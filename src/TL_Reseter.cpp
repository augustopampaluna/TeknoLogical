#include "plugin.hpp"
#include "tl/ui/panel.hpp"
#include "tl/ui/switches.hpp"
#include "tl/expanders/reseter_message.hpp"

extern Model* modelTL_Seq4;  // external model declaration for the neighbor

// Resetter/expander module: generates reset pulses for adjacent TL_Seq4 instances.
struct TL_Reseter : Module {
// --------------------   Parameter / I/O / Light indices  ----------------------
	enum ParamId {
		PUSH_A_PARAM,
		SIDE_A_PARAM,
		PUSH_B_PARAM,
		SIDE_B_PARAM,
		PARAMS_LEN
	};
	enum InputId {
		IN_A_INPUT,
		IN_B_INPUT,
		INPUTS_LEN
	};
	enum OutputId {
		OUTPUTS_LEN
	};
	enum LightId {
		PUSH_A_LED,
		PUSH_B_LED,
		LIGHTS_LEN
	};

// --------------------   Runtime state (buttons, fades, edges)  -----------------
    float aLightIntensity = 0.f;
    float bLightIntensity = 0.f;
    bool aPressed = false;
    bool bPressed = false;
	bool lastAPressed = false;
	bool lastBPressed = false;
	// Pressed at any sample since the last light update, so even a one-sample
	// gate still flashes its LED.
	bool aSeen = false;
	bool bSeen = false;

	// Lights are written every LIGHT_DIVISION samples, not at audio rate.
	static constexpr int LIGHT_DIVISION = 32;
	dsp::ClockDivider lightDivider;

// --------------------   Constructor / configuration  ---------------------------
	TL_Reseter() {
		config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);
		configButton(PUSH_A_PARAM, "Push A");
		configButton(PUSH_B_PARAM, "Push B");
		configSwitch(SIDE_A_PARAM, 0.f, 1.f, 0.f, "Side A", {"Left", "Right"});
		configSwitch(SIDE_B_PARAM, 0.f, 1.f, 0.f, "Side B", {"Left", "Right"});
		configInput(IN_A_INPUT, "Gate A");
		configInput(IN_B_INPUT, "Gate B");

		lightDivider.setDivision(LIGHT_DIVISION);
	}

// --------------------   Helpers: UI feedback & expander I/O  -------------------
    void readButtons() {
        // Read momentary buttons or gate inputs (>= 1 V considered active)
        aPressed = (params[PUSH_A_PARAM].getValue() > 0.f) 
                || (inputs[IN_A_INPUT].isConnected() && std::fabs(inputs[IN_A_INPUT].getVoltage()) > 1.f);
        bPressed = (params[PUSH_B_PARAM].getValue() > 0.f) 
                || (inputs[IN_B_INPUT].isConnected() && std::fabs(inputs[IN_B_INPUT].getVoltage()) > 1.f);
        aSeen |= aPressed;
        bSeen |= bPressed;
    }

    // LED fade: jumps up while pressed, falls at 5 per second. Light rate.
    void updateLights(float deltaTime) {
        aLightIntensity += (aSeen ? (1.f - aLightIntensity) : -5.f * deltaTime);
        bLightIntensity += (bSeen ? (1.f - bLightIntensity) : -5.f * deltaTime);
        aSeen = false;
        bSeen = false;

        // Clamp to [0..1]
        aLightIntensity = clamp(aLightIntensity, 0.f, 1.f);
        bLightIntensity = clamp(bLightIntensity, 0.f, 1.f);

        // Apply to LEDs
        lights[PUSH_A_LED].setBrightness(aLightIntensity);
        lights[PUSH_B_LED].setBrightness(bLightIntensity);
    }

	void sendToExpander() {
		// Rising-edge detection on A/B to generate one-frame pulses
		bool sendA = (!lastAPressed && aPressed);
		bool sendB = (!lastBPressed && bPressed);
		lastAPressed = aPressed;
		lastBPressed = bPressed;

		// Route pulses to left or right neighbor depending on switch state
		bool aToLeft  = params[SIDE_A_PARAM].getValue() == 0 && sendA;
		bool aToRight = params[SIDE_A_PARAM].getValue() == 1 && sendA;
		bool bToLeft  = params[SIDE_B_PARAM].getValue() == 0 && sendB;
		bool bToRight = params[SIDE_B_PARAM].getValue() == 1 && sendB;

		sendToNeighbor(leftExpander.module, true, aToLeft, bToLeft);
		sendToNeighbor(rightExpander.module, false, aToRight, bToRight);
	}

	// Official Rack expander path: the message goes into the TL_Seq4
	// neighbour's own buffer (its right side if it sits on our left, and the
	// other way round), then the flip is requested on that side. The
	// neighbour reads it from its consumer buffer on the next frame.
	static void sendToNeighbor(Module* neighbor, bool neighborOnLeft, bool a, bool b) {
		if (!neighbor || neighbor->model != modelTL_Seq4)
			return;
		Expander& expander = neighborOnLeft ? neighbor->rightExpander : neighbor->leftExpander;
		auto* message = (tl::ReseterMessage*) expander.producerMessage;
		if (!message)
			return;
		message->aGate = a;
		message->bGate = b;
		expander.requestMessageFlip();
	}

// --------------------   Process: per-sample UI + expander messaging ------------
	void process(const ProcessArgs& args) override {
        readButtons();
		sendToExpander();
		if (lightDivider.process())
			updateLights(args.sampleTime * LIGHT_DIVISION);
    }
};


// --------------------   Widget / panel layout  ---------------------------------
struct TL_ReseterWidget : ModuleWidget {
	TL_ReseterWidget(TL_Reseter* module) {
		setModule(module);
		setPanel(createPanel(asset::plugin(pluginInstance, "res/TL_Reseter.svg")));

		tl::ui::addPanelScrews(this);

		// Push buttons (with integrated lights).
		addParam(createLightParamCentered<VCVLightButton<LargeSimpleLight<WhiteLight>>>(mm2px(Vec(7.629, 42.405)), module, TL_Reseter::PUSH_A_PARAM, TL_Reseter::PUSH_A_LED));
		addParam(createLightParamCentered<VCVLightButton<LargeSimpleLight<WhiteLight>>>(mm2px(Vec(7.664, 90.533)), module, TL_Reseter::PUSH_B_PARAM, TL_Reseter::PUSH_B_LED));
		
		// Left/Right routing switches.
		addParam(createParamCentered<tl::ui::Switch2Horiz>(mm2px(Vec(7.673, 55.553)), module, TL_Reseter::SIDE_A_PARAM));
		addParam(createParamCentered<tl::ui::Switch2Horiz>(mm2px(Vec(7.676, 103.721)), module, TL_Reseter::SIDE_B_PARAM));
		
		// Gate inputs.
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(7.724, 28.584)), module, TL_Reseter::IN_A_INPUT));
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(7.7, 76.748)), module, TL_Reseter::IN_B_INPUT));

	}
};


Model* modelTL_Reseter = createModel<TL_Reseter, TL_ReseterWidget>("TL_Reseter");
