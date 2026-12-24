#include "sitka/components/Checkbox.h"

#include "sitka/Context.h"
#include "sitka/detail/Snapshot.h"
#include "sitka/theme/Tokens.h"
#include "sitka/theme/Variants.h"

namespace sitka {

	namespace {
		constexpr float kBox = 16.0F;
		constexpr float kGap = 8.0F;
		constexpr float kTick = 2.0F;
	} // namespace

	Checkbox::Checkbox(const Args& args)
		: label(args.label),
		  checked(args.checked),
		  indeterminate(args.indeterminate),
		  onChange(args.onChange) {}

	void Checkbox::describe(nlohmann::json& node) const {
		Control::describe(node);
		node["state"]["selected"] = checked;
		node["state"]["indeterminate"] = indeterminate;
		node["value"] = checked;
	}

	StyleId Checkbox::themeStyle() const {
		return styles::listRow.theme; // the row itself has no fill; the box carries the look
	}

	void Checkbox::onMount() {
		Control::onMount();
		Layout row = getLayout();
		row.display = Display::Flex;
		row.flexDirection = FlexDirection::Row;
		row.alignItems = AlignItems::Center;
		row.gap = kGap;
		setLayout(row);
		box = addChild<Rectangle>({.size = {kBox, kBox}});
		tickShort = box.addChild<Line>(
			{.pointerEvents = PointerEvents::None, .start = {3.5F, 8.0F}, .end = {6.5F, 11.0F}, .lineWidth = kTick, .roundCaps = true}
		);
		tickLong = box.addChild<Line>(
			{.pointerEvents = PointerEvents::None, .start = {6.5F, 11.0F}, .end = {12.5F, 4.5F}, .lineWidth = kTick, .roundCaps = true}
		);
		dash = box.addChild<Line>(
			{.pointerEvents = PointerEvents::None, .start = {4.0F, 8.0F}, .end = {12.0F, 8.0F}, .lineWidth = kTick, .roundCaps = true}
		);
		if (!label.empty()) {
			addChild<Text>({.style = styles::text::body, .text = label});
		}
		show();
	}

	void Checkbox::setStyle(const Style& declared) {
		Control::setStyle(declared);
		show();
	}

	void Checkbox::setChecked(bool value) {
		checked = value;
		show();
	}

	void Checkbox::setIndeterminate(bool value) {
		indeterminate = value;
		show();
	}

	void Checkbox::activate() {
		indeterminate = false;
		setChecked(!checked);
		if (onChange) {
			onChange(checked);
		}
	}

	void Checkbox::show() {
		Rectangle* shown = box.get();
		if (shown == nullptr || getContext() == nullptr) {
			return;
		}
		const ToneColors accent = toneColors(getContext()->getTheme(), Tone::Accent);
		const bool		 filled = checked || indeterminate;
		shown->setStyle(filled ? styles::check.extend({.backgroundColor = accent.color, .borderColor = accent.color}) : styles::check);
		for (Line* tick : {tickShort.get(), tickLong.get()}) {
			if (tick != nullptr) {
				tick->setVisible(checked && !indeterminate);
				tick->setStyle({.color = accent.onColor});
			}
		}
		if (Line* mark = dash.get()) {
			mark->setVisible(indeterminate);
			mark->setStyle({.color = accent.onColor});
		}
	}

} // namespace sitka
