#pragma once

#include <cmath>

namespace tl {

// Counts the pulses of one clock output from a shared master position in
// beats, so outputs with different ratios can never drift apart. The ratio is
// a fraction (num / den pulses per beat), so /3 stays exact.
struct ClockTrack {
	int num = 1;
	int den = 1;
	int index = -1;         // last pulse fired; -1 = the first one is still pending
	double oddDelay = 0.0;  // swing used by the current pair of pulses

	ClockTrack() {}
	ClockTrack(int num, int den) : num(num), den(den) {}

	void reset() {
		index = -1;
	}

	// Changes the ratio without firing: the next pulse is the next one on the
	// new grid.
	void setRatio(int newNum, int newDen, double beat) {
		if (newNum == num && newDen == den)
			return;
		num = newNum;
		den = newDen;
		if (index >= 0)
			index = (int) std::floor(beat * num / den);
	}

	// Returns true when a new pulse starts at `beat`. `swing` delays every
	// second pulse by that fraction of a pulse. It is read at the start of each
	// pair, so moving the knob can never repeat or skip a pulse.
	bool process(double beat, double swing = 0.0) {
		const double position = beat * num / den;
		int current = (int) std::floor(position);
		if (current % 2 == 0)
			oddDelay = swing;
		else if (position - current < oddDelay)
			current--;

		if (current == index)
			return false;
		index = current;
		return true;
	}
};

// Gate with a fixed length in seconds. If it is triggered while still high, it
// first goes low for RETRIGGER_GAP, so the next module always sees a new edge.
struct ClockGate {
	static constexpr float RETRIGGER_GAP = 1e-3f;

	float remaining = 0.f;
	float gap = 0.f;

	void reset() {
		remaining = 0.f;
		gap = 0.f;
	}

	void trigger(float seconds) {
		gap = remaining > 0.f ? RETRIGGER_GAP : 0.f;
		remaining = seconds;
	}

	// Returns true while the gate is high.
	bool process(float sampleTime) {
		if (gap > 0.f) {
			gap -= sampleTime;
			return false;
		}
		if (remaining > 0.f) {
			remaining -= sampleTime;
			return true;
		}
		return false;
	}
};

}  // namespace tl
