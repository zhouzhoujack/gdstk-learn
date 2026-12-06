/*
Copyright 2020 Lucas Heitzmann Gabrielli.
This file is part of gdstk, distributed under the terms of the
Boost Software License - Version 1.0.  See the accompanying
LICENSE file or <http://www.boost.org/LICENSE_1_0.txt>
*/

// C++ port of tests/robustpath_test.py.
//
// The Python fixture builds its path with offset=0.2 for 2 elements, which the
// wrapper interprets as the separation between elements (offsets -0.1 and
// 0.1).  The same offsets are passed explicitly here.

#include <math.h>

#include "test_helpers.hpp"

using namespace gdstk;
using namespace helpers;

namespace {

RobustPath* copy_path(const RobustPath* source) {
    RobustPath* result = (RobustPath*)allocate_clear(sizeof(RobustPath));
    result->copy_from(*source);
    return result;
}

void collect_polygons(RobustPath* path, Array<Polygon*>& result) {
    path->to_polygons(false, 0, result);
}

// Builds the fixture used by the position/gradient/width/offset tests.
RobustPath* build_fixture_path() {
    const double widths[] = {0.1, 0};
    const double offsets[] = {0, 0};
    const Tag tags[] = {tag(0, 0), tag(0, 0)};
    RobustPath* path = new_robustpath(Vec2{-1, 0}, widths, offsets, 1e-4, 1000, tags, 2);

    // Linear width/offset changes along the segment, starting from the
    // current element values (as the Python wrapper does for plain numbers).
    Interpolation segment_widths[2] = {};
    segment_widths[0].type = InterpolationType::Linear;
    segment_widths[0].initial_value = path->elements[0].end_width;
    segment_widths[0].final_value = 0.2;
    segment_widths[1].type = InterpolationType::Linear;
    segment_widths[1].initial_value = path->elements[1].end_width;
    segment_widths[1].final_value = 0.1;

    Interpolation segment_offsets[2] = {};
    segment_offsets[0].type = InterpolationType::Linear;
    segment_offsets[0].initial_value = path->elements[0].end_offset;
    segment_offsets[0].final_value = -0.1;
    segment_offsets[1].type = InterpolationType::Linear;
    segment_offsets[1].initial_value = path->elements[1].end_offset;
    segment_offsets[1].final_value = 0.1;

    path->segment(Vec2{1, 1}, segment_widths, segment_offsets, false);

    Interpolation arc_widths[2] = {};
    arc_widths[0].type = InterpolationType::Constant;
    arc_widths[0].value = 0.15;
    arc_widths[1].type = InterpolationType::Constant;
    arc_widths[1].value = 0.15;

    Interpolation arc_offsets[2] = {};
    arc_offsets[0].type = InterpolationType::Constant;
    arc_offsets[0].value = -0.1;
    arc_offsets[1].type = InterpolationType::Smooth;
    arc_offsets[1].initial_value = path->elements[1].end_offset;
    arc_offsets[1].final_value = 0;

    path->arc(2, 2, 0.5 * M_PI, 0, 0, arc_widths, arc_offsets);
    return path;
}

}  // namespace

TEST(RobustPath, init) {
    RobustPath* path = new_robustpath(Vec2{0, 0}, 1, 2, 0, 1e-2, 1000, tag(0, 0));
    EXPECT_EQ(get_layer(path->elements[0].tag), 0);
    EXPECT_EQ(get_type(path->elements[0].tag), 0);
    EXPECT_NEAR(path->tolerance, 1e-2, 1e-15);
    EXPECT_EQ(path->max_evals, 1000);
    EXPECT_TRUE(!path->simple_path);
    EXPECT_TRUE(path->elements[0].end_type == EndType::Flush);
    EXPECT_EQ(path->num_elements, 1);
    EXPECT_EQ(path->subpath_array.count, 0);

    path->elements[0].tag = tag(1, 2);
    path->tolerance = 1e-3;
    path->max_evals = 10;
    path->simple_path = true;
    path->elements[0].end_type = EndType::Extended;
    path->elements[0].end_extensions = Vec2{1, 2};

    EXPECT_EQ(get_layer(path->elements[0].tag), 1);
    EXPECT_EQ(get_type(path->elements[0].tag), 2);
    EXPECT_NEAR(path->tolerance, 1e-3, 1e-15);
    EXPECT_EQ(path->max_evals, 10);
    EXPECT_TRUE(path->simple_path);
    EXPECT_TRUE(path->elements[0].end_type == EndType::Extended);
    EXPECT_VEC2(path->elements[0].end_extensions, 1, 2);
    path->clear();
    free_allocation(path);

    const double widths[] = {2, 2};
    const double offsets[] = {0, 0};
    const Tag tags[] = {tag(3, 4), tag(3, 5)};
    RobustPath* multi = new_robustpath(Vec2{0, 0}, widths, offsets, 1e-2, 1000, tags, 2);
    EXPECT_EQ(get_layer(multi->elements[0].tag), 3);
    EXPECT_EQ(get_type(multi->elements[0].tag), 4);
    EXPECT_EQ(get_layer(multi->elements[1].tag), 3);
    EXPECT_EQ(get_type(multi->elements[1].tag), 5);
    EXPECT_EQ(multi->num_elements, 2);
    EXPECT_EQ(multi->subpath_array.count, 0);
    multi->elements[0].tag = tag(5, 3);
    multi->elements[1].tag = tag(4, 2);
    EXPECT_EQ(get_layer(multi->elements[0].tag), 5);
    EXPECT_EQ(get_type(multi->elements[0].tag), 3);
    EXPECT_EQ(get_layer(multi->elements[1].tag), 4);
    EXPECT_EQ(get_type(multi->elements[1].tag), 2);
    multi->clear();
    free_allocation(multi);

    const double widths2[] = {2, 2};
    const double offsets2[] = {-1, 1};
    const Tag tags2[] = {tag(0, 0), tag(0, 0)};
    RobustPath* horizontal = new_robustpath(Vec2{1, 1}, widths2, offsets2, 1e-2, 1000, tags2, 2);
    horizontal->horizontal(10, NULL, NULL, false);
    EXPECT_EQ(get_layer(horizontal->elements[0].tag), 0);
    EXPECT_EQ(get_layer(horizontal->elements[1].tag), 0);
    EXPECT_EQ(get_type(horizontal->elements[0].tag), 0);
    EXPECT_EQ(get_type(horizontal->elements[1].tag), 0);
    EXPECT_EQ(horizontal->num_elements, 2);
    EXPECT_EQ(horizontal->subpath_array.count, 1);
    horizontal->clear();
    free_allocation(horizontal);

    const double widths3[] = {2, 2};
    const double offsets3[] = {-1, 1};
    const Tag tags3[] = {tag(3, 4), tag(3, 5)};
    RobustPath* tagged = new_robustpath(Vec2{0, -1}, widths3, offsets3, 1e-2, 1000, tags3, 2);
    EXPECT_EQ(get_layer(tagged->elements[0].tag), 3);
    EXPECT_EQ(get_type(tagged->elements[0].tag), 4);
    EXPECT_EQ(get_layer(tagged->elements[1].tag), 3);
    EXPECT_EQ(get_type(tagged->elements[1].tag), 5);
    EXPECT_EQ(tagged->num_elements, 2);
    tagged->clear();
    free_allocation(tagged);
}

TEST(RobustPath, transforms) {
    for (int scale_width = 1; scale_width >= 0; scale_width--) {
        const double widths[] = {0.1, 0.2};
        const double offsets[] = {-0.15, 0.15};
        const Tag tags[] = {tag(0, 0), tag(0, 0)};

        RobustPath* path0 = (RobustPath*)allocate_clear(sizeof(RobustPath));
        path0->init(Vec2{0, 0}, 2, widths, offsets, 1e-4, 1000, tags);
        path0->scale_width = scale_width != 0;
        path0->vertical(1, NULL, NULL, false);
        path0->horizontal(0.5, NULL, NULL, false);
        Interpolation turn_widths[2] = {};
        turn_widths[0].type = InterpolationType::Linear;
        turn_widths[0].initial_value = 0.1;
        turn_widths[0].final_value = 0.2;
        turn_widths[1].type = InterpolationType::Linear;
        turn_widths[1].initial_value = 0.2;
        turn_widths[1].final_value = 0.1;
        path0->turn(0.4, -M_PI, turn_widths, NULL);
        path0->segment(Vec2{-0.2, 0}, NULL, NULL, true);

        RobustPath* path1 = copy_path(path0);
        path1->mirror(Vec2{1.5, 0}, Vec2{0, 0});
        path1->elements[0].tag = tag(1, 1);
        path1->elements[1].tag = tag(1, 1);

        RobustPath* path2 = copy_path(path0);
        path2->mirror(Vec2{1.5, 0}, Vec2{1.5, 1});
        path2->elements[0].tag = tag(2, 2);
        path2->elements[1].tag = tag(2, 2);

        RobustPath* path3 = copy_path(path0);
        path3->scale(2, Vec2{3, 0});
        path3->elements[0].tag = tag(3, 3);
        path3->elements[1].tag = tag(3, 3);

        RobustPath* path4 = copy_path(path0);
        path4->scale(-2, Vec2{-1, 0});
        path4->elements[0].tag = tag(4, 4);
        path4->elements[1].tag = tag(4, 4);

        RobustPath* path5 = copy_path(path0);
        path5->rotate(0.5 * M_PI, Vec2{2, 1});
        path5->translate(Vec2{0.2, -0.3});
        path5->elements[0].tag = tag(5, 5);
        path5->elements[1].tag = tag(5, 5);

        RobustPath* paths[] = {path0, path1, path2, path3, path4, path5};
        Array<Polygon*> actual = {};
        for (int i = 0; i < 6; i++) collect_polygons(paths[i], actual);

        Cell* expected = proof_cell(scale_width ? "RobustPath:scale_width_True"
                                                : "RobustPath:scale_width_False");
        EXPECT_SAME_SHAPE(actual, expected->polygon_array);

        free_polygon_array(actual);
        for (int i = 0; i < 6; i++) {
            paths[i]->clear();
            free_allocation(paths[i]);
        }
    }
}

TEST(RobustPath, position) {
    RobustPath* path = build_fixture_path();
    const double s2 = sqrt(2.0);

    EXPECT_VEC2_NEAR(path->position(-0.1, true), -1, 0, 1e-9);
    EXPECT_VEC2_NEAR(path->position(0, true), -1, 0, 1e-9);
    EXPECT_VEC2_NEAR(path->position(0.5, true), 0, 0.5, 1e-9);
    EXPECT_VEC2_NEAR(path->position(1, true), 1, 1, 1e-9);
    EXPECT_VEC2_NEAR(path->position(1.5, true), 1 + s2, -1 + s2, 1e-9);
    EXPECT_VEC2_NEAR(path->position(2, true), 3, -1, 1e-9);
    EXPECT_VEC2_NEAR(path->position(2.1, true), 3, -1, 1e-9);

    path->clear();
    free_allocation(path);
}

TEST(RobustPath, gradient) {
    RobustPath* path = build_fixture_path();

    EXPECT_VEC2_NEAR(path->gradient(-0.1, true), 2, 1, 1e-9);
    EXPECT_VEC2_NEAR(path->gradient(0, true), 2, 1, 1e-9);
    EXPECT_VEC2_NEAR(path->gradient(0.5, true), 2, 1, 1e-9);
    EXPECT_VEC2_NEAR(path->gradient(1, true), 2, 1, 1e-9);
    EXPECT_VEC2_NEAR(path->gradient(1, false), M_PI, 0, 1e-9);
    EXPECT_VEC2_NEAR(path->gradient(1.5, true), M_PI / sqrt(2.0), -M_PI / sqrt(2.0), 1e-9);
    EXPECT_VEC2_NEAR(path->gradient(2, true), 0, -M_PI, 1e-9);
    EXPECT_VEC2_NEAR(path->gradient(2, false), 0, -M_PI, 1e-9);
    EXPECT_VEC2_NEAR(path->gradient(2.1, true), 0, -M_PI, 1e-9);

    path->clear();
    free_allocation(path);
}

TEST(RobustPath, widths) {
    RobustPath* path = build_fixture_path();
    double values[2];

    path->width(-0.1, true, values);
    EXPECT_NEAR(values[0], 0.1, 1e-9);
    EXPECT_NEAR(values[1], 0, 1e-9);

    path->width(0, true, values);
    EXPECT_NEAR(values[0], 0.1, 1e-9);
    EXPECT_NEAR(values[1], 0, 1e-9);

    path->width(0.5, true, values);
    EXPECT_NEAR(values[0], 0.15, 1e-9);
    EXPECT_NEAR(values[1], 0.05, 1e-9);

    path->width(1, true, values);
    EXPECT_NEAR(values[0], 0.2, 1e-9);
    EXPECT_NEAR(values[1], 0.1, 1e-9);

    path->width(1, false, values);
    EXPECT_NEAR(values[0], 0.15, 1e-9);
    EXPECT_NEAR(values[1], 0.15, 1e-9);

    path->width(1.5, true, values);
    EXPECT_NEAR(values[0], 0.15, 1e-9);
    EXPECT_NEAR(values[1], 0.15, 1e-9);

    path->width(2, true, values);
    EXPECT_NEAR(values[0], 0.15, 1e-9);
    EXPECT_NEAR(values[1], 0.15, 1e-9);

    path->width(2, false, values);
    EXPECT_NEAR(values[0], 0.15, 1e-9);
    EXPECT_NEAR(values[1], 0.15, 1e-9);

    path->width(2.1, true, values);
    EXPECT_NEAR(values[0], 0.15, 1e-9);
    EXPECT_NEAR(values[1], 0.15, 1e-9);

    path->clear();
    free_allocation(path);
}

TEST(RobustPath, offsets) {
    RobustPath* path = build_fixture_path();
    double values[2];

    path->offset(-0.1, true, values);
    EXPECT_NEAR(values[0], 0, 1e-9);
    EXPECT_NEAR(values[1], 0, 1e-9);

    path->offset(0, true, values);
    EXPECT_NEAR(values[0], 0, 1e-9);
    EXPECT_NEAR(values[1], 0, 1e-9);

    path->offset(0.5, true, values);
    EXPECT_NEAR(values[0], -0.05, 1e-9);
    EXPECT_NEAR(values[1], 0.05, 1e-9);

    path->offset(1, true, values);
    EXPECT_NEAR(values[0], -0.1, 1e-9);
    EXPECT_NEAR(values[1], 0.1, 1e-9);

    path->offset(1, false, values);
    EXPECT_NEAR(values[0], -0.1, 1e-9);
    EXPECT_NEAR(values[1], 0.1, 1e-9);

    path->offset(1.5, true, values);
    EXPECT_NEAR(values[0], -0.1, 1e-9);
    EXPECT_NEAR(values[1], 0.05, 1e-9);

    path->offset(2, true, values);
    EXPECT_NEAR(values[0], -0.1, 1e-9);
    EXPECT_NEAR(values[1], 0, 1e-9);

    path->offset(2, false, values);
    EXPECT_NEAR(values[0], -0.1, 1e-9);
    EXPECT_NEAR(values[1], 0, 1e-9);

    path->offset(2.1, true, values);
    EXPECT_NEAR(values[0], -0.1, 1e-9);
    EXPECT_NEAR(values[1], 0, 1e-9);

    path->clear();
    free_allocation(path);
}

TEST(RobustPath, deepcopy) {
    RobustPath* path = new_robustpath(Vec2{0, 0}, 1, 2, 0, 1e-2, 1000, tag(0, 0));
    path->segment(Vec2{1, 1}, NULL, NULL, false);

    RobustPath* path2 = copy_path(path);

    EXPECT_TRUE(path != path2);
    EXPECT_EQ(get_layer(path->elements[0].tag), get_layer(path2->elements[0].tag));
    EXPECT_EQ(get_type(path->elements[0].tag), get_type(path2->elements[0].tag));
    EXPECT_NEAR(path->tolerance, path2->tolerance, 0);
    EXPECT_EQ(path->max_evals, path2->max_evals);
    EXPECT_EQ(path->simple_path, path2->simple_path);
    EXPECT_TRUE(path->elements[0].end_type == path2->elements[0].end_type);
    EXPECT_EQ(path->num_elements, path2->num_elements);
    EXPECT_EQ(path->subpath_array.count, path2->subpath_array.count);
    EXPECT_TRUE(path->subpath_array.items != path2->subpath_array.items);

    path2->elements[0].tag = tag(1, 0);
    EXPECT_EQ(get_layer(path->elements[0].tag), 0);
    EXPECT_EQ(get_layer(path2->elements[0].tag), 1);

    path->clear();
    free_allocation(path);
    path2->clear();
    free_allocation(path2);
}
