#include "sitka/shapes/Rectangle.h"

#include "sitka/detail/Snapshot.h"

#include <cedar/primitives/Primitives.h>

namespace sitka {

	namespace {
		constexpr cedar::Color kBackground = cedar::Color::white();
		constexpr cedar::Color kBorder = cedar::Color::white();
	} // namespace

	float Rectangle::inkExtent() const {
		return detail::shadowReach(style.boxShadow);
	}

	void Rectangle::describe(nlohmann::json& node) const {
		const bool bordered = style.borderWidth.value_or(0.0F) > 0.0F;
		node["style"] = detail::styleJson(
			style.backgroundColor.value_or(kBackground),
			std::nullopt,
			bordered ? std::optional(style.borderColor.value_or(kBorder)) : std::nullopt
		);
	}

	void Rectangle::render() {
		const float						  alpha = opacity();
		const float						  borderWidth = style.borderWidth.value_or(0.0F);
		const float						  radius = style.borderRadius.value_or(0.0F);
		std::optional<cedar::BorderStyle> border;
		if (borderWidth > 0.0F || radius > 0.0F) {
			border = cedar::BorderStyle{
				.color = detail::withOpacity(style.borderColor.value_or(kBorder), borderWidth > 0.0F ? alpha : 0.0F),
				.width = borderWidth,
				.cornerRadius = radius,
				.position = cedar::BorderPosition::Inside,
				.sides = style.borderSides.value_or(cedar::BorderSides{}),
				.dash = style.borderStyle ? style.borderStyle->dash(borderWidth) : std::nullopt,
			};
		}
		std::optional<cedar::BoxShadow> shadow = style.boxShadow;
		if (shadow) {
			shadow->color = detail::withOpacity(shadow->color, alpha);
		}
		const cedar::Color fill = detail::withOpacity(style.backgroundColor.value_or(kBackground), alpha);
		// Nothing would show, so no quad: a clear cover over the screen costs nothing.
		if (fill.a <= 0.0F && (!border || border->color.a <= 0.0F) && (!shadow || shadow->color.a <= 0.0F)) {
			return;
		}
		cedar::Primitives::drawRect({
			.bounds = {0.0F, 0.0F, size.x, size.y},
			.style = {.fill = fill, .border = border, .boxShadow = shadow},
			.id = getId().empty() ? nullptr : getId().c_str(),
			.key = drawKey(),
		});
	}

} // namespace sitka
