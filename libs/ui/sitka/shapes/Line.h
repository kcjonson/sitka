#pragma once

// A straight stroke (R12.3) from `start` to `end`, given in the parent's space, in style.color (white
// unset), dashed or dotted by style.borderStyle. Its box is the endpoints' bounds grown by half the width on each side, so `position` and
// `size` in its Args are ignored; a new position moves both endpoints, and layout can't resize it.

#include "sitka/Component.h"

namespace sitka {

	class Line : public Component {
	  public:
		struct Args {
			UI_COMMON_ARGS
			cedar::Vec2 start{0.0F, 0.0F};
			cedar::Vec2 end{0.0F, 0.0F};
			float		lineWidth = 1.0F;
			bool		roundCaps = false;
		};

		explicit Line(const Args& args);

		void setSize(const Size& /*value*/) override {}
		// Both endpoints, in the parent's space.
		void					  setEndpoints(cedar::Vec2 start, cedar::Vec2 end);
		[[nodiscard]] const char* typeName() const override { return "Line"; }
		void					  describe(nlohmann::json& node) const override;

	  protected:
		void						onMount() override;
		void						render() override;
		[[nodiscard]] PointerEvents defaultPointerEvents() const override { return PointerEvents::Auto; }

	  private:
		cedar::Vec2 initialStart;
		cedar::Vec2 initialEnd;
		cedar::Vec2 localStart{0.0F, 0.0F}; // in its own box
		cedar::Vec2 localEnd{0.0F, 0.0F};
		float		lineWidth;
		bool		roundCaps;
	};

} // namespace sitka
