#pragma once

#include "dsp_utils.hpp"

namespace tl {

// LED segment meter with N segments. Segment i lights while the level reaches
// thresholds[i], a fraction of fullScale (default: evenly spaced, (i + 1) / N).
//
// Feed it at audio rate with process(|x|): instant attack, then an
// exponential release, either to zero (peak meter) or towards the current
// input (a smoothed level that never drops below it). Or set a control level
// directly with setLevel().
// Write the LEDs at light rate with write() or writeSmooth().
template <int N>
struct SegmentMeter {
	float thresholds[N];
	float fullScale = 5.f;
	float level = 0.f;
	float releaseCoeff = 0.f;
	float releaseInput = 0.f;  // 1 - releaseCoeff when releasing towards the input

	SegmentMeter() {
		for (int i = 0; i < N; ++i)
			thresholds[i] = (float) (i + 1) / (float) N;
	}

	void setThresholds(const float (&t)[N]) {
		for (int i = 0; i < N; ++i)
			thresholds[i] = t[i];
	}

	// Release time constant in seconds. Call again on sample rate change.
	void setRelease(float seconds, float sampleRate, bool towardsInput = false) {
		releaseCoeff = (seconds > 0.f && sampleRate > 0.f) ? std::exp(-1.f / (seconds * sampleRate)) : 0.f;
		releaseInput = towardsInput ? 1.f - releaseCoeff : 0.f;
	}

	void reset() {
		level = 0.f;
	}

	inline void process(float absValue) {
		level = absValue > level ? absValue : level * releaseCoeff + absValue * releaseInput;
	}

	void setLevel(float value) {
		level = value;
	}

	bool segmentOn(int i) const {
		return clamp(level / fullScale, 0.f, 1.f) >= thresholds[i];
	}

	// LEDs firstLight, firstLight + stride, ... (stride 2 for interleaved L/R ids).
	template <typename Lights>
	void write(Lights& lights, int firstLight, int stride = 1) const {
		for (int i = 0; i < N; ++i)
			lights[firstLight + i * stride].setBrightness(segmentOn(i) ? 1.f : 0.f);
	}

	template <typename Lights>
	void writeSmooth(Lights& lights, int firstLight, int stride, float deltaTime) const {
		for (int i = 0; i < N; ++i)
			lights[firstLight + i * stride].setBrightnessSmooth(segmentOn(i) ? 1.f : 0.f, deltaTime);
	}
};

}  // namespace tl
