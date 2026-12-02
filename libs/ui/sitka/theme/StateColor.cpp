#include "sitka/theme/StateColor.h"

#include "sitka/Context.h"
#include "sitka/theme/Tokens.h"

namespace sitka {

	void StateColor::attach(Component& component, cedar::Color color, const InteractionState& interaction) {
		owner = &component;
		base = color;
		state = interaction;
		const cedar::Color start = target();
		tween = component.tween<cedar::Color>({.from = start, .to = start});
	}

	void StateColor::setBase(cedar::Color color) {
		base = color;
		setState(state);
	}

	void StateColor::setState(const InteractionState& interaction) {
		state = interaction;
		if (owner == nullptr || owner->getContext() == nullptr) {
			return;
		}
		const Theme& theme = owner->getContext()->getTheme();
		tween.retarget(target(), theme.get(tokens::motion::duration::fast), Easing(theme.get(tokens::motion::easing::standard)));
	}

	cedar::Color StateColor::value() const {
		return owner != nullptr ? tween.value() : base;
	}

	cedar::Color StateColor::target() const {
		const Context* context = owner != nullptr ? owner->getContext() : nullptr;
		return context != nullptr ? applyStateLayers(context->getTheme(), base, state) : base;
	}

} // namespace sitka
