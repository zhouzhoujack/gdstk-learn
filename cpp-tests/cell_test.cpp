/*
Copyright 2020 Lucas Heitzmann Gabrielli.
This file is part of gdstk, distributed under the terms of the
Boost Software License - Version 1.0.  See the accompanying
LICENSE file or <http://www.boost.org/LICENSE_1_0.txt>
*/

// C++ port of tests/cell_test.py.
//
// Not ported: test_filter and test_area, which are implemented in the Python
// wrapper only (there is no Cell::filter or Cell::area in the C++ API).

#include <math.h>

#include "test_helpers.hpp"

using namespace gdstk;
using namespace helpers;

namespace {

struct Tree {
    Cell* c3;
    Cell* c2;
    Cell* c1;
};

// Builds the same hierarchy used by the Python fixture:
//   c1: polygon (0,0),(0,1),(1,0) tag (0,0) and label "label1" at (0,0) layer 11
//   c2: label "label2" at (2,1) layer 12, polygon tag (1,1), reference to c1
//   c3: reference to c2 repeated 3x2 with spacing (3,3)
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

TEST(Cell, add_element) {
    Polygon p = {};
    p.point_array = make_array<Vec2>({{0, 0}, {1, 0}, {0, 1}});
    Label l = {};
    l.init("label");

    Cell* cell = new_cell("c_add_element");
    cell->polygon_array.append(&p);
    cell->label_array.append(&l);
    cell->polygon_array.append(&p);

    EXPECT_EQ(cell->polygon_array.count, (uint64_t)2);
    EXPECT_TRUE(cell->polygon_array[0] == &p);
    EXPECT_TRUE(cell->polygon_array[1] == &p);
    EXPECT_EQ(cell->label_array.count, (uint64_t)1);
    EXPECT_TRUE(cell->label_array[0] == &l);

    cell->polygon_array.clear();
    cell->label_array.clear();
    p.clear();
    l.clear();
    free_allocation(cell->name);
    free_allocation(cell);
}

TEST(Cell, copy) {
    Polygon* p = (Polygon*)allocate_clear(sizeof(Polygon));
    *p = rectangle(Vec2{0, 0}, Vec2{1, 1}, tag(0, 0));
    Label* lbl = (Label*)allocate_clear(sizeof(Label));
    lbl->init("label");
    Cell* ref_cell = new_cell("ref");
    Polygon* rect = (Polygon*)allocate_clear(sizeof(Polygon));
    *rect = rectangle(Vec2{-1, -1}, Vec2{-2, -2}, tag(0, 0));
    add_polygon(ref_cell, *rect);
    free_allocation(rect);
    Reference* ref = (Reference*)allocate_clear(sizeof(Reference));
    ref->init(ref_cell);

    Cell* cell = new_cell("original");
    cell->polygon_array.append(p);
    cell->label_array.append(lbl);
    cell->reference_array.append(ref);

    Cell shallow = {};
    shallow.copy_from(*cell, "copy_0", false);
    EXPECT_EQ(shallow.polygon_array.count, cell->polygon_array.count);
    EXPECT_TRUE(shallow.polygon_array[0] == p);
    EXPECT_EQ(shallow.label_array.count, cell->label_array.count);
    EXPECT_TRUE(shallow.label_array[0] == lbl);
    EXPECT_EQ(shallow.reference_array.count, cell->reference_array.count);
    EXPECT_TRUE(shallow.reference_array[0] == ref);

    Cell deep = {};
    deep.copy_from(*cell, "copy_1", true);
    EXPECT_EQ(deep.polygon_array.count, cell->polygon_array.count);
    EXPECT_TRUE(deep.polygon_array[0] != p);
    EXPECT_EQ(deep.label_array.count, cell->label_array.count);
    EXPECT_TRUE(deep.label_array[0] != lbl);
    EXPECT_EQ(deep.reference_array.count, cell->reference_array.count);
    EXPECT_TRUE(deep.reference_array[0] != ref);
    EXPECT_TRUE(deep.reference_array[0]->cell == ref->cell);

    shallow.clear();  // Does not own its elements.
    deep.free_all();
    EXPECT_EQ(deep.polygon_array.count, (uint64_t)0);

    free_cell(ref_cell);
    free_cell(cell);
}

TEST(Cell, copy_transform) {
    Cell* ref_cell1 = new_cell("Reference 1");
    Array<Polygon*> text_polygons = {};
    text("F.", 10, Vec2{0, 0}, false, tag(0, 0), text_polygons);
    take_polygons(ref_cell1, text_polygons);

    Label label = {};
    label.init("LaBeL");
    label.origin = Vec2{2.4, 8.7};
    label.anchor = Anchor::S;
    add_label(ref_cell1, label);

    FlexPath* flexpath = new_flexpath(Vec2{8, 4}, 1, 1, 0, 1e-2, tag(3, 0));
    flexpath->simple_path = true;
    flexpath->scale_width = true;  // Python default
    flexpath->arc(2, 2, 0, 0.5 * M_PI, 0, NULL, NULL);
    add_flexpath(ref_cell1, flexpath);

    RobustPath* robustpath = new_robustpath(Vec2{7.5, 7}, 1, 1, 0, 1e-2, 1000, tag(4, 0));
    robustpath->simple_path = true;
    robustpath->scale_width = true;  // Python default
    Array<Vec2> bezier_points = make_array<Vec2>({{-2, 1}, {-2, 3}, {0, 4}, {0, 6}, {-3, 6}});
    robustpath->bezier(bezier_points, NULL, NULL, true);
    bezier_points.clear();
    add_robustpath(ref_cell1, robustpath);

    Cell* ref_cell2 = new_cell("Reference 2");
    Array<Polygon*> caret_polygons = {};
    text("^", 10, Vec2{0, 5}, false, tag(1, 0), caret_polygons);
    take_polygons(ref_cell2, caret_polygons);

    Reference ref1 = {};
    ref1.init(ref_cell1);
    add_reference(ref_cell2, ref1);

    Cell* cell = new_cell("Original cell");
    Polygon rect = rectangle(Vec2{-1, -0.5}, Vec2{1, 0.5}, tag(2, 0));
    add_polygon(cell, rect);

    Reference ref2 = {};
    ref2.init(ref_cell2);
    add_reference(cell, ref2);

    Reference ref3 = {};
    ref3.init(ref_cell1);
    ref3.origin = Vec2{10, 7};
    ref3.rotation = 0.25 * M_PI;
    ref3.magnification = 0.5;
    ref3.x_reflection = true;
    add_reference(cell, ref3);

    Reference ref4 = {};
    ref4.init(ref_cell1);
    ref4.origin = Vec2{-7, 15};
    ref4.rotation = -M_PI / 3;
    ref4.magnification = 0.5;
    ref4.x_reflection = true;
    ref4.repetition.type = RepetitionType::Rectangular;
    ref4.repetition.columns = 3;
    ref4.repetition.rows = 2;
    ref4.repetition.spacing = Vec2{5, 4};
    ref4.repetition.transform(1, true, ref4.rotation);
    add_reference(cell, ref4);

    Reference ref5 = {};
    ref5.init(ref_cell2);
    ref5.origin = Vec2{-7, 23};
    ref5.rotation = M_PI / 3;
    ref5.magnification = 0.5;
    ref5.x_reflection = true;
    ref5.repetition.type = RepetitionType::Rectangular;
    ref5.repetition.columns = 3;
    ref5.repetition.rows = 2;
    ref5.repetition.spacing = Vec2{5, 8};
    ref5.repetition.transform(1, true, ref5.rotation);
    add_reference(cell, ref5);

    Cell cell_copy = {};
    cell_copy.copy_from(*cell, "Cell.copy", true);
    transform_cell(&cell_copy, 2, true, 0.5 * M_PI, Vec2{-10, -10});

    Array<Reference*> removed = {};
    cell_copy.flatten(true, removed);
    free_reference_array(removed);

    // Paths become polygons when the library is written, so compare the same
    // representation here.
    add_path_polygons(&cell_copy);

    Cell* proof = proof_cell("Cell.copy");
    EXPECT_EQ(cell_copy.polygon_array.count, proof->polygon_array.count);
    EXPECT_SAME_SHAPE(cell_copy.polygon_array, proof->polygon_array);

    cell_copy.free_all();
    free_cell(cell);
    free_cell(ref_cell2);
    free_cell(ref_cell1);
}

TEST(Cell, remove) {
    Tree tree = make_tree();
    Polygon* p1 = tree.c1->polygon_array[0];
    Label* l1 = tree.c1->label_array[0];

    EXPECT_TRUE(tree.c1->polygon_array.remove_item(p1));
    EXPECT_EQ(tree.c1->polygon_array.count, (uint64_t)0);
    EXPECT_EQ(tree.c1->label_array.count, (uint64_t)1);

    EXPECT_TRUE(!tree.c1->polygon_array.remove_item(p1));
    EXPECT_TRUE(tree.c1->label_array.remove_item(l1));
    EXPECT_EQ(tree.c1->polygon_array.count, (uint64_t)0);
    EXPECT_EQ(tree.c1->label_array.count, (uint64_t)0);

    free_tree(tree);
}

TEST(Cell, remap) {
    Tree tree = make_tree();

    TagMap map = {};
    map.set(tag(0, 0), tag(10, 10));
    map.set(tag(12, 0), tag(0, 12));

    tree.c2->remap_tags(map);

    EXPECT_EQ(get_layer(tree.c1->label_array[0]->tag), 11);
    EXPECT_EQ(get_type(tree.c1->label_array[0]->tag), 0);
    EXPECT_EQ(get_layer(tree.c1->polygon_array[0]->tag), 0);
    EXPECT_EQ(get_type(tree.c1->polygon_array[0]->tag), 0);
    EXPECT_EQ(get_layer(tree.c2->label_array[0]->tag), 0);
    EXPECT_EQ(get_type(tree.c2->label_array[0]->tag), 12);
    EXPECT_EQ(get_layer(tree.c2->polygon_array[0]->tag), 1);
    EXPECT_EQ(get_type(tree.c2->polygon_array[0]->tag), 1);

    tree.c1->remap_tags(map);
    EXPECT_EQ(get_layer(tree.c1->label_array[0]->tag), 11);
    EXPECT_EQ(get_type(tree.c1->label_array[0]->tag), 0);
    EXPECT_EQ(get_layer(tree.c1->polygon_array[0]->tag), 10);
    EXPECT_EQ(get_type(tree.c1->polygon_array[0]->tag), 10);

    map.clear();
    free_tree(tree);
}

TEST(Cell, flatten) {
    Tree tree = make_tree();
    Array<Reference*> removed = {};
    tree.c3->flatten(true, removed);
    free_reference_array(removed);

    EXPECT_EQ(tree.c3->polygon_array.count, (uint64_t)12);
    for (uint64_t i = 0; i < tree.c3->polygon_array.count; i++) {
        const Tag tag_ = tree.c3->polygon_array[i]->tag;
        EXPECT_TRUE(get_layer(tag_) == 0 || get_layer(tag_) == 1);
        EXPECT_EQ(get_layer(tag_), get_type(tag_));
    }
    EXPECT_EQ(tree.c3->label_array.count, (uint64_t)12);

    free_tree(tree);
}

TEST(Cell, bb) {
    Tree tree = make_tree();
    Vec2 min, max;

    tree.c3->bounding_box(min, max);
    EXPECT_VEC2_NEAR(min, 0, 0, 1e-9);
    EXPECT_VEC2_NEAR(max, 8, 4, 1e-9);

    Polygon p2 = {};
    p2.tag = tag(2, 2);
    p2.point_array = make_array<Vec2>({{-1, 2}, {-1, 1}, {0, 2}});
    add_polygon(tree.c2, p2);
    tree.c3->bounding_box(min, max);
    EXPECT_VEC2_NEAR(min, -1, 0, 1e-9);
    EXPECT_VEC2_NEAR(max, 8, 5, 1e-9);

    Polygon p1 = {};
    p1.tag = tag(3, 3);
    p1.point_array = make_array<Vec2>({{0, 3}, {0, 2}, {1, 3}});
    add_polygon(tree.c1, p1);
    tree.c3->bounding_box(min, max);
    EXPECT_VEC2_NEAR(min, -1, 0, 1e-9);
    EXPECT_VEC2_NEAR(max, 8, 6, 1e-9);

    free_tree(tree);
}

TEST(Cell, bb_label_repetition) {
    Label* label = (Label*)allocate_clear(sizeof(Label));
    label->init("label");
    label->origin = Vec2{1, 2};
    label->repetition.type = RepetitionType::ExplicitX;
    label->repetition.coords = make_array<double>({1, 3, -2});

    Cell* cell_a = new_cell("A");
    cell_a->label_array.append(label);
    Vec2 min, max;
    cell_a->bounding_box(min, max);
    EXPECT_VEC2_NEAR(min, -1, 2, 1e-9);
    EXPECT_VEC2_NEAR(max, 4, 2, 1e-9);

    Reference* ref = (Reference*)allocate_clear(sizeof(Reference));
    ref->init(cell_a);
    ref->repetition.type = RepetitionType::ExplicitY;
    ref->repetition.coords = make_array<double>({-1, 2, -4});

    Cell* cell_b = new_cell("B");
    cell_b->reference_array.append(ref);
    cell_b->bounding_box(min, max);
    EXPECT_VEC2_NEAR(min, -1, -2, 1e-9);
    EXPECT_VEC2_NEAR(max, 4, 4, 1e-9);

    ref->rotation = 0.25 * M_PI;
    Vec2 a = cplx_mul(Vec2{-1, 2}, cplx_from_angle(0.25 * M_PI));
    Vec2 b = cplx_mul(Vec2{4, 2}, cplx_from_angle(0.25 * M_PI));
    cell_b->bounding_box(min, max);
    EXPECT_VEC2_NEAR(min, a.x, a.y - 4, 1e-9);
    EXPECT_VEC2_NEAR(max, b.x, b.y + 2, 1e-9);

    free_cell(cell_b);
    free_cell(cell_a);
}

TEST(Cell, bb_polygon_repetition) {
    Polygon* polygon = (Polygon*)allocate_clear(sizeof(Polygon));
    *polygon = rectangle(Vec2{0, 0}, Vec2{1, 1}, tag(0, 0));
    polygon->repetition.type = RepetitionType::ExplicitX;
    polygon->repetition.coords = make_array<double>({1, 3, -2});

    Cell* cell_c = new_cell("C");
    cell_c->polygon_array.append(polygon);
    Vec2 min, max;
    cell_c->bounding_box(min, max);
    EXPECT_VEC2_NEAR(min, -2, 0, 1e-9);
    EXPECT_VEC2_NEAR(max, 4, 1, 1e-9);

    Reference* ref = (Reference*)allocate_clear(sizeof(Reference));
    ref->init(cell_c);
    ref->repetition.type = RepetitionType::ExplicitY;
    ref->repetition.coords = make_array<double>({-1, 2, -4});

    Cell* cell_d = new_cell("D");
    cell_d->reference_array.append(ref);
    cell_d->bounding_box(min, max);
    EXPECT_VEC2_NEAR(min, -2, -4, 1e-9);
    EXPECT_VEC2_NEAR(max, 4, 3, 1e-9);

    ref->rotation = 0.25 * M_PI;
    Vec2 a = cplx_mul(Vec2{-2, 1}, cplx_from_angle(0.25 * M_PI));
    Vec2 b = cplx_mul(Vec2{-2, 0}, cplx_from_angle(0.25 * M_PI));
    Vec2 c = cplx_mul(Vec2{4, 0}, cplx_from_angle(0.25 * M_PI));
    Vec2 d = cplx_mul(Vec2{4, 1}, cplx_from_angle(0.25 * M_PI));
    cell_d->bounding_box(min, max);
    EXPECT_VEC2_NEAR(min, a.x, b.y - 4, 1e-9);
    EXPECT_VEC2_NEAR(max, c.x, d.y + 2, 1e-9);

    free_cell(cell_d);
    free_cell(cell_c);
}

TEST(Cell, bb_flexpath_repetition) {
    FlexPath* path = new_flexpath(Vec2{0.5, 0}, 1, 1, 0, 1e-2, tag(0, 0));
    path->segment(Vec2{0.5, 1}, NULL, NULL, false);
    path->repetition.type = RepetitionType::ExplicitX;
    path->repetition.coords = make_array<double>({1, 3, -2});

    Cell* cell_e = new_cell("E");
    cell_e->flexpath_array.append(path);
    Vec2 min, max;
    cell_e->bounding_box(min, max);
    EXPECT_VEC2_NEAR(min, -2, 0, 1e-9);
    EXPECT_VEC2_NEAR(max, 4, 1, 1e-9);

    Reference* ref = (Reference*)allocate_clear(sizeof(Reference));
    ref->init(cell_e);
    ref->repetition.type = RepetitionType::ExplicitY;
    ref->repetition.coords = make_array<double>({-1, 2, -4});

    Cell* cell_f = new_cell("F");
    cell_f->reference_array.append(ref);
    cell_f->bounding_box(min, max);
    EXPECT_VEC2_NEAR(min, -2, -4, 1e-9);
    EXPECT_VEC2_NEAR(max, 4, 3, 1e-9);

    ref->rotation = 0.25 * M_PI;
    Vec2 a = cplx_mul(Vec2{-2, 1}, cplx_from_angle(0.25 * M_PI));
    Vec2 b = cplx_mul(Vec2{-2, 0}, cplx_from_angle(0.25 * M_PI));
    Vec2 c = cplx_mul(Vec2{4, 0}, cplx_from_angle(0.25 * M_PI));
    Vec2 d = cplx_mul(Vec2{4, 1}, cplx_from_angle(0.25 * M_PI));
    cell_f->bounding_box(min, max);
    EXPECT_VEC2_NEAR(min, a.x, b.y - 4, 1e-9);
    EXPECT_VEC2_NEAR(max, c.x, d.y + 2, 1e-9);

    free_cell(cell_f);
    free_cell(cell_e);
}

TEST(Cell, bb_robustpath_repetition) {
    RobustPath* path = new_robustpath(Vec2{0, 0.5}, 1, 1, 0, 1e-2, 1000, tag(0, 0));
    path->segment(Vec2{1, 0.5}, NULL, NULL, false);
    path->repetition.type = RepetitionType::ExplicitX;
    path->repetition.coords = make_array<double>({1, 3, -2});

    Cell* cell_g = new_cell("G");
    cell_g->robustpath_array.append(path);
    Vec2 min, max;
    cell_g->bounding_box(min, max);
    EXPECT_VEC2_NEAR(min, -2, 0, 1e-9);
    EXPECT_VEC2_NEAR(max, 4, 1, 1e-9);

    Reference* ref = (Reference*)allocate_clear(sizeof(Reference));
    ref->init(cell_g);
    ref->repetition.type = RepetitionType::ExplicitY;
    ref->repetition.coords = make_array<double>({-1, 2, -4});

    Cell* cell_h = new_cell("H");
    cell_h->reference_array.append(ref);
    cell_h->bounding_box(min, max);
    EXPECT_VEC2_NEAR(min, -2, -4, 1e-9);
    EXPECT_VEC2_NEAR(max, 4, 3, 1e-9);

    ref->rotation = 0.25 * M_PI;
    Vec2 a = cplx_mul(Vec2{-2, 1}, cplx_from_angle(0.25 * M_PI));
    Vec2 b = cplx_mul(Vec2{-2, 0}, cplx_from_angle(0.25 * M_PI));
    Vec2 c = cplx_mul(Vec2{4, 0}, cplx_from_angle(0.25 * M_PI));
    Vec2 d = cplx_mul(Vec2{4, 1}, cplx_from_angle(0.25 * M_PI));
    cell_h->bounding_box(min, max);
    EXPECT_VEC2_NEAR(min, a.x, b.y - 4, 1e-9);
    EXPECT_VEC2_NEAR(max, c.x, d.y + 2, 1e-9);

    free_cell(cell_h);
    free_cell(cell_g);
}

TEST(Cell, get_polygons_depth) {
    Tree tree = make_tree();

    Array<Polygon*> polygons = {};
    tree.c3->get_polygons(true, false, -1, false, 0, polygons);
    EXPECT_EQ(polygons.count, (uint64_t)12);
    free_polygon_array(polygons);

    tree.c3->get_polygons(true, false, 0, false, 0, polygons);
    EXPECT_EQ(polygons.count, (uint64_t)0);
    free_polygon_array(polygons);

    tree.c3->get_polygons(true, false, 1, false, 0, polygons);
    EXPECT_EQ(polygons.count, (uint64_t)6);
    free_polygon_array(polygons);

    free_tree(tree);
}

TEST(Cell, get_polygons_filter) {
    Tree tree = make_tree();
    Array<Polygon*> polygons = {};

    tree.c3->get_polygons(true, false, -1, true, tag(0, 0), polygons);
    EXPECT_EQ(polygons.count, (uint64_t)6);
    free_polygon_array(polygons);

    tree.c3->get_polygons(true, false, -1, true, tag(1, 1), polygons);
    EXPECT_EQ(polygons.count, (uint64_t)6);
    free_polygon_array(polygons);

    tree.c3->get_polygons(true, false, -1, true, tag(0, 1), polygons);
    EXPECT_EQ(polygons.count, (uint64_t)0);
    free_polygon_array(polygons);

    tree.c3->get_polygons(true, false, -1, true, tag(1, 0), polygons);
    EXPECT_EQ(polygons.count, (uint64_t)0);
    free_polygon_array(polygons);

    free_tree(tree);
}

TEST(Cell, get_paths) {
    Tree tree = make_tree();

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
    tree.c3->get_flexpaths(true, -1, false, 0, flexpaths);
    tree.c3->get_robustpaths(true, -1, false, 0, robustpaths);
    EXPECT_EQ(flexpaths.count + robustpaths.count, (uint64_t)12);
    for (uint64_t i = 0; i < flexpaths.count; i++) EXPECT_EQ(flexpaths[i]->num_elements, 2);
    for (uint64_t i = 0; i < robustpaths.count; i++) EXPECT_EQ(robustpaths[i]->num_elements, 2);
    free_flexpath_array(flexpaths);
    free_robustpath_array(robustpaths);

    tree.c3->get_flexpaths(true, 1, false, 0, flexpaths);
    tree.c3->get_robustpaths(true, 1, false, 0, robustpaths);
    EXPECT_EQ(flexpaths.count + robustpaths.count, (uint64_t)6);
    free_flexpath_array(flexpaths);
    free_robustpath_array(robustpaths);

    tree.c3->get_flexpaths(true, 1, true, tag(1, 3), flexpaths);
    tree.c3->get_robustpaths(true, 1, true, tag(1, 3), robustpaths);
    EXPECT_EQ(flexpaths.count + robustpaths.count, (uint64_t)6);
    for (uint64_t i = 0; i < robustpaths.count; i++) EXPECT_EQ(robustpaths[i]->num_elements, 1);
    free_flexpath_array(flexpaths);
    free_robustpath_array(robustpaths);

    free_tree(tree);
}

TEST(Cell, get_labels) {
    Tree tree = make_tree();
    Array<Label*> labels = {};

    tree.c3->get_labels(true, -1, false, 0, labels);
    EXPECT_EQ(labels.count, (uint64_t)12);
    free_label_array(labels);

    tree.c3->get_labels(true, 1, false, 0, labels);
    EXPECT_EQ(labels.count, (uint64_t)6);
    free_label_array(labels);

    tree.c3->get_labels(true, 1, true, tag(11, 0), labels);
    EXPECT_EQ(labels.count, (uint64_t)0);
    free_label_array(labels);

    tree.c3->get_labels(true, 2, true, tag(11, 0), labels);
    EXPECT_EQ(labels.count, (uint64_t)6);
    free_label_array(labels);

    free_tree(tree);
}
