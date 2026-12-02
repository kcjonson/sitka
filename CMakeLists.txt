# sitka: a component library in C++20, drawn with cedar. Two libraries:
#
#   ui       the component tree, layout, focus, theme and tokens, icons, animation, overlays
#    |
#   cedar    (the renderer, fetched below)        input    plain-data input types, ActionMap
#
# ui depends on cedar::renderer and on input. input depends on neither: it names no
# renderer and no window library. sitka_check_layering() at the bottom of this file
# checks the links and the public headers at configure time.

# 3.25 for CMAKE_MSVC_DEBUG_INFORMATION_FORMAT (CMP0141): the Windows preset
# selects /Z7 embedded debug info, which ccache requires to cache MSVC objects.
cmake_minimum_required(VERSION 3.25)

# Refuse Visual Studio's bundled vcpkg. A developer shell (vcvars64, VsDevCmd) sets
# VCPKG_ROOT to it, over your own checkout, and the preset's toolchain follows: no
# binary cache, every port built from source. vcpkg installs the manifest's ports
# inside project(), so the check sits before it. Top-level only: a project pulling
# sitka in through FetchContent runs its own.
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR AND CMAKE_TOOLCHAIN_FILE)
    block(SCOPE_FOR VARIABLES)
        string(REPLACE "\\" "/" toolchain "${CMAKE_TOOLCHAIN_FILE}")
        string(TOLOWER "${toolchain}" toolchain_lower)
        if(toolchain_lower MATCHES "^(.*/microsoft visual studio/.+/vc/vcpkg)(/|$)")
            string(LENGTH "${CMAKE_MATCH_1}" bundled_length)
            string(SUBSTRING "${toolchain}" 0 ${bundled_length} bundled)
            message(FATAL_ERROR
                "CMAKE_TOOLCHAIN_FILE is in Visual Studio's bundled vcpkg (${bundled}); a developer shell sets VCPKG_ROOT to it.\n"
                "Set VCPKG_ROOT to your own vcpkg checkout, then configure with --fresh or delete the build directory.")
        endif()
    endblock()
endif()

project(sitka VERSION 0.1.0 LANGUAGES CXX)

# On for the standalone build, off when a project pulls sitka in through FetchContent.
option(SITKA_BUILD_TESTS "Build sitka's tests and benchmarks" ${PROJECT_IS_TOP_LEVEL})
# Off for a consumer that wants the input types alone.
option(SITKA_BUILD_UI "Build sitka_ui" ON)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# MSVC enforces C++20 declaration order for designated initializers (C7560);
# the matching error on Clang catches the same portability break locally.
# Feature-detected because AppleClang and GCC don't all know the warning group.
# Directory-scoped: these reach sitka's own targets, not a consumer's.
if(MSVC)
    add_compile_options(/utf-8)
else()
    include(CheckCXXCompilerFlag)
    check_cxx_compiler_flag("-Werror=reorder-init-list" SITKA_HAS_WERROR_REORDER_INIT_LIST)
    if(SITKA_HAS_WERROR_REORDER_INIT_LIST)
        add_compile_options(-Werror=reorder-init-list)
    endif()
endif()

if(PROJECT_IS_TOP_LEVEL)
    set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
    set_property(GLOBAL PROPERTY USE_FOLDERS ON)
endif()

if(SITKA_BUILD_TESTS)
    include(CTest)
endif()

# cedar, the renderer ui draws with. A project that has already declared cedar (its own
# pin, or a local checkout) wins: the first FetchContent_Declare of a name is the one used.
# FETCHCONTENT_SOURCE_DIR_CEDAR points this at a checkout beside this one; the `local`
# preset sets it.
include(FetchContent)
FetchContent_Declare(cedar GIT_REPOSITORY https://github.com/kcjonson/cedar.git GIT_TAG v0.1.0)
FetchContent_MakeAvailable(cedar)

include(cmake/SitkaTesting.cmake)
include(cmake/SitkaTokens.cmake)
include(cmake/SitkaIcons.cmake)

add_subdirectory(libs/input)
if(SITKA_BUILD_UI)
    add_subdirectory(libs/ui)
endif()

# The layering, at configure time: input links nothing of cedar's or ui's, ui exports no
# GL or GLFW link, and no public sitka header reaches a GL, GLES, OpenGL, GLFW or glad
# header, through cedar's headers included.
function(sitka_check_layering)
    get_target_property(direct sitka_input LINK_LIBRARIES)
    get_target_property(iface sitka_input INTERFACE_LINK_LIBRARIES)
    foreach(dep IN LISTS direct iface)
        if(dep MATCHES "(^|[:<])(sitka(_|::)ui|cedar(_|::)[a-z_]+)>?$")
            message(FATAL_ERROR "sitka_input links ${dep}; it depends on neither ui nor cedar.")
        endif()
    endforeach()
    file(GLOB roots LIST_DIRECTORIES true "${PROJECT_SOURCE_DIR}/libs/*" "${cedar_SOURCE_DIR}/libs/*")
    cedar_check_public_headers(input "${PROJECT_SOURCE_DIR}/libs/input" "" docs/ui-design.md ${roots})
    if(TARGET sitka_ui)
        cedar_check_gl_private(sitka_ui docs/ui-design.md)
        cedar_check_public_headers(ui "${PROJECT_SOURCE_DIR}/libs/ui" "" docs/ui-design.md ${roots})
    endif()
endfunction()
sitka_check_layering()
