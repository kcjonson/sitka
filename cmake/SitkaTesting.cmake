# sitka_add_tests(<lib>): builds every *.test.cpp under the calling directory
# into sitka_<lib>_tests, linked against sitka::<lib> and gtest, and registers
# it with CTest. Every *.bench.cpp becomes sitka_<lib>_benchmarks against
# Google Benchmark, built but not registered. Nothing happens unless sitka is
# building its own tests, so a consumer never pays for gtest.
function(sitka_add_tests lib)
    if(NOT (SITKA_BUILD_TESTS AND BUILD_TESTING))
        return()
    endif()

    file(GLOB_RECURSE test_sources CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.test.cpp")
    if(test_sources)
        find_package(GTest CONFIG REQUIRED)
        add_executable(sitka_${lib}_tests ${test_sources})
        target_link_libraries(sitka_${lib}_tests
            PRIVATE
                sitka::${lib}
                GTest::gtest
                GTest::gtest_main
        )
        cedar_strict_floating_point(sitka_${lib}_tests)
        set_target_properties(sitka_${lib}_tests PROPERTIES FOLDER sitka/tests)
        add_test(NAME sitka_${lib}_tests COMMAND sitka_${lib}_tests)
    endif()

    file(GLOB_RECURSE bench_sources CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.bench.cpp")
    if(bench_sources)
        find_package(benchmark CONFIG REQUIRED)
        add_executable(sitka_${lib}_benchmarks ${bench_sources})
        target_link_libraries(sitka_${lib}_benchmarks
            PRIVATE
                sitka::${lib}
                benchmark::benchmark
                benchmark::benchmark_main
        )
        cedar_strict_floating_point(sitka_${lib}_benchmarks)
        set_target_properties(sitka_${lib}_benchmarks PROPERTIES FOLDER sitka/benchmarks)
    endif()
endfunction()
