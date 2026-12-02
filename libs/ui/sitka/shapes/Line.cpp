#include "sitka/shapes/Line.h"

#include "sitka/detail/Snapshot.h"

#include <cedar/primitives/Primitives.h>

#include <array>

namespace sitka {

	namespace {
		constexpr cedar::Color kStroke = cedar::Color::white();
	} // namespace

	Line::Line(const Args& args)
		: initialStart(args.start),
		  initialEnd(args.end),
		  lineWidth(args.lineWidth),
		  roundCaps(args.roundCaps) {}

	// The common attributes are in by now, so the box the endpoints make replaces the Args' position
	// and size.
	void Line::onMount() {
		setEndpoints(initialStart, initialEnd);
	}

	void Line::setEndpoints(cedar::Vec2 start, cedar::Vec2 end) {
		const float		  half = lineWidth * 0.5F;
		const cedar::Vec2 low = glm::min(start, end) - half;
		const cedar::Vec2 high = glm::max(start, end) + half;
		localStart = start - low;
		localEnd = end - low;
		setPosition(low);
		Component::setSize(Size(high - low));
	}

	void Line::describe(nlohmann::json& node) const {
		node["style"] = detail::styleJson(std::nullopt, std::nullopt, style.color.value_or(kStroke));
	}

	void Line::render() {
		const std::array<cedar::Vec2, 2> points{localStart, localEnd};
		cedar::Primitives::drawPolyline({
			.points = points,
			.width = lineWidth,
			.color = detail::withOpacity(style.color.value_or(kStroke), opacity()),
			.cap = roundCaps ? cedar::Primitives::LineCap::Round : cedar::Primitives::LineCap::Butt,
			.dash = style.borderStyle ? style.borderStyle->dash(lineWidth) : std::nullopt,
			.id = getId().empty() ? nullptr : getId().c_str(),
			.key = drawKey(),
		});
	}

} // namespace sitka
