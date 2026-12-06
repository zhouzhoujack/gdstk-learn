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
    target_compile_features(${TEST} PRIVATE cxx_std_11)
    target_link_libraries(${TEST} PRIVATE gdstk)
    # Proof data (proof_lib.gds, min_length_path.oas) stays in tests/.
    target_compile_definitions(${TEST} PRIVATE
        GDSTK_TESTS_DIR="${PROJECT_SOURCE_DIR}/tests")
    add_test(NAME ${TEST} COMMAND ${TEST})
endforeach()
