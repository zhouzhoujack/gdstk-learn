/*
This file is part of gdstk, distributed under the terms of the
Boost Software License - Version 1.0.  See the accompanying
LICENSE file or <http://www.boost.org/LICENSE_1_0.txt>
*/

// C++ port of tests/oas_layernames_test.py.
//
// The Python wrapper exposes layer names as a dictionary; in C++ they are
// stored directly as an array of LayerName records, built the same way the
// Python setter does (one DATA and one TEXT record per (layer, datatype)).

#include <string.h>

#include "test_helpers.hpp"

using namespace gdstk;
using namespace helpers;

namespace {

void add_layer_name(Library& library, LayerNameType type, const char* name, uint64_t layer,
                    uint64_t datatype) {
    LayerName layer_name = {};
    layer_name.type = type;
    layer_name.name = copy_string(name, NULL);
    layer_name.layer_interval.type = OasisInterval::SingleValue;
    layer_name.layer_interval.bound_a = layer;
    layer_name.layer_interval.bound_b = 0;
    layer_name.type_interval.type = OasisInterval::SingleValue;
    layer_name.type_interval.bound_a = datatype;
    layer_name.type_interval.bound_b = 0;
    library.layer_names.append(layer_name);
}

bool has_layer_name(const Array<LayerName>& layer_names, LayerNameType type, const char* name,
                    uint64_t layer, uint64_t datatype) {
    for (uint64_t i = 0; i < layer_names.count; i++) {
        const LayerName& layer_name = layer_names[i];
        if (layer_name.type != type) continue;
        if (layer_name.layer_interval.type != OasisInterval::SingleValue ||
            layer_name.layer_interval.bound_a != layer)
            continue;
        if (layer_name.type_interval.type != OasisInterval::SingleValue ||
            layer_name.type_interval.bound_a != datatype)
            continue;
        if (layer_name.name && strcmp(layer_name.name, name) == 0) return true;
    }
    return false;
}

Library make_library(const char* name) {
    Library library = {};
    library.init(name, 1e-6, 1e-9);
    Cell* cell = new_cell(library, "TOP");
    add_polygon(cell, rectangle(Vec2{0, 0}, Vec2{10, 10}, tag(1, 0)));
    add_polygon(cell, rectangle(Vec2{5, 5}, Vec2{6, 6}, tag(2, 0)));
    return library;
}

}  // namespace

TEST(OasLayerNames, layernames_roundtrip) {
    Library library = make_library("test_layernames");
    add_layer_name(library, LayerNameType::DATA, "METAL1", 1, 0);
    add_layer_name(library, LayerNameType::TEXT, "METAL1_TEXT", 1, 0);
    add_layer_name(library, LayerNameType::DATA, "VIA1", 2, 0);
    add_layer_name(library, LayerNameType::TEXT, "drawing", 2, 0);
    EXPECT_EQ(library.layer_names.count, (uint64_t)4);

    const std::string filename = temp_path(".oas");
    EXPECT_TRUE(library.write_oas(filename.c_str(), 0, 6, 0) == ErrorCode::NoError);
    EXPECT_TRUE(file_exists(filename));

    Library read_back = read_oas(filename.c_str());
    EXPECT_EQ(read_back.layer_names.count, (uint64_t)4);
    EXPECT_TRUE(has_layer_name(read_back.layer_names, LayerNameType::DATA, "METAL1", 1, 0));
    EXPECT_TRUE(has_layer_name(read_back.layer_names, LayerNameType::TEXT, "METAL1_TEXT", 1, 0));
    EXPECT_TRUE(has_layer_name(read_back.layer_names, LayerNameType::DATA, "VIA1", 2, 0));
    EXPECT_TRUE(has_layer_name(read_back.layer_names, LayerNameType::TEXT, "drawing", 2, 0));

    remove_file(filename);
    read_back.free_all();
    library.free_all();
}

TEST(OasLayerNames, layernames_empty) {
    Library library = make_library("empty_test");
    EXPECT_EQ(library.layer_names.count, (uint64_t)0);

    const std::string filename = temp_path(".oas");
    EXPECT_TRUE(library.write_oas(filename.c_str(), 0, 6, 0) == ErrorCode::NoError);

    Library read_back = read_oas(filename.c_str());
    EXPECT_EQ(read_back.layer_names.count, (uint64_t)0);

    remove_file(filename);
    read_back.free_all();
    library.free_all();
}

TEST(OasLayerNames, layernames_single_name) {
    Library library = make_library("single_test");
    // Only a data name (no text name).
    add_layer_name(library, LayerNameType::DATA, "DATA_LAYER", 1, 0);

    const std::string filename = temp_path(".oas");
    EXPECT_TRUE(library.write_oas(filename.c_str(), 0, 6, 0) == ErrorCode::NoError);

    Library read_back = read_oas(filename.c_str());
    EXPECT_EQ(read_back.layer_names.count, (uint64_t)1);
    EXPECT_TRUE(has_layer_name(read_back.layer_names, LayerNameType::DATA, "DATA_LAYER", 1, 0));

    remove_file(filename);
    read_back.free_all();
    library.free_all();
}

TEST(OasLayerNames, layernames_multiple_layers) {
    Library library = make_library("multi_test");
    add_layer_name(library, LayerNameType::DATA, "METAL1", 1, 0);
    add_layer_name(library, LayerNameType::TEXT, "M1_TEXT", 1, 0);
    add_layer_name(library, LayerNameType::DATA, "VIA1", 2, 0);
    add_layer_name(library, LayerNameType::DATA, "METAL2", 3, 1);
    add_layer_name(library, LayerNameType::TEXT, "M2_TEXT", 3, 1);
    add_layer_name(library, LayerNameType::DATA, "CUSTOM", 10, 5);
    add_layer_name(library, LayerNameType::TEXT, "CUSTOM_TXT", 10, 5);
    EXPECT_EQ(library.layer_names.count, (uint64_t)7);

    const std::string filename = temp_path(".oas");
    EXPECT_TRUE(library.write_oas(filename.c_str(), 0, 6, 0) == ErrorCode::NoError);

    Library read_back = read_oas(filename.c_str());
    EXPECT_EQ(read_back.layer_names.count, (uint64_t)7);
    EXPECT_TRUE(has_layer_name(read_back.layer_names, LayerNameType::DATA, "METAL1", 1, 0));
    EXPECT_TRUE(has_layer_name(read_back.layer_names, LayerNameType::TEXT, "M1_TEXT", 1, 0));
    EXPECT_TRUE(has_layer_name(read_back.layer_names, LayerNameType::DATA, "VIA1", 2, 0));
    EXPECT_TRUE(has_layer_name(read_back.layer_names, LayerNameType::DATA, "METAL2", 3, 1));
    EXPECT_TRUE(has_layer_name(read_back.layer_names, LayerNameType::TEXT, "M2_TEXT", 3, 1));
    EXPECT_TRUE(has_layer_name(read_back.layer_names, LayerNameType::DATA, "CUSTOM", 10, 5));
    EXPECT_TRUE(has_layer_name(read_back.layer_names, LayerNameType::TEXT, "CUSTOM_TXT", 10, 5));

    remove_file(filename);
    read_back.free_all();
    library.free_all();
}
