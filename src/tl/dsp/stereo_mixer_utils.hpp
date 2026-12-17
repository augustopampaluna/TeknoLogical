#pragma once

#include "dsp_utils.hpp"

namespace tl {

// Cached equal-power pan (mono source) and balance (stereo source) gains,
// used while the pan CV is unpatched, so the knob costs no trig per sample.
struct PanCache {
	float lastPanKnob = 0.f;
	float monoLeft = 0.7071f;
	float monoRight = 0.7071f;
	float balanceAttenuation = 1.f;
	bool valid = false;

	void reset() {
		lastPanKnob = 0.f;
		monoLeft = 0.7071f;
		monoRight = 0.7071f;
		balanceAttenuation = 1.f;
		valid = false;
	}

	void update(float panKnob, bool panCvConnected) {
		if (panCvConnected)
			return;

		if (!valid || changedEnough(panKnob, lastPanKnob)) {
			lastPanKnob = panKnob;
			equalPowerGains(panKnob, monoLeft, monoRight);
			balanceAttenuation = equalPowerAttenuation(panKnob);
			valid = true;
		}
	}
};

// Stereo sum of the mixer channels, with master gain and the ±5 V soft limiter.
struct StereoBus {
	float left = 0.f;
	float right = 0.f;

	void clear() {
		left = 0.f;
		right = 0.f;
	}

	void output(float master, float& outL, float& outR) const {
		outL = softLimit5V(left * master);
		outR = softLimit5V(right * master);
	}
};

// One sample of a mixer channel's ports and controls.
struct StereoChannelInput {
	bool leftConnected = false;
	bool rightConnected = false;
	float left = 0.f;
	float right = 0.f;
	bool cut = false;
	float volumeKnob = 0.f;        // 0..10
	bool volumeCvConnected = false;
	float volumeCv = 0.f;          // 0..10 V, scales the knob
	float panKnob = 0.f;           // -1..1
	bool panCvConnected = false;
	float panCv = 0.f;             // ±5 V, replaces the knob
};

// One stereo mixer channel:
// - one patched side is folded to mono on both sides;
// - CUT: first-order high-pass at the cut frequency;
// - volume: the knob sets the maximum, the CV scales it;
// - pan: equal-power pan for a mono source, equal-power balance for a stereo one.
struct StereoChannelStrip {
	HP1 hpL;
	HP1 hpR;
	PanCache panCache;

	void setSampleRate(float sampleRate, float cutHz) {
		hpL.setCutoff(cutHz, sampleRate);
		hpR.setCutoff(cutHz, sampleRate);
	}

	void reset() {
		hpL.reset();
		hpR.reset();
		panCache.reset();
	}

	// Adds the channel to the bus. Mute and solo are resolved by the caller.
	void process(const StereoChannelInput& in, StereoBus& bus) {
		if (!in.leftConnected && !in.rightConnected)
			return;

		float inL = in.leftConnected ? in.left : 0.f;
		float inR = in.rightConnected ? in.right : 0.f;

		const bool stereo = in.leftConnected && in.rightConnected;
		if (!stereo) {
			float mono = in.leftConnected ? inL : inR;
			inL = mono;
			inR = mono;
		}

		if (in.cut) {
			inL = hpL.process(inL);
			inR = hpR.process(inR);
		}

		const float vol = resolveVolume01(in.volumeKnob, in.volumeCvConnected, in.volumeCv);
		inL *= vol;
		inR *= vol;

		const float pan = in.panCvConnected
			? resolvePanMinus1to1(0.f, true, in.panCv)
			: in.panKnob;

		panCache.update(pan, in.panCvConnected);

		if (stereo) {
			const float g = in.panCvConnected ? equalPowerAttenuation(pan) : panCache.balanceAttenuation;
			if (pan > 0.f)
				inL *= g;
			else if (pan < 0.f)
				inR *= g;

			bus.left += inL;
			bus.right += inR;
		}
		else {
			const float mono = 0.5f * (inL + inR);
			if (in.panCvConnected) {
				float gl = 0.f;
				float gr = 0.f;
				equalPowerGains(pan, gl, gr);
				bus.left += mono * gl;
				bus.right += mono * gr;
			}
			else {
				bus.left += mono * panCache.monoLeft;
				bus.right += mono * panCache.monoRight;
			}
		}
	}
};

// Solo and mute: a muted channel is silent; while any channel is soloed, only
// soloed channels play.
inline bool channelAudible(bool mute, bool solo, bool anySolo) {
	return !(mute || (anySolo && !solo));
}

// Runs the channel strips of a TeknoLogical stereo mixer (TL-Mixes, TL-Treex)
// and adds them to the bus. The module must use the shared id layout, each
// block indexed by channel: CUT/PAN/VOL/MUTE/SOLO_1_PARAM,
// L/R/VOL/PAN_IN_1_INPUT, LED_1_LIGHT, MUTE/SOLO_1_LED.
template <typename TModule, int N>
void mixStereoChannels(TModule& m, StereoChannelStrip (&strips)[N], StereoBus& bus) {
	bool anySolo = false;
	for (int c = 0; c < N; ++c)
		anySolo |= m.params[TModule::SOLO_1_PARAM + c].getValue() > 0.5f;

	for (int c = 0; c < N; ++c) {
		const bool cut = m.params[TModule::CUT_1_PARAM + c].getValue() > 0.5f;
		const bool mute = m.params[TModule::MUTE_1_PARAM + c].getValue() > 0.5f;
		const bool solo = m.params[TModule::SOLO_1_PARAM + c].getValue() > 0.5f;

		if (!channelAudible(mute, solo, anySolo))
			continue;

		StereoChannelInput in;
		in.leftConnected = m.inputs[TModule::L_IN_1_INPUT + c].isConnected();
		in.rightConnected = m.inputs[TModule::R_IN_1_INPUT + c].isConnected();
		if (!in.leftConnected && !in.rightConnected)
			continue;

		in.left = m.inputs[TModule::L_IN_1_INPUT + c].getVoltage();
		in.right = m.inputs[TModule::R_IN_1_INPUT + c].getVoltage();
		in.cut = cut;
		in.volumeKnob = m.params[TModule::VOL_1_PARAM + c].getValue();
		in.volumeCvConnected = m.inputs[TModule::VOL_IN_1_INPUT + c].isConnected();
		in.volumeCv = m.inputs[TModule::VOL_IN_1_INPUT + c].getVoltage();
		in.panKnob = m.params[TModule::PAN_1_PARAM + c].getValue();
		in.panCvConnected = m.inputs[TModule::PAN_IN_1_INPUT + c].isConnected();
		in.panCv = m.inputs[TModule::PAN_IN_1_INPUT + c].getVoltage();

		strips[c].process(in, bus);
	}
}

// CUT/MUTE/SOLO LEDs of a stereo mixer (same id layout). Call at light rate.
template <typename TModule, int N>
void writeStereoChannelLeds(TModule& m) {
	for (int c = 0; c < N; ++c) {
		m.lights[TModule::LED_1_LIGHT + c].setBrightness(m.params[TModule::CUT_1_PARAM + c].getValue() > 0.5f ? 1.f : 0.f);
		m.lights[TModule::MUTE_1_LED + c].setBrightness(m.params[TModule::MUTE_1_PARAM + c].getValue() > 0.5f ? 1.f : 0.f);
		m.lights[TModule::SOLO_1_LED + c].setBrightness(m.params[TModule::SOLO_1_PARAM + c].getValue() > 0.5f ? 1.f : 0.f);
	}
}

}  // namespace tl
