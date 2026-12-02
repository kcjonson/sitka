#include "sitka/components/FadeIn.h"

#include "sitka/Context.h"
#include "sitka/theme/Tokens.h"

namespace sitka {

	Tween<float> fadeIn(Component& component) {
		const Theme& theme = component.getContext()->getTheme();
		return component.tween<float>({
			.from = 0.0F,
			.to = 1.0F,
			.durationMs = theme.get(tokens::motion::duration::fast),
			.easing = Easing(theme.get(tokens::motion::easing::enter)),
			.onUpdate = [&component](const float& alpha) { component.setFade(alpha); },
		});
	}

} // namespace sitka
