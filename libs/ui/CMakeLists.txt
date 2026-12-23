find_package(nlohmann_json CONFIG REQUIRED)
find_package(Stb REQUIRED)

# The Design Tokens loader and resolver (sitka/theme/dtcg/), on nlohmann-json alone: the theme loads
# with it at run time, and sitka_tokens() (cmake/SitkaTokens.cmake) runs it at build time through
# sitka_tokens_tool, so a consumer's build needs no Node. Built whenever ui is.
add_library(sitka_ui_dtcg STATIC
    sitka/theme/dtcg/Values.cpp
    sitka/theme/dtcg/Document.cpp
    sitka/theme/dtcg/Resolver.cpp
    sitka/theme/dtcg/Codegen.cpp
)
target_compile_features(sitka_ui_dtcg PUBLIC cxx_std_20)
target_include_directories(sitka_ui_dtcg PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>)
target_link_libraries(sitka_ui_dtcg PUBLIC nlohmann_json::nlohmann_json)
add_executable(sitka_tokens_tool tools/TokensMain.cpp)
target_link_libraries(sitka_tokens_tool PRIVATE sitka_ui_dtcg)
set_target_properties(sitka_ui_dtcg sitka_tokens_tool PROPERTIES FOLDER sitka)

# The icon build step (sitka/iconbuild/) on msdfgen, nanosvg and stb_image_write, which sitka_icons()
# (cmake/SitkaIcons.cmake) runs through sitka_icons_tool. Built where msdfgen is found, a host
# dependency a game that builds no icons needn't have.
find_package(msdfgen CONFIG QUIET)
if(msdfgen_FOUND)
    find_package(NanoSVG CONFIG REQUIRED)
    add_library(sitka_ui_iconbuild STATIC
        sitka/iconbuild/SvgCheck.cpp
        sitka/iconbuild/IconAtlasBuilder.cpp
    )
    target_compile_features(sitka_ui_iconbuild PUBLIC cxx_std_20)
    target_include_directories(sitka_ui_iconbuild
        PUBLIC
            $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
        PRIVATE
            ${Stb_INCLUDE_DIR}
    )
    target_link_libraries(sitka_ui_iconbuild
        PUBLIC cedar_svg_build # the SVG markup scanner and its Problem, which SvgCheck.h names
        PRIVATE msdfgen::msdfgen-core NanoSVG::nanosvg nlohmann_json::nlohmann_json
    )
    add_executable(sitka_icons_tool tools/IconsMain.cpp)
    target_link_libraries(sitka_icons_tool PRIVATE sitka_ui_iconbuild)
    set_target_properties(sitka_ui_iconbuild sitka_icons_tool PROPERTIES FOLDER sitka)
endif()

add_library(sitka_ui STATIC
    sitka/Animator.cpp
    sitka/components/Badge.cpp
    sitka/components/Button.cpp
    sitka/components/Checkbox.cpp
    sitka/components/ContextMenu.cpp
    sitka/components/Control.cpp
    sitka/components/Dialog.cpp
    sitka/components/DropdownButton.cpp
    sitka/components/FadeIn.cpp
    sitka/components/ListRow.cpp
    sitka/components/Divider.cpp
    sitka/components/KeyCap.cpp
    sitka/components/Menu.cpp
    sitka/components/Panel.cpp
    sitka/components/RadioGroup.cpp
    sitka/components/SegmentedControl.cpp
    sitka/components/Select.cpp
    sitka/components/Slider.cpp
    sitka/components/ProgressBar.cpp
    sitka/components/Stat.cpp
    sitka/components/TabBar.cpp
    sitka/components/TextEditor.cpp
    sitka/components/TextInput.cpp
    sitka/components/Toast.cpp
    sitka/components/Toggle.cpp
    sitka/components/Tooltip.cpp
    sitka/components/TreeView.cpp
    sitka/Component.cpp
    sitka/Context.cpp
    sitka/Overlay.cpp
    sitka/Focus.cpp
    sitka/Registry.cpp
    sitka/Style.cpp
    sitka/Transform.cpp
    sitka/debug/LayoutLint.cpp
    sitka/debug/TreeSnapshot.cpp
    sitka/detail/Dispatcher.cpp
    sitka/detail/DragService.cpp
    sitka/detail/FocusManager.cpp
    sitka/detail/Grid.cpp
    sitka/detail/LayoutEngine.cpp
    sitka/shapes/Circle.cpp
    sitka/shapes/Chevron.cpp
    sitka/shapes/Line.cpp
    sitka/shapes/Rectangle.cpp
    sitka/shapes/Icon.cpp
    sitka/shapes/Text.cpp
    sitka/theme/Theme.cpp
    sitka/theme/Variants.cpp
    sitka/theme/StateColor.cpp
    sitka/icons/IconAtlas.cpp
    sitka/icons/IconService.cpp
)
add_library(sitka::ui ALIAS sitka_ui)

# Headers are included as <sitka/...>, so they can't collide with a consumer's own layout/ or
# components/ folders.
target_compile_features(sitka_ui PUBLIC cxx_std_20)
cedar_strict_floating_point(sitka_ui)
target_include_directories(sitka_ui
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
        $<INSTALL_INTERFACE:include>
    PRIVATE
        ${Stb_INCLUDE_DIR} # IconAtlas decodes its PNG with the renderer's stb_image
)

# nlohmann-json is public for Component::describe, whose header names it through json_fwd.hpp.
target_link_libraries(sitka_ui
    PUBLIC
        cedar::renderer
        sitka::input
        nlohmann_json::nlohmann_json
    PRIVATE
        sitka_ui_dtcg
)

set_target_properties(sitka_ui PROPERTIES FOLDER sitka)

# ui's default theme, tokens/ui.tokens.json: sitka::styles, sitka::tokens and the table every theme
# loads first.
sitka_tokens(sitka_ui tokens NAMESPACE sitka HEADER sitka/theme/Tokens.h)

sitka_add_tests(ui)
if(TARGET sitka_ui_tests)
    # The draw-order tests run Primitives on the null backend with the base shader.
    cedar_base_shader(sitka_ui_tests)
    # The tests drive the loader directly, and load every tokens file under the source tree.
    target_link_libraries(sitka_ui_tests PRIVATE sitka_ui_dtcg)
    target_include_directories(sitka_ui_tests PRIVATE tests)
    target_compile_definitions(sitka_ui_tests PRIVATE "SITKA_SOURCE_DIR=\"${PROJECT_SOURCE_DIR}\"")
    # A game's tokens over ui's, with a light and a dark mode, as sitka_tokens() builds them for one.
    sitka_tokens(sitka_ui_tests tests/tokens NAMESPACE theme_test HEADER theme_test/Tokens.h)

    # A style name is checked by the compiler: the same file builds with sitka::styles::pane and fails
    # with a misspelling, and the test passes only on that failure, naming it.
    add_executable(sitka_ui_style_name tests/StyleName.cpp)
    target_link_libraries(sitka_ui_style_name PRIVATE sitka::ui)
    add_executable(sitka_ui_style_typo EXCLUDE_FROM_ALL tests/StyleName.cpp)
    target_link_libraries(sitka_ui_style_typo PRIVATE sitka::ui)
    target_compile_definitions(sitka_ui_style_typo PRIVATE SITKA_STYLE_TYPO)
    set_target_properties(sitka_ui_style_name sitka_ui_style_typo PROPERTIES FOLDER sitka/tests)
    add_test(NAME sitka_ui_style_name COMMAND sitka_ui_style_name)
    add_test(
        NAME sitka_ui_style_typo_fails_to_compile
        COMMAND "${CMAKE_COMMAND}" "-DBUILD_DIR=${PROJECT_BINARY_DIR}" "-DCONFIG=$<CONFIG>" -DTARGET=sitka_ui_style_typo -DEXPECT=pnae
                -P "${PROJECT_SOURCE_DIR}/cmake/SitkaExpectCompileError.cmake"
    )
endif()
if(TARGET sitka_ui_tests AND TARGET sitka_ui_iconbuild)
    # The icon tests drive the build step directly, over the SVGs in tests/icons/, and decode what
    # it encodes with stb_image.
    target_link_libraries(sitka_ui_tests PRIVATE sitka_ui_iconbuild nlohmann_json::nlohmann_json)
    target_include_directories(sitka_ui_tests PRIVATE ${Stb_INCLUDE_DIR})
    target_compile_definitions(sitka_ui_tests PRIVATE "SITKA_UI_TEST_ICONS=\"${CMAKE_CURRENT_SOURCE_DIR}/tests/icons\"")
    # The step itself, as a game gets it, over the same folder.
    sitka_icons(sitka_ui_tests tests/icons NAMESPACE icon_test HEADER icon_test/Icons.h)
endif()
