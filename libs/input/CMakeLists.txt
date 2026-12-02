find_package(glm CONFIG REQUIRED)

# The plain-data input types (Key, MouseButton, the gamepad enums, the event structs), the
# accumulator behind the per-tick InputSnapshot, and the ActionMap. No renderer, no window
# library, nothing drawable: a host's simulation can link this without linking ui.
add_library(sitka_input STATIC
    sitka/input/ActionMap.cpp
    sitka/input/InputAccumulator.cpp
)
add_library(sitka::input ALIAS sitka_input)

target_compile_features(sitka_input PUBLIC cxx_std_20)
cedar_strict_floating_point(sitka_input)

target_include_directories(sitka_input
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
        $<INSTALL_INTERFACE:include>
)

target_link_libraries(sitka_input PUBLIC glm::glm)
set_target_properties(sitka_input PROPERTIES FOLDER sitka)

sitka_add_tests(input)
