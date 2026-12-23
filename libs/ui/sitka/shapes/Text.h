#pragma once

// A run of text (R12.4) in its box. An auto axis hugs the text, measured with the font, size, letter
// spacing and case it draws with (R10.14); with `wrap`, a decided or bounded width breaks words to
// fit it and the height follows. Explicit newlines always break. The text aligns in its box by
// style.textAlign and style.verticalAlign; `position` is the box's top-left, the top of its first
// line box, never the baseline. In a flex row it shrinks no narrower than its longest word, or its
// whole width when it doesn't wrap. A word wider than the box runs past it unless `overflowWrap`
// lets it break.
//
// Style: color (white), fontFamily (the game's default), fontSize (16), textAlign, verticalAlign,
// letterSpacing (single-line text only), textTransform and textShadow (drawn from the same glyphs,
// behind them). Its glyphs are laid out once and kept until the text, its style, its size or its
// opacity changes.

#include "sitka/Component.h"

#include <cedar/font/FontRenderer.h>

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace sitka {

	// CSS's overflow-wrap, for text that wraps: whether a word wider than the line, on a line of its
	// own, breaks between any two characters. BreakWord and Anywhere break alike and differ in the
	// narrowest a flex row or a grid column takes the text to: its longest word, or its widest character.
	enum class OverflowWrap : std::uint8_t { Normal, BreakWord, Anywhere };

	class Text : public Component {
	  public:
		struct Args {
			UI_COMMON_ARGS
			std::string	 text;
			bool		 wrap = false;
			OverflowWrap overflowWrap = OverflowWrap::Normal;
		};

		struct Extent {
			cedar::Vec2 size{0.0F, 0.0F};
			int			lines = 0;
		};

		explicit Text(const Args& args);

		[[nodiscard]] const std::string& getText() const { return text; }
		void							 setText(std::string value);
		void							 setStyle(const Style& value) override;
		[[nodiscard]] bool				 wraps() const { return wrap; }
		// The text's own extent laid out in its box as it is now, and its line count.
		[[nodiscard]] Extent measureExtent() const;

		[[nodiscard]] const char* typeName() const override { return "Text"; }
		[[nodiscard]] float		  inkExtent() const override;
		// sitka::styles::text::body.
		[[nodiscard]] StyleId themeStyle() const override;
		void				  describe(nlohmann::json& node) const override;

	  protected:
		void									 render() override;
		[[nodiscard]] PointerEvents				 defaultPointerEvents() const override { return PointerEvents::Auto; }
		[[nodiscard]] std::optional<cedar::Vec2> intrinsicSize(std::optional<float> width, float availableWidth) const override;
		[[nodiscard]] float						 minContentWidth() const override;

	  private:
		[[nodiscard]] std::string shown() const; // with textTransform applied
		// Shown text in lines, as measured and as drawn; without a width it breaks only at newlines.
		[[nodiscard]] const cedar::FontRenderer::WrappedTextResult&
							 linesOf(const cedar::FontRenderer& fonts, const std::string& content, std::optional<float> wrapWidth) const;
		[[nodiscard]] Extent measureAt(std::optional<float> wrapWidth) const;
		void				 layOut();

		std::string									text;
		bool										wrap;
		OverflowWrap								overflowWrap;
		std::vector<cedar::FontRenderer::GlyphQuad> glyphs;
		cedar::Vec2									glyphSize{-1.0F, -1.0F}; // the box glyphs were laid out in
		float										glyphOpacity = -1.0F;	 // what they were coloured for; -1 for not laid out
	};

} // namespace sitka
