#pragma once

// A colour that follows a component's interaction state through the animator (R11.13): R11.12's
// state layers over a base, eased over motion.duration.fast with motion.easing.standard on each
// change, so hover in and out fades rather than snapping, and under reduced motion it snaps. A
// widget holds one for each part whose colour has states, and draws with value().

#include "sitka/Animator.h"
#include "sitka/theme/Variants.h"

namespace sitka {

	class Component;

	class StateColor {
	  public:
		// At `base` under `state` from the start, its tween owned by `owner`, which is mounted and holds
		// this as a member.
		void attach(Component& owner, cedar::Color base, const InteractionState& state = {});
		void setBase(cedar::Color base);
		void setState(const InteractionState& state);

		[[nodiscard]] cedar::Color value() const;

	  private:
		[[nodiscard]] cedar::Color target() const;

		Component*			owner = nullptr;
		cedar::Color		base;
		InteractionState	state;
		Tween<cedar::Color> tween;
	};

} // namespace sitka
