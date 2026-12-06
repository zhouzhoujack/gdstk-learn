# Shared toolchain: adds GTest_ROOT / CMAKE_PREFIX_PATH so find_package(GTest)
# resolves the bundled GoogleTest.
include("/home/hz/toolchain/cmake/toolchain.cmake")

find_package(GTest REQUIRED)

include(GoogleTest)

set(ALL_CPP_TESTS
    cell_test
    curve_test
    file_io_test
    flexpath_test
    functions_test
    library_test
    oas_layernames_test
    polygon_test
    property_test
    reference_test
    robustpath_test)

foreach(TEST ${ALL_CPP_TESTS})
    add_executable(${TEST} "${TEST}.cpp")
    # GoogleTest 1.17 requires C++17 (the library itself stays at C++11).
    target_compile_features(${TEST} PRIVATE cxx_std_17)
    target_link_libraries(${TEST} PRIVATE gdstk GTest::gtest_main)
    # Proof data (proof_lib.gds, min_length_path.oas) stays in tests/.
    target_compile_definitions(${TEST} PRIVATE
        GDSTK_TESTS_DIR="${PROJECT_SOURCE_DIR}/tests")
    # One CTest entry per GoogleTest case, named cpp/<Suite>.<case>.
    gtest_discover_tests(${TEST} TEST_PREFIX "cpp/" DISCOVERY_TIMEOUT 30)
endforeach()
