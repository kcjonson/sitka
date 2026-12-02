# AGENTS.md

Guidance for coding agents working in this repository.

## What this is

**Sitka** is a component library in C++20, drawn with cedar (`../cedar`). It
lays out, styles, focuses and draws a tree of components; it does not own a
window or a loop. See [README.md](README.md).

It was split out of salal (`../salal`), a game engine, which now fetches it
pinned to a tag. A change here reaches salal and its games through a tag bump.

## Layout

- `libs/input` is `sitka::input`: the plain-data input types, the accumulator
  behind the per-tick snapshot, and `ActionMap`. It links glm and nothing
  else: no cedar, no ui, no window library.
- `libs/ui` is `sitka::ui`. `sitka/` holds the sources and is the include
  prefix (`#include <sitka/Context.h>`), `tokens/` is the default theme,
  `tools/` are the build-time token and icon tools, `tests/` holds fixtures.
- Everything is in namespace `sitka`.

## Rules

- **`input` stays free of cedar and ui**, so a host's simulation can take the
  input types without linking anything drawable. `sitka_check_layering()` in
  the root `CMakeLists.txt` checks it.
- **ui reaches the renderer through its public headers only**:
  `cedar/primitives/Primitives.h` and `cedar/font/FontRenderer.h`. Nothing
  under `cedar/backend/gl/`, and no GL header through any public sitka header.
- **A drawing feature belongs in cedar.** If a component needs something
  `Primitives` can't draw, that is a change there first, then a pin bump here.
- **One node interface.** A node renders its own draws only and the framework
  walks children. Widgets are compositions of nodes, not new primitives.
  [docs/ui-design.md](docs/ui-design.md) is the design, decided rule by rule,
  and is normative. It was written in salal, so "a game" in it means any
  consumer.

## Conventions

Salal's, which are worldsim's, so code moves between the repos without
reformatting. `.clang-format` and `.clang-tidy` are copied from there, and CI
checks clang-format 21.

| Thing | Style |
|---|---|
| Classes, structs, enums | `PascalCase` |
| Functions and methods | `camelCase` |
| Variables and members | `camelCase`, no prefix |
| Constants | `k` prefix |
| Files | headers and implementation side by side, `#pragma once` |

Tabs, width 4, column limit 140, braces attached, designated initializers where
a call takes several parameters. Names are whole readable words: no one- or
two-letter variables, parameters or namespace aliases, loop indices and `x`,
`y`, `z` excepted.

When you replace something, delete what it replaced in the same commit. No
flags for the old path, no functions kept for reference, no TODO comments.

New scripts and tooling are Node (ESM, `.mjs`). No Python.

## Build and test

```
cmake --preset local -DCMAKE_BUILD_TYPE=Debug     # cedar from ../cedar
cmake --build --preset local
ctest --test-dir build -C Debug
```

`default` and `windows` fetch cedar at the tag the root `CMakeLists.txt`
pins instead.

`*.test.cpp` files become `sitka_<lib>_tests` through `sitka_add_tests`
(`cmake/SitkaTesting.cmake`). The ui tests run `Primitives` on cedar's null
backend, so they need no window.

A consumer gets two build steps: `sitka_tokens(<target> <dir>)`
(`cmake/SitkaTokens.cmake`) checks a folder of Design Tokens over sitka's own
in every mode and generates typed `<ns>::styles` and `<ns>::tokens`, so a
misspelt style doesn't compile, and `sitka_icons(<target> <dir>)`
(`cmake/SitkaIcons.cmake`) builds an MSDF icon atlas from a folder of SVG,
where msdfgen is found.

There is no app in this repo. Salal's sandbox (`../salal/apps/sandbox`) has the
ui scenes; build it with salal's `local` preset to see a change on screen.
