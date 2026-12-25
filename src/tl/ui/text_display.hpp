#pragma once

#include "../../plugin.hpp"

#include <string>

namespace tl {
namespace ui {

// One centered line of text in Liberation Sans Bold. It draws on the light
// layer, so it stays bright when the room lights are dimmed. The frame around
// it belongs to the panel. Set `text` from step() in a subclass.
struct TextDisplay : TransparentWidget {
	std::string text;
	NVGcolor color = nvgRGB(0xff, 0xff, 0xff);
	float digitHeight = mm2px(4.5f);
	float stretchX = 1.f;  // horizontal scale of the letters

	void drawLayer(const DrawArgs& args, int layer) override {
		if (layer == 1)
			drawText(args.vg);
		TransparentWidget::drawLayer(args, layer);
	}

private:
	void drawText(NVGcontext* vg) {
		// Rack caches the font; it has to be requested on every frame.
		std::shared_ptr<window::Font> font = APP->window->loadFont(asset::plugin(pluginInstance, "res/fonts/LiberationSans-Bold.ttf"));
		if (!font || font->handle < 0)
			return;

		// NanoVG sizes a font by its ascent + descent (1854 + 434 units); the
		// digits are 1409 units high.
		const float fontSize = digitHeight * (1854.f + 434.f) / 1409.f;

		nvgSave(vg);
		nvgTranslate(vg, box.size.x * 0.5f, (box.size.y + digitHeight) * 0.5f);
		nvgScale(vg, stretchX, 1.f);
		nvgFontFaceId(vg, font->handle);
		nvgFontSize(vg, fontSize);
		nvgTextLetterSpacing(vg, 0.f);
		nvgTextAlign(vg, NVG_ALIGN_CENTER | NVG_ALIGN_BASELINE);
		nvgFillColor(vg, color);
		nvgText(vg, 0.f, 0.f, text.c_str(), NULL);
		nvgRestore(vg);
	}
};

}  // namespace ui
}  // namespace tl
