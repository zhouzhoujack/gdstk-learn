/*
Copyright 2020 Lucas Heitzmann Gabrielli.
This file is part of gdstk, distributed under the terms of the
Boost Software License - Version 1.0.  See the accompanying
LICENSE file or <http://www.boost.org/LICENSE_1_0.txt>
*/

// C++ port of tests/reference_test.py.
//
// The GDS array round-trip test is ported with a reduced parameter set (a few
// representative grid/rotation/reflection combinations) to keep the suite
// fast, while still exercising rectangular and regular repetitions.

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

void check_string(const PropertyValue* value, const char* expected, uint64_t count,
                  const char* file, int line) {
    if (value == NULL) {
        ADD_FAILURE_AT(file, line) << "expected a property value, got NULL";
        return;
    }
    if (value->type != PropertyType::String || value->count != count ||
        memcmp(value->bytes, expected, count) != 0) {
        ADD_FAILURE_AT(file, line) << "string value mismatch, expected \"" << expected << "\"";
    }
}

#define EXPECT_STRING(value, expected, count) \
    check_string((value), (expected), (count), __FILE__, __LINE__)

struct Tree {
    Cell* c3;
    Cell* c2;
    Cell* c1;
};

Tree make_tree() {
    Tree tree = {};

    Polygon p1 = {};
    p1.tag = tag(0, 0);
    p1.point_array = make_array<Vec2>({{0, 0}, {0, 1}, {1, 0}});
    Label l1 = {};
    l1.init("label1");
    l1.origin = Vec2{0, 0};
    l1.tag = tag(11, 0);

    tree.c1 = new_cell("tree1");
    add_polygon(tree.c1, p1);
    add_label(tree.c1, l1);

    Polygon p2 = {};
    p2.tag = tag(1, 1);
    p2.point_array = make_array<Vec2>({{2, 0}, {2, 1}, {1, 0}});
    Label l2 = {};
    l2.init("label2");
    l2.origin = Vec2{2, 1};
    l2.tag = tag(12, 0);

    tree.c2 = new_cell("tree2");
    add_label(tree.c2, l2);
    add_polygon(tree.c2, p2);

    Reference c1_ref = {};
    c1_ref.init(tree.c1);
    add_reference(tree.c2, c1_ref);

    Reference c2_ref = {};
    c2_ref.init(tree.c2);
    c2_ref.repetition.type = RepetitionType::Rectangular;
    c2_ref.repetition.columns = 3;
    c2_ref.repetition.rows = 2;
    c2_ref.repetition.spacing = Vec2{3, 3};

    tree.c3 = new_cell("tree3");
    add_reference(tree.c3, c2_ref);
    return tree;
}

void free_tree(Tree& tree) {
    free_cell(tree.c3);
    free_cell(tree.c2);
    free_cell(tree.c1);
}

}  // namespace

TEST(Reference, noreference) {
    Reference* ref = (Reference*)allocate_clear(sizeof(Reference));
    ref->init("ca_noreference");
    ref->origin = Vec2{1, -1};
    ref->rotation = 0.5 * M_PI;
    ref->magnification = 2.1;
    ref->x_reflection = true;

    EXPECT_TRUE(ref->type == ReferenceType::Name);
    EXPECT_STREQ(ref->name, "ca_noreference");
    Vec2 min, max;
    ref->bounding_box(min, max);
    EXPECT_TRUE(min.x > max.x);
    EXPECT_VEC2(ref->origin, 1, -1);
    EXPECT_NEAR(ref->rotation, 0.5 * M_PI, 1e-15);
    EXPECT_NEAR(ref->magnification, 2.1, 1e-15);
    EXPECT_TRUE(ref->x_reflection);

    ref->clear();
    free_allocation(ref);
}

TEST(Reference, x_reflection) {
    Cell* cell = new_cell("test");
    Reference* ref = (Reference*)allocate_clear(sizeof(Reference));
    ref->init(cell);
    EXPECT_TRUE(!ref->x_reflection);

    ref->x_reflection = true;
    EXPECT_TRUE(ref->x_reflection);

    ref->x_reflection = false;
    EXPECT_TRUE(!ref->x_reflection);

    ref->clear();
    free_allocation(ref);
    free_cell(cell);
}

TEST(Reference, empty) {
    Cell* cell = new_cell("ca_empty");
    Reference* ref = (Reference*)allocate_clear(sizeof(Reference));
    ref->init(cell);
    ref->origin = Vec2{1, -1};
    ref->rotation = 0.5 * M_PI;
    ref->magnification = 2;
    ref->x_reflection = true;
    ref->repetition.type = RepetitionType::Rectangular;
    ref->repetition.columns = 2;
    ref->repetition.rows = 3;
    ref->repetition.spacing = Vec2{3, 2};

    EXPECT_TRUE(ref->type == ReferenceType::Cell);
    EXPECT_TRUE(ref->cell == cell);
    Vec2 min, max;
    ref->bounding_box(min, max);
    EXPECT_TRUE(min.x > max.x);

    ref->clear();
    free_allocation(ref);
    free_cell(cell);
}

TEST(Reference, notempty) {
    Cell* cell = new_cell("ca_notempty");
    Reference* ref = (Reference*)allocate_clear(sizeof(Reference));
    ref->init(cell);
    ref->origin = Vec2{0, 0};
    ref->rotation = 0.5 * M_PI;
    ref->magnification = 2;
    ref->x_reflection = true;
    ref->repetition.type = RepetitionType::Rectangular;
    ref->repetition.columns = 2;
    ref->repetition.rows = 3;
    ref->repetition.spacing = Vec2{3, 2};
    // Repetition vectors live in the parent frame: pre-transform them as the
    // Python wrapper does for references created with rotation/reflection.
    ref->repetition.transform(1, true, 0.5 * M_PI);

    add_polygon(cell, rectangle(Vec2{0, 0}, Vec2{1, 2}, tag(2, 3)));

    Vec2 min, max;
    ref->bounding_box(min, max);
    EXPECT_VEC2_NEAR(min, 0, 0, 1e-9);
    EXPECT_VEC2_NEAR(max, 8, 5, 1e-9);

    Cell* tmp = new_cell("TMP");
    tmp->reference_array.append(ref);
    Array<Reference*> removed = {};
    tmp->flatten(true, removed);
    free_reference_array(removed);

    Polygon r1 = rectangle(Vec2{0, 0}, Vec2{8, 2}, tag(0, 0));
    Polygon r2 = rectangle(Vec2{0, 3}, Vec2{8, 5}, tag(0, 0));
    Array<Polygon*> expected = {};
    expected.append(&r1);
    expected.append(&r2);
    EXPECT_SAME_SHAPE(tmp->polygon_array, expected);
    expected.clear();
    r1.clear();
    r2.clear();

    EXPECT_STREQ(cell->name, "ca_notempty");

    free_cell(tmp);
    free_cell(cell);
}

TEST(Reference, label_bounding_box) {
    Cell* cell = new_cell("CELL");
    Label* label = (Label*)allocate_clear(sizeof(Label));
    label->init("Label");
    label->origin = Vec2{2, 3};
    cell->label_array.append(label);

    Vec2 min, max;
    cell->bounding_box(min, max);
    EXPECT_VEC2_NEAR(min, 2, 3, 1e-12);
    EXPECT_VEC2_NEAR(max, 2, 3, 1e-12);

    Reference* ref = (Reference*)allocate_clear(sizeof(Reference));
    ref->init(cell);
    ref->origin = Vec2{-1, 1};
    ref->bounding_box(min, max);
    EXPECT_VEC2_NEAR(min, 1, 4, 1e-12);
    EXPECT_VEC2_NEAR(max, 1, 4, 1e-12);

    const double angle = 0.25 * M_PI;
    const double x = ref->origin.x + label->origin.x * cos(angle) - label->origin.y * sin(angle);
    const double y = ref->origin.y + label->origin.x * sin(angle) + label->origin.y * cos(angle);
    ref->rotation = angle;
    ref->bounding_box(min, max);
    EXPECT_VEC2_NEAR(min, x, y, 1e-12);
    EXPECT_VEC2_NEAR(max, x, y, 1e-12);

    ref->clear();
    free_allocation(ref);
    free_cell(cell);
}

TEST(Reference, copy_with_cell) {
    Cell* cell = new_cell("CELL");
    Reference* ref = (Reference*)allocate_clear(sizeof(Reference));
    ref->init(cell);

    Reference* ref_copy = (Reference*)allocate_clear(sizeof(Reference));
    ref_copy->copy_from(*ref);
    set_gds_property(ref_copy->properties, 101, "test", 4);

    EXPECT_STRING(get_gds_property(ref_copy->properties, 101), "test", 4);
    EXPECT_STREQ(ref_copy->cell->name, "CELL");

    ref_copy->clear();
    free_allocation(ref_copy);
    ref->clear();
    free_allocation(ref);
    free_cell(cell);
}

TEST(Reference, copy_with_rawcell) {
    RawCell* rawcell = (RawCell*)allocate_clear(sizeof(RawCell));
    rawcell->name = copy_string("CELL", NULL);

    Reference* ref = (Reference*)allocate_clear(sizeof(Reference));
    ref->init(rawcell);

    Reference* ref_copy = (Reference*)allocate_clear(sizeof(Reference));
    ref_copy->copy_from(*ref);
    set_gds_property(ref_copy->properties, 101, "test", 4);

    EXPECT_STRING(get_gds_property(ref_copy->properties, 101), "test", 4);
    EXPECT_STREQ(ref_copy->rawcell->name, "CELL");

    ref_copy->clear();
    free_allocation(ref_copy);
    ref->clear();
    free_allocation(ref);
    rawcell->clear();
    free_allocation(rawcell);
}

TEST(Reference, gds_array) {
    Library library = {};
    library.init("Library", 1e-6, 1e-9);
    Cell* ref_cell = new_cell(library, "Base");
    Array<Polygon*> text_polygons = {};
    text("F", 1, Vec2{0, 0}, false, tag(0, 0), text_polygons);
    take_polygons(ref_cell, text_polygons);

    const int column_options[] = {1, 3};
    const int row_options[] = {1, 3};
    const double dx_options[] = {-3, 0, 3};
    const double dy_options[] = {-4, 4};
    const int rotation_options[] = {-3, 0, 3};

    for (int rect = 1; rect >= 0; rect--) {
        for (int ci = 0; ci < 2; ci++) {
            for (int ri = 0; ri < 2; ri++) {
                const uint64_t columns = column_options[ci];
                const uint64_t rows = row_options[ri];
                if (columns * rows == 1) continue;
                for (int dxi = 0; dxi < 3; dxi++) {
                    for (int dyi = 0; dyi < 2; dyi++) {
                        for (int rti = 0; rti < 3; rti++) {
                            for (int refl = 1; refl >= 0; refl--) {
                                char name[128];
                                snprintf(name, sizeof(name),
                                         "%s_%" PRIu64 "_%" PRIu64 "_%g_%g_%d%s",
                                         rect ? "RECT" : "REGL", columns, rows, dx_options[dxi],
                                         dy_options[dyi], rotation_options[rti], refl ? "_X" : "");

                                Cell* cell = new_cell(library, name);
                                Reference* ref = (Reference*)allocate_clear(sizeof(Reference));
                                ref->init(ref_cell);
                                ref->origin = Vec2{-0.5, -1};
                                ref->rotation = 0.5 * M_PI * rotation_options[rti];
                                ref->x_reflection = refl != 0;
                                ref->repetition.type =
                                    rect ? RepetitionType::Rectangular : RepetitionType::Regular;
                                ref->repetition.columns = columns;
                                ref->repetition.rows = rows;
                                if (rect) {
                                    ref->repetition.spacing =
                                        Vec2{dx_options[dxi], dy_options[dyi]};
                                } else {
                                    ref->repetition.v1 = Vec2{dx_options[dxi], 0};
                                    ref->repetition.v2 = Vec2{0, dy_options[dyi]};
                                }
                                if (ref->rotation != 0 || ref->x_reflection) {
                                    ref->repetition.transform(1, ref->x_reflection, ref->rotation);
                                }
                                cell->reference_array.append(ref);
                            }
                        }
                    }
                }
            }
        }
    }

    const std::string filename = temp_path(".gds");
    EXPECT_TRUE(library.write_gds(filename.c_str(), 0, NULL) == ErrorCode::NoError);

    Library read_back = read_gds(filename.c_str());
    EXPECT_TRUE(read_back.cell_array.count == library.cell_array.count);

    uint64_t checked = 0;
    for (uint64_t i = 0; i < read_back.cell_array.count; i++) {
        Cell* cell = read_back.cell_array[i];
        if (cell->reference_array.count == 0) continue;
        EXPECT_EQ(cell->reference_array.count, (uint64_t)1);
        EXPECT_TRUE(cell->reference_array[0]->repetition.get_count() > 1);

        Cell* original = library.get_cell(cell->name);
        EXPECT_TRUE(original != NULL);
        if (original == NULL) continue;

        Array<Polygon*> polygons1 = {};
        Array<Polygon*> polygons2 = {};
        original->get_polygons(true, true, -1, false, 0, polygons1);
        cell->get_polygons(true, true, -1, false, 0, polygons2);
        EXPECT_EQ(polygons1.count, polygons2.count);
        EXPECT_SAME_SHAPE(polygons1, polygons2);
        free_polygon_array(polygons1);
        free_polygon_array(polygons2);
        checked++;
    }
    EXPECT_TRUE(checked > 0);

    remove_file(filename);
    read_back.free_all();
    library.free_all();
}

TEST(Reference, get_polygons_depth) {
    Tree tree = make_tree();
    Reference* ref = tree.c3->reference_array[0];
    Array<Polygon*> polygons = {};

    ref->get_polygons(true, true, -1, false, 0, polygons);
    EXPECT_EQ(polygons.count, (uint64_t)12);
    free_polygon_array(polygons);

    ref->get_polygons(true, true, 0, false, 0, polygons);
    EXPECT_EQ(polygons.count, (uint64_t)6);
    free_polygon_array(polygons);

    ref->get_polygons(true, true, 1, false, 0, polygons);
    EXPECT_EQ(polygons.count, (uint64_t)12);
    free_polygon_array(polygons);

    free_tree(tree);
}

TEST(Reference, get_polygons_filter) {
    Tree tree = make_tree();
    Reference* ref = tree.c3->reference_array[0];
    Array<Polygon*> polygons = {};

    ref->get_polygons(true, true, -1, true, tag(0, 0), polygons);
    EXPECT_EQ(polygons.count, (uint64_t)6);
    free_polygon_array(polygons);

    ref->get_polygons(true, true, -1, true, tag(1, 1), polygons);
    EXPECT_EQ(polygons.count, (uint64_t)6);
    free_polygon_array(polygons);

    ref->get_polygons(true, true, -1, true, tag(0, 1), polygons);
    EXPECT_EQ(polygons.count, (uint64_t)0);
    free_polygon_array(polygons);

    ref->get_polygons(true, true, -1, true, tag(1, 0), polygons);
    EXPECT_EQ(polygons.count, (uint64_t)0);
    free_polygon_array(polygons);

    free_tree(tree);
}

TEST(Reference, get_paths) {
    Tree tree = make_tree();
    Reference* ref = tree.c3->reference_array[0];

    const double widths[] = {0.1, 0.1};
    const double offsets[] = {0, 0};
    const Tag tags[] = {tag(0, 2), tag(1, 3)};
    FlexPath* flexpath = new_flexpath(Vec2{0, 0}, widths, offsets, 1e-2, tags, 2);
    flexpath->segment(Vec2{1, 1}, NULL, NULL, false);
    add_flexpath(tree.c1, flexpath);

    RobustPath* robustpath = new_robustpath(Vec2{0, 0}, widths, offsets, 1e-2, 1000, tags, 2);
    add_robustpath(tree.c2, robustpath);

    Array<FlexPath*> flexpaths = {};
    Array<RobustPath*> robustpaths = {};
    ref->get_flexpaths(true, -1, false, 0, flexpaths);
    ref->get_robustpaths(true, -1, false, 0, robustpaths);
    EXPECT_EQ(flexpaths.count + robustpaths.count, (uint64_t)12);
    for (uint64_t i = 0; i < flexpaths.count; i++) EXPECT_EQ(flexpaths[i]->num_elements, 2);
    for (uint64_t i = 0; i < robustpaths.count; i++) EXPECT_EQ(robustpaths[i]->num_elements, 2);
    free_flexpath_array(flexpaths);
    free_robustpath_array(robustpaths);

    ref->get_flexpaths(true, 0, false, 0, flexpaths);
    ref->get_robustpaths(true, 0, false, 0, robustpaths);
    EXPECT_EQ(flexpaths.count + robustpaths.count, (uint64_t)6);
    free_flexpath_array(flexpaths);
    free_robustpath_array(robustpaths);

    ref->get_flexpaths(true, 0, true, tag(1, 3), flexpaths);
    ref->get_robustpaths(true, 0, true, tag(1, 3), robustpaths);
    EXPECT_EQ(flexpaths.count + robustpaths.count, (uint64_t)6);
    for (uint64_t i = 0; i < robustpaths.count; i++) EXPECT_EQ(robustpaths[i]->num_elements, 1);
    free_flexpath_array(flexpaths);
    free_robustpath_array(robustpaths);

    free_tree(tree);
}

TEST(Reference, get_labels) {
    Tree tree = make_tree();
    Reference* ref = tree.c3->reference_array[0];
    Array<Label*> labels = {};

    ref->get_labels(true, -1, false, 0, labels);
    EXPECT_EQ(labels.count, (uint64_t)12);
    free_label_array(labels);

    ref->get_labels(true, 0, false, 0, labels);
    EXPECT_EQ(labels.count, (uint64_t)6);
    free_label_array(labels);

    ref->get_labels(true, 0, true, tag(11, 0), labels);
    EXPECT_EQ(labels.count, (uint64_t)0);
    free_label_array(labels);

    ref->get_labels(true, 1, true, tag(11, 0), labels);
    EXPECT_EQ(labels.count, (uint64_t)6);
    free_label_array(labels);

    free_tree(tree);
}
