#pragma once

#include "../../plugin.hpp"

namespace tl {
namespace ui {

// Adds the four corner screws used by every TeknoLogical panel.
// Call after setPanel(), so box.size already matches the panel width.
inline void addPanelScrews(ModuleWidget* mw) {
	const float right = mw->box.size.x - 2 * RACK_GRID_WIDTH;
	const float bottom = RACK_GRID_HEIGHT - RACK_GRID_WIDTH;
	mw->addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, 0)));
	mw->addChild(createWidget<ScrewSilver>(Vec(right, 0)));
	mw->addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, bottom)));
	mw->addChild(createWidget<ScrewSilver>(Vec(right, bottom)));
}

}  // namespace ui
}  // namespace tl
