#pragma once

#include "../plugin.hpp"

#include <algorithm>
#include <cmath>

namespace DSPUtils {

struct QuadMixWeights {
	float topLeft = 0.f;
	float topRight = 0.f;
	float bottomLeft = 0.f;
	float bottomRight = 0.f;
};

inline bool changedEnough(float a, float b, float eps = 1e-4f) {
	return std::fabs(a - b) > eps;
}

inline void equalPowerGains(float pan, float& gL, float& gR) {
	float theta = (clamp(pan, -1.f, 1.f) * 0.5f + 0.5f) * (float) M_PI_2;
	gL = std::cos(theta);
	gR = std::sin(theta);
}

inline float equalPowerAttenuation(float pan) {
	float theta = std::fabs(clamp(pan, -1.f, 1.f)) * (float) M_PI_2;
	return std::cos(theta);
}

struct HP1 {
	float a = 0.f;
	float y1 = 0.f;
	float x1 = 0.f;

	void setCutoff(float fc, float sampleRate) {
		fc = std::max(1.f, fc);
		float dt = 1.f / sampleRate;
		float rc = 1.f / (2.f * (float) M_PI * fc);
		a = rc / (rc + dt);
	}

	inline float process(float x) {
		float y = a * (y1 + x - x1);
		y1 = y;
		x1 = x;
		return y;
	}

	void reset() {
		y1 = 0.f;
		x1 = 0.f;
	}
};

struct LowPassFilter {
	float b0 = 1.f, b1 = 0.f, b2 = 0.f, a1 = 0.f, a2 = 0.f;
	float z1 = 0.f, z2 = 0.f;

	void setCutoff(float cutoff, float sampleRate, float q = 0.707f) {
		cutoff = std::max(20.f, std::min(cutoff, 0.45f * sampleRate));
		float w0 = 2.f * (float) M_PI * cutoff / sampleRate;
		float c = std::cos(w0);
		float s = std::sin(w0);
		float alpha = s / (2.f * std::max(0.0001f, q));

		float b0n = (1.f - c) * 0.5f;
		float b1n = 1.f - c;
		float b2n = (1.f - c) * 0.5f;
		float a0 = 1.f + alpha;
		float a1n = -2.f * c;
		float a2n = 1.f - alpha;

		b0 = b0n / a0;
		b1 = b1n / a0;
		b2 = b2n / a0;
		a1 = a1n / a0;
		a2 = a2n / a0;
	}

	inline float process(float x) {
		float y = b0 * x + z1;
		z1 = b1 * x - a1 * y + z2;
		z2 = b2 * x - a2 * y;
		return y;
	}
};

struct HighPassFilter {
	float b0 = 1.f, b1 = 0.f, b2 = 0.f, a1 = 0.f, a2 = 0.f;
	float z1 = 0.f, z2 = 0.f;

	void setCutoff(float cutoff, float sampleRate, float q = 0.707f) {
		cutoff = std::max(20.f, std::min(cutoff, 0.45f * sampleRate));
		float w0 = 2.f * (float) M_PI * cutoff / sampleRate;
		float c = std::cos(w0);
		float s = std::sin(w0);
		float alpha = s / (2.f * std::max(0.0001f, q));

		float b0n = (1.f + c) * 0.5f;
		float b1n = -(1.f + c);
		float b2n = (1.f + c) * 0.5f;
		float a0 = 1.f + alpha;
		float a1n = -2.f * c;
		float a2n = 1.f - alpha;

		b0 = b0n / a0;
		b1 = b1n / a0;
		b2 = b2n / a0;
		a1 = a1n / a0;
		a2 = a2n / a0;
	}

	inline float process(float x) {
		float y = b0 * x + z1;
		z1 = b1 * x - a1 * y + z2;
		z2 = b2 * x - a2 * y;
		return y;
	}
};

// One-pole lowpass smoother for control signals (gains, params).
// Time constant in seconds; coefficient is cached per sample time / tau.
struct OnePoleSmoother {
	float value = 0.f;
	float coeff = 1.f;
	float lastSampleTime = -1.f;
	float lastTau = -1.f;

	OnePoleSmoother() {}
	explicit OnePoleSmoother(float initial) : value(initial) {}

	void reset(float v) {
		value = v;
	}

	inline float process(float target, float sampleTime, float tau) {
		if (sampleTime != lastSampleTime || tau != lastTau) {
			coeff = tau > 0.f ? 1.f - std::exp(-sampleTime / tau) : 1.f;
			lastSampleTime = sampleTime;
			lastTau = tau;
		}
		value += coeff * (target - value);
		return value;
	}
};

// Linear fade to silence for click-free stops. start() sets the gain to 1;
// process() returns the current gain and moves it down to 0 over `duration`
// seconds. Gain 0 means idle.
struct FadeOutRamp {
	float gain = 0.f;
	float step = 0.f;

	void start(float sampleTime, float duration) {
		gain = 1.f;
		step = duration > 0.f ? sampleTime / duration : 1.f;
	}

	void reset() {
		gain = 0.f;
	}

	bool active() const {
		return gain > 0.f;
	}

	inline float process() {
		const float g = gain;
		gain -= step;
		if (gain < 0.f)
			gain = 0.f;
		return g;
	}
};

struct DecayEnvelope {
	float value = 0.f;
	float decayCoeff = 0.f;

	void trigger(float decayParam, float sampleRate) {
		const float minTime = 0.08f;
		const float maxTime = 0.8f;
		float normalized = (decayParam + 10.f) / 20.f;
		float decayTime = minTime * std::pow(maxTime / minTime, normalized);
		decayTime = std::max(decayTime, 0.001f);
		decayCoeff = std::exp(-1.f / (decayTime * sampleRate));
		value = 1.f;
	}

	float process() {
		value *= decayCoeff;
		return value;
	}

	bool isActive() const {
		return value > 0.001f;
	}
};

inline float mapLP_Cutoff(float filterParam, float sampleRate) {
	(void) sampleRate;
	return std::pow(10.f, rescale(filterParam, -10.f, 0.f, std::log10(20.f), std::log10(20000.f)));
}

inline float mapHP_Cutoff(float filterParam, float sampleRate) {
	(void) sampleRate;
	return std::pow(10.f, rescale(filterParam, 0.f, 10.f, std::log10(20.f), std::log10(20000.f)));
}

inline float mapResonanceQ(float amount01) {
	const float qMin = 0.707f;
	const float qMax = 2.5f;
	const float shape = 1.35f;
	float t = std::pow(clamp(amount01, 0.f, 1.f), shape);
	return qMin + (qMax - qMin) * t;
}

struct CachedLowPass {
	LowPassFilter filter;
	float lastParam = 999.f;
	float lastSampleRate = 0.f;

	float process(float input, float filterParam, float sampleRate) {
		if (filterParam < 0.f) {
			if (filterParam != lastParam || sampleRate != lastSampleRate) {
				float cutoff = mapLP_Cutoff(filterParam, sampleRate);
				float q = mapResonanceQ((-filterParam) / 10.f);
				filter.setCutoff(cutoff, sampleRate, q);
				lastParam = filterParam;
				lastSampleRate = sampleRate;
			}
			return filter.process(input);
		}
		return input;
	}
};

struct CachedHighPass {
	HighPassFilter filter;
	float lastParam = -999.f;
	float lastSampleRate = 0.f;

	float process(float input, float filterParam, float sampleRate) {
		if (filterParam > 0.f) {
			if (filterParam != lastParam || sampleRate != lastSampleRate) {
				float cutoff = mapHP_Cutoff(filterParam, sampleRate);
				float q = mapResonanceQ(filterParam / 10.f);
				filter.setCutoff(cutoff, sampleRate, q);
				lastParam = filterParam;
				lastSampleRate = sampleRate;
			}
			return filter.process(input);
		}
		return input;
	}
};

inline float applyVolume(float signal, float volumeParam) {
	return signal * clamp(volumeParam / 10.f, 0.f, 1.f);
}

inline void applyPan(float input, float panParam, float& left, float& right) {
	float pan = clamp(panParam, -1.f, 1.f);
	left = input * (pan <= 0.f ? 1.f : 1.f - pan);
	right = input * (pan >= 0.f ? 1.f : 1.f + pan);
}

inline float applyBoost(float signal, float push) {
	if (push == 1.f)
		return clamp(signal * 1.5f, -1.f, 1.f);
	return signal;
}

inline float applyLowPassFilter(float input, float filterParam, float sampleRate, LowPassFilter& filter) {
	if (filterParam < 0.f) {
		float cutoff = mapLP_Cutoff(filterParam, sampleRate);
		float q = mapResonanceQ((-filterParam) / 10.f);
		filter.setCutoff(cutoff, sampleRate, q);
		return filter.process(input);
	}
	return input;
}

inline float applyHighPassFilter(float input, float filterParam, float sampleRate, HighPassFilter& filter) {
	if (filterParam > 0.f) {
		float cutoff = mapHP_Cutoff(filterParam, sampleRate);
		float q = mapResonanceQ(filterParam / 10.f);
		filter.setCutoff(cutoff, sampleRate, q);
		return filter.process(input);
	}
	return input;
}

inline void panMonoEqualPower(float in, float pan, float& l, float& r) {
	float gl = 0.f;
	float gr = 0.f;
	equalPowerGains(pan, gl, gr);
	l += in * gl;
	r += in * gr;
}

inline void balanceStereoEqualPower(float& l, float& r, float pan) {
	float g = equalPowerAttenuation(pan);
	if (pan > 0.f)
		l *= g;
	else if (pan < 0.f)
		r *= g;
}

inline float softLimit5V(float x) {
#ifdef DSP_FAST_LIMIT
	float y = x - (x * x * x) / 75.f;
	return clamp(y, -5.f, 5.f);
#else
	return 5.f * std::tanh(x / 5.f);
#endif
}

inline float resolveVolume01(float knob0to10, bool cvConnected, float cvVolts0to10) {
	float volMax = clamp(knob0to10 / 10.f, 0.f, 1.f);
	if (!cvConnected)
		return volMax;
	return volMax * (clamp(cvVolts0to10, 0.f, 10.f) / 10.f);
}

inline float resolvePanMinus1to1(float knobMinus1to1, bool cvConnected, float cvVoltsPlusMinus5) {
	if (!cvConnected)
		return clamp(knobMinus1to1, -1.f, 1.f);
	return clamp(cvVoltsPlusMinus5 / 5.f, -1.f, 1.f);
}

inline QuadMixWeights bilinearMixWeights(float x01, float y01) {
	float x = clamp(x01, 0.f, 1.f);
	float y = clamp(y01, 0.f, 1.f);
	float invX = 1.f - x;
	float invY = 1.f - y;

	QuadMixWeights weights;
	weights.topLeft = invX * invY;
	weights.topRight = x * invY;
	weights.bottomLeft = invX * y;
	weights.bottomRight = x * y;
	return weights;
}

}
