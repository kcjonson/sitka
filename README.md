# Sitka

A component library in C++20, drawn with
[cedar](https://github.com/kcjonson/cedar): one node type for every element,
CSS-named layout (flex and grid), focus and keyboard and gamepad navigation, a
theme loaded from Design Tokens, icons, animation, overlays, and the display,
control and overlay components built from them. It does not own a window or a
loop. The host feeds it input events and calls `update`, `layout` and `render`.

Named after *Picea sitchensis*, Sitka spruce.

It was split out of [salal](https://github.com/kcjonson/salal), a game engine,
so that projects that aren't games can build interfaces with it. Salal is its
first consumer.

## Shape

```
libs/
  input/   sitka::input   Key, MouseButton, the gamepad enums, the event structs, the per-tick
                          snapshot and its accumulator, ActionMap. Plain data: no renderer, no window library
  ui/      sitka::ui      Context, Component, layout, focus, theme and tokens, icons, animation,
                          overlays, components. Depends on cedar::renderer and sitka::input
```

Headers are under `sitka/` (`#include <sitka/Context.h>`,
`#include <sitka/input/InputTypes.h>`) and everything is in namespace `sitka`.

## Using it

```cmake
include(FetchContent)
FetchContent_Declare(sitka GIT_REPOSITORY https://github.com/kcjonson/sitka.git GIT_TAG <tag>)
FetchContent_MakeAvailable(sitka)   # fetches cedar at the tag sitka pins, unless you declared cedar first

target_link_libraries(my_tool PRIVATE sitka::ui)
cedar_base_shader(my_tool)
sitka_tokens(my_tool tokens NAMESPACE my_theme HEADER my_theme/Tokens.h)   # optional: your theme over sitka's
sitka_icons(my_tool icons NAMESPACE my_icons HEADER my_icons/Icons.h)      # optional: needs msdfgen
```

```cpp
sitka::Context context({800.0F, 600.0F});
// build a tree under context.root()

// per event from the host's window
context.dispatch(event);   // a sitka::InputEvent

// per frame, between cedar::Primitives::beginFrame() and endFrame()
context.update(deltaSeconds);
context.layout();
context.render();
```

The consumer's vcpkg manifest lists what cedar links, plus `msdfgen` (without
its default features, as a host dependency) if it builds icons.

## Docs

- [docs/ui-design.md](docs/ui-design.md): the design, decided rule by rule
- [docs/ui-plan.md](docs/ui-plan.md): the sequence it was built in

Both were written in salal and still read from there in places: a "game" is
any consumer, and links into salal's architecture and decision records point at
that repo.

## Build

CMake 3.25+ with vcpkg (`VCPKG_ROOT` set), Ninja, ccache.

```
cmake --preset default -DCMAKE_BUILD_TYPE=Debug     # or: cmake --preset windows
cmake --build --preset default
ctest --test-dir build -C Debug
```

With a cedar checkout beside this one, `cmake --preset local` and
`cmake --build --preset local` build against `../cedar` instead of the pinned
tag.

## What's known to be unfinished

- A theme's tokens still name their extension `salal` in `$extensions`
  (`textTransform`, `borderSides`). That is a file format existing token files
  are written in, so it wasn't renamed with the code.
- The input types carry gamepads, player slots and an `ActionMap`, which a
  desktop tool won't use.

## License

Copyright (c) 2025-2026 Kevin Jonson. All rights reserved.

Licensed under the [PolyForm Noncommercial License 1.0.0](LICENSE). You may use, modify, and distribute this software for non-commercial purposes only. Attribution is required.

For commercial licensing inquiries, please contact the maintainer.
