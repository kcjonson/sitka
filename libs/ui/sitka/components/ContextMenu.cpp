#include "sitka/components/ContextMenu.h"

namespace sitka {

	Ref<ContextMenu> ContextMenu::open(Component& opener, cedar::Vec2 at, const Args& args, int player) {
		Ref<ContextMenu> menu = opener.openOverlay<ContextMenu>(
			args,
			{.kind = OverlayKind::Menu,
			 .player = player,
			 .placement = Anchored{.side = Side::Below, .align = Align::Start, .gap = 0.0F, .point = at}}
		);
		if (ContextMenu* shown = menu.get()) {
			shown->opened(player);
		}
		return menu;
	}

} // namespace sitka
