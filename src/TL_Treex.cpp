#include "plugin.hpp"
#include "tl/ui/panel.hpp"
#include "tl/dsp/dsp_utils.hpp"
#include "tl/dsp/stereo_mixer_utils.hpp"
#include "tl/dsp/segment_meter.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>


struct TL_Treex : Module {
	enum ParamId {
		CUT_1_PARAM,
		CUT_2_PARAM,
		CUT_3_PARAM,
		PAN_1_PARAM,
		PAN_2_PARAM,
		PAN_3_PARAM,
		VOL_1_PARAM,
		VOL_2_PARAM,
		VOL_3_PARAM,
		MUTE_1_PARAM,
		MUTE_2_PARAM,
		MUTE_3_PARAM,
		SOLO_1_PARAM,
		SOLO_2_PARAM,
		SOLO_3_PARAM,
		PARAMS_LEN
	};

	enum InputId {
		L_IN_1_INPUT,
		L_IN_2_INPUT,
		L_IN_3_INPUT,
		R_IN_1_INPUT,
		R_IN_2_INPUT,
		R_IN_3_INPUT,
		VOL_IN_1_INPUT,
		VOL_IN_2_INPUT,
		VOL_IN_3_INPUT,
		PAN_IN_1_INPUT,
		PAN_IN_2_INPUT,
		PAN_IN_3_INPUT,
		INPUTS_LEN
	};

	enum OutputId {
		OUT_L_OUTPUT,
		OUT_R_OUTPUT,
		OUTPUTS_LEN
	};

	enum LightId {
		LED_1_LIGHT,
		LED_2_LIGHT,
		LED_3_LIGHT,
		L_VU_1_LIGHT,
		L_VU_2_LIGHT,
		L_VU_3_LIGHT,
		L_VU_4_LIGHT,
		L_VU_5_LIGHT,
		R_VU_1_LIGHT,
		R_VU_2_LIGHT,
		R_VU_3_LIGHT,
		R_VU_4_LIGHT,
		R_VU_5_LIGHT,
		MUTE_1_LED,
		MUTE_2_LED,
		MUTE_3_LED,
		SOLO_1_LED,
		SOLO_2_LED,
		SOLO_3_LED,
		LIGHTS_LEN
	};

	static constexpr int CH = 3;
	// Post-limiter VU: 5 segments at fixed fractions of 5 V. Fast release
	// (~1.1 ms) towards the signal level, the same as the former per-sample
	// 0.98 decay at 44.1 kHz.
	static constexpr float VU_RELEASE = 0.00112f;
	static constexpr int LIGHT_DIVISION = 32;  // VU and channel LEDs

	tl::StereoChannelStrip strips[CH];
	tl::StereoBus bus;
	tl::SegmentMeter<5> vuL;
	tl::SegmentMeter<5> vuR;
	dsp::ClockDivider lightDivider;

	float cutHz = 180.f;
	float sampleRate = 44100.f;

	TL_Treex() {
		config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);

		static const std::vector<std::string> onoffLabels = {"Off", "On"};

		for (int c = 0; c < CH; ++c) {
			configSwitch(CUT_1_PARAM + c, 0.f, 1.f, 0.f, "Cutoff", onoffLabels);
			configParam(PAN_1_PARAM + c, -1.f, 1.f, 0.f, "Pan");
			configParam(VOL_1_PARAM + c, 0.f, 10.f, 0.f, "Vol");
			configSwitch(MUTE_1_PARAM + c, 0.f, 1.f, 0.f, "Mute", onoffLabels);
			configSwitch(SOLO_1_PARAM + c, 0.f, 1.f, 0.f, "Solo", onoffLabels);

			configInput(L_IN_1_INPUT + c, "L audio");
			configInput(R_IN_1_INPUT + c, "R audio");
			configInput(VOL_IN_1_INPUT + c, "Vol CV");
			configInput(PAN_IN_1_INPUT + c, "Pan CV");
		}

		configOutput(OUT_L_OUTPUT, "Left");
		configOutput(OUT_R_OUTPUT, "Right");

		static const float vuThresholds[5] = {0.05f, 0.12f, 0.25f, 0.50f, 0.90f};
		vuL.setThresholds(vuThresholds);
		vuR.setThresholds(vuThresholds);
		setupSampleRate(APP->engine->getSampleRate());
		lightDivider.setDivision(LIGHT_DIVISION);

		resetState();
	}

	void setupSampleRate(float sr) {
		sampleRate = sr;
		for (int c = 0; c < CH; ++c)
			strips[c].setSampleRate(sr, cutHz);
		vuL.setRelease(VU_RELEASE, sr, true);
		vuR.setRelease(VU_RELEASE, sr, true);
	}

	void onSampleRateChange(const SampleRateChangeEvent& e) override {
		Module::onSampleRateChange(e);
		setupSampleRate(e.sampleRate);
	}

	void onReset(const ResetEvent& e) override {
		Module::onReset(e);
		resetState();
	}

	void resetState() {
		vuL.reset();
		vuR.reset();

		for (int c = 0; c < CH; ++c)
			strips[c].reset();
	}

	// Per-channel mixing (see tl::StereoChannelStrip), limiter and VU. No master.
	void process(const ProcessArgs& args) override {
		bus.clear();
		tl::mixStereoChannels(*this, strips, bus);

		float outL = 0.f;
		float outR = 0.f;
		bus.output(1.f, outL, outR);

		vuL.process(std::fabs(outL));
		vuR.process(std::fabs(outR));
		if (lightDivider.process()) {
			vuL.write(lights, L_VU_1_LIGHT);
			vuR.write(lights, R_VU_1_LIGHT);
			tl::writeStereoChannelLeds<TL_Treex, CH>(*this);
		}

		outputs[OUT_L_OUTPUT].setVoltage(outL);
		outputs[OUT_R_OUTPUT].setVoltage(outR);
	}
};


struct TL_TreexWidget : ModuleWidget {
	TL_TreexWidget(TL_Treex* module) {
		setModule(module);
		setPanel(createPanel(asset::plugin(pluginInstance, "res/TL_Treex.svg")));

		tl::ui::addPanelScrews(this);

		const float X_SHIFT = 31.05f;
		const float Y_SHIFT = 11.113f;

		auto P = [&](float x, float y) {
			return mm2px(Vec(x - X_SHIFT, y + Y_SHIFT));
		};

		addParam(createParamCentered<NKK>(P(41.3, 48.233), module, TL_Treex::CUT_1_PARAM));
		addParam(createParamCentered<NKK>(P(60.922, 46.174), module, TL_Treex::CUT_2_PARAM));
		addParam(createParamCentered<NKK>(P(81.346, 48.171), module, TL_Treex::CUT_3_PARAM));

		addParam(createParamCentered<Trimpot>(P(41.4, 62.026), module, TL_Treex::PAN_1_PARAM));
		addParam(createParamCentered<Trimpot>(P(61.05, 59.835), module, TL_Treex::PAN_2_PARAM));
		addParam(createParamCentered<Trimpot>(P(81.4, 61.898), module, TL_Treex::PAN_3_PARAM));

		addParam(createParamCentered<Rogan1PWhite>(P(41.238, 75.329), module, TL_Treex::VOL_1_PARAM));
		addParam(createParamCentered<Rogan1PWhite>(P(61.025, 73.204), module, TL_Treex::VOL_2_PARAM));
		addParam(createParamCentered<Rogan1PWhite>(P(81.4, 75.267), module, TL_Treex::VOL_3_PARAM));

		addParam(createLightParamCentered<VCVLightLatch<MediumSimpleLight<BlueLight>>>(P(36.764, 88.753), 
		module, TL_Treex::MUTE_1_PARAM, TL_Treex::MUTE_1_LED));
		addParam(createLightParamCentered<VCVLightLatch<MediumSimpleLight<BlueLight>>>(P(57.31, 86.156), 
		module, TL_Treex::MUTE_2_PARAM, TL_Treex::MUTE_2_LED));
		addParam(createLightParamCentered<VCVLightLatch<MediumSimpleLight<BlueLight>>>(P(77.6, 87.792), 
		module, TL_Treex::MUTE_3_PARAM, TL_Treex::MUTE_3_LED));

		addParam(createLightParamCentered<VCVLightLatch<MediumSimpleLight<BlueLight>>>(P(45.29, 87.753), 
		module, TL_Treex::SOLO_1_PARAM, TL_Treex::SOLO_1_LED));
		addParam(createLightParamCentered<VCVLightLatch<MediumSimpleLight<BlueLight>>>(P(65.6, 86.141), 
		module, TL_Treex::SOLO_2_PARAM, TL_Treex::SOLO_2_LED));
		addParam(createLightParamCentered<VCVLightLatch<MediumSimpleLight<BlueLight>>>(P(86.05, 88.777), 
		module, TL_Treex::SOLO_3_PARAM, TL_Treex::SOLO_3_LED));

		addInput(createInputCentered<PJ301MPort>(P(41.169, 6.017), module, TL_Treex::L_IN_1_INPUT));
		addInput(createInputCentered<PJ301MPort>(P(60.956, 3.892), module, TL_Treex::L_IN_2_INPUT));
		addInput(createInputCentered<PJ301MPort>(P(81.215, 5.955), module, TL_Treex::L_IN_3_INPUT));

		addInput(createInputCentered<PJ301MPort>(P(41.169, 15.564), module, TL_Treex::R_IN_1_INPUT));
		addInput(createInputCentered<PJ301MPort>(P(60.956, 13.439), module, TL_Treex::R_IN_2_INPUT));
		addInput(createInputCentered<PJ301MPort>(P(81.215, 15.502), module, TL_Treex::R_IN_3_INPUT));

		addInput(createInputCentered<PJ301MPort>(P(41.18, 27.162), module, TL_Treex::VOL_IN_1_INPUT));
		addInput(createInputCentered<PJ301MPort>(P(60.967, 25.036), module, TL_Treex::VOL_IN_2_INPUT));
		addInput(createInputCentered<PJ301MPort>(P(81.226, 27.1), module, TL_Treex::VOL_IN_3_INPUT));

		addInput(createInputCentered<PJ301MPort>(P(41.158, 36.687), module, TL_Treex::PAN_IN_1_INPUT));
		addInput(createInputCentered<PJ301MPort>(P(60.945, 34.561), module, TL_Treex::PAN_IN_2_INPUT));
		addInput(createInputCentered<PJ301MPort>(P(81.204, 36.625), module, TL_Treex::PAN_IN_3_INPUT));

		addOutput(createOutputCentered<DarkPJ301MPort>(P(56.7, 105.97), module, TL_Treex::OUT_L_OUTPUT));
		addOutput(createOutputCentered<DarkPJ301MPort>(P(66.2, 106.1), module, TL_Treex::OUT_R_OUTPUT));

		addChild(createLightCentered<TinyLight<WhiteLight>>(P(36.083, 45.158), module, TL_Treex::LED_1_LIGHT));
		addChild(createLightCentered<TinyLight<WhiteLight>>(P(55.87, 43.033), module, TL_Treex::LED_2_LIGHT));
		addChild(createLightCentered<TinyLight<WhiteLight>>(P(76.129, 45.096), module, TL_Treex::LED_3_LIGHT));

		addChild(createLightCentered<TinyLight<WhiteLight>>(mm2px(Vec(5.024, 111.013)), module, TL_Treex::L_VU_1_LIGHT));
		addChild(createLightCentered<TinyLight<WhiteLight>>(mm2px(Vec(7.263, 110.844)), module, TL_Treex::L_VU_2_LIGHT));
		addChild(createLightCentered<TinyLight<WhiteLight>>(mm2px(Vec(9.795, 110.639)), module, TL_Treex::L_VU_3_LIGHT));
		addChild(createLightCentered<SmallLight<WhiteLight>>(mm2px(Vec(12.955, 110.414)), module, TL_Treex::L_VU_4_LIGHT));
		addChild(createLightCentered<MediumLight<WhiteLight>>(mm2px(Vec(16.666, 110.125)), module, TL_Treex::L_VU_5_LIGHT));

		addChild(createLightCentered<TinyLight<WhiteLight>>(mm2px(Vec(55.819, 110.918)), module, TL_Treex::R_VU_1_LIGHT));
		addChild(createLightCentered<TinyLight<WhiteLight>>(mm2px(Vec(53.493, 110.708)), module, TL_Treex::R_VU_2_LIGHT));
		addChild(createLightCentered<TinyLight<WhiteLight>>(mm2px(Vec(51.043, 110.485)), module, TL_Treex::R_VU_3_LIGHT));
		addChild(createLightCentered<SmallLight<WhiteLight>>(mm2px(Vec(47.879, 110.198)), module, TL_Treex::R_VU_4_LIGHT));
		addChild(createLightCentered<MediumLight<WhiteLight>>(mm2px(Vec(44.123, 109.849)), module, TL_Treex::R_VU_5_LIGHT));
	}
};

Model* modelTL_Treex = createModel<TL_Treex, TL_TreexWidget>("TL_Treex");
