#include "plugin.hpp"
#include "tl/ui/panel.hpp"
#include "tl/ui/text_display.hpp"
#include "tl/dsp/clock.hpp"
#include "tl/dsp/trigger_source.hpp"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <string>
#include <vector>


// Ratios of the CUSTOM output, in knob order (pulses per beat = num / den).
struct RelojRatio {
	const char* label;
	int num;
	int den;
};

static const RelojRatio RELOJ_RATIOS[] = {
	{"/16", 1, 16}, {"/8", 1, 8}, {"/4", 1, 4}, {"/3", 1, 3}, {"/2", 1, 2},
	{"x1", 1, 1}, {"x1.5", 3, 2}, {"x2", 2, 1}, {"x2.5", 5, 2}, {"x3", 3, 1},
	{"x4", 4, 1}, {"x6", 6, 1}, {"x8", 8, 1},
};
static const int RELOJ_RATIO_COUNT = sizeof(RELOJ_RATIOS) / sizeof(RELOJ_RATIOS[0]);
static const int RELOJ_RATIO_DEFAULT = 5;  // x1


// Master clock. One master position, in beats, drives every output.
struct TL_Reloj : Module {
	enum ParamId {
		RUN_PARAM,
		RESET_PARAM,
		CUSTOM_PARAM,
		FINE_PARAM,
		BPM_PARAM,
		SWING_PARAM,
		WIDTH_PARAM,
		PARAMS_LEN
	};
	enum InputId {
		RUN_INPUT,
		RESET_INPUT,
		INPUTS_LEN
	};
	enum OutputId {
		// The clock outputs come first, in the same order as tracks[] and gates[].
		X1_OUTPUT,
		X2_OUTPUT,
		X4_OUTPUT,
		CUSTOM_OUTPUT,
		MIN_OUTPUT,
		HOUR_OUTPUT,
		CLOCKS_LEN,
		RUN_OUTPUT = CLOCKS_LEN,
		RESET_OUTPUT,
		OUTPUTS_LEN
	};
	static constexpr int RING_STEPS = 16;
	enum LightId {
		RUN_LIGHT,
		RESET_LIGHT,
		// Rings: first LED at 12 o'clock, then clockwise.
		ENUMS(X1_LIGHT, RING_STEPS),
		ENUMS(X2_LIGHT, RING_STEPS),
		ENUMS(X4_LIGHT, RING_STEPS),
		LIGHTS_LEN
	};

	static constexpr float MAX_BPM = 200.f;
	// Beats per turn of the clock hands: each one passes a number exactly on
	// every pulse of its output.
	static constexpr double MIN_HAND_BEATS = 8.0;
	static constexpr double HOUR_HAND_BEATS = 96.0;
	// The master position wraps here. Every ratio, LED ring and hand completes a
	// whole number of cycles in 96 beats, so the wrap is seamless.
	static constexpr double CYCLE_BEATS = 96.0;
	// Full swing delays the even 16ths by a third of a 16th (triplet feel).
	static constexpr double MAX_SWING = 1.0 / 3.0;
	static constexpr float TRIGGER_TIME = 1e-3f;  // RUN and RESET outputs
	static constexpr int CONTROL_DIVISION = 32;   // knobs and lights

	std::atomic<bool> running{false};
	double beat = 0.0;
	std::atomic<float> displayBeat{0.f};  // copy of beat for the UI thread
	double beatsPerSecond = 2.0;
	double swing = 0.0;
	float gateTime = 0.01f;

	tl::ClockTrack tracks[CLOCKS_LEN];
	tl::ClockGate gates[OUTPUTS_LEN];
	tl::TriggerSource runTrigger;
	tl::TriggerSource resetTrigger;
	dsp::ClockDivider controlDivider;
	bool resetSeen = false;  // a reset happened since the last light update

	TL_Reloj() {
		config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);

		configButton(RUN_PARAM, "Run");
		configButton(RESET_PARAM, "Reset");

		std::vector<std::string> ratioLabels;
		for (int i = 0; i < RELOJ_RATIO_COUNT; ++i)
			ratioLabels.push_back(RELOJ_RATIOS[i].label);
		configSwitch(CUSTOM_PARAM, 0.f, RELOJ_RATIO_COUNT - 1, RELOJ_RATIO_DEFAULT, "Custom ratio", ratioLabels);

		configParam(BPM_PARAM, 60.f, MAX_BPM, 120.f, "Tempo", " BPM")->snapEnabled = true;
		configParam(FINE_PARAM, 0.f, 99.f, 0.f, "Fine tempo", " BPM", 0.f, 0.01f)->snapEnabled = true;
		configParam(SWING_PARAM, 0.f, 1.f, 0.f, "Swing", "%", 0.f, 100.f);
		// The longest gate still ends before the next pulse at 200 BPM x8 (37.5 ms).
		configParam(WIDTH_PARAM, 1.f, 30.f, 10.f, "Pulse width", " ms");

		configInput(RUN_INPUT, "Run trigger");
		configInput(RESET_INPUT, "Reset trigger");

		configOutput(X1_OUTPUT, "x1 clock");
		configOutput(X2_OUTPUT, "x2 clock");
		configOutput(X4_OUTPUT, "x4 clock");
		configOutput(CUSTOM_OUTPUT, "Custom clock");
		configOutput(MIN_OUTPUT, "Minute clock");
		configOutput(HOUR_OUTPUT, "Hour clock");
		configOutput(RUN_OUTPUT, "Run trigger");
		configOutput(RESET_OUTPUT, "Reset trigger");

		tracks[X1_OUTPUT] = tl::ClockTrack(1, 1);
		tracks[X2_OUTPUT] = tl::ClockTrack(2, 1);
		tracks[X4_OUTPUT] = tl::ClockTrack(4, 1);
		tracks[CUSTOM_OUTPUT] = tl::ClockTrack(1, 1);
		tracks[MIN_OUTPUT] = tl::ClockTrack(3, 2);   // 3 pulses every 2 beats
		tracks[HOUR_OUTPUT] = tl::ClockTrack(1, 8);  // 1 pulse every 8 beats

		controlDivider.setDivision(CONTROL_DIVISION);
	}

	void onReset(const ResetEvent& e) override {
		Module::onReset(e);
		running = false;
		rewind();
		for (tl::ClockGate& gate : gates)
			gate.reset();
	}

	// Back to beat 1. Every clock output fires on the next running sample.
	void rewind() {
		beat = 0.0;
		for (tl::ClockTrack& track : tracks)
			track.reset();
	}

	void processTransport() {
		if (runTrigger.process(inputs[RUN_INPUT].getVoltage(), params[RUN_PARAM].getValue())) {
			running = !running;
			gates[RUN_OUTPUT].trigger(TRIGGER_TIME);
		}
		if (resetTrigger.process(inputs[RESET_INPUT].getVoltage(), params[RESET_PARAM].getValue())) {
			rewind();
			resetSeen = true;
			gates[RESET_OUTPUT].trigger(TRIGGER_TIME);
		}
	}

	void processClocks() {
		for (int i = 0; i < CLOCKS_LEN; ++i) {
			if (tracks[i].process(beat, i == X4_OUTPUT ? swing : 0.0))
				gates[i].trigger(gateTime);
		}
	}

	// Tempo set by the BPM and FINE knobs.
	float getBpm() {
		const float bpm = params[BPM_PARAM].getValue() + params[FINE_PARAM].getValue() * 0.01f;
		return std::min(bpm, MAX_BPM);
	}

	// Position of the CUSTOM knob in RELOJ_RATIOS.
	int getRatioIndex() {
		return clamp((int) std::round(params[CUSTOM_PARAM].getValue()), 0, RELOJ_RATIO_COUNT - 1);
	}

	void readControls() {
		beatsPerSecond = getBpm() / 60.0;
		swing = params[SWING_PARAM].getValue() * MAX_SWING;
		gateTime = params[WIDTH_PARAM].getValue() * 1e-3f;

		const RelojRatio& ratio = RELOJ_RATIOS[getRatioIndex()];
		tracks[CUSTOM_OUTPUT].setRatio(ratio.num, ratio.den, beat);
	}

	// One lit LED per ring: the last pulse of its output (12 o'clock before the first).
	void writeRing(int firstLight, const tl::ClockTrack& track) {
		const int lit = std::max(track.index, 0) % RING_STEPS;
		for (int i = 0; i < RING_STEPS; ++i)
			lights[firstLight + i].setBrightness(i == lit ? 1.f : 0.f);
	}

	void writeLights(float deltaTime) {
		lights[RUN_LIGHT].setBrightness(running ? 1.f : 0.f);
		lights[RESET_LIGHT].setBrightnessSmooth(resetSeen ? 1.f : 0.f, deltaTime);
		resetSeen = false;

		writeRing(X1_LIGHT, tracks[X1_OUTPUT]);
		writeRing(X2_LIGHT, tracks[X2_OUTPUT]);
		writeRing(X4_LIGHT, tracks[X4_OUTPUT]);
	}

	void process(const ProcessArgs& args) override {
		processTransport();
		if (running)
			processClocks();

		// After the clocks, so a ratio change never swallows a pulse due now.
		if (controlDivider.process()) {
			readControls();
			displayBeat = (float) beat;
			writeLights(args.sampleTime * CONTROL_DIVISION);
		}

		if (running) {
			beat += beatsPerSecond * args.sampleTime;
			if (beat >= CYCLE_BEATS)
				beat -= CYCLE_BEATS;
		}

		for (int i = 0; i < OUTPUTS_LEN; ++i)
			outputs[i].setVoltage(gates[i].process(args.sampleTime) ? 10.f : 0.f);
	}
};


// The small ring LED: 1.33 mm, between Rack's TinyLight and SmallLight.
template <typename TBase>
struct RelojSmallLight : TBase {
	RelojSmallLight() {
		this->box.size = mm2px(Vec(1.33f, 1.33f));
	}
};


// Shows the tempo, or the CUSTOM ratio for a moment after its knob moves.
struct RelojDisplay : tl::ui::TextDisplay {
	static constexpr double RATIO_TIME = 1.0;  // seconds

	TL_Reloj* module = nullptr;
	int lastRatio = -1;
	double ratioUntil = 0.0;

	void step() override {
		TextDisplay::step();
		if (!module) {
			text = "120.00";  // module browser preview
			return;
		}

		const double now = system::getTime();
		const int ratio = module->getRatioIndex();
		if (ratio != lastRatio) {
			// Not on the first frame: opening a patch shows the tempo.
			if (lastRatio >= 0)
				ratioUntil = now + RATIO_TIME;
			lastRatio = ratio;
		}
		text = now < ratioUntil ? RELOJ_RATIOS[ratio].label : string::f("%.2f", module->getBpm());
	}
};


// The minute and hour hands. The SVGs point at 12 o'clock and turn around the
// middle of their bottom edge, placed at the center of this widget.
struct RelojHands : TransparentWidget {
	struct Hand {
		std::shared_ptr<window::Svg> svg;
		double beatsPerTurn = 1.0;
		double turn = 0.0;  // 0..1, clockwise from 12 o'clock

		// Moves at the clock speed and glides to the real position. This hides the
		// steps of the audio blocks and turns a reset into a short sweep.
		void update(double beat, double beatsPerSecond, double deltaTime) {
			turn += beatsPerSecond / beatsPerTurn * deltaTime;
			double error = beat / beatsPerTurn - turn;
			error -= std::round(error);  // shortest way around
			turn += error * (1.0 - std::exp(-deltaTime / GLIDE_TIME));
			turn -= std::floor(turn);
		}
	};

	static constexpr double GLIDE_TIME = 0.05;  // seconds; a reset sweep lasts about 0.2 s

	TL_Reloj* module = nullptr;
	Hand minute;
	Hand hour;

	RelojHands() {
		minute.svg = Svg::load(asset::plugin(pluginInstance, "res/custom_components/RelojHandMin.svg"));
		minute.beatsPerTurn = TL_Reloj::MIN_HAND_BEATS;
		hour.svg = Svg::load(asset::plugin(pluginInstance, "res/custom_components/RelojHandHour.svg"));
		hour.beatsPerTurn = TL_Reloj::HOUR_HAND_BEATS;

		// Ten past ten, for the module browser preview.
		minute.turn = 2.0 / 12.0;
		hour.turn = (10.0 + 1.0 / 6.0) / 12.0;
	}

	void setModule(TL_Reloj* module) {
		this->module = module;
		if (module) {
			const double beat = module->displayBeat;
			minute.turn = beat / minute.beatsPerTurn;
			hour.turn = beat / hour.beatsPerTurn;
		}
	}

	void step() override {
		TransparentWidget::step();
		if (!module)
			return;
		const double deltaTime = clamp((float) APP->window->getLastFrameDuration(), 0.f, 0.1f);
		const double beatsPerSecond = module->running ? module->getBpm() / 60.0 : 0.0;
		const double beat = module->displayBeat;
		minute.update(beat, beatsPerSecond, deltaTime);
		hour.update(beat, beatsPerSecond, deltaTime);
	}

	// Light layer: the hands stay bright when the room lights are dimmed.
	void drawLayer(const DrawArgs& args, int layer) override {
		if (layer == 1) {
			drawHand(args.vg, hour);
			drawHand(args.vg, minute);
			drawHub(args.vg);
		}
		TransparentWidget::drawLayer(args, layer);
	}

private:
	void drawHand(NVGcontext* vg, const Hand& hand) {
		if (!hand.svg || !hand.svg->handle)
			return;
		const Vec size = hand.svg->getSize();
		nvgSave(vg);
		nvgTranslate(vg, box.size.x * 0.5f, box.size.y * 0.5f);
		nvgRotate(vg, (float) (2.0 * M_PI * hand.turn));
		nvgTranslate(vg, -size.x * 0.5f, -size.y);
		hand.svg->draw(vg);
		nvgRestore(vg);
	}

	// Round joint, the same size as the dot on the panel.
	void drawHub(NVGcontext* vg) {
		nvgBeginPath(vg);
		nvgCircle(vg, box.size.x * 0.5f, box.size.y * 0.5f, mm2px(0.905f));
		nvgFillColor(vg, nvgRGB(0xff, 0xff, 0xff));
		nvgFill(vg);
	}
};


struct TL_RelojWidget : ModuleWidget {
	TL_RelojWidget(TL_Reloj* module) {
		setModule(module);
		setPanel(createPanel(asset::plugin(pluginInstance, "res/TL_Reloj.svg")));

		tl::ui::addPanelScrews(this);

		// Buttons (with integrated lights)
		addParam(createLightParamCentered<VCVLightButton<MediumSimpleLight<BlueLight>>>(mm2px(Vec(14.015, 13.625)), module, TL_Reloj::RUN_PARAM, TL_Reloj::RUN_LIGHT));
		addParam(createLightParamCentered<VCVLightButton<MediumSimpleLight<BlueLight>>>(mm2px(Vec(46.622, 13.531)), module, TL_Reloj::RESET_PARAM, TL_Reloj::RESET_LIGHT));

		// Knobs
		addParam(createParamCentered<Trimpot>(mm2px(Vec(20.564, 23.075)), module, TL_Reloj::CUSTOM_PARAM));
		addParam(createParamCentered<Trimpot>(mm2px(Vec(40.394, 23.065)), module, TL_Reloj::FINE_PARAM));
		addParam(createParamCentered<Rogan1PWhite>(mm2px(Vec(30.461, 32.830)), module, TL_Reloj::BPM_PARAM));
		addParam(createParamCentered<Rogan1PWhite>(mm2px(Vec(10.926, 36.076)), module, TL_Reloj::SWING_PARAM));
		addParam(createParamCentered<Rogan1PWhite>(mm2px(Vec(50.083, 36.026)), module, TL_Reloj::WIDTH_PARAM));

		// Inputs
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(6.518, 20.311)), module, TL_Reloj::RUN_INPUT));
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(54.362, 20.377)), module, TL_Reloj::RESET_INPUT));

		// Outputs
		addOutput(createOutputCentered<DarkPJ301MPort>(mm2px(Vec(6.062, 95.204)), module, TL_Reloj::X1_OUTPUT));
		addOutput(createOutputCentered<DarkPJ301MPort>(mm2px(Vec(15.213, 101.632)), module, TL_Reloj::X2_OUTPUT));
		addOutput(createOutputCentered<DarkPJ301MPort>(mm2px(Vec(25.584, 104.912)), module, TL_Reloj::X4_OUTPUT));
		addOutput(createOutputCentered<DarkPJ301MPort>(mm2px(Vec(35.397, 104.919)), module, TL_Reloj::CUSTOM_OUTPUT));
		addOutput(createOutputCentered<DarkPJ301MPort>(mm2px(Vec(45.596, 101.711)), module, TL_Reloj::MIN_OUTPUT));
		addOutput(createOutputCentered<DarkPJ301MPort>(mm2px(Vec(54.963, 95.195)), module, TL_Reloj::HOUR_OUTPUT));
		addOutput(createOutputCentered<DarkPJ301MPort>(mm2px(Vec(7.129, 111.605)), module, TL_Reloj::RUN_OUTPUT));
		addOutput(createOutputCentered<DarkPJ301MPort>(mm2px(Vec(53.923, 111.577)), module, TL_Reloj::RESET_OUTPUT));

		// LED rings: x4 outside, x2 in the middle, x1 inside. Radii of the panel circles.
		addRing(module, TL_Reloj::X4_LIGHT, 22.182f);
		addRing(module, TL_Reloj::X2_LIGHT, 19.273f);
		addRing(module, TL_Reloj::X1_LIGHT, 16.365f);

		// Display, on the frame drawn in the panel
		RelojDisplay* display = new RelojDisplay;
		display->module = module;
		display->box.pos = mm2px(Vec(19.279, 8.756));
		display->box.size = mm2px(Vec(22.528, 8.848));
		display->color = nvgRGB(0x00, 0xfd, 0xfd);
		display->stretchX = 0.94f;
		addChild(display);

		// Hands, inside the white circle of the clock face
		RelojHands* hands = new RelojHands;
		hands->setModule(module);
		hands->box.size = mm2px(Vec(27.f, 27.f));
		hands->box.pos = mm2px(clockCenter()).minus(hands->box.size.div(2.f));
		addChild(hands);
	}

	static Vec clockCenter() {
		return Vec(30.478f, 68.974f);  // mm
	}

	// 16 LEDs clockwise from 12 o'clock; every fourth one is bigger.
	void addRing(TL_Reloj* module, int firstLight, float radius) {
		for (int i = 0; i < TL_Reloj::RING_STEPS; ++i) {
			const float angle = 2.f * (float) M_PI * i / TL_Reloj::RING_STEPS;
			const Vec pos = mm2px(clockCenter().plus(Vec(std::sin(angle), -std::cos(angle)).mult(radius)));
			if (i % 4 == 0)
				addChild(createLightCentered<SmallLight<WhiteLight>>(pos, module, firstLight + i));
			else
				addChild(createLightCentered<RelojSmallLight<WhiteLight>>(pos, module, firstLight + i));
		}
	}
};


Model* modelTL_Reloj = createModel<TL_Reloj, TL_RelojWidget>("TL_Reloj");
