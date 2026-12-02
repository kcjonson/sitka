#pragma once

// The theme's shared vocabulary (docs/ui-design.md, "Theme"): tones, sizes, state layers and the
// focus ring, read from ui's tokens, so a game restyles all of them through its tokens file.

#include "sitka/theme/Theme.h"

namespace sitka {

	enum class Tone : std::uint8_t { Default, Accent, Info, Positive, Warning, Danger, Auto };
	enum class ControlSize : std::uint8_t { Sm, Md, Lg };

	struct ToneColors {
		cedar::Color color;	  // the tone itself, for text and indicators
		cedar::Color subtle;  // a fill wash
		cedar::Color onColor; // text on a solid fill of the tone
	};

	// Auto picks by `value`, from 0 to 1: under tone.auto.dangerBelow danger, under
	// tone.auto.warningBelow warning, else positive. Any other tone is itself.
	Tone	   resolveTone(const Theme& theme, Tone tone, float value = 1.0F);
	ToneColors toneColors(const Theme& theme, Tone tone, float value = 1.0F);

	struct SizeMetrics {
		float fontSize = 0.0F;
		float controlHeight = 0.0F;
	};

	SizeMetrics sizeMetrics(const Theme& theme, ControlSize size);

	struct InteractionState {
		bool hovered = false;
		bool pressed = false;	   // a press held on it, or for a moment after a key or pad activated it
		bool active = false;	   // open or selected
		bool focused = false;	   // some player's focus is on it
		bool focusVisible = false; // and shows a ring (CSS :focus-visible)
		bool dragging = false;	   // its drag is under way (ui/Drag.h)
		bool dropActive = false;   // a drag it accepts is over it

		bool operator==(const InteractionState&) const = default;
	};

	// `base` under its state layers in R11.12's order: the hover, pressed and active washes
	// composited over it. The focus ring comes last, drawn apart, and a disabled control fades whole
	// (Control::stateOpacity) rather than in its fill, so neither focus field changes the colour.
	cedar::Color applyStateLayers(const Theme& theme, cedar::Color base, const InteractionState& state);

	struct FocusRing {
		cedar::Color color;
		float		 width = 0.0F;
		float		 offset = 0.0F; // outside the component's box
	};

	FocusRing focusRing(const Theme& theme);

} // namespace sitka
