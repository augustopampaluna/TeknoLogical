#include "plugin.hpp"
#include "tl/ui/panel.hpp"
#include "tl/dsp/dsp_utils.hpp"
#include "tl/dsp/polyblep_osc.hpp"
#include "tl/dsp/trigger_source.hpp"


// -----------------------------------------------------------------------------
// Module: mono bass voice with macro DJ-style filter and two timbres.
// - PolyBLEP core, decay envelope, anti-click micro-attack.
// - Macro filter: center=bypass; left=LP; right=HP (with dynamic-Q in DSP).
// -----------------------------------------------------------------------------
struct TL_Bass : Module {
	enum ParamId {
		BTN_TRIG_PARAM,
		FILTER_KNOB_PARAM,     // -10..+10  (0=bypass; <0 LP; >0 HP)
		DECAY_KNOB_PARAM,      // -10..+10
		TIMBRE_SELECTOR_PARAM, // “1 / 2”
		PARAMS_LEN
	};
	enum InputId {
		TRIGGER_JACK_INPUT,
		VOCT_JACK_INPUT,       // limited to ±2 oct
		FILTER_JACK_INPUT,     // sums with knob, same -10..+10 range
		DECAY_JACK_INPUT,
		INPUTS_LEN
	};
	enum OutputId { OUT_MONO_OUTPUT, OUTPUTS_LEN };
	enum LightId { BTN_TRIG_LIGHT, LIGHTS_LEN };

	// --- DSP state (triggers, oscillator) ---
	tl::TriggerSource trigger;  // jack or button
	tl::PolyBLEPOsc osc;

	// --- Envelope / click-free retrigger ---
	tl::DecayEnvelope env; // main D-envelope
	// On every trigger the gain moves from its current level to the new note
	// over a 2 ms S-curve, so retriggers never cut the previous note.
	tl::RetriggerRamp retrigger;
	static constexpr float RETRIGGER_TIME = 0.002f;

	// --- Macro filter stages: coefficients at control rate ---
	tl::CachedLowPass lowFilter;
	tl::CachedHighPass highFilter;
	// The knob + CV value is smoothed every sample and the coefficients are
	// updated every FILTER_DIVISION samples, so a moving CV costs no trig and
	// pow per sample and the sweep has no audible steps.
	static constexpr int FILTER_DIVISION = 16;
	static constexpr float FILTER_SMOOTH_TAU = 0.001f;
	// Crossfade into / out of the bypass at the centre of the knob.
	static constexpr float FILTER_BYPASS_FADE = 0.005f;
	dsp::ClockDivider filterDivider;
	tl::OnePoleSmoother filterSmoother;
	bool filterSmootherReady = false;

	// --- Timbre 2 tone stages (fixed) ---
	tl::HighPassFilter preT2HP;   // tighten < ~50 Hz
	tl::LowPassFilter postT2LP;  // soften > ~6 kHz

	// --- DC blocker ---
	tl::HighPassFilter dcBlock;

	// --- V/Oct handling ---
	bool voctWasConnected = false;

	// 0 V = 440 Hz; default pitch offset so C2 ~ 65.4 Hz
	static constexpr float BASE_V_DEFAULT = -2.75f;

	// Trigger LED pulse holder
	dsp::PulseGenerator trigLed;
	// Lights are written every LIGHT_DIVISION samples, not at audio rate.
	static constexpr int LIGHT_DIVISION = 32;
	dsp::ClockDivider lightDivider;

	TL_Bass() {
		config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);
		configButton(BTN_TRIG_PARAM, "Trigger");
		configParam(FILTER_KNOB_PARAM, -10.f, 10.f, 0.f, "Filter");
		configParam(DECAY_KNOB_PARAM, -10.f, 10.f, 0.f, "Decay");
		configSwitch(TIMBRE_SELECTOR_PARAM, 0.f, 1.f, 1.f, "Timbre", {"2", "1"}); // panel labels

		configInput(TRIGGER_JACK_INPUT, "Trigger");
		configInput(VOCT_JACK_INPUT,    "V/Oct (±2 oct)");
		configInput(FILTER_JACK_INPUT,  "Filter CV");
		configInput(DECAY_JACK_INPUT,   "Decay CV");
		configOutput(OUT_MONO_OUTPUT,   "Mono");

		filterDivider.setDivision(FILTER_DIVISION);
		lightDivider.setDivision(LIGHT_DIVISION);
	}

	// -------------------------------------------------------------------------
	// SR-dependent setup (oscillator rate, DC blocker, tone).
	// -------------------------------------------------------------------------
	void onSampleRateChange(const SampleRateChangeEvent& e) override {
		Module::onSampleRateChange(e);
		const float sr = e.sampleRate;
		osc.setSampleRate(sr);

		// DC-block ~20 Hz
		dcBlock.setCutoff(20.f, sr);

		// Timbre 2: fixed tone stages
		preT2HP.setCutoff(45.f, sr);    // trim ultra-low rumble
		postT2LP.setCutoff(6000.f, sr); // round the harsh top

		lowFilter.bypass.setTime(FILTER_BYPASS_FADE, sr);
		highFilter.bypass.setTime(FILTER_BYPASS_FADE, sr);
	}

	// -------------------------------------------------------------------------
	// Process: trigger handling, pitch, oscillator, timbre, macro filter, VCA.
	// -------------------------------------------------------------------------
	void process(const ProcessArgs& args) override {
		const float sr = args.sampleRate;

		// --- Trigger from jack or button (rising edge, 0.1 / 1 V) ---
		bool fired = trigger.process(inputs[TRIGGER_JACK_INPUT].getVoltage(), params[BTN_TRIG_PARAM].getValue());

		// Retrigger on V/Oct unplug event (restore default note)
		const bool voctNow = inputs[VOCT_JACK_INPUT].isConnected();
		if (voctWasConnected && !voctNow) {
			fired = true;
		}
		voctWasConnected = voctNow;

		// Short LED pulse on trigger
		if (fired) trigLed.trigger(1e-3f);
		const bool ledOn = trigLed.process(args.sampleTime);
		if (lightDivider.process())
			lights[BTN_TRIG_LIGHT].setBrightness(ledOn ? 1.f : 0.f);

		// --- Decay (knob + CV) ---
		const bool decayCvConnected = inputs[DECAY_JACK_INPUT].isConnected();
		float decayParam = params[DECAY_KNOB_PARAM].getValue()
			+ (decayCvConnected ? inputs[DECAY_JACK_INPUT].getVoltage() : 0.f);
		decayParam = clamp(decayParam, -10.f, 10.f);

		if (fired) {
			env.trigger(decayParam, sr);
			retrigger.trigger(RETRIGGER_TIME);
		}

		// --- Pitch (1 V/oct, clamped ±2 oct) ---
		const float pitchIn = voctNow ? clamp(inputs[VOCT_JACK_INPUT].getVoltage(), -2.f, 2.f) : 0.f;
		const float pitchV  = BASE_V_DEFAULT + pitchIn;

		// Fast 2^x and Nyquist-safe ceiling
		float freq = 440.f * dsp::exp2_taylor5(pitchV);
		const float nyqSafe = 0.45f * sr;
		if (freq > nyqSafe) freq = nyqSafe;
		osc.setFreq(freq);

		// --- Oscillator: advance once, read only the active timbre's shapes ---
		osc.advance();

		// Panel switch: > 0.5 => timbre "1" (clean)
		const bool pos1_clean = params[TIMBRE_SELECTOR_PARAM].getValue() > 0.5f;

		// --- Timbre paths (pre) ---
		float pre = 0.f;
		if (pos1_clean) {
			// Timbre 1: near-sine with slight soft drive
			const float clean = 0.90f * osc.sine() + 0.10f * osc.triangle();
			pre = tl::fastTanh(1.05f * clean);
		} else {
			// Timbre 2: aggressive “MM”-style blend + tone shaping
			float mixCore = 0.55f * osc.squareBLEP(0.48f) + 0.45f * osc.sawBLEP();
			mixCore = preT2HP.process(mixCore);
			mixCore = 0.85f * mixCore + 0.15f * osc.subSine();
			const float shaped = tl::fastTanh(1.40f * mixCore) * 0.9f + 0.1f * mixCore;
			pre = postT2LP.process(shaped);
		}

		// --- Envelope with click-free retrigger ---
		const float gain = retrigger.process(env.process(), args.sampleTime);

		// --- Macro filter (LP<0 | bypass=0 | >0 HP), coefficients at control rate ---
		const bool filtCvConnected = inputs[FILTER_JACK_INPUT].isConnected();
		float filterVal = params[FILTER_KNOB_PARAM].getValue()
			+ (filtCvConnected ? inputs[FILTER_JACK_INPUT].getVoltage() : 0.f);
		filterVal = clamp(filterVal, -10.f, 10.f);

		const bool firstSample = !filterSmootherReady;
		if (firstSample) {
			filterSmoother.reset(filterVal);
			filterSmootherReady = true;
		}
		float filterSmooth = filterSmoother.process(filterVal, args.sampleTime, FILTER_SMOOTH_TAU);
		// Land exactly on the target, so a still knob stops recomputing.
		if (std::fabs(filterSmooth - filterVal) < 1e-3f) {
			filterSmoother.reset(filterVal);
			filterSmooth = filterVal;
		}
		if (filterDivider.process() || firstSample) {
			lowFilter.update(filterSmooth, sr);
			highFilter.update(filterSmooth, sr);
		}

		float x = pre;
		x = lowFilter.processAudio(x);
		x = highFilter.processAudio(x);

		// --- VCA, DC block, scaling, output ---
		float out = x * gain;
		out = dcBlock.process(out);
		out = tl::softLimit5V(out * 5.f);

		outputs[OUT_MONO_OUTPUT].setVoltage(out);
	}
};

// -----------------------------------------------------------------------------
// Widget (panel & controls layout).
// -----------------------------------------------------------------------------
struct TL_BassWidget : ModuleWidget {
	TL_BassWidget(TL_Bass* module) {
		setModule(module);
		setPanel(createPanel(asset::plugin(pluginInstance, "res/TL_Bass.svg")));

		tl::ui::addPanelScrews(this);

		addParam(createLightParamCentered<VCVLightButton<LargeSimpleLight<WhiteLight>>>(mm2px(Vec(15.142, 24.404)), module, TL_Bass::BTN_TRIG_PARAM, TL_Bass::BTN_TRIG_LIGHT));
		addParam(createParamCentered<Rogan1PSWhite>(mm2px(Vec(15.056, 46.994)), module, TL_Bass::FILTER_KNOB_PARAM));
		addParam(createParamCentered<Rogan1PSWhite>(mm2px(Vec(14.933, 68.928)), module, TL_Bass::DECAY_KNOB_PARAM));
		addParam(createParamCentered<CKSS>(mm2px(Vec(7.957, 109.690)), module, TL_Bass::TIMBRE_SELECTOR_PARAM));

		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(6.297, 28.152)), module, TL_Bass::TRIGGER_JACK_INPUT));
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(24.206, 28.152)), module, TL_Bass::VOCT_JACK_INPUT));
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(7.891, 92.414)), module, TL_Bass::FILTER_JACK_INPUT));
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(22.650, 92.422)), module, TL_Bass::DECAY_JACK_INPUT));

		addOutput(createOutputCentered<DarkPJ301MPort>(mm2px(Vec(22.638, 108.322)), module, TL_Bass::OUT_MONO_OUTPUT));
	}
};

Model* modelTL_Bass = createModel<TL_Bass, TL_BassWidget>("TL_Bass");
