#include "plugin.hpp"
#include "tl/ui/panel.hpp"
#include "tl/ui/sliders.hpp"
#include "tl/dsp/lfo.hpp"

struct TL_LowF : Module {
	enum ParamId {
		// General controls
		AMP_KNOB_PARAM,
		FREQ_KNOB_PARAM,

		// Multipliers
		MULTIPLIER1_PARAM,
		MULTIPLIER2_PARAM,
		MULTIPLIER3_PARAM,
		MULTIPLIER4_PARAM,

		// Waves
		WAVE1_PARAM,
		WAVE2_PARAM,
		WAVE3_PARAM,
		WAVE4_PARAM,

		PARAMS_LEN
	};

	enum InputId {
		AMP_CV_INPUT,
		FREQ_CV_INPUT,
		INPUTS_LEN
	};

	enum OutputId {
		OUT1_OUTPUT,
		OUT2_OUTPUT,
		OUT3_OUTPUT,
		OUT4_OUTPUT,
		OUTPUTS_LEN
	};

	enum LightId {
		LED1_LIGHT,
		LED2_LIGHT,
		LED3_LIGHT,
		LED4_LIGHT,
		LIGHTS_LEN
	};

	float phase = 0.f;
	dsp::ClockDivider lightDivider;

	static constexpr int LIGHT_DIVISION = 16;

	TL_LowF() {
		config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);
		lightDivider.setDivision(LIGHT_DIVISION);

		// General controls
		configParam(FREQ_KNOB_PARAM, -8.f, 10.f, 1.f, "Frequency", " Hz", 2.f, 1.f);

		// AMP is peak amplitude in volts, 0..5V, default 2.5V (center/up position)
		configParam(AMP_KNOB_PARAM, 0.f, 5.f, 2.5f, "Amplitude", " V");

		// Multipliers
		configSwitch(MULTIPLIER1_PARAM, 0.f, 2.f, 0.f, "Multiplier 1", {"x1", "x2", "x3"});
		configSwitch(MULTIPLIER2_PARAM, 0.f, 2.f, 0.f, "Multiplier 2", {"x1", "x2", "x3"});
		configSwitch(MULTIPLIER3_PARAM, 0.f, 2.f, 0.f, "Multiplier 3", {"x1", "x2", "x3"});
		configSwitch(MULTIPLIER4_PARAM, 0.f, 2.f, 0.f, "Multiplier 4", {"x1", "x2", "x3"});

		// Waves
		configSwitch(WAVE1_PARAM, 0.f, 2.f, 0.f, "Wave 1", {"Sine", "Triangle", "Square"});
		configSwitch(WAVE2_PARAM, 0.f, 2.f, 0.f, "Wave 2", {"Sine", "Triangle", "Square"});
		configSwitch(WAVE3_PARAM, 0.f, 2.f, 0.f, "Wave 3", {"Sine", "Triangle", "Square"});
		configSwitch(WAVE4_PARAM, 0.f, 2.f, 0.f, "Wave 4", {"Sine", "Triangle", "Square"});

		// Inputs
		configInput(AMP_CV_INPUT, "Amplitude CV");
		configInput(FREQ_CV_INPUT, "Frequency CV");

		// Outputs
		configOutput(OUT1_OUTPUT, "Channel 1");
		configOutput(OUT2_OUTPUT, "Channel 2");
		configOutput(OUT3_OUTPUT, "Channel 3");
		configOutput(OUT4_OUTPUT, "Channel 4");
	}

	// Main cycle.
	void process(const ProcessArgs& args) override {
		// Frequency control
		// If CV is connected, ignore knob.
		float freqControl;
		if (inputs[FREQ_CV_INPUT].isConnected()) {
			// 0..10V mapped to -8..10, same full travel as knob
			float cv = clamp(inputs[FREQ_CV_INPUT].getVoltage(), 0.f, 10.f);
			freqControl = cv * 1.8f - 8.f;
		}
		else {
			freqControl = params[FREQ_KNOB_PARAM].getValue();
		}

		float baseFreq = dsp::exp2_taylor5(freqControl);
		if (baseFreq > 1024.f)
			baseFreq = 1024.f;

		// Amplitude control
		// If CV is connected, ignore knob.
		float amplitude;
		if (inputs[AMP_CV_INPUT].isConnected()) {
			// 0..10V mapped to 0..5V
			float cv = clamp(inputs[AMP_CV_INPUT].getVoltage(), 0.f, 10.f);
			amplitude = cv * 0.5f;
		}
		else {
			amplitude = params[AMP_KNOB_PARAM].getValue();
		}
		// Advance master phase with base frequency
		phase += baseFreq * args.sampleTime;
		if (phase >= 1.f)
			phase -= std::floor(phase);
		const bool updateLights = lightDivider.process();

		static constexpr int outputIds[4] = {
			OUT1_OUTPUT,
			OUT2_OUTPUT,
			OUT3_OUTPUT,
			OUT4_OUTPUT
		};

		static constexpr int ledIds[4] = {
			LED1_LIGHT,
			LED2_LIGHT,
			LED3_LIGHT,
			LED4_LIGHT
		};

		if (amplitude <= 0.f) {
			for (int i = 0; i < 4; i++) {
				outputs[outputIds[i]].setVoltage(0.f);
				if (updateLights)
					lights[ledIds[i]].setBrightnessSmooth(0.f, args.sampleTime * LIGHT_DIVISION);
			}
			return;
		}

		// Read stepped params
		int mults[4] = {
			(int) (params[MULTIPLIER1_PARAM].getValue() + 0.5f) + 1,
			(int) (params[MULTIPLIER2_PARAM].getValue() + 0.5f) + 1,
			(int) (params[MULTIPLIER3_PARAM].getValue() + 0.5f) + 1,
			(int) (params[MULTIPLIER4_PARAM].getValue() + 0.5f) + 1
		};

		int waves[4] = {
			(int) (params[WAVE1_PARAM].getValue() + 0.5f),
			(int) (params[WAVE2_PARAM].getValue() + 0.5f),
			(int) (params[WAVE3_PARAM].getValue() + 0.5f),
			(int) (params[WAVE4_PARAM].getValue() + 0.5f)
		};

		static constexpr float phaseOffsets[4] = {
			0.00f,  //   0°
			0.25f,  //  90°
			0.50f,  // 180°
			0.75f   // 270°
		};

		for (int i = 0; i < 4; i++) {
			float p = phase * mults[i] + phaseOffsets[i];
			p -= (int) p;

			float wave = tl::evalLfoWave(waves[i], p);     // [-1, 1]
			float out = wave * amplitude;           // bipolar, peak = amplitude

			outputs[outputIds[i]].setVoltage(out);

			// LED:
			if (updateLights) {
				float ledBrightness = std::fabs(out) * 0.2f;
				lights[ledIds[i]].setBrightnessSmooth(ledBrightness, args.sampleTime * LIGHT_DIVISION);
			}
		}
	}
};

struct TL_LowFWidget : ModuleWidget {
	TL_LowFWidget(TL_LowF* module) {
		setModule(module);
		setPanel(createPanel(asset::plugin(pluginInstance, "res/TL_LowF.svg")));

		// Screws
		tl::ui::addPanelScrews(this);

		// General controls
		addParam(createParamCentered<Rogan1PSWhite>(mm2px(Vec(11.207, 25.205)), module, TL_LowF::AMP_KNOB_PARAM));
		addParam(createParamCentered<Rogan1PSWhite>(mm2px(Vec(34.19, 25.176)), module, TL_LowF::FREQ_KNOB_PARAM));

		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(9.115, 43.668)), module, TL_LowF::AMP_CV_INPUT));
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(36.313, 43.657)), module, TL_LowF::FREQ_CV_INPUT));

		// Multipliers
		addParam(createParamCentered<tl::ui::MiniVSlider>(mm2px(Vec(8.188, 78.412)), module, TL_LowF::MULTIPLIER1_PARAM));
		addParam(createParamCentered<tl::ui::MiniVSlider>(mm2px(Vec(37.613, 78.436)), module, TL_LowF::MULTIPLIER2_PARAM));
		addParam(createParamCentered<tl::ui::MiniVSlider>(mm2px(Vec(8.179, 109.092)), module, TL_LowF::MULTIPLIER3_PARAM));
		addParam(createParamCentered<tl::ui::MiniVSlider>(mm2px(Vec(37.594, 109.159)), module, TL_LowF::MULTIPLIER4_PARAM));
		
		// Waves
		addParam(createParamCentered<tl::ui::MiniVSlider>(mm2px(Vec(16.121, 76.85)), module, TL_LowF::WAVE1_PARAM));
		addParam(createParamCentered<tl::ui::MiniVSlider>(mm2px(Vec(29.661, 76.8)), module, TL_LowF::WAVE2_PARAM));
		addParam(createParamCentered<tl::ui::MiniVSlider>(mm2px(Vec(16.124, 107.551)), module, TL_LowF::WAVE3_PARAM));
		addParam(createParamCentered<tl::ui::MiniVSlider>(mm2px(Vec(29.651, 107.487)), module, TL_LowF::WAVE4_PARAM));
		
		// Outputs
		addOutput(createOutputCentered<DarkPJ301MPort>(mm2px(Vec(10.242, 61.627)), module, TL_LowF::OUT1_OUTPUT));
		addOutput(createOutputCentered<DarkPJ301MPort>(mm2px(Vec(35.47, 61.663)), module, TL_LowF::OUT2_OUTPUT));
		addOutput(createOutputCentered<DarkPJ301MPort>(mm2px(Vec(8.658, 92.319)), module, TL_LowF::OUT3_OUTPUT));
		addOutput(createOutputCentered<DarkPJ301MPort>(mm2px(Vec(37.063, 92.329)), module, TL_LowF::OUT4_OUTPUT));

		// Leds
		addChild(createLightCentered<SmallLight<WhiteLight>>(mm2px(Vec(5.24, 56.334)), module, TL_LowF::LED1_LIGHT));
		addChild(createLightCentered<SmallLight<WhiteLight>>(mm2px(Vec(40.406, 56.31)), module, TL_LowF::LED2_LIGHT));
		addChild(createLightCentered<SmallLight<WhiteLight>>(mm2px(Vec(3.43, 97.54)), module, TL_LowF::LED3_LIGHT));
		addChild(createLightCentered<SmallLight<WhiteLight>>(mm2px(Vec(42.23, 97.515)), module, TL_LowF::LED4_LIGHT));
	}
};

Model* modelTL_LowF = createModel<TL_LowF, TL_LowFWidget>("TL_LowF");
