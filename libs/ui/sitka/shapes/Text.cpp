#include "sitka/shapes/Text.h"

#include "sitka/detail/Snapshot.h"
#include "sitka/theme/Tokens.h"

#include <cedar/primitives/Primitives.h>
#include <cedar/utils/Utf8.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <string_view>
#include <utility>

namespace sitka {

	namespace {
		constexpr cedar::Color kColor = cedar::Color::white();
		constexpr float		   kFontSize = 16.0F;
		constexpr float		   kBaseFontSize = 16.0F; // FontRenderer's scale 1
		// FontRenderer takes a wrap width of 0 as one line, newlines and all, so text that breaks only
		// at newlines wraps at a width it never reaches.
		constexpr float kNoWrap = std::numeric_limits<float>::max();
		// How far past the wrap width a line still fits. A text that hugs its lines gets its width back
		// from the layout with a rounding taken off it, and has to break into the same lines there.
		constexpr float kLineSlack = 0.01F;

		float alignOffset(float room, cedar::HorizontalAlign align) {
			switch (align) {
				case cedar::HorizontalAlign::Center:
					return room * 0.5F;
				case cedar::HorizontalAlign::Right:
					return room;
				case cedar::HorizontalAlign::Left:
					break;
			}
			return 0.0F;
		}

		float alignOffset(float room, cedar::VerticalAlign align) {
			switch (align) {
				case cedar::VerticalAlign::Middle:
					return room * 0.5F;
				case cedar::VerticalAlign::Bottom:
					return room;
				case cedar::VerticalAlign::Top:
					break;
			}
			return 0.0F;
		}

		// Calls `visit` with each word's offset and the word: the runs between spaces and newlines, which
		// is where FontRenderer breaks.
		template <typename Visit>
		void forEachWord(std::string_view content, Visit&& visit) {
			std::size_t start = 0;
			while ((start = content.find_first_not_of(" \n", start)) != std::string_view::npos) {
				const std::size_t end = std::min(content.find_first_of(" \n", start), content.size());
				visit(start, content.substr(start, end - start));
				start = end;
			}
		}

		// The content with a newline wherever a word wider than `width` breaks. Such a word starts a line,
		// as CSS breaks at a space before it breaks a word, and each line takes as many of its characters
		// as fit, at least one.
		template <typename Measure>
		std::string withLongWordsBroken(std::string_view content, float width, Measure&& widthOf) {
			std::string broken;
			std::size_t copied = 0;
			forEachWord(content, [&](std::size_t start, std::string_view word) {
				if (widthOf(word) <= width) {
					return;
				}
				broken.append(content, copied, start - copied);
				broken.erase(broken.find_last_not_of(' ') + 1); // the line breaks in the spaces before the word
				if (!broken.empty() && broken.back() != '\n') {
					broken += '\n';
				}
				std::size_t lineStart = 0;
				for (std::size_t at = cedar::UTF8::nextCharacterBoundary(word, 0); at < word.size();) {
					const std::size_t next = cedar::UTF8::nextCharacterBoundary(word, at);
					if (widthOf(word.substr(lineStart, next - lineStart)) > width) {
						broken.append(word, lineStart, at - lineStart);
						broken += '\n';
						lineStart = at;
					}
					at = next;
				}
				broken.append(word, lineStart);
				copied = start + word.size();
			});
			broken.append(content, copied);
			return broken;
		}
	} // namespace

	Text::Text(const Args& args)
		: text(args.text),
		  wrap(args.wrap),
		  overflowWrap(args.overflowWrap) {}

	void Text::setText(std::string value) {
		if (value != text) {
			text = std::move(value);
			glyphOpacity = -1.0F;
			contentChanged();
		}
	}

	StyleId Text::themeStyle() const {
		return styles::text::body.theme;
	}

	void Text::setStyle(const Style& value) {
		Component::setStyle(value);
		glyphOpacity = -1.0F;
		contentChanged();
	}

	std::string Text::shown() const {
		if (style.textTransform.value_or(cedar::TextTransform::None) != cedar::TextTransform::Uppercase) {
			return text;
		}
		return cedar::UTF8::uppercase(text);
	}

	const cedar::FontRenderer::WrappedTextResult&
	Text::linesOf(const cedar::FontRenderer& fonts, const std::string& content, std::optional<float> wrapWidth) const {
		const float				scale = style.fontSize.value_or(kFontSize) / kBaseFontSize;
		const cedar::FontFamily family = style.fontFamily.value_or(cedar::FontFamily::Default);
		// At a width of 0 FontRenderer keeps to one line, so there is nothing to break a word for.
		if (!wrapWidth || *wrapWidth <= 0.0F) {
			return fonts.wrapText(content, scale, wrapWidth.value_or(kNoWrap), family);
		}
		const float width = *wrapWidth + kLineSlack;
		if (overflowWrap == OverflowWrap::Normal) {
			return fonts.wrapText(content, scale, width, family);
		}
		const auto widthOf = [&](std::string_view run) {
			return fonts.MeasureText(std::string(run), scale, family).x;
		};
		return fonts.wrapText(withLongWordsBroken(content, width, widthOf), scale, width, family);
	}

	// Wrapping and explicit newlines take FontRenderer's wrapped path, which has no letter spacing.
	Text::Extent Text::measureAt(std::optional<float> wrapWidth) const {
		const cedar::FontRenderer* fonts = cedar::Primitives::getFontRenderer();
		if (fonts == nullptr || text.empty()) {
			return {};
		}
		const float				scale = style.fontSize.value_or(kFontSize) / kBaseFontSize;
		const cedar::FontFamily family = style.fontFamily.value_or(cedar::FontFamily::Default);
		const std::string		content = shown();
		if (wrapWidth || content.find('\n') != std::string::npos) {
			const auto& wrapped = linesOf(*fonts, content, wrapWidth);
			return {.size = {wrapped.totalWidth, wrapped.totalHeight}, .lines = static_cast<int>(wrapped.lines.size())};
		}
		const glm::vec2 extent = fonts->MeasureText(content, scale, family, style.letterSpacing.value_or(0.0F));
		return {.size = {extent.x, extent.y}, .lines = 1};
	}

	std::optional<cedar::Vec2> Text::intrinsicSize(std::optional<float> width, float availableWidth) const {
		if (!wrap) {
			return measureAt(std::nullopt).size;
		}
		std::optional<float> wrapWidth = width;
		if (!wrapWidth && std::isfinite(availableWidth)) {
			wrapWidth = availableWidth;
		}
		const Extent extent = measureAt(wrapWidth);
		return cedar::Vec2{width.value_or(extent.size.x), extent.size.y};
	}

	// Its longest word when it wraps (R10.4), or its widest character when it breaks anywhere; all of it
	// when it doesn't wrap.
	float Text::minContentWidth() const {
		if (!wrap) {
			return measureAt(std::nullopt).size.x;
		}
		const cedar::FontRenderer* fonts = cedar::Primitives::getFontRenderer();
		if (fonts == nullptr) {
			return 0.0F;
		}
		const float				scale = style.fontSize.value_or(kFontSize) / kBaseFontSize;
		const cedar::FontFamily family = style.fontFamily.value_or(cedar::FontFamily::Default);
		const std::string		content = shown();
		float					longest = 0.0F;
		const auto				take = [&](std::string_view run) {
			 longest = std::max(longest, fonts->MeasureText(std::string(run), scale, family).x);
		};
		forEachWord(content, [&](std::size_t /*start*/, std::string_view word) {
			if (overflowWrap != OverflowWrap::Anywhere) {
				take(word);
				return;
			}
			for (std::size_t at = 0; at < word.size();) {
				const std::size_t next = cedar::UTF8::nextCharacterBoundary(word, at);
				take(word.substr(at, next - at));
				at = next;
			}
		});
		return longest;
	}

	Text::Extent Text::measureExtent() const {
		return measureAt(wrap ? std::optional(size.x) : std::nullopt);
	}

	void Text::layOut() {
		glyphs.clear();
		glyphOpacity = opacity();
		glyphSize = size;
		const cedar::FontRenderer* fonts = cedar::Primitives::getFontRenderer();
		if (fonts == nullptr || text.empty()) {
			return;
		}
		const cedar::HorizontalAlign textAlign = style.textAlign.value_or(cedar::HorizontalAlign::Left);
		const cedar::Color			 color = detail::withOpacity(style.color.value_or(kColor), glyphOpacity);
		const glm::vec4				 rgba(color.r, color.g, color.b, color.a);
		const Extent				 extent = measureExtent();
		const float					 top = alignOffset(size.y - extent.size.y, style.verticalAlign.value_or(cedar::VerticalAlign::Top));
		const std::string			 content = shown();
		if (wrap || content.find('\n') != std::string::npos) {
			const auto& wrapped = linesOf(*fonts, content, wrap ? std::optional(size.x) : std::nullopt);
			fonts->generateWrappedGlyphQuads(wrapped, {0.0F, top}, rgba, textAlign, size.x, glyphs);
		} else {
			const float				scale = style.fontSize.value_or(kFontSize) / kBaseFontSize;
			const cedar::FontFamily family = style.fontFamily.value_or(cedar::FontFamily::Default);
			const float				left = alignOffset(size.x - extent.size.x, textAlign);
			fonts->generateGlyphQuads(content, {left, top}, scale, rgba, glyphs, family, style.letterSpacing.value_or(0.0F));
		}
	}

	void Text::render() {
		if (glyphOpacity != opacity() || glyphSize != size) {
			layOut();
		}
		if (glyphs.empty()) {
			return;
		}
		if (style.textShadow) {
			cedar::BoxShadow shadow = *style.textShadow;
			shadow.color = detail::withOpacity(shadow.color, glyphOpacity);
			cedar::Primitives::drawGlyphShadow(glyphs.data(), glyphs.size(), shadow, drawKey());
		}
		cedar::Primitives::drawGlyphs(glyphs.data(), glyphs.size(), drawKey());
	}

	float Text::inkExtent() const {
		return detail::shadowReach(style.textShadow);
	}

	void Text::describe(nlohmann::json& node) const {
		const Extent extent = measureExtent();
		const bool	 overflows = extent.size.x > size.x + 0.5F || extent.size.y > size.y + 0.5F;
		node["text"] = {
			{"content", text},
			{"measured", {{"w", extent.size.x}, {"h", extent.size.y}, {"lines", extent.lines}}},
			{"overflow", overflows ? "overflowing" : "none"},
			{"fontFamily", style.fontFamily ? nlohmann::json(static_cast<int>(*style.fontFamily)) : nlohmann::json(nullptr)},
			{"fontWeight", style.fontWeight ? nlohmann::json(*style.fontWeight) : nlohmann::json(nullptr)},
		};
		node["style"] = detail::styleJson(std::nullopt, style.color.value_or(kColor), std::nullopt);
	}

} // namespace sitka
