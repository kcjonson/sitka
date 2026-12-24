#pragma once

// A checkbox (R12.9): a box, its accent fill and tick when checked, and a label beside it, the whole
// row pressable. A press toggles it and calls onChange with the new state. As in HTML, it can also be
// indeterminate, for a box over others that differ: it draws a dash in place of the tick, whatever
// `checked` is, until a press clears that and toggles `checked`. The box is sitka::styles::check.

#include "sitka/components/Control.h"
#include "sitka/shapes/Line.h"
#include "sitka/shapes/Text.h"

#include <functional>
#include <string>

namespace sitka {

	class Checkbox : public Control {
	  public:
		struct Args {
			UI_COMMON_ARGS
			std::string				  label;
			bool					  checked = false;
			bool					  indeterminate = false;
			std::function<void(bool)> onChange;
		};

		explicit Checkbox(const Args& args);

		[[nodiscard]] bool isChecked() const { return checked; }
		// Sets it without calling onChange.
		void			   setChecked(bool value);
		[[nodiscard]] bool isIndeterminate() const { return indeterminate; }
		// Leaves `checked` as it is, as setChecked leaves this.
		void setIndeterminate(bool value);
		void setStyle(const Style& declared) override;

		[[nodiscard]] const char* typeName() const override { return "Checkbox"; }
		[[nodiscard]] StyleId	  themeStyle() const override;
		void					  describe(nlohmann::json& node) const override;

	  protected:
		void onMount() override;
		void activate() override;

	  private:
		void show();

		std::string				  label;
		bool					  checked;
		bool					  indeterminate;
		std::function<void(bool)> onChange;
		Ref<Rectangle>			  box;
		Ref<Line>				  tickShort;
		Ref<Line>				  tickLong;
		Ref<Line>				  dash;
	};

} // namespace sitka
