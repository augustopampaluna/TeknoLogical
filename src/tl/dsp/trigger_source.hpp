#pragma once

#include "../../plugin.hpp"

namespace tl {

// "Trigger jack OR panel button", the same in every module.
// Each source has its own Schmitt trigger: it goes high at 1 V and low again
// below 0.1 V. Buttons give 0 or 1, so they follow the same rule.
struct TriggerSource {
	dsp::SchmittTrigger jack;
	dsp::SchmittTrigger button;

	// Returns true on a rising edge of either source. An unpatched jack reads 0 V.
	bool process(float jackVoltage, float buttonValue) {
		const float low = 0.1f;
		const float high = 1.f;
		const bool jackEdge = jack.process(jackVoltage, low, high);
		const bool buttonEdge = button.process(buttonValue, low, high);
		return jackEdge || buttonEdge;
	}

	// Gate: true while either source is high. Valid after process().
	bool isHigh() {
		return jack.isHigh() || button.isHigh();
	}
};

}  // namespace tl
