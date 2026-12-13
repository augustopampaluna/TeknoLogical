#include "plugin.hpp"
#include "tl/ui/panel.hpp"
#include "tl/expanders/reseter_message.hpp"


extern Model* modelTL_Reseter;

// Ids of one Seq4 track. Plain aggregate, so it can be brace-initialized (C++11).
struct StepTrackIds {
	int firstStepParam;
	int lengthParam;
	int reverseParam;
	int clockInput;
	int lengthInput;
	int reverseInput;
	int output;
	int firstRingLight;
	int firstStepLed;
	int firstMiniLed;
	int shortLength;  // steps with the length switch off
	int longLength;   // steps with the length switch on (also the number of step buttons)
};

// One Seq4 track: a row of on/off steps advanced by a clock trigger, forward
// or reversed, with a two-way length switch. A rising edge on the length or
// reverse CV toggles that switch, and the switch on the panel shows the
// result. Every clock that lands on an active step fires a 1 ms, 10 V gate.
struct StepTrack {
	static constexpr int MAX_STEPS = 16;

	StepTrackIds ids;
	bool latch[MAX_STEPS] = {};
	bool clockHigh = false;
	bool lengthState = false;
	bool reverseState = false;
	int currentStep = 0;
	dsp::SchmittTrigger clockTrigger;
	dsp::SchmittTrigger lengthCvTrigger;
	dsp::SchmittTrigger reverseCvTrigger;
	dsp::PulseGenerator gatePulse;

	int totalSteps() const {
		return lengthState ? ids.longLength : ids.shortLength;
	}

	// The switches show the toggled state; write only when it changed.
	static void setIfChanged(engine::Param& param, float value) {
		if (param.getValue() != value)
			param.setValue(value);
	}

	// Steps, clock level and the length/reverse switches with their CV toggles.
	void readControls(Module& m) {
		for (int i = 0; i < ids.longLength; i++)
			latch[i] = m.params[ids.firstStepParam + i].getValue() == 1.0f;

		clockHigh = m.inputs[ids.clockInput].getVoltage() >= 1.0f;

		lengthState = m.params[ids.lengthParam].getValue() == 1.0f;
		if (lengthCvTrigger.process(m.inputs[ids.lengthInput].getVoltage()))
			lengthState = !lengthState;
		setIfChanged(m.params[ids.lengthParam], lengthState ? 1.0f : 0.0f);

		reverseState = m.params[ids.reverseParam].getValue() == 1.0f;
		if (reverseCvTrigger.process(m.inputs[ids.reverseInput].getVoltage()))
			reverseState = !reverseState;
		setIfChanged(m.params[ids.reverseParam], reverseState ? 1.0f : 0.0f);
	}

	// Back to the first step (the last one when reversed), gate off.
	void reset() {
		gatePulse.reset();
		currentStep = reverseState ? (totalSteps() - 1) : 0;
	}

	// Advance on a clock edge and return the gate output voltage.
	float process(float sampleTime) {
		const int total = totalSteps();
		if (clockTrigger.process(clockHigh)) {
			if (reverseState)
				currentStep = (currentStep - 1 + total) % total;
			else
				currentStep = (currentStep + 1) % total;

			if (latch[currentStep])
				gatePulse.trigger(1e-3f);
		}
		return gatePulse.process(sampleTime) ? 10.f : 0.f;
	}

	void writeStepLeds(Module& m) const {
		for (int i = 0; i < ids.longLength; ++i)
			m.lights[ids.firstStepLed + i].setBrightness(latch[i] ? 1.0f : 0.0f);
	}

	// Ring LED and mini LED of the current step.
	void writeRing(Module& m) const {
		for (int i = 0; i < ids.longLength; ++i) {
			const float active = (i == currentStep) ? 1.f : 0.f;
			m.lights[ids.firstRingLight + i].setBrightness(active);
			m.lights[ids.firstMiniLed + i].setBrightness(active);
		}
	}
};

// Main module class for a dual trigger sequencer (A: 4/8 steps, B: 8/16 steps).
struct TL_Seq4 : Module {
// --------------------   UI enums / parameter & I/O indices  --------------------
	enum ParamId {
		LENGTH_1_PARAM,
		REVERSE_1_PARAM,

		STEP_A1_PARAM,
		STEP_A2_PARAM,
		STEP_A3_PARAM,
		STEP_A4_PARAM,
		STEP_A5_PARAM,
		STEP_A6_PARAM,
		STEP_A7_PARAM,
		STEP_A8_PARAM,

		LENGTH_2_PARAM,
		REVERSE_2_PARAM,

		STEP_B1_PARAM,
		STEP_B2_PARAM,
		STEP_B3_PARAM,
		STEP_B4_PARAM,
		STEP_B5_PARAM,
		STEP_B6_PARAM,
		STEP_B7_PARAM,
		STEP_B8_PARAM,
		STEP_B9_PARAM,
		STEP_B10_PARAM,
		STEP_B11_PARAM,
		STEP_B12_PARAM,
		STEP_B13_PARAM,
		STEP_B14_PARAM,
		STEP_B15_PARAM,
		STEP_B16_PARAM,

		PARAMS_LEN
	};
	enum InputId {
		IN_STEP_1_INPUT,
		LENGTH_1_INPUT,
		REVERSE_1_INPUT,

		IN_STEP_2_INPUT,
		LENGTH_2_INPUT,
		REVERSE_2_INPUT,

		INPUTS_LEN
	};
	enum OutputId {
		OUT_1_OUTPUT,
		OUT_2_OUTPUT,
		OUTPUTS_LEN
	};
	enum LightId {
		// A ring LEDs
		LED_A1_LIGHT,
		LED_A2_LIGHT,
		LED_A3_LIGHT,
		LED_A4_LIGHT,
		LED_A5_LIGHT,
		LED_A6_LIGHT,
		LED_A7_LIGHT,
		LED_A8_LIGHT,

		// A step latch LEDs
		STEP_A1_LED,
		STEP_A2_LED,
		STEP_A3_LED,
		STEP_A4_LED,
		STEP_A5_LED,
		STEP_A6_LED,
		STEP_A7_LED,
		STEP_A8_LED,

		// A mini activity LEDs
		MINILED_A1_LIGHT,
		MINILED_A2_LIGHT,
		MINILED_A3_LIGHT,
		MINILED_A4_LIGHT,
		MINILED_A5_LIGHT,
		MINILED_A6_LIGHT,
		MINILED_A7_LIGHT,
		MINILED_A8_LIGHT,

		// B ring LEDs
		LED_B1_LIGHT,
		LED_B2_LIGHT,
		LED_B3_LIGHT,
		LED_B4_LIGHT,
		LED_B5_LIGHT,
		LED_B6_LIGHT,
		LED_B7_LIGHT,
		LED_B8_LIGHT,
		LED_B9_LIGHT,
		LED_B10_LIGHT,
		LED_B11_LIGHT,
		LED_B12_LIGHT,
		LED_B13_LIGHT,
		LED_B14_LIGHT,
		LED_B15_LIGHT,
		LED_B16_LIGHT,
		
		// B step latch LEDs
		STEP_B1_LED,
		STEP_B2_LED,
		STEP_B3_LED,
		STEP_B4_LED,
		STEP_B5_LED,
		STEP_B6_LED,
		STEP_B7_LED,
		STEP_B8_LED,
		STEP_B9_LED,
		STEP_B10_LED,
		STEP_B11_LED,
		STEP_B12_LED,
		STEP_B13_LED,
		STEP_B14_LED,
		STEP_B15_LED,
		STEP_B16_LED,

		// B mini activity LEDs
		MINILED_B1_LIGHT,
		MINILED_B2_LIGHT,
		MINILED_B3_LIGHT,
		MINILED_B4_LIGHT,
		MINILED_B5_LIGHT,
		MINILED_B6_LIGHT,
		MINILED_B7_LIGHT,
		MINILED_B8_LIGHT,
		MINILED_B9_LIGHT,
		MINILED_B10_LIGHT,
		MINILED_B11_LIGHT,
		MINILED_B12_LIGHT,
		MINILED_B13_LIGHT,
		MINILED_B14_LIGHT,
		MINILED_B15_LIGHT,
		MINILED_B16_LIGHT,

		LIGHTS_LEN
	};

// --------------------   Runtime state / edge detectors  ------------------------
	StepTrack trackA;  // 4 / 8 steps
	StepTrack trackB;  // 8 / 16 steps

	// --- Expander: reset pulses from neighbouring TL_Reseter modules ----------
	dsp::BooleanTrigger resetATrigger;
	dsp::BooleanTrigger resetBTrigger;
	bool resetAPulse = false;
	bool resetBPulse = false;

	// Message buffers a TL_Reseter neighbour writes into (see readResetMessage).
	tl::ReseterMessage leftBuf[2];
	tl::ReseterMessage rightBuf[2];

	// Lights are written every LIGHT_DIVISION samples, not at audio rate.
	static constexpr int LIGHT_DIVISION = 32;
	dsp::ClockDivider lightDivider;

	// Official Rack expander path: a TL_Reseter writes into this module's
	// producer buffer and requests the flip, so its message is read here from
	// the consumer buffer one frame later. Without a TL_Reseter on that side,
	// both buffers are cleared so no stale gate is left behind.
	static void readResetMessage(Expander& expander, bool& a, bool& b) {
		auto* consumer = (tl::ReseterMessage*) expander.consumerMessage;
		if (expander.module && expander.module->model == modelTL_Reseter) {
			a |= consumer->aGate;
			b |= consumer->bGate;
			return;
		}
		auto* producer = (tl::ReseterMessage*) expander.producerMessage;
		consumer->aGate = consumer->bGate = false;
		producer->aGate = producer->bGate = false;
	}

	// Combine both sides and turn the gate levels into one-frame pulses.
	inline void readExpanderResets() {
		bool a = false, b = false;
		readResetMessage(leftExpander, a, b);
		readResetMessage(rightExpander, a, b);
		resetAPulse = resetATrigger.process(a);
		resetBPulse = resetBTrigger.process(b);
	}


// --------------------   Constructor / configuration  ---------------------------
	TL_Seq4() {
		config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);
		static const std::vector<std::string> on_off_labels = {"OFF", "ON"};
		
		// Sequencer A controls.
		static const std::vector<std::string> steps_labels_a = {"4", "8"};
		configSwitch(LENGTH_1_PARAM, 0.f, 1.f, 0.f, "Steps", steps_labels_a);
		configSwitch(REVERSE_1_PARAM, 0.f, 1.f, 0.f, "Reverse", on_off_labels);
		configInput(IN_STEP_1_INPUT, "Trigger A");
		configInput(LENGTH_1_INPUT, "CV Steps");
		configInput(REVERSE_1_INPUT, "CV Reverse");
		
		configSwitch(STEP_A1_PARAM, 0.f, 1.f, 0.f, "1", on_off_labels);
		configSwitch(STEP_A2_PARAM, 0.f, 1.f, 0.f, "2", on_off_labels);
		configSwitch(STEP_A3_PARAM, 0.f, 1.f, 0.f, "3", on_off_labels);
		configSwitch(STEP_A4_PARAM, 0.f, 1.f, 0.f, "4", on_off_labels);
		configSwitch(STEP_A5_PARAM, 0.f, 1.f, 0.f, "5", on_off_labels);
		configSwitch(STEP_A6_PARAM, 0.f, 1.f, 0.f, "6", on_off_labels);
		configSwitch(STEP_A7_PARAM, 0.f, 1.f, 0.f, "7", on_off_labels);
		configSwitch(STEP_A8_PARAM, 0.f, 1.f, 0.f, "8", on_off_labels);
		
		configOutput(OUT_1_OUTPUT, "Seq A");
		
		// Sequencer B controls.
		static const std::vector<std::string> steps_labels_b = {"8", "16"};
		configSwitch(LENGTH_2_PARAM, 0.f, 1.f, 0.f, "Steps", steps_labels_b);
		configSwitch(REVERSE_2_PARAM, 0.f, 1.f, 0.f, "Reverse", on_off_labels);
		configInput(IN_STEP_2_INPUT, "Trigger B");
		configInput(LENGTH_2_INPUT, "CV Steps");
		configInput(REVERSE_2_INPUT, "CV Reverse");
		
		configSwitch(STEP_B1_PARAM, 0.f, 1.f, 0.f, "1", on_off_labels);
		configSwitch(STEP_B2_PARAM, 0.f, 1.f, 0.f, "2", on_off_labels);
		configSwitch(STEP_B3_PARAM, 0.f, 1.f, 0.f, "3", on_off_labels);
		configSwitch(STEP_B4_PARAM, 0.f, 1.f, 0.f, "4", on_off_labels);
		configSwitch(STEP_B5_PARAM, 0.f, 1.f, 0.f, "5", on_off_labels);
		configSwitch(STEP_B6_PARAM, 0.f, 1.f, 0.f, "6", on_off_labels);
		configSwitch(STEP_B7_PARAM, 0.f, 1.f, 0.f, "7", on_off_labels);
		configSwitch(STEP_B8_PARAM, 0.f, 1.f, 0.f, "8", on_off_labels);
		configSwitch(STEP_B9_PARAM, 0.f, 1.f, 0.f, "9", on_off_labels);
		configSwitch(STEP_B10_PARAM, 0.f, 1.f, 0.f, "10", on_off_labels);
		configSwitch(STEP_B11_PARAM, 0.f, 1.f, 0.f, "11", on_off_labels);
		configSwitch(STEP_B12_PARAM, 0.f, 1.f, 0.f, "12", on_off_labels);
		configSwitch(STEP_B13_PARAM, 0.f, 1.f, 0.f, "13", on_off_labels);
		configSwitch(STEP_B14_PARAM, 0.f, 1.f, 0.f, "14", on_off_labels);
		configSwitch(STEP_B15_PARAM, 0.f, 1.f, 0.f, "15", on_off_labels);
		configSwitch(STEP_B16_PARAM, 0.f, 1.f, 0.f, "16", on_off_labels);
			
		configOutput(OUT_2_OUTPUT, "Seq B");

		const StepTrackIds idsA = {STEP_A1_PARAM, LENGTH_1_PARAM, REVERSE_1_PARAM,
			IN_STEP_1_INPUT, LENGTH_1_INPUT, REVERSE_1_INPUT, OUT_1_OUTPUT,
			LED_A1_LIGHT, STEP_A1_LED, MINILED_A1_LIGHT, 4, 8};
		const StepTrackIds idsB = {STEP_B1_PARAM, LENGTH_2_PARAM, REVERSE_2_PARAM,
			IN_STEP_2_INPUT, LENGTH_2_INPUT, REVERSE_2_INPUT, OUT_2_OUTPUT,
			LED_B1_LIGHT, STEP_B1_LED, MINILED_B1_LIGHT, 8, 16};
		trackA.ids = idsA;
		trackB.ids = idsB;
		lightDivider.setDivision(LIGHT_DIVISION);

		// Expander: assign message buffers for this module.
		leftExpander.producerMessage  = &leftBuf[0];
		leftExpander.consumerMessage  = &leftBuf[1];
		rightExpander.producerMessage = &rightBuf[0];
		rightExpander.consumerMessage = &rightBuf[1];
	}

// --------------------   Audio/logic process loop  ------------------------------
	void process(const ProcessArgs& args) override {
		trackA.readControls(*this);
		trackB.readControls(*this);
		readExpanderResets();

		if (resetAPulse)
			trackA.reset();
		outputs[OUT_1_OUTPUT].setVoltage(trackA.process(args.sampleTime));

		if (resetBPulse)
			trackB.reset();
		outputs[OUT_2_OUTPUT].setVoltage(trackB.process(args.sampleTime));

		if (lightDivider.process()) {
			trackA.writeStepLeds(*this);
			trackB.writeStepLeds(*this);
			trackA.writeRing(*this);
			trackB.writeRing(*this);
		}
	}
};


// --------------------   Widget / UI layout  ------------------------------------
struct TL_Seq4Widget : ModuleWidget {
	TL_Seq4Widget(TL_Seq4* module) {
		setModule(module);
		setPanel(createPanel(asset::plugin(pluginInstance, "res/TL_Seq4.svg")));

		tl::ui::addPanelScrews(this);

		// Sequencer A -----------------------------------------------------------

		// Params.
		addParam(createParamCentered<NKK>(mm2px(Vec(22.535, 33.906)), module, TL_Seq4::LENGTH_1_PARAM));
		addParam(createParamCentered<NKK>(mm2px(Vec(68.936, 33.827)), module, TL_Seq4::REVERSE_1_PARAM));
		// Steps.
		addParam(createLightParamCentered<VCVLightLatch<MediumSimpleLight<BlueLight>>>(mm2px(Vec(17.159, 52.133)), module, TL_Seq4::STEP_A1_PARAM, TL_Seq4::STEP_A1_LED));
		addParam(createLightParamCentered<VCVLightLatch<MediumSimpleLight<BlueLight>>>(mm2px(Vec(25.368, 51.069)), module, TL_Seq4::STEP_A2_PARAM, TL_Seq4::STEP_A2_LED));
		addParam(createLightParamCentered<VCVLightLatch<MediumSimpleLight<BlueLight>>>(mm2px(Vec(33.518, 50.005)), module, TL_Seq4::STEP_A3_PARAM, TL_Seq4::STEP_A3_LED));
		addParam(createLightParamCentered<VCVLightLatch<MediumSimpleLight<BlueLight>>>(mm2px(Vec(41.679, 48.988)), module, TL_Seq4::STEP_A4_PARAM, TL_Seq4::STEP_A4_LED));
		addParam(createLightParamCentered<VCVLightLatch<MediumSimpleLight<BlueLight>>>(mm2px(Vec(49.906, 48.953)), module, TL_Seq4::STEP_A5_PARAM, TL_Seq4::STEP_A5_LED));
		addParam(createLightParamCentered<VCVLightLatch<MediumSimpleLight<BlueLight>>>(mm2px(Vec(58.045, 50.028)), module, TL_Seq4::STEP_A6_PARAM, TL_Seq4::STEP_A6_LED));
		addParam(createLightParamCentered<VCVLightLatch<MediumSimpleLight<BlueLight>>>(mm2px(Vec(66.218, 51.092)), module, TL_Seq4::STEP_A7_PARAM, TL_Seq4::STEP_A7_LED));
		addParam(createLightParamCentered<VCVLightLatch<MediumSimpleLight<BlueLight>>>(mm2px(Vec(74.391, 52.121)), module, TL_Seq4::STEP_A8_PARAM, TL_Seq4::STEP_A8_LED));
		// Inputs.
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(15.371, 18.447)), module, TL_Seq4::IN_STEP_1_INPUT));
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(7.973, 34.265)), module, TL_Seq4::LENGTH_1_INPUT));
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(83.588, 34.314)), module, TL_Seq4::REVERSE_1_INPUT));
		// Output.
		addOutput(createOutputCentered<DarkPJ301MPort>(mm2px(Vec(75.937, 18.496)), module, TL_Seq4::OUT_1_OUTPUT));
		// LEDs (ring).
		addChild(createLightCentered<MediumLight<WhiteLight>>(mm2px(Vec(45.788, 14.285)), module, TL_Seq4::LED_A1_LIGHT));
		addChild(createLightCentered<MediumLight<WhiteLight>>(mm2px(Vec(54.965, 18.117)), module, TL_Seq4::LED_A2_LIGHT));
		addChild(createLightCentered<MediumLight<WhiteLight>>(mm2px(Vec(58.743, 27.276)), module, TL_Seq4::LED_A3_LIGHT));
		addChild(createLightCentered<MediumLight<WhiteLight>>(mm2px(Vec(54.946, 36.447)), module, TL_Seq4::LED_A4_LIGHT));
		addChild(createLightCentered<MediumLight<WhiteLight>>(mm2px(Vec(45.777, 40.251)), module, TL_Seq4::LED_A5_LIGHT));
		addChild(createLightCentered<MediumLight<WhiteLight>>(mm2px(Vec(36.612, 36.437)), module, TL_Seq4::LED_A6_LIGHT));
		addChild(createLightCentered<MediumLight<WhiteLight>>(mm2px(Vec(32.79, 27.284)), module, TL_Seq4::LED_A7_LIGHT));
		addChild(createLightCentered<MediumLight<WhiteLight>>(mm2px(Vec(36.612, 18.091)), module, TL_Seq4::LED_A8_LIGHT));
		// Mini-LEDs (per step).
		addChild(createLightCentered<TinyLight<WhiteLight>>(mm2px(Vec(17.228, 47.927)), module, TL_Seq4::MINILED_A1_LIGHT));
		addChild(createLightCentered<TinyLight<WhiteLight>>(mm2px(Vec(25.414, 46.848)), module, TL_Seq4::MINILED_A2_LIGHT));
		addChild(createLightCentered<TinyLight<WhiteLight>>(mm2px(Vec(33.55, 45.891)), module, TL_Seq4::MINILED_A3_LIGHT));
		addChild(createLightCentered<TinyLight<WhiteLight>>(mm2px(Vec(41.716, 44.754)), module, TL_Seq4::MINILED_A4_LIGHT));
		addChild(createLightCentered<TinyLight<WhiteLight>>(mm2px(Vec(49.953, 44.78)), module, TL_Seq4::MINILED_A5_LIGHT));
		addChild(createLightCentered<TinyLight<WhiteLight>>(mm2px(Vec(58.081, 45.834)), module, TL_Seq4::MINILED_A6_LIGHT));
		addChild(createLightCentered<TinyLight<WhiteLight>>(mm2px(Vec(66.242, 46.905)), module, TL_Seq4::MINILED_A7_LIGHT));
		addChild(createLightCentered<TinyLight<WhiteLight>>(mm2px(Vec(74.403, 47.96)), module, TL_Seq4::MINILED_A8_LIGHT));


		// Sequencer B -----------------------------------------------------------

		// Params.
		addParam(createParamCentered<NKK>(mm2px(Vec(22.496, 84.135)), module, TL_Seq4::LENGTH_2_PARAM));
		addParam(createParamCentered<NKK>(mm2px(Vec(68.893, 84.16)), module, TL_Seq4::REVERSE_2_PARAM));
		// Steps.
		addParam(createLightParamCentered<VCVLightLatch<MediumSimpleLight<BlueLight>>>(mm2px(Vec(13.984, 104.521)), module, TL_Seq4::STEP_B1_PARAM, TL_Seq4::STEP_B1_LED));
		addParam(createLightParamCentered<VCVLightLatch<MediumSimpleLight<BlueLight>>>(mm2px(Vec(23.251, 102.927)), module, TL_Seq4::STEP_B2_PARAM, TL_Seq4::STEP_B2_LED));
		addParam(createLightParamCentered<VCVLightLatch<MediumSimpleLight<BlueLight>>>(mm2px(Vec(32.459, 101.863)), module, TL_Seq4::STEP_B3_PARAM, TL_Seq4::STEP_B3_LED));
		addParam(createLightParamCentered<VCVLightLatch<MediumSimpleLight<BlueLight>>>(mm2px(Vec(41.15, 100.846)), module, TL_Seq4::STEP_B4_PARAM, TL_Seq4::STEP_B4_LED));
		addParam(createLightParamCentered<VCVLightLatch<MediumSimpleLight<BlueLight>>>(mm2px(Vec(50.435, 100.811)), module, TL_Seq4::STEP_B5_PARAM, TL_Seq4::STEP_B5_LED));
		addParam(createLightParamCentered<VCVLightLatch<MediumSimpleLight<BlueLight>>>(mm2px(Vec(59.103, 101.887)), module, TL_Seq4::STEP_B6_PARAM, TL_Seq4::STEP_B6_LED));
		addParam(createLightParamCentered<VCVLightLatch<MediumSimpleLight<BlueLight>>>(mm2px(Vec(68.335, 102.951)), module, TL_Seq4::STEP_B7_PARAM, TL_Seq4::STEP_B7_LED));
		addParam(createLightParamCentered<VCVLightLatch<MediumSimpleLight<BlueLight>>>(mm2px(Vec(77.566, 104.509)), module, TL_Seq4::STEP_B8_PARAM, TL_Seq4::STEP_B8_LED));
		addParam(createLightParamCentered<VCVLightLatch<MediumSimpleLight<BlueLight>>>(mm2px(Vec(13.984, 114.046)), module, TL_Seq4::STEP_B9_PARAM, TL_Seq4::STEP_B9_LED));
		addParam(createLightParamCentered<VCVLightLatch<MediumSimpleLight<BlueLight>>>(mm2px(Vec(23.251, 112.452)), module, TL_Seq4::STEP_B10_PARAM, TL_Seq4::STEP_B10_LED));
		addParam(createLightParamCentered<VCVLightLatch<MediumSimpleLight<BlueLight>>>(mm2px(Vec(32.459, 111.388)), module, TL_Seq4::STEP_B11_PARAM, TL_Seq4::STEP_B11_LED));
		addParam(createLightParamCentered<VCVLightLatch<MediumSimpleLight<BlueLight>>>(mm2px(Vec(41.15, 110.371)), module, TL_Seq4::STEP_B12_PARAM, TL_Seq4::STEP_B12_LED));
		addParam(createLightParamCentered<VCVLightLatch<MediumSimpleLight<BlueLight>>>(mm2px(Vec(50.435, 110.336)), module, TL_Seq4::STEP_B13_PARAM, TL_Seq4::STEP_B13_LED));
		addParam(createLightParamCentered<VCVLightLatch<MediumSimpleLight<BlueLight>>>(mm2px(Vec(59.103, 111.412)), module, TL_Seq4::STEP_B14_PARAM, TL_Seq4::STEP_B14_LED));
		addParam(createLightParamCentered<VCVLightLatch<MediumSimpleLight<BlueLight>>>(mm2px(Vec(68.335, 112.476)), module, TL_Seq4::STEP_B15_PARAM, TL_Seq4::STEP_B15_LED));
		addParam(createLightParamCentered<VCVLightLatch<MediumSimpleLight<BlueLight>>>(mm2px(Vec(77.566, 114.034)), module, TL_Seq4::STEP_B16_PARAM, TL_Seq4::STEP_B16_LED));

		// Inputs.
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(15.412, 68.624)), module, TL_Seq4::IN_STEP_2_INPUT));
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(7.973, 84.537)), module, TL_Seq4::LENGTH_2_INPUT));
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(83.575, 84.548)), module, TL_Seq4::REVERSE_2_INPUT));
		// Output.
		addOutput(createOutputCentered<DarkPJ301MPort>(mm2px(Vec(75.869, 68.816)), module, TL_Seq4::OUT_2_OUTPUT));
		// LEDs (ring).
		addChild(createLightCentered<MediumLight<WhiteLight>>(mm2px(Vec(45.689, 56.925)), module, TL_Seq4::LED_B1_LIGHT));
		addChild(createLightCentered<MediumLight<WhiteLight>>(mm2px(Vec(52.132, 58.218)), module, TL_Seq4::LED_B2_LIGHT));
		addChild(createLightCentered<MediumLight<WhiteLight>>(mm2px(Vec(57.672, 61.911)), module, TL_Seq4::LED_B3_LIGHT));
		addChild(createLightCentered<MediumLight<WhiteLight>>(mm2px(Vec(61.318, 67.392)), module, TL_Seq4::LED_B4_LIGHT));
		addChild(createLightCentered<MediumLight<WhiteLight>>(mm2px(Vec(62.593, 73.891)), module, TL_Seq4::LED_B5_LIGHT));
		addChild(createLightCentered<MediumLight<WhiteLight>>(mm2px(Vec(61.311, 80.329)), module, TL_Seq4::LED_B6_LIGHT));
		addChild(createLightCentered<MediumLight<WhiteLight>>(mm2px(Vec(57.603, 85.805)), module, TL_Seq4::LED_B7_LIGHT));
		addChild(createLightCentered<MediumLight<WhiteLight>>(mm2px(Vec(52.157, 89.486)), module, TL_Seq4::LED_B8_LIGHT));
		addChild(createLightCentered<MediumLight<WhiteLight>>(mm2px(Vec(45.663, 90.796)), module, TL_Seq4::LED_B9_LIGHT));
		addChild(createLightCentered<MediumLight<WhiteLight>>(mm2px(Vec(39.226, 89.504)), module, TL_Seq4::LED_B10_LIGHT));
		addChild(createLightCentered<MediumLight<WhiteLight>>(mm2px(Vec(33.738, 85.81)), module, TL_Seq4::LED_B11_LIGHT));
		addChild(createLightCentered<MediumLight<WhiteLight>>(mm2px(Vec(30.043, 80.349)), module, TL_Seq4::LED_B12_LIGHT));
		addChild(createLightCentered<MediumLight<WhiteLight>>(mm2px(Vec(28.746, 73.871)), module, TL_Seq4::LED_B13_LIGHT));
		addChild(createLightCentered<MediumLight<WhiteLight>>(mm2px(Vec(30.059, 67.37)), module, TL_Seq4::LED_B14_LIGHT));
		addChild(createLightCentered<MediumLight<WhiteLight>>(mm2px(Vec(33.744, 61.878)), module, TL_Seq4::LED_B15_LIGHT));
		addChild(createLightCentered<MediumLight<WhiteLight>>(mm2px(Vec(39.215, 58.251)), module, TL_Seq4::LED_B16_LIGHT));
		// Mini-LEDs (per step).
		addChild(createLightCentered<TinyLight<WhiteLight>>(mm2px(Vec(14.053, 100.315)), module, TL_Seq4::MINILED_B1_LIGHT));
		addChild(createLightCentered<TinyLight<WhiteLight>>(mm2px(Vec(23.297, 98.707)), module, TL_Seq4::MINILED_B2_LIGHT));
		addChild(createLightCentered<TinyLight<WhiteLight>>(mm2px(Vec(32.492, 97.749)), module, TL_Seq4::MINILED_B3_LIGHT));
		addChild(createLightCentered<TinyLight<WhiteLight>>(mm2px(Vec(41.186, 96.613)), module, TL_Seq4::MINILED_B4_LIGHT));
		addChild(createLightCentered<TinyLight<WhiteLight>>(mm2px(Vec(50.482, 96.638)), module, TL_Seq4::MINILED_B5_LIGHT));
		addChild(createLightCentered<TinyLight<WhiteLight>>(mm2px(Vec(59.139, 97.693)), module, TL_Seq4::MINILED_B6_LIGHT));
		addChild(createLightCentered<TinyLight<WhiteLight>>(mm2px(Vec(68.359, 98.763)), module, TL_Seq4::MINILED_B7_LIGHT));
		addChild(createLightCentered<TinyLight<WhiteLight>>(mm2px(Vec(77.578, 100.347)), module, TL_Seq4::MINILED_B8_LIGHT));
		addChild(createLightCentered<TinyLight<WhiteLight>>(mm2px(Vec(14.053, 109.84)), module, TL_Seq4::MINILED_B9_LIGHT));
		addChild(createLightCentered<TinyLight<WhiteLight>>(mm2px(Vec(23.297, 108.232)), module, TL_Seq4::MINILED_B10_LIGHT));
		addChild(createLightCentered<TinyLight<WhiteLight>>(mm2px(Vec(32.492, 107.274)), module, TL_Seq4::MINILED_B11_LIGHT));
		addChild(createLightCentered<TinyLight<WhiteLight>>(mm2px(Vec(41.186, 106.138)), module, TL_Seq4::MINILED_B12_LIGHT));
		addChild(createLightCentered<TinyLight<WhiteLight>>(mm2px(Vec(50.482, 106.163)), module, TL_Seq4::MINILED_B13_LIGHT));
		addChild(createLightCentered<TinyLight<WhiteLight>>(mm2px(Vec(59.139, 107.218)), module, TL_Seq4::MINILED_B14_LIGHT));
		addChild(createLightCentered<TinyLight<WhiteLight>>(mm2px(Vec(68.359, 108.288)), module, TL_Seq4::MINILED_B15_LIGHT));
		addChild(createLightCentered<TinyLight<WhiteLight>>(mm2px(Vec(77.578, 109.872)), module, TL_Seq4::MINILED_B16_LIGHT));


	}
};


Model* modelTL_Seq4 = createModel<TL_Seq4, TL_Seq4Widget>("TL_Seq4");
extern Model* modelTL_Reseter;
