#pragma once

// The tree snapshot's value shapes, for the serializer and the types' describe(). Internal to ui.

#include <cedar/graphics/Color.h>
#include <cedar/graphics/PrimitiveStyles.h>
#include <cedar/graphics/Rect.h>

#include <nlohmann/json.hpp>

#include <algorithm>
#include <cmath>
#include <optional>

namespace sitka::detail {

	inline nlohmann::json rectJson(const cedar::Rect& rect) {
		return {{"x", rect.x}, {"y", rect.y}, {"w", rect.width}, {"h", rect.height}};
	}

	inline nlohmann::json colorJson(const std::optional<cedar::Color>& color) {
		if (!color) {
			return nullptr;
		}
		return nlohmann::json::array({color->r, color->g, color->b, color->a});
	}

	// The snapshot's `style`: the fill, text and border colours a type resolves to.
	inline nlohmann::json
	styleJson(const std::optional<cedar::Color>& fill, const std::optional<cedar::Color>& text, const std::optional<cedar::Color>& border) {
		return {{"fill", colorJson(fill)}, {"text", colorJson(text)}, {"border", colorJson(border)}};
	}

	inline cedar::Color withOpacity(cedar::Color color, float opacity) {
		color.a *= opacity;
		return color;
	}

	// How far a shadow draws past what casts it, its inkExtent: its blur and spread, moved by its offset.
	inline float shadowReach(const std::optional<cedar::BoxShadow>& shadow) {
		if (!shadow) {
			return 0.0F;
		}
		return std::max(0.0F, shadow->blur + shadow->spread + std::max(std::abs(shadow->offset.x), std::abs(shadow->offset.y)));
	}

} // namespace sitka::detail
