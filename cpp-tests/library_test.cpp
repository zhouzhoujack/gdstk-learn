/*
Copyright 2020 Lucas Heitzmann Gabrielli.
This file is part of gdstk, distributed under the terms of the
Boost Software License - Version 1.0.  See the accompanying
LICENSE file or <http://www.boost.org/LICENSE_1_0.txt>
*/

// C++ port of tests/library_test.py.
//
// Not ported: the MD5 hash tests (Python implementation detail) and the AREF
// binary-patching test, which is replaced by a simpler regular-repetition
// round-trip.

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <string>
#include <vector>

#include "test_helpers.hpp"

using namespace gdstk;
using namespace helpers;

namespace {

// Builds the tree used by the top-level tests:
//   c0 -> c1, c3
//   c1 -> c2, c2 (2x1), c3 (2x1)
//   c4 -> c3
//   c6 -> c5 (2x1)
Library make_tree_library(Cell** cells) {
    Library library = {};
    library.init("LIB", 1e-6, 1e-9);
    for (int i = 0; i < 8; i++) {
        char name[8];
        snprintf(name, sizeof(name), "tree_%d", i);
        cells[i] = new_cell(library, name);
    }

    add_reference(cells[0], Reference{});
    cells[0]->reference_array[0]->init(cells[1]);
    add_reference(cells[0], Reference{});
    cells[0]->reference_array[1]->init(cells[3]);

    Reference c1_ref = {};
    c1_ref.init(cells[2]);
    add_reference(cells[1], c1_ref);
    Reference c1_array = {};
    c1_array.init(cells[2]);
    c1_array.repetition.type = RepetitionType::Rectangular;
    c1_array.repetition.columns = 2;
    c1_array.repetition.rows = 1;
    c1_array.repetition.spacing = Vec2{0, 0};
    add_reference(cells[1], c1_array);
    Reference c3_array = {};
    c3_array.init(cells[3]);
    c3_array.repetition.type = RepetitionType::Rectangular;
    c3_array.repetition.columns = 2;
    c3_array.repetition.rows = 1;
    c3_array.repetition.spacing = Vec2{0, 0};
    add_reference(cells[1], c3_array);

    Reference c4_ref = {};
    c4_ref.init(cells[3]);
    add_reference(cells[4], c4_ref);

    Reference c6_array = {};
    c6_array.init(cells[5]);
    c6_array.repetition.type = RepetitionType::Rectangular;
    c6_array.repetition.columns = 2;
    c6_array.repetition.rows = 1;
    c6_array.repetition.spacing = Vec2{0, 0};
    add_reference(cells[6], c6_array);

    return library;
}

Library make_sample_library() {
    Library library = {};
    library.init("lib", 2e-3, 1e-5);

    Cell* c1 = new_cell(library, "gl_rw_gds_1");
    add_polygon(c1, rectangle(Vec2{0, -1}, Vec2{1, 2}, tag(2, 4)));
    Label label = {};
    label.init("label");
    label.origin = Vec2{1, -1};
    label.anchor = Anchor::W;
    label.rotation = 10 * M_PI / 180;
    label.magnification = 1.5;
    label.x_reflection = true;
    label.tag = tag(5, 6);
    add_label(c1, label);

    Cell* c2 = new_cell(library, "gl_rw_gds_2");
    add_polygon(c2, ellipse(Vec2{0, 0}, 1, 1, 0, 0, 0, 2 * M_PI, 1e-2, tag(0, 0)));

    Cell* c3 = new_cell(library, "gl_rw_gds_3");
    Reference ref3 = {};
    ref3.init(c1);
    ref3.origin = Vec2{0, 1};
    ref3.rotation = -0.5 * M_PI;
    ref3.magnification = 2;
    ref3.x_reflection = true;
    add_reference(c3, ref3);

    Cell* c4 = new_cell(library, "gl_rw_gds_4");
    Reference ref4 = {};
    ref4.init(c2);
    ref4.origin = Vec2{-1, -2};
    ref4.rotation = M_PI;
    ref4.magnification = 0.5;
    ref4.x_reflection = true;
    ref4.repetition.type = RepetitionType::Rectangular;
    ref4.repetition.columns = 2;
    ref4.repetition.rows = 3;
    ref4.repetition.spacing = Vec2{1, 4};
    ref4.repetition.transform(1, true, M_PI);
    add_reference(c4, ref4);

    return library;
}

Cell* get_cell_by_name(Library& library, const char* name) {
    Cell* cell = library.get_cell(name);
    CHECK(cell != NULL);
    return cell;
}

bool has_cell(Array<Cell*>& array, Cell* cell) { return array.index(cell) < array.count; }

}  // namespace

TEST(top_level_1) {
    Cell* cells[8];
    Library library = make_tree_library(cells);

    Array<Cell*> top_cells = {};
    Array<RawCell*> top_rawcells = {};
    library.top_level(top_cells, top_rawcells);

    CHECK_EQ(top_cells.count, (uint64_t)4);
    CHECK(has_cell(top_cells, cells[0]));
    CHECK(has_cell(top_cells, cells[4]));
    CHECK(has_cell(top_cells, cells[6]));
    CHECK(has_cell(top_cells, cells[7]));

    top_cells.clear();
    top_rawcells.clear();
    library.free_all();
}

TEST(top_level_2) {
    Cell* cells[8];
    Library library = make_tree_library(cells);

    Reference ref0 = {};
    ref0.init(cells[0]);
    add_reference(cells[7], ref0);
    Reference ref4 = {};
    ref4.init(cells[4]);
    add_reference(cells[7], ref4);
    Reference ref6 = {};
    ref6.init(cells[6]);
    add_reference(cells[7], ref6);

    Array<Cell*> top_cells = {};
    Array<RawCell*> top_rawcells = {};
    library.top_level(top_cells, top_rawcells);
    CHECK_EQ(top_cells.count, (uint64_t)1);
    CHECK(top_cells[0] == cells[7]);

    top_cells.clear();
    top_rawcells.clear();
    library.free_all();
}

TEST(top_level_3) {
    Cell* cells[8];
    Library library = make_tree_library(cells);

    Reference ref0 = {};
    ref0.init(cells[0]);
    add_reference(cells[7], ref0);
    Reference ref4 = {};
    ref4.init(cells[4]);
    add_reference(cells[3], ref4);
    Reference ref6 = {};
    ref6.init(cells[6]);
    add_reference(cells[2], ref6);
    Reference ref7 = {};
    ref7.init(cells[7]);
    add_reference(cells[1], ref7);

    Array<Cell*> top_cells = {};
    Array<RawCell*> top_rawcells = {};
    library.top_level(top_cells, top_rawcells);
    CHECK_EQ(top_cells.count, (uint64_t)0);

    top_cells.clear();
    top_rawcells.clear();
    library.free_all();
}

TEST(mapping) {
    Library empty = {};
    empty.init("Empty", 1e-6, 1e-9);
    CHECK_EQ(empty.cell_array.count, (uint64_t)0);
    CHECK(empty.get_cell("X") == NULL);
    empty.clear();

    Cell* cells[8];
    Library library = make_tree_library(cells);
    CHECK_EQ(library.cell_array.count, (uint64_t)8);
    CHECK(library.get_cell("tree_0") == cells[0]);
    CHECK(library.get_cell("X") == NULL);
    library.free_all();
}

TEST(remap) {
    Library library = make_sample_library();

    TagMap map = {};
    map.set(tag(0, 0), tag(10, 11));
    map.set(tag(2, 4), tag(4, 8));
    library.remap_tags(map);

    Cell* c1 = get_cell_by_name(library, "gl_rw_gds_1");
    CHECK_EQ(get_layer(c1->polygon_array[0]->tag), 4);
    CHECK_EQ(get_type(c1->polygon_array[0]->tag), 8);
    CHECK_EQ(get_layer(c1->label_array[0]->tag), 5);
    CHECK_EQ(get_type(c1->label_array[0]->tag), 6);

    library.remap_tags(map);
    Cell* c2 = get_cell_by_name(library, "gl_rw_gds_2");
    CHECK_EQ(get_layer(c2->polygon_array[0]->tag), 10);
    CHECK_EQ(get_type(c2->polygon_array[0]->tag), 11);

    map.clear();
    library.free_all();
}

TEST(gds_info) {
    Library library = make_sample_library();
    const std::string filename = temp_path(".gds");
    CHECK(library.write_gds(filename.c_str(), 20, NULL) == ErrorCode::NoError);

    LibraryInfo info = {};
    CHECK(gds_info(filename.c_str(), info) == ErrorCode::NoError);
    CHECK_EQ(info.cell_names.count, (uint64_t)4);
    CHECK(info.shape_tags.has_value(tag(0, 0)));
    CHECK(info.shape_tags.has_value(tag(2, 4)));
    CHECK_EQ(info.shape_tags.count, (uint64_t)2);
    CHECK(info.label_tags.has_value(tag(5, 6)));
    CHECK_EQ(info.label_tags.count, (uint64_t)1);
    CHECK_EQ(info.num_polygons, (uint64_t)3);
    CHECK_EQ(info.num_paths, (uint64_t)0);
    CHECK_EQ(info.num_references, (uint64_t)2);
    CHECK_EQ(info.num_labels, (uint64_t)1);
    CHECK_CLOSE(info.unit, 2e-3, 1e-15);
    CHECK_CLOSE(info.precision, 1e-5, 1e-18);

    info.clear();
    remove_file(filename);
    library.free_all();
}

TEST(rw_gds) {
    Library library = make_sample_library();
    const std::string filename = temp_path(".gds");
    CHECK(library.write_gds(filename.c_str(), 20, NULL) == ErrorCode::NoError);

    Library read_back = read_gds(filename.c_str(), 1e-3);
    CHECK_STR_EQ(read_back.name, "lib");
    CHECK_EQ(read_back.cell_array.count, (uint64_t)4);

    Cell* c1 = get_cell_by_name(read_back, "gl_rw_gds_1");
    CHECK_EQ(c1->polygon_array.count, (uint64_t)1);
    CHECK_EQ(c1->label_array.count, (uint64_t)1);
    CHECK_CLOSE(c1->polygon_array[0]->area(), 12.0, 1e-9);
    CHECK_EQ(get_layer(c1->polygon_array[0]->tag), 2);
    CHECK_EQ(get_type(c1->polygon_array[0]->tag), 4);
    CHECK_STR_EQ(c1->label_array[0]->text, "label");
    CHECK_VEC2_CLOSE(c1->label_array[0]->origin, 2, -2, 1e-9);
    CHECK(c1->label_array[0]->anchor == Anchor::W);
    CHECK_CLOSE(c1->label_array[0]->rotation, 10 * M_PI / 180, 1e-9);
    CHECK_CLOSE(c1->label_array[0]->magnification, 1.5, 1e-12);
    CHECK(c1->label_array[0]->x_reflection);
    CHECK_EQ(get_layer(c1->label_array[0]->tag), 5);
    CHECK_EQ(get_type(c1->label_array[0]->tag), 6);

    Cell* c2 = get_cell_by_name(read_back, "gl_rw_gds_2");
    CHECK_EQ(c2->polygon_array.count, (uint64_t)2);

    Cell* c3 = get_cell_by_name(read_back, "gl_rw_gds_3");
    CHECK_EQ(c3->reference_array.count, (uint64_t)1);
    CHECK(c3->reference_array[0]->cell == c1);
    CHECK_VEC2_CLOSE(c3->reference_array[0]->origin, 0, 2, 1e-9);
    CHECK_CLOSE(c3->reference_array[0]->rotation, -0.5 * M_PI, 1e-9);
    CHECK_CLOSE(c3->reference_array[0]->magnification, 2, 1e-12);
    CHECK(c3->reference_array[0]->x_reflection);

    Cell* c4 = get_cell_by_name(read_back, "gl_rw_gds_4");
    CHECK_EQ(c4->reference_array.count, (uint64_t)1);
    CHECK(c4->reference_array[0]->cell == c2);
    CHECK_VEC2_CLOSE(c4->reference_array[0]->origin, -2, -4, 1e-9);
    CHECK_CLOSE(c4->reference_array[0]->rotation, M_PI, 1e-9);
    CHECK_CLOSE(c4->reference_array[0]->magnification, 0.5, 1e-12);
    CHECK(c4->reference_array[0]->x_reflection);
    CHECK_EQ(c4->reference_array[0]->repetition.columns, (uint64_t)2);
    CHECK_EQ(c4->reference_array[0]->repetition.rows, (uint64_t)3);
    CHECK(repetition_matches(c4->reference_array[0]->repetition, Vec2{-2, 0}, Vec2{0, 8}));

    remove_file(filename);
    read_back.free_all();
    library.free_all();
}

TEST(rw_gds_filter) {
    Library library = make_sample_library();
    const std::string filename = temp_path(".gds");
    CHECK(library.write_gds(filename.c_str(), 20, NULL) == ErrorCode::NoError);

    Set<Tag> filter = {};
    filter.add(tag(0, 0));
    Library read_back = read_gds(filename.c_str(), 1e-3, 0, &filter);
    filter.clear();

    CHECK_STR_EQ(read_back.name, "lib");
    CHECK_EQ(read_back.cell_array.count, (uint64_t)4);

    Cell* c1 = get_cell_by_name(read_back, "gl_rw_gds_1");
    CHECK_EQ(c1->polygon_array.count, (uint64_t)0);
    CHECK_EQ(c1->label_array.count, (uint64_t)1);

    Cell* c2 = get_cell_by_name(read_back, "gl_rw_gds_2");
    CHECK_EQ(c2->polygon_array.count, (uint64_t)2);

    remove_file(filename);
    read_back.free_all();
    library.free_all();
}

TEST(read_gds_missing_refs) {
    Cell* c1 = new_cell("c1");
    add_polygon(c1, rectangle(Vec2{0, -1}, Vec2{1, 2}, tag(2, 4)));

    Cell* c2 = new_cell("c2");
    Reference ref = {};
    ref.init(c1);
    ref.magnification = 2;
    add_reference(c2, ref);

    Library library = {};
    library.init("LIB", 1e-6, 1e-9);
    library.cell_array.append(c2);

    const std::string filename = temp_path(".gds");
    library.write_gds(filename.c_str(), 0, NULL);

    ErrorCode error_code = ErrorCode::NoError;
    Library read_back = read_gds(filename.c_str(), 0, 0, NULL, &error_code);
    CHECK(error_code == ErrorCode::MissingReference);
    CHECK_EQ(read_back.cell_array.count, (uint64_t)1);
    CHECK_STR_EQ(read_back.cell_array[0]->name, "c2");

    remove_file(filename);
    read_back.free_all();
    free_cell(c2);
    free_cell(c1);
}

TEST(large_layer_number) {
    Cell* cell = new_cell("CELL");
    add_polygon(cell, rectangle(Vec2{0, 0}, Vec2{1, 1}, tag(255, 256)));
    add_polygon(cell, rectangle(Vec2{0, 0}, Vec2{1, 1}, tag(50000, 50001)));
    add_polygon(cell, rectangle(Vec2{0, 0}, Vec2{1, 1}, tag(60100, 60101)));
    add_polygon(cell, rectangle(Vec2{0, 0}, Vec2{1, 1}, tag(65535, 65536)));
    add_polygon(cell, rectangle(Vec2{0, 0}, Vec2{1, 1}, tag(100000, 100001)));

    Library library = {};
    library.init("LIB", 1e-6, 1e-9);
    library.cell_array.append(cell);

    Set<Tag> tags = {};
    library.get_shape_tags(tags);
    CHECK_EQ(tags.count, (uint64_t)5);
    CHECK(tags.has_value(tag(255, 256)));
    CHECK(tags.has_value(tag(50000, 50001)));
    CHECK(tags.has_value(tag(60100, 60101)));
    CHECK(tags.has_value(tag(65535, 65536)));
    CHECK(tags.has_value(tag(100000, 100001)));
    tags.clear();

    const std::string filename = temp_path(".gds");
    CHECK(library.write_gds(filename.c_str(), 0, NULL) == ErrorCode::NoError);

    Library read_back = read_gds(filename.c_str());
    Set<Tag> read_tags = {};
    read_back.get_shape_tags(read_tags);
    CHECK_EQ(read_tags.count, (uint64_t)5);
    CHECK(read_tags.has_value(tag(100000, 100001)));
    CHECK(read_tags.has_value(tag(65535, 65536)));
    read_tags.clear();

    LibraryInfo info = {};
    CHECK(gds_info(filename.c_str(), info) == ErrorCode::NoError);
    CHECK_EQ(info.shape_tags.count, (uint64_t)5);
    CHECK(info.shape_tags.has_value(tag(60100, 60101)));
    info.clear();

    remove_file(filename);
    read_back.free_all();
    free_cell(cell);
}

TEST(rw_oas) {
    Library library = make_sample_library();
    const std::string filename = temp_path(".oas");
    CHECK(library.write_oas(filename.c_str(), 0, 6, 0) == ErrorCode::NoError);

    Library read_back = read_oas(filename.c_str(), 1e-3);
    CHECK_STR_EQ(read_back.name, "LIB");
    CHECK_EQ(read_back.cell_array.count, (uint64_t)4);

    Cell* c1 = get_cell_by_name(read_back, "gl_rw_gds_1");
    CHECK_EQ(c1->polygon_array.count, (uint64_t)1);
    CHECK_EQ(c1->label_array.count, (uint64_t)1);
    CHECK_CLOSE(c1->polygon_array[0]->area(), 12.0, 1e-9);
    CHECK_EQ(get_layer(c1->polygon_array[0]->tag), 2);
    CHECK_EQ(get_type(c1->polygon_array[0]->tag), 4);
    CHECK_STR_EQ(c1->label_array[0]->text, "label");
    CHECK_VEC2_CLOSE(c1->label_array[0]->origin, 2, -2, 1e-9);
    CHECK(c1->label_array[0]->anchor == Anchor::SW);
    CHECK_CLOSE(c1->label_array[0]->rotation, 0, 1e-12);
    CHECK_CLOSE(c1->label_array[0]->magnification, 1, 1e-12);
    CHECK(!c1->label_array[0]->x_reflection);
    CHECK_EQ(get_layer(c1->label_array[0]->tag), 5);
    CHECK_EQ(get_type(c1->label_array[0]->tag), 6);

    Cell* c2 = get_cell_by_name(read_back, "gl_rw_gds_2");
    CHECK_EQ(c2->polygon_array.count, (uint64_t)1);

    Cell* c3 = get_cell_by_name(read_back, "gl_rw_gds_3");
    CHECK_EQ(c3->reference_array.count, (uint64_t)1);
    CHECK(c3->reference_array[0]->cell == c1);
    CHECK_VEC2_CLOSE(c3->reference_array[0]->origin, 0, 2, 1e-9);
    CHECK_CLOSE(c3->reference_array[0]->rotation, -0.5 * M_PI, 1e-9);
    CHECK(c3->reference_array[0]->x_reflection);

    Cell* c4 = get_cell_by_name(read_back, "gl_rw_gds_4");
    CHECK_EQ(c4->reference_array.count, (uint64_t)1);
    CHECK(c4->reference_array[0]->cell == c2);
    CHECK_VEC2_CLOSE(c4->reference_array[0]->origin, -2, -4, 1e-9);
    CHECK_CLOSE(c4->reference_array[0]->rotation, M_PI, 1e-9);
    CHECK_CLOSE(c4->reference_array[0]->magnification, 0.5, 1e-12);
    CHECK(c4->reference_array[0]->x_reflection);
    CHECK_EQ(c4->reference_array[0]->repetition.columns, (uint64_t)2);
    CHECK_EQ(c4->reference_array[0]->repetition.rows, (uint64_t)3);
    CHECK(repetition_matches(c4->reference_array[0]->repetition, Vec2{-2, 0}, Vec2{0, 8}));

    remove_file(filename);
    read_back.free_all();
    library.free_all();
}

TEST(replace) {
    // Cell -> Cell replacement updates references by pointer.
    Library library = {};
    library.init("LIB", 1e-6, 1e-9);
    Cell* old_cell = new_cell("OLD");
    Cell* new_cell_ = new_cell("NEW");
    Cell* user = new_cell("USER");
    Reference cell_ref = {};
    cell_ref.init(old_cell);
    add_reference(user, cell_ref);
    library.cell_array.append(old_cell);
    library.cell_array.append(user);

    library.replace_cell(old_cell, new_cell_);
    CHECK(library.get_cell("OLD") == NULL);
    CHECK(library.get_cell("NEW") == new_cell_);
    CHECK(user->reference_array[0]->cell == new_cell_);

    free_cell(old_cell);

    // RawCell -> Cell replacement updates references by name.
    RawCell* rawcell = (RawCell*)allocate_clear(sizeof(RawCell));
    rawcell->name = copy_string("RAWN", NULL);
    library.rawcell_array.append(rawcell);

    Cell* user2 = new_cell("USER2");
    Reference name_ref = {};
    name_ref.init("RAWN");
    add_reference(user2, name_ref);
    library.cell_array.append(user2);

    Cell* replacement = new_cell("RAWN");
    library.replace_cell(rawcell, replacement);
    CHECK(library.get_rawcell("RAWN") == NULL);
    CHECK(library.get_cell("RAWN") == replacement);
    // Name-based references keep pointing to the (unchanged) name.
    CHECK(user2->reference_array[0]->type == ReferenceType::Name);
    CHECK_STR_EQ(user2->reference_array[0]->name, "RAWN");

    rawcell->clear();
    free_allocation(rawcell);
    library.free_all();
}

TEST(layers_and_types) {
    Library library = make_sample_library();
    Set<Tag> shape_tags = {};
    Set<Tag> label_tags = {};
    library.get_shape_tags(shape_tags);
    library.get_label_tags(label_tags);

    CHECK_EQ(shape_tags.count, (uint64_t)2);
    CHECK(shape_tags.has_value(tag(2, 4)));
    CHECK(shape_tags.has_value(tag(0, 0)));
    CHECK_EQ(label_tags.count, (uint64_t)1);
    CHECK(label_tags.has_value(tag(5, 6)));

    shape_tags.clear();
    label_tags.clear();
    library.free_all();
}

TEST(aref_vectors) {
    Library library = {};
    library.init("LIB", 1e-6, 1e-9);
    Cell* leaf = new_cell(library, "LEAF");
    add_polygon(leaf, rectangle(Vec2{0, 0}, Vec2{1, 2}, tag(0, 0)));
    Cell* top = new_cell(library, "TOP");
    Reference ref = {};
    ref.init(leaf);
    ref.origin = Vec2{-25, 35};
    ref.rotation = 0.5 * M_PI;
    ref.magnification = 2;
    ref.x_reflection = true;
    ref.repetition.type = RepetitionType::Regular;
    ref.repetition.columns = 2;
    ref.repetition.rows = 3;
    ref.repetition.v1 = Vec2{-20, 0};
    ref.repetition.v2 = Vec2{0, -30};
    // Repetition vectors live in the parent frame (see the Python wrapper).
    ref.repetition.transform(1, true, 0.5 * M_PI);
    add_reference(top, ref);

    const std::string filename = temp_path(".gds");
    CHECK(library.write_gds(filename.c_str(), 0, NULL) == ErrorCode::NoError);

    Library read_back = read_gds(filename.c_str());
    Cell* read_top = get_cell_by_name(read_back, "TOP");
    CHECK_EQ(read_top->reference_array.count, (uint64_t)1);
    Reference* read_ref = read_top->reference_array[0];
    CHECK_EQ(read_ref->repetition.columns, (uint64_t)2);
    CHECK_EQ(read_ref->repetition.rows, (uint64_t)3);
    CHECK_VEC2_CLOSE(read_ref->origin, -25, 35, 1e-9);
    CHECK_CLOSE(read_ref->rotation, 0.5 * M_PI, 1e-9);
    CHECK_CLOSE(read_ref->magnification, 2, 1e-12);
    CHECK(read_ref->x_reflection);

    // The repetition is the grid i * v1 + j * v2, with v1 and v2 transformed
    // by the reference rotation and reflection (magnification is not applied
    // to AREF vectors).
    Array<Vec2> offsets = {};
    read_ref->repetition.get_offsets(offsets);
    CHECK_EQ(offsets.count, (uint64_t)6);
    const Vec2 expected[6] = {{0, 0}, {0, -20}, {-30, 0}, {-30, -20}, {-60, 0}, {-60, -20}};
    for (uint64_t i = 0; i < COUNT(expected); i++) {
        bool found = false;
        for (uint64_t j = 0; j < offsets.count; j++) {
            if (fabs(offsets[j].x - expected[i].x) <= 1e-9 &&
                fabs(offsets[j].y - expected[i].y) <= 1e-9) {
                found = true;
                break;
            }
        }
        CHECK(found);
    }
    offsets.clear();

    remove_file(filename);
    read_back.free_all();
    library.free_all();
}

TEST(rename_cell) {
    Cell* c1 = new_cell("C1");
    Cell* c2 = new_cell("C2");
    Cell* c3 = new_cell("C3");
    Cell* c4 = new_cell("C4");

    Reference name_ref1 = {};
    name_ref1.init("C1");
    add_reference(c4, name_ref1);
    Reference cell_ref = {};
    cell_ref.init(c3);
    add_reference(c4, cell_ref);
    Reference name_ref2 = {};
    name_ref2.init("C2");
    add_reference(c3, name_ref2);
    Reference name_ref3 = {};
    name_ref3.init("C1");
    add_reference(c2, name_ref3);

    Library library = {};
    library.init("TEST", 1e-6, 1e-9);
    library.cell_array.append(c1);
    library.cell_array.append(c2);
    library.cell_array.append(c3);
    library.cell_array.append(c4);

    library.rename_cell("C1", "c1");
    CHECK_STR_EQ(c1->name, "c1");
    CHECK_STR_EQ(c2->name, "C2");
    CHECK_STR_EQ(c3->name, "C3");
    CHECK(c2->reference_array[0]->type == ReferenceType::Name);
    CHECK_STR_EQ(c2->reference_array[0]->name, "c1");
    CHECK(c4->reference_array[0]->type == ReferenceType::Name);
    CHECK_STR_EQ(c4->reference_array[0]->name, "c1");
    CHECK(c4->reference_array[1]->cell == c3);

    library.rename_cell(c1, "C1");
    CHECK_STR_EQ(c1->name, "C1");
    CHECK_STR_EQ(c2->name, "C2");
    CHECK_STR_EQ(c3->name, "C3");
    CHECK_STR_EQ(c2->reference_array[0]->name, "C1");
    CHECK_STR_EQ(c4->reference_array[0]->name, "C1");
    CHECK(c4->reference_array[1]->cell == c3);

    free_cell(c4);
    free_cell(c3);
    free_cell(c2);
    free_cell(c1);
    library.clear();
}

TEST(roundtrip_path_ends) {
    // FlexPath
    {
        Library library = {};
        library.init("path_test", 1e-6, 1e-9);
        Cell* cell = new_cell(library, "path_test");
        FlexPath* path = new_flexpath(Vec2{0, 0}, 1, 0.2, 0, 1e-2, tag(0, 0));
        path->simple_path = true;
        path->elements[0].end_type = EndType::Extended;
        path->elements[0].end_extensions = Vec2{0.1, 0};
        path->vertical(2, NULL, NULL, false);
        add_flexpath(cell, path);

        const std::string gds_name = temp_path(".gds");
        const std::string oas_name = temp_path(".oas");
        CHECK(library.write_gds(gds_name.c_str(), 0, NULL) == ErrorCode::NoError);
        CHECK(library.write_oas(oas_name.c_str(), 0, 6, 0) == ErrorCode::NoError);

        Library gds_lib = read_gds(gds_name.c_str());
        Array<FlexPath*> gds_paths = {};
        gds_lib.cell_array[0]->get_flexpaths(true, -1, false, 0, gds_paths);
        CHECK_EQ(gds_paths.count, (uint64_t)1);
        if (gds_paths.count > 0) {
            CHECK(gds_paths[0]->elements[0].end_type == EndType::Extended);
            CHECK_VEC2_CLOSE(gds_paths[0]->elements[0].end_extensions, 0.1, 0, 1e-9);
        }
        free_flexpath_array(gds_paths);

        Library oas_lib = read_oas(oas_name.c_str());
        Array<FlexPath*> oas_paths = {};
        oas_lib.cell_array[0]->get_flexpaths(true, -1, false, 0, oas_paths);
        CHECK_EQ(oas_paths.count, (uint64_t)1);
        if (oas_paths.count > 0) {
            CHECK(oas_paths[0]->elements[0].end_type == EndType::Extended);
            CHECK_VEC2_CLOSE(oas_paths[0]->elements[0].end_extensions, 0.1, 0, 1e-9);
        }
        free_flexpath_array(oas_paths);

        remove_file(gds_name);
        remove_file(oas_name);
        oas_lib.free_all();
        gds_lib.free_all();
        library.free_all();
    }

    // RobustPath
    {
        Library library = {};
        library.init("path_test", 1e-6, 1e-9);
        Cell* cell = new_cell(library, "path_test");
        RobustPath* path = new_robustpath(Vec2{0, 0}, 1, 0.2, 0, 1e-2, 1000, tag(0, 0));
        path->simple_path = true;
        path->elements[0].end_type = EndType::Extended;
        path->elements[0].end_extensions = Vec2{0.1, 0};
        path->vertical(2, NULL, NULL, false);
        add_robustpath(cell, path);

        const std::string gds_name = temp_path(".gds");
        const std::string oas_name = temp_path(".oas");
        CHECK(library.write_gds(gds_name.c_str(), 0, NULL) == ErrorCode::NoError);
        CHECK(library.write_oas(oas_name.c_str(), 0, 6, 0) == ErrorCode::NoError);

        Library gds_lib = read_gds(gds_name.c_str());
        Array<FlexPath*> gds_paths = {};
        gds_lib.cell_array[0]->get_flexpaths(true, -1, false, 0, gds_paths);
        CHECK_EQ(gds_paths.count, (uint64_t)1);
        if (gds_paths.count > 0) {
            CHECK(gds_paths[0]->elements[0].end_type == EndType::Extended);
            CHECK_VEC2_CLOSE(gds_paths[0]->elements[0].end_extensions, 0.1, 0, 1e-9);
        }
        free_flexpath_array(gds_paths);

        Library oas_lib = read_oas(oas_name.c_str());
        Array<FlexPath*> oas_paths = {};
        oas_lib.cell_array[0]->get_flexpaths(true, -1, false, 0, oas_paths);
        CHECK_EQ(oas_paths.count, (uint64_t)1);
        if (oas_paths.count > 0) {
            CHECK(oas_paths[0]->elements[0].end_type == EndType::Extended);
            CHECK_VEC2_CLOSE(oas_paths[0]->elements[0].end_extensions, 0.1, 0, 1e-9);
        }
        free_flexpath_array(oas_paths);

        remove_file(gds_name);
        remove_file(oas_name);
        oas_lib.free_all();
        gds_lib.free_all();
        library.free_all();
    }
}

TEST(roundtrip_path_width_oas) {
    {
        Library library = {};
        library.init("LIB", 1e-6, 1e-9);
        Cell* cell = new_cell(library, "path_test");
        FlexPath* path = new_flexpath(Vec2{0, 0}, 1, 2, 0, 1e-2, tag(0, 0));
        path->simple_path = true;
        path->segment(Vec2{10, 0}, NULL, NULL, false);
        add_flexpath(cell, path);

        const std::string filename = temp_path(".oas");
        CHECK(library.write_oas(filename.c_str(), 0, 6, 0) == ErrorCode::NoError);
        Library read_back = read_oas(filename.c_str());
        Array<FlexPath*> paths = {};
        read_back.cell_array[0]->get_flexpaths(true, -1, false, 0, paths);
        CHECK_EQ(paths.count, (uint64_t)1);
        if (paths.count > 0) {
            CHECK_CLOSE(2 * paths[0]->elements[0].half_width_and_offset[0].u, 2, 1e-9);
        }
        free_flexpath_array(paths);
        remove_file(filename);
        read_back.free_all();
        library.free_all();
    }

    {
        Library library = {};
        library.init("LIB", 1e-6, 1e-9);
        Cell* cell = new_cell(library, "path_test");
        RobustPath* path = new_robustpath(Vec2{0, 0}, 1, 2, 0, 1e-2, 1000, tag(0, 0));
        path->simple_path = true;
        path->segment(Vec2{10, 0}, NULL, NULL, false);
        add_robustpath(cell, path);

        const std::string filename = temp_path(".oas");
        CHECK(library.write_oas(filename.c_str(), 0, 6, 0) == ErrorCode::NoError);
        Library read_back = read_oas(filename.c_str());
        Array<FlexPath*> paths = {};
        read_back.cell_array[0]->get_flexpaths(true, -1, false, 0, paths);
        CHECK_EQ(paths.count, (uint64_t)1);
        if (paths.count > 0) {
            CHECK_CLOSE(2 * paths[0]->elements[0].half_width_and_offset[0].u, 2, 1e-9);
        }
        free_flexpath_array(paths);
        remove_file(filename);
        read_back.free_all();
        library.free_all();
    }
}

TEST(write_min_length_path) {
    const std::string source_name = std::string(GDSTK_TESTS_DIR) + "/min_length_path.oas";
    Library source = read_oas(source_name.c_str());
    CHECK_EQ(source.cell_array.count, (uint64_t)1);
    if (source.cell_array.count == 0) return;
    Array<FlexPath*> source_paths = {};
    Array<RobustPath*> source_robustpaths = {};
    source.cell_array[0]->get_flexpaths(true, -1, false, 0, source_paths);
    source.cell_array[0]->get_robustpaths(true, -1, false, 0, source_robustpaths);
    CHECK(source_paths.count + source_robustpaths.count > 0);

    const std::string gds_name = temp_path(".gds");
    const std::string oas_name = temp_path(".oas");
    CHECK(source.write_gds(gds_name.c_str(), 0, NULL) == ErrorCode::NoError);
    CHECK(source.write_oas(oas_name.c_str(), 0, 6, 0) == ErrorCode::NoError);

    Library gds_lib = read_gds(gds_name.c_str());
    Library oas_lib = read_oas(oas_name.c_str());
    CHECK(gds_lib.cell_array.count > 0);
    CHECK(oas_lib.cell_array.count > 0);

    // Spines must survive the round-trip unchanged.
    if (source_paths.count > 0 && gds_lib.cell_array.count > 0) {
        Array<FlexPath*> paths = {};
        gds_lib.cell_array[0]->get_flexpaths(true, -1, false, 0, paths);
        CHECK_EQ(paths.count, source_paths.count);
        for (uint64_t i = 0; i < paths.count && i < source_paths.count; i++) {
            Array<Vec2>& expected = source_paths[i]->spine.point_array;
            Array<Vec2>& actual = paths[i]->spine.point_array;
            CHECK_EQ(actual.count, expected.count);
            for (uint64_t j = 0; j < actual.count && j < expected.count; j++) {
                CHECK_VEC2_CLOSE(actual[j], expected[j].x, expected[j].y, 1e-9);
            }
        }
        free_flexpath_array(paths);
    }

    free_flexpath_array(source_paths);
    free_robustpath_array(source_robustpaths);
    remove_file(gds_name);
    remove_file(oas_name);
    oas_lib.free_all();
    gds_lib.free_all();
    source.free_all();
}

TEST(empty_path_warning) {
    for (int simple = 1; simple >= 0; simple--) {
        Library library = {};
        library.init("test", 1e-6, 1e-9);
        const double tolerance = library.precision / library.unit;

        FlexPath* path = new_flexpath(Vec2{0, 0}, 1, 0.01, 0, tolerance, tag(0, 0));
        path->simple_path = simple != 0;
        path->segment(Vec2{0.5 * tolerance, 0}, NULL, NULL, false);

        Cell* cell = new_cell(library, "top");
        add_flexpath(cell, path);

        const std::string gds_name = temp_path(".gds");
        const std::string oas_name = temp_path(".oas");
        const ErrorCode gds_code = library.write_gds(gds_name.c_str(), 0, NULL);
        const ErrorCode oas_code = library.write_oas(oas_name.c_str(), 0, 6, 0);
        if (simple) {
            CHECK(gds_code == ErrorCode::NoError);
            CHECK(oas_code == ErrorCode::NoError);
        } else {
            CHECK(gds_code == ErrorCode::EmptyPath);
            CHECK(oas_code == ErrorCode::EmptyPath);
        }

        remove_file(gds_name);
        remove_file(oas_name);
        library.free_all();
    }
}

TEST_MAIN("library")
