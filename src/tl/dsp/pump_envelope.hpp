#pragma once

#include "dsp_utils.hpp"

namespace tl {

// Trigger-driven sidechain gain envelope with four fixed shapes.
// The output gain is click-free: every discontinuity (trigger, retrigger,
// shape C restart, unlatch) is bridged with a short S-curve (raised-cosine)
// ramp starting from the current gain, and the result goes through a ~0.5 ms one-pole
// smoother as a safety net.
struct PumpEnvelope {
	struct ShapeDef {
		float hold;
		float release;
		float releasePow;
		float fade;
		float fadePow;
		bool latchZero;
	};

	static constexpr float minGain = 0.03f;
	static constexpr float attackTime = 0.008f;   // ramp into the duck on trigger
	static constexpr float unlatchTime = 0.010f;  // ramp back up when shape C latch is released
	static constexpr float smoothTau = 0.0005f;   // final gain smoother

	ShapeDef shapes[4] = {
		{0.040f, 0.280f, 0.70f, 0.000f, 1.00f, false},
		{0.040f, 0.200f, 2.40f, 0.000f, 1.00f, false},
		{0.000f, 0.000f, 1.00f, 0.350f, 1.10f, true},
		{0.020f, 0.140f, 0.75f, 0.000f, 1.00f, false},
	};

	bool active = false;
	int activeShape = 0;  // latched at trigger time
	float time = 0.f;

	float rampStart = 1.f;
	float rampTime = 0.f;
	float rampDuration = 0.f;  // 0 = no ramp in progress

	float lastGain = 1.f;
	OnePoleSmoother smoother{1.f};

	void reset() {
		active = false;
		activeShape = 0;
		time = 0.f;
		rampDuration = 0.f;
		lastGain = 1.f;
		smoother.reset(1.f);
	}

	void trigger(int shapeIndex) {
		active = true;
		activeShape = clamp(shapeIndex, 0, 3);
		time = 0.f;
		startRamp(attackTime);
	}

	float gainFromShape(int idx, float t) const {
		const ShapeDef& s = shapes[idx];

		if (idx == 2) {
			float x = s.fade > 0.f ? t / s.fade : 1.f;
			x = clamp(x, 0.f, 1.f);
			return clamp(1.f - std::pow(x, s.fadePow), 0.f, 1.f);
		}

		if (t <= s.hold)
			return minGain;

		float x = s.release > 0.f ? (t - s.hold) / s.release : 1.f;
		x = clamp(x, 0.f, 1.f);
		float shaped = std::pow(x, s.releasePow);
		return clamp(minGain + (1.f - minGain) * shaped, minGain, 1.f);
	}

	// selectedShape only matters to release a shape C latch when the user
	// switches to another shape; a running envelope keeps its latched shape.
	float process(int selectedShape, float sampleTime) {
		float target = 1.f;

		if (active) {
			const ShapeDef& s = shapes[activeShape];
			target = gainFromShape(activeShape, time);
			time += sampleTime;

			if (activeShape == 2) {
				bool fadeDone = time > s.fade;
				if (fadeDone && (!s.latchZero || clamp(selectedShape, 0, 3) != 2)) {
					active = false;
					time = 0.f;
					startRamp(unlatchTime);
				}
			}
			else if (time > s.hold + s.release + 0.01f) {
				active = false;
				time = 0.f;
				target = 1.f;
			}
		}

		if (rampDuration > 0.f) {
			float a = rampTime / rampDuration;
			if (a >= 1.f) {
				rampDuration = 0.f;
			}
			else {
				// Raised-cosine S-curve: zero slope at both ends, no corner at the trigger
				float curve = 0.5f - 0.5f * std::cos(a * float(M_PI));
				target = rampStart + (target - rampStart) * curve;
				rampTime += sampleTime;
			}
		}

		lastGain = smoother.process(target, sampleTime, smoothTau);
		return lastGain;
	}

private:
	void startRamp(float duration) {
		rampStart = lastGain;
		rampTime = 0.f;
		rampDuration = duration;
	}
};

}  // namespace tl
