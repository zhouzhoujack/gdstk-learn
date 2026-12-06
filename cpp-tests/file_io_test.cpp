/*
This file is part of gdstk, distributed under the terms of the
Boost Software License - Version 1.0.  See the accompanying
LICENSE file or <http://www.boost.org/LICENSE_1_0.txt>
*/

// C++ port of tests/file_io_test.py.
//
// The parametrized combinations (path types, Unicode directory names, Windows
// specific behavior) are reduced to the representative cases that are
// meaningful for the C++ API.

#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include <string>

#include "test_helpers.hpp"

using namespace gdstk;
using namespace helpers;

namespace {

std::string unique_path(const char* name) {
    static uint64_t counter = 0;
    char buffer[320];
    snprintf(buffer, sizeof(buffer), "gdstk_cpp_io_%ld_%llu_%s", (long)time(NULL),
             (unsigned long long)counter++, name);
    return std::string(buffer);
}

Library make_layout() {
    Library library = {};
    library.init("layout", 2e-6, 1e-9);
    Cell* cell = new_cell(library, "TOP");
    add_polygon(cell, rectangle(Vec2{0, 0}, Vec2{2, 3}, tag(5, 0)));
    return library;
}

const char* const FILE_NAMES[] = {"layout", "t\u00e4st", "\u6d4b\u8bd5", "mask_\U0001f9ea"};

}  // namespace

TEST(FileIO, write_read_gds) {
    for (int i = 0; i < 4; i++) {
        Library library = make_layout();
        const std::string filename =
            unique_path(std::string(std::string(FILE_NAMES[i]) + ".gds").c_str());

        EXPECT_TRUE(library.write_gds(filename.c_str(), 0, NULL) == ErrorCode::NoError);
        EXPECT_TRUE(file_exists(filename));

        ErrorCode error_code = ErrorCode::NoError;
        Library read_back = read_gds(filename.c_str(), library.unit, 0, NULL, &error_code);
        EXPECT_TRUE(error_code == ErrorCode::NoError);
        EXPECT_NEAR(read_back.unit, library.unit, 1e-18);
        EXPECT_NEAR(read_back.precision, library.precision, 1e-21);
        Cell* top = read_back.get_cell("TOP");
        EXPECT_TRUE(top != NULL);
        if (top && top->polygon_array.count > 0) {
            EXPECT_NEAR(top->polygon_array[0]->area(), 6.0, 1e-9);
        }

        remove_file(filename);
        read_back.free_all();
        library.free_all();
    }
}

TEST(FileIO, write_read_oas) {
    for (int i = 0; i < 4; i++) {
        Library library = make_layout();
        const std::string filename =
            unique_path(std::string(std::string(FILE_NAMES[i]) + ".oas").c_str());

        EXPECT_TRUE(library.write_oas(filename.c_str(), 0, 6, OASIS_CONFIG_INCLUDE_CRC32) ==
                    ErrorCode::NoError);
        EXPECT_TRUE(file_exists(filename));

        ErrorCode error_code = ErrorCode::NoError;
        Library read_back = read_oas(filename.c_str(), library.unit, 0, &error_code);
        EXPECT_TRUE(error_code == ErrorCode::NoError);
        EXPECT_NEAR(read_back.precision, library.precision, 1e-21);
        Cell* top = read_back.get_cell("TOP");
        EXPECT_TRUE(top != NULL);
        if (top && top->polygon_array.count > 0) {
            EXPECT_NEAR(top->polygon_array[0]->area(), 6.0, 1e-9);
        }

        remove_file(filename);
        read_back.free_all();
        library.free_all();
    }
}

TEST(FileIO, write_gds_stream) {
    Library library = make_layout();
    const std::string filename = unique_path("stream.gds");

    ErrorCode error_code = ErrorCode::NoError;
    GdsWriter writer = gdswriter_init(filename.c_str(), "layout", library.unit, library.precision,
                                      0, NULL, &error_code);
    EXPECT_TRUE(error_code == ErrorCode::NoError);
    EXPECT_TRUE(writer.out != NULL);
    for (uint64_t i = 0; i < library.cell_array.count; i++) {
        EXPECT_TRUE(writer.write_cell(*library.cell_array[i]) == ErrorCode::NoError);
    }
    writer.close();

    Library read_back = read_gds(filename.c_str(), library.unit);
    Cell* top = read_back.get_cell("TOP");
    EXPECT_TRUE(top != NULL);
    if (top && top->polygon_array.count > 0) {
        EXPECT_NEAR(top->polygon_array[0]->area(), 6.0, 1e-9);
    }

    remove_file(filename);
    read_back.free_all();
    library.free_all();
}

TEST(FileIO, write_svg) {
    Library library = make_layout();
    const std::string filename = unique_path("layout.svg");

    EXPECT_TRUE(library.get_cell("TOP")->write_svg(filename.c_str(), 10, 6, NULL, NULL, "#222222",
                                                   5, true, NULL) == ErrorCode::NoError);
    EXPECT_TRUE(file_exists(filename));
    EXPECT_TRUE(file_size(filename) > 0);

    remove_file(filename);
    library.free_all();
}

TEST(FileIO, gds_units_and_info) {
    Library library = make_layout();
    const std::string filename = unique_path("info.gds");
    EXPECT_TRUE(library.write_gds(filename.c_str(), 0, NULL) == ErrorCode::NoError);

    double unit = 0;
    double precision = 0;
    EXPECT_TRUE(gds_units(filename.c_str(), unit, precision) == ErrorCode::NoError);
    EXPECT_NEAR(unit, library.unit, 1e-18);
    EXPECT_NEAR(precision, library.precision, 1e-21);

    LibraryInfo info = {};
    EXPECT_TRUE(gds_info(filename.c_str(), info) == ErrorCode::NoError);
    EXPECT_EQ(info.cell_names.count, (uint64_t)1);
    if (info.cell_names.count > 0) {
        EXPECT_STREQ(info.cell_names[0], "TOP");
    }
    EXPECT_EQ(info.num_polygons, (uint64_t)1);
    EXPECT_EQ(info.num_labels, (uint64_t)0);
    EXPECT_NEAR(info.unit, library.unit, 1e-18);
    EXPECT_NEAR(info.precision, library.precision, 1e-21);
    info.clear();

    remove_file(filename);
    library.free_all();
}

TEST(FileIO, gds_timestamp) {
    Library library = make_layout();
    const std::string filename = unique_path("timestamp.gds");

    tm original = {};
    original.tm_year = 124;  // 2024
    original.tm_mon = 0;
    original.tm_mday = 2;
    original.tm_hour = 3;
    original.tm_min = 4;
    original.tm_sec = 5;
    EXPECT_TRUE(library.write_gds(filename.c_str(), 0, &original) == ErrorCode::NoError);

    ErrorCode error_code = ErrorCode::NoError;
    tm read_back = gds_timestamp(filename.c_str(), NULL, &error_code);
    EXPECT_TRUE(error_code == ErrorCode::NoError);
    EXPECT_EQ(read_back.tm_year, original.tm_year);
    EXPECT_EQ(read_back.tm_mon, original.tm_mon);
    EXPECT_EQ(read_back.tm_mday, original.tm_mday);
    EXPECT_EQ(read_back.tm_hour, original.tm_hour);
    EXPECT_EQ(read_back.tm_min, original.tm_min);
    EXPECT_EQ(read_back.tm_sec, original.tm_sec);

    tm updated = {};
    updated.tm_year = 125;  // 2025
    updated.tm_mon = 1;
    updated.tm_mday = 3;
    updated.tm_hour = 4;
    updated.tm_min = 5;
    updated.tm_sec = 6;
    tm previous = gds_timestamp(filename.c_str(), &updated, &error_code);
    EXPECT_TRUE(error_code == ErrorCode::NoError);
    EXPECT_EQ(previous.tm_year, original.tm_year);
    EXPECT_EQ(previous.tm_mday, original.tm_mday);

    tm reread = gds_timestamp(filename.c_str(), NULL, &error_code);
    EXPECT_TRUE(error_code == ErrorCode::NoError);
    EXPECT_EQ(reread.tm_year, updated.tm_year);
    EXPECT_EQ(reread.tm_mday, updated.tm_mday);

    remove_file(filename);
    library.free_all();
}

TEST(FileIO, oas_precision_and_validate) {
    Library library = make_layout();
    const std::string filename = unique_path("validate.oas");
    EXPECT_TRUE(library.write_oas(filename.c_str(), 0, 6, OASIS_CONFIG_INCLUDE_CRC32) ==
                ErrorCode::NoError);

    double precision = 0;
    EXPECT_TRUE(oas_precision(filename.c_str(), precision) == ErrorCode::NoError);
    EXPECT_NEAR(precision, library.precision, 1e-21);

    uint32_t signature = 0;
    ErrorCode error_code = ErrorCode::NoError;
    EXPECT_TRUE(oas_validate(filename.c_str(), &signature, &error_code));
    EXPECT_TRUE(error_code == ErrorCode::NoError);
    EXPECT_TRUE(signature != 0);

    remove_file(filename);
    library.free_all();
}

TEST(FileIO, missing_input_file) {
    const std::string filename = unique_path("does_not_exist");

    ErrorCode error_code = ErrorCode::NoError;
    Library read_back = read_gds(filename.c_str(), 0, 0, NULL, &error_code);
    EXPECT_TRUE(error_code == ErrorCode::InputFileOpenError);
    read_back.clear();

    error_code = ErrorCode::NoError;
    read_back = read_oas(filename.c_str(), 0, 0, &error_code);
    EXPECT_TRUE(error_code == ErrorCode::InputFileOpenError);
    read_back.clear();

    double unit = 0;
    double precision = 0;
    EXPECT_TRUE(gds_units(filename.c_str(), unit, precision) == ErrorCode::InputFileOpenError);
    EXPECT_TRUE(oas_precision(filename.c_str(), precision) == ErrorCode::InputFileOpenError);

    LibraryInfo info = {};
    EXPECT_TRUE(gds_info(filename.c_str(), info) == ErrorCode::InputFileOpenError);
    info.clear();

    error_code = ErrorCode::NoError;
    EXPECT_TRUE(!oas_validate(filename.c_str(), NULL, &error_code));
    EXPECT_TRUE(error_code == ErrorCode::InputFileOpenError);
}

TEST(FileIO, missing_output_parent) {
    Library library = make_layout();
    const std::string directory = unique_path("missing_dir");
    const std::string filename = directory + "/output";

    EXPECT_TRUE(library.write_gds(filename.c_str(), 0, NULL) == ErrorCode::OutputFileOpenError);
    EXPECT_TRUE(library.write_oas(filename.c_str(), 0, 6, 0) == ErrorCode::OutputFileOpenError);
    EXPECT_TRUE(library.get_cell("TOP")->write_svg(filename.c_str(), 10, 6, NULL, NULL, NULL, 0,
                                                   false, NULL) == ErrorCode::OutputFileOpenError);

    ErrorCode error_code = ErrorCode::NoError;
    GdsWriter writer = gdswriter_init(filename.c_str(), "layout", library.unit, library.precision,
                                      0, NULL, &error_code);
    EXPECT_TRUE(error_code == ErrorCode::OutputFileOpenError);
    EXPECT_TRUE(writer.out == NULL);

    library.free_all();
}

TEST(FileIO, invalid_output_path) {
    Library library = make_layout();
    const std::string directory = ".";

    EXPECT_TRUE(library.write_gds(directory.c_str(), 0, NULL) == ErrorCode::OutputFileOpenError);
    EXPECT_TRUE(library.write_oas(directory.c_str(), 0, 6, 0) == ErrorCode::OutputFileOpenError);

    library.free_all();
}
