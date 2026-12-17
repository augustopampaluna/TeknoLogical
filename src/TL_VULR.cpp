#include "plugin.hpp"
#include "tl/ui/panel.hpp"
#include "tl/dsp/segment_meter.hpp"

struct TL_VULR : Module {
	enum InputId {
		IN_L_INPUT,
		IN_R_INPUT,
		INPUTS_LEN
	};
	enum OutputId {
		OUTPUTS_LEN
	};
	enum ParamId {
		PARAMS_LEN
	};
	enum LightId {
		// Interleaved L/R so we can index lights as (segment-1)*2 + channel
		LED_L_1_LIGHT,
		LED_R_1_LIGHT,
		LED_L_2_LIGHT,
		LED_R_2_LIGHT,
		LED_L_3_LIGHT,
		LED_R_3_LIGHT,
		LED_L_4_LIGHT,
		LED_R_4_LIGHT,
		LED_L_5_LIGHT,
		LED_R_5_LIGHT,
		LED_L_6_LIGHT,
		LED_R_6_LIGHT,
		LED_L_7_LIGHT,
		LED_R_7_LIGHT,
		LED_L_8_LIGHT,
		LED_R_8_LIGHT,
		LED_L_9_LIGHT,
		LED_R_9_LIGHT,
		LED_L_10_LIGHT,
		LED_R_10_LIGHT,
		LED_L_11_LIGHT,
		LED_R_11_LIGHT,
		LED_L_12_LIGHT,
		LED_R_12_LIGHT,
		LED_L_13_LIGHT,
		LED_R_13_LIGHT,
		LED_L_14_LIGHT,
		LED_R_14_LIGHT,
		LIGHTS_LEN
	};

	// 14 evenly spaced segments over 0..5 V (VCV audio nominal peak), peak
	// follower with instant attack and ~300 ms release.
	static constexpr int kSegments = 14;
	static constexpr float kReleaseTime = 0.30f;
	static constexpr int kLightDivision = 32;

	tl::SegmentMeter<kSegments> meterL;
	tl::SegmentMeter<kSegments> meterR;
	dsp::ClockDivider lightDivider;

	TL_VULR() {
		config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);
		configInput(IN_L_INPUT, "L");
		configInput(IN_R_INPUT, "R");

		lightDivider.setDivision(kLightDivision);
		setRelease(APP->engine->getSampleRate());
	}

	void setRelease(float sampleRate) {
		meterL.setRelease(kReleaseTime, sampleRate);
		meterR.setRelease(kReleaseTime, sampleRate);
	}

	void onSampleRateChange(const SampleRateChangeEvent& e) override {
		Module::onSampleRateChange(e);
		setRelease(e.sampleRate);
	}

	void onReset(const ResetEvent& e) override {
		Module::onReset(e);
		meterL.reset();
		meterR.reset();
	}

	void process(const ProcessArgs& args) override {
		meterL.process(std::fabs(inputs[IN_L_INPUT].getVoltage()));
		meterR.process(std::fabs(inputs[IN_R_INPUT].getVoltage()));

		// Lights are interleaved L/R: (segment - 1) * 2 + channel.
		if (lightDivider.process()) {
			meterL.write(lights, LED_L_1_LIGHT, 2);
			meterR.write(lights, LED_R_1_LIGHT, 2);
		}
	}
};

struct TL_VULRWidget : ModuleWidget {
	TL_VULRWidget(TL_VULR* module) {
		setModule(module);
		setPanel(createPanel(asset::plugin(pluginInstance, "res/TL_VULR.svg")));

		tl::ui::addPanelScrews(this);

		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(5.116, 99.129)), module, TL_VULR::IN_L_INPUT));
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(10.226, 107.559)), module, TL_VULR::IN_R_INPUT));

		addChild(createLightCentered<LargeLight<WhiteLight>>(mm2px(Vec(3.983, 88.849)), module, TL_VULR::LED_L_1_LIGHT));
		addChild(createLightCentered<LargeLight<WhiteLight>>(mm2px(Vec(11.392, 88.849)), module, TL_VULR::LED_R_1_LIGHT));

		addChild(createLightCentered<LargeLight<WhiteLight>>(mm2px(Vec(3.976, 80.901)), module, TL_VULR::LED_L_2_LIGHT));
		addChild(createLightCentered<LargeLight<WhiteLight>>(mm2px(Vec(11.385, 80.901)), module, TL_VULR::LED_R_2_LIGHT));

		addChild(createLightCentered<LargeLight<WhiteLight>>(mm2px(Vec(3.977, 72.952)), module, TL_VULR::LED_L_3_LIGHT));
		addChild(createLightCentered<LargeLight<WhiteLight>>(mm2px(Vec(11.385, 72.952)), module, TL_VULR::LED_R_3_LIGHT));

		addChild(createLightCentered<MediumLight<WhiteLight>>(mm2px(Vec(3.496, 66.004)), module, TL_VULR::LED_L_4_LIGHT));
		addChild(createLightCentered<MediumLight<WhiteLight>>(mm2px(Vec(11.969, 65.998)), module, TL_VULR::LED_R_4_LIGHT));

		addChild(createLightCentered<MediumLight<WhiteLight>>(mm2px(Vec(2.961, 60.184)), module, TL_VULR::LED_L_5_LIGHT));
		addChild(createLightCentered<MediumLight<WhiteLight>>(mm2px(Vec(12.497, 60.178)), module, TL_VULR::LED_R_5_LIGHT));

		addChild(createLightCentered<MediumLight<WhiteLight>>(mm2px(Vec(2.965, 54.348)), module, TL_VULR::LED_L_6_LIGHT));
		addChild(createLightCentered<MediumLight<WhiteLight>>(mm2px(Vec(12.49, 54.354)), module, TL_VULR::LED_R_6_LIGHT));

		addChild(createLightCentered<SmallLight<WhiteLight>>(mm2px(Vec(2.597, 49.239)), module, TL_VULR::LED_L_7_LIGHT));
		addChild(createLightCentered<SmallLight<WhiteLight>>(mm2px(Vec(12.724, 49.180)), module, TL_VULR::LED_R_7_LIGHT));

		addChild(createLightCentered<SmallLight<WhiteLight>>(mm2px(Vec(2.459, 44.429)), module, TL_VULR::LED_L_8_LIGHT));
		addChild(createLightCentered<SmallLight<WhiteLight>>(mm2px(Vec(12.954, 44.417)), module, TL_VULR::LED_R_8_LIGHT));

		addChild(createLightCentered<SmallLight<WhiteLight>>(mm2px(Vec(2.457, 39.664)), module, TL_VULR::LED_L_9_LIGHT));
		addChild(createLightCentered<SmallLight<WhiteLight>>(mm2px(Vec(12.964, 39.652)), module, TL_VULR::LED_R_9_LIGHT));

		addChild(createLightCentered<TinyLight<WhiteLight>>(mm2px(Vec(2.215, 35.425)), module, TL_VULR::LED_L_10_LIGHT));
		addChild(createLightCentered<TinyLight<WhiteLight>>(mm2px(Vec(13.222, 35.351)), module, TL_VULR::LED_R_10_LIGHT));

		addChild(createLightCentered<TinyLight<WhiteLight>>(mm2px(Vec(1.938, 31.646)), module, TL_VULR::LED_L_11_LIGHT));
		addChild(createLightCentered<TinyLight<WhiteLight>>(mm2px(Vec(13.453, 31.637)), module, TL_VULR::LED_R_11_LIGHT));

		addChild(createLightCentered<TinyLight<WhiteLight>>(mm2px(Vec(1.931, 27.944)), module, TL_VULR::LED_L_12_LIGHT));
		addChild(createLightCentered<TinyLight<WhiteLight>>(mm2px(Vec(13.447, 27.935)), module, TL_VULR::LED_R_12_LIGHT));

		addChild(createLightCentered<TinyLight<WhiteLight>>(mm2px(Vec(1.934, 24.233)), module, TL_VULR::LED_L_13_LIGHT));
		addChild(createLightCentered<TinyLight<WhiteLight>>(mm2px(Vec(13.452, 24.233)), module, TL_VULR::LED_R_13_LIGHT));

		addChild(createLightCentered<TinyLight<WhiteLight>>(mm2px(Vec(1.934, 20.529)), module, TL_VULR::LED_L_14_LIGHT));
		addChild(createLightCentered<TinyLight<WhiteLight>>(mm2px(Vec(13.446, 20.526)), module, TL_VULR::LED_R_14_LIGHT));

	}
};

Model* modelTL_VULR = createModel<TL_VULR, TL_VULRWidget>("TL_VULR");
