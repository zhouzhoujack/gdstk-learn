/*
Copyright 2020 Lucas Heitzmann Gabrielli.
This file is part of gdstk, distributed under the terms of the
Boost Software License - Version 1.0.  See the accompanying
LICENSE file or <http://www.boost.org/LICENSE_1_0.txt>
*/

// C++ port of tests/flexpath_test.py.
//
// Unlike the Python wrapper, FlexPath::init does not enable scale_width by
// default, so tests that depend on it set the flag explicitly.

#include <math.h>

#include <vector>

#include "test_helpers.hpp"

using namespace gdstk;
using namespace helpers;

namespace {

Array<Vec2> custom_bend_function(double, double, double, const Vec2, void*) {
    Array<Vec2> result = {};
    result.append(Vec2{0, 0});
    return result;
}

FlexPath* copy_path(const FlexPath* source) {
    FlexPath* result = (FlexPath*)allocate_clear(sizeof(FlexPath));
    result->copy_from(*source);
    return result;
}

void collect_polygons(FlexPath* path, Array<Polygon*>& result) {
    path->to_polygons(false, 0, result);
}

}  // namespace

TEST(FlexPath, init) {
    FlexPath* path = new_flexpath(Vec2{0, 0}, 1, 2, 0, 1e-2, tag(0, 0));
    EXPECT_EQ(path->num_elements, 1);
    EXPECT_EQ(get_layer(path->elements[0].tag), 0);
    EXPECT_EQ(get_type(path->elements[0].tag), 0);
    EXPECT_EQ(path->spine.point_array.count, 1);
    EXPECT_NEAR(path->spine.tolerance, 1e-2, 1e-15);
    EXPECT_TRUE(!path->simple_path);
    EXPECT_TRUE(path->elements[0].join_type == JoinType::Natural);
    EXPECT_TRUE(path->elements[0].end_type == EndType::Flush);
    EXPECT_NEAR(path->elements[0].bend_radius, 0, 1e-15);
    EXPECT_TRUE(path->elements[0].bend_function == NULL);
    EXPECT_EQ(path->elements[0].half_width_and_offset.count, 1);
    EXPECT_NEAR(path->elements[0].half_width_and_offset[0].u, 1.0, 1e-15);
    EXPECT_NEAR(path->elements[0].half_width_and_offset[0].v, 0.0, 1e-15);

    path->elements[0].tag = tag(1, 2);
    path->spine.tolerance = 1e-3;
    path->simple_path = true;
    path->elements[0].join_type = JoinType::Round;
    path->elements[0].end_type = EndType::Extended;
    path->elements[0].end_extensions = Vec2{1, 2};
    path->elements[0].bend_type = BendType::Circular;
    path->elements[0].bend_radius = 0.1;
    path->elements[0].bend_function = NULL;

    EXPECT_EQ(get_layer(path->elements[0].tag), 1);
    EXPECT_EQ(get_type(path->elements[0].tag), 2);
    EXPECT_NEAR(path->spine.tolerance, 1e-3, 1e-15);
    EXPECT_TRUE(path->simple_path);
    EXPECT_TRUE(path->elements[0].join_type == JoinType::Round);
    EXPECT_TRUE(path->elements[0].end_type == EndType::Extended);
    EXPECT_VEC2(path->elements[0].end_extensions, 1, 2);
    EXPECT_NEAR(path->elements[0].bend_radius, 0.1, 1e-15);
    EXPECT_TRUE(path->elements[0].bend_function == NULL);
    path->clear();
    free_allocation(path);

    const double widths[] = {2, 2};
    const double offsets[] = {0, 0};
    const Tag tags[] = {tag(3, 4), tag(3, 5)};
    FlexPath* multi = new_flexpath(Vec2{0, 0}, widths, offsets, 1e-2, tags, 2);
    EXPECT_EQ(multi->num_elements, 2);
    EXPECT_EQ(multi->spine.point_array.count, 1);
    EXPECT_EQ(get_layer(multi->elements[0].tag), 3);
    EXPECT_EQ(get_type(multi->elements[0].tag), 4);
    EXPECT_EQ(get_layer(multi->elements[1].tag), 3);
    EXPECT_EQ(get_type(multi->elements[1].tag), 5);
    multi->elements[0].tag = tag(5, 3);
    multi->elements[1].tag = tag(4, 2);
    EXPECT_EQ(get_layer(multi->elements[0].tag), 5);
    EXPECT_EQ(get_type(multi->elements[0].tag), 3);
    EXPECT_EQ(get_layer(multi->elements[1].tag), 4);
    EXPECT_EQ(get_type(multi->elements[1].tag), 2);
    multi->clear();
    free_allocation(multi);

    // Two spine points and two path elements.
    const double widths2[] = {2, 2};
    const double offsets2[] = {-1, 1};
    const Tag tags2[] = {tag(0, 0), tag(0, 0)};
    FlexPath* two_points = new_flexpath(Vec2{0, 0}, widths2, offsets2, 1e-2, tags2, 2);
    two_points->segment(Vec2{1, 1}, NULL, NULL, false);
    EXPECT_EQ(two_points->num_elements, 2);
    EXPECT_EQ(two_points->spine.point_array.count, 2);
    two_points->clear();
    free_allocation(two_points);

    const double widths3[] = {2, 2};
    const double offsets3[] = {-1, 1};
    const Tag tags3[] = {tag(3, 4), tag(3, 5)};
    FlexPath* bend = new_flexpath(Vec2{0, 1}, widths3, offsets3, 1e-2, tags3, 2);
    bend->segment(Vec2{0, -1}, NULL, NULL, false);
    EXPECT_EQ(get_layer(bend->elements[0].tag), 3);
    EXPECT_EQ(get_type(bend->elements[0].tag), 4);
    EXPECT_EQ(get_layer(bend->elements[1].tag), 3);
    EXPECT_EQ(get_type(bend->elements[1].tag), 5);
    EXPECT_EQ(bend->num_elements, 2);
    EXPECT_TRUE(bend->elements[0].bend_function == NULL);
    EXPECT_TRUE(bend->elements[1].bend_function == NULL);
    bend->elements[0].bend_function = custom_bend_function;
    bend->elements[1].bend_function = NULL;
    EXPECT_TRUE(bend->elements[0].bend_function == custom_bend_function);
    EXPECT_TRUE(bend->elements[1].bend_function == NULL);
    bend->clear();
    free_allocation(bend);
}

TEST(FlexPath, transforms) {
    for (int scale_width = 1; scale_width >= 0; scale_width--) {
        const double widths[] = {0.1, 0.2};
        const double offsets[] = {-0.15, 0.15};
        const Tag tags[] = {tag(0, 0), tag(0, 0)};

        FlexPath* path0 = (FlexPath*)allocate_clear(sizeof(FlexPath));
        path0->init(Vec2{0, 0}, 2, widths, offsets, 1e-4, tags);
        path0->scale_width = scale_width != 0;
        path0->segment(Vec2{0, 1}, NULL, NULL, false);
        path0->segment(Vec2{0.5, 1}, NULL, NULL, false);
        const double turn_widths[] = {0.2, 0.1};
        path0->turn(0.4, -M_PI, turn_widths, NULL);
        path0->segment(Vec2{-0.2, 0}, NULL, NULL, true);

        FlexPath* path1 = copy_path(path0);
        path1->mirror(Vec2{1.5, 0}, Vec2{0, 0});
        path1->elements[0].tag = tag(1, 1);
        path1->elements[1].tag = tag(1, 1);

        FlexPath* path2 = copy_path(path0);
        path2->mirror(Vec2{1.5, 0}, Vec2{1.5, 1});
        path2->elements[0].tag = tag(2, 2);
        path2->elements[1].tag = tag(2, 2);

        FlexPath* path3 = copy_path(path0);
        path3->scale(2, Vec2{3, 0});
        path3->elements[0].tag = tag(3, 3);
        path3->elements[1].tag = tag(3, 3);

        FlexPath* path4 = copy_path(path0);
        path4->scale(-2, Vec2{-1, 0});
        path4->elements[0].tag = tag(4, 4);
        path4->elements[1].tag = tag(4, 4);

        FlexPath* path5 = copy_path(path0);
        path5->rotate(0.5 * M_PI, Vec2{2, 1});
        path5->translate(Vec2{0.2, -0.3});
        path5->elements[0].tag = tag(5, 5);
        path5->elements[1].tag = tag(5, 5);

        FlexPath* paths[] = {path0, path1, path2, path3, path4, path5};
        Array<Polygon*> actual = {};
        for (int i = 0; i < 6; i++) collect_polygons(paths[i], actual);

        Cell* expected =
            proof_cell(scale_width ? "FlexPath:scale_width_True" : "FlexPath:scale_width_False");
        EXPECT_SAME_SHAPE(actual, expected->polygon_array);

        free_polygon_array(actual);
        for (int i = 0; i < 6; i++) {
            paths[i]->clear();
            free_allocation(paths[i]);
        }
    }
}

TEST(FlexPath, points) {
    {
        FlexPath* path = new_flexpath(Vec2{0, 0}, 1, 2, 0, 1e-2, tag(0, 0));
        path->segment(Vec2{0, 10}, NULL, NULL, false);
        // A scalar offset is a separation; a single element stays centered.
        const double width[] = {2};
        const double offset[] = {0};
        path->horizontal(10, width, offset, false);
        const double width2[] = {1};
        const double offset2[] = {1};
        path->vertical(0, width2, offset2, false);

        const double expected_spine[][2] = {{0, 0}, {0, 10}, {10, 10}, {10, 0}};
        EXPECT_EQ(path->spine.point_array.count, 4);
        for (uint64_t i = 0; i < path->spine.point_array.count && i < 4; i++) {
            EXPECT_VEC2(path->spine.point_array[i], expected_spine[i][0], expected_spine[i][1]);
        }

        const double expected_widths[] = {2, 2, 2, 1};
        const double expected_offsets[] = {0, 0, 0, 1};
        for (uint64_t i = 0; i < path->spine.point_array.count && i < 4; i++) {
            EXPECT_NEAR(2 * path->elements[0].half_width_and_offset[i].u, expected_widths[i],
                        1e-12);
            EXPECT_NEAR(path->elements[0].half_width_and_offset[i].v, expected_offsets[i], 1e-12);
        }

        Array<Vec2> centers = {};
        path->element_center(&path->elements[0], centers);
        EXPECT_EQ(centers.count, 4);
        if (centers.count == 4) {
            EXPECT_VEC2(centers[3], 11, 0);
        }
        centers.clear();
        path->clear();
        free_allocation(path);
    }

    {
        // The separation argument splits the two elements symmetrically.
        FlexPath* path = (FlexPath*)allocate_clear(sizeof(FlexPath));
        path->init(Vec2{0, 0}, 2, 2, 2, 1e-2, tag(0, 0));
        path->segment(Vec2{0, 10}, NULL, NULL, false);
        const double width[] = {2, 2};
        const double offset[] = {-0.5, 0.5};
        path->horizontal(10, width, offset, false);
        const double width2[] = {1, 1};
        const double offset2[] = {-2, 1};
        path->vertical(0, width2, offset2, false);

        EXPECT_EQ(path->spine.point_array.count, 4);
        const double expected_spine[][2] = {{0, 0}, {0, 10}, {10, 10}, {10, 0}};
        for (uint64_t i = 0; i < 4; i++) {
            EXPECT_VEC2(path->spine.point_array[i], expected_spine[i][0], expected_spine[i][1]);
        }
        const double expected_widths[] = {2, 2, 2, 1};
        const double expected_offsets[][2] = {{-1, 1}, {-1, 1}, {-0.5, 0.5}, {-2, 1}};
        for (uint64_t j = 0; j < 4; j++) {
            for (uint64_t i = 0; i < 2; i++) {
                EXPECT_NEAR(2 * path->elements[i].half_width_and_offset[j].u, expected_widths[j],
                            1e-12);
                EXPECT_NEAR(path->elements[i].half_width_and_offset[j].v, expected_offsets[j][i],
                            1e-12);
            }
        }
        EXPECT_EQ(path->num_elements, 2);
        path->clear();
        free_allocation(path);
    }
}

TEST(FlexPath, path_ends) {
    Library library = {};
    library.init("path_ends", 1e-6, 1e-9);

    Cell* round_cell = new_cell(library, "Round");
    FlexPath* round_path = new_flexpath(Vec2{0, 2}, 1, 0.5, 0, 1e-2, tag(0, 0));
    round_path->simple_path = true;
    round_path->elements[0].end_type = EndType::Round;
    const double round_width[] = {0.5};
    round_path->turn(5, 0.5 * M_PI, round_width, NULL);
    add_flexpath(round_cell, round_path);

    Cell* flush_cell = new_cell(library, "Flush");
    FlexPath* flush_path = new_flexpath(Vec2{0, 3}, 1, 0.5, 0, 1e-2, tag(0, 0));
    flush_path->simple_path = true;
    flush_path->elements[0].end_type = EndType::Flush;
    flush_path->segment(Vec2{3, 2}, NULL, NULL, false);
    add_flexpath(flush_cell, flush_path);

    Cell* half_width_cell = new_cell(library, "Half-width");
    FlexPath* half_width_path = new_flexpath(Vec2{0, 4}, 1, 0.1, 0, 1e-2, tag(0, 0));
    half_width_path->simple_path = true;
    half_width_path->elements[0].end_type = EndType::HalfWidth;
    half_width_path->segment(Vec2{1, 4}, NULL, NULL, false);
    add_flexpath(half_width_cell, half_width_path);

    Cell* extended_cell = new_cell(library, "Extended");
    FlexPath* extended_path = new_flexpath(Vec2{0, 5}, 1, 0.1, 0, 1e-2, tag(0, 0));
    extended_path->simple_path = true;
    extended_path->elements[0].end_type = EndType::Extended;
    extended_path->elements[0].end_extensions = Vec2{0.05, 0.1};
    extended_path->segment(Vec2{1, 5}, NULL, NULL, false);
    add_flexpath(extended_cell, extended_path);

    const std::string filename = temp_path(".gds");
    EXPECT_TRUE(library.write_gds(filename.c_str(), 0, NULL) == ErrorCode::NoError);
    EXPECT_TRUE(file_exists(filename));

    Library read_back = read_gds(filename.c_str());
    EXPECT_EQ(read_back.cell_array.count, (uint64_t)4);
    read_back.free_all();

    remove_file(filename);
    library.free_all();
}

TEST(FlexPath, deepcopy) {
    FlexPath* path = new_flexpath(Vec2{0, 0}, 1, 2, 0, 1e-2, tag(0, 0));
    path->scale_width = true;
    path->simple_path = true;
    path->elements[0].join_type = JoinType::Round;
    path->elements[0].end_type = EndType::Round;
    path->elements[0].bend_type = BendType::Circular;
    path->elements[0].bend_radius = 0.25;
    path->segment(Vec2{1, 1}, NULL, NULL, false);

    FlexPath* path2 = copy_path(path);

    EXPECT_TRUE(path != path2);
    EXPECT_EQ(path->num_elements, path2->num_elements);
    EXPECT_EQ(path->spine.point_array.count, path2->spine.point_array.count);
    EXPECT_NEAR(path->spine.tolerance, path2->spine.tolerance, 0);
    EXPECT_EQ(path->simple_path, path2->simple_path);
    EXPECT_EQ(path->scale_width, path2->scale_width);
    EXPECT_TRUE(path->elements[0].join_type == path2->elements[0].join_type);
    EXPECT_TRUE(path->elements[0].end_type == path2->elements[0].end_type);
    EXPECT_NEAR(path->elements[0].bend_radius, path2->elements[0].bend_radius, 0);
    EXPECT_TRUE(path->elements[0].bend_function == path2->elements[0].bend_function);
    EXPECT_TRUE(path->spine.point_array.items != path2->spine.point_array.items);

    path2->elements[0].tag = tag(1, 0);
    EXPECT_EQ(get_layer(path->elements[0].tag), 0);
    EXPECT_EQ(get_layer(path2->elements[0].tag), 1);

    path->clear();
    free_allocation(path);
    path2->clear();
    free_allocation(path2);
}

TEST(FlexPath, raith_data) {
    FlexPath* path = new_flexpath(Vec2{0, 0}, 1, 2, 0, 1e-2, tag(0, 0));
    EXPECT_TRUE(path->raith_data.base_cell_name == NULL);
    EXPECT_NEAR(path->raith_data.pitch_parallel_to_path, 0, 0);
    EXPECT_TRUE(path->raith_data.dots_per_cycle == 0);

    path->raith_data.base_cell_name = copy_string("CELL", NULL);
    path->raith_data.dwelltime_selection = 1;
    path->raith_data.pitch_parallel_to_path = 2;
    path->raith_data.pitch_perpendicular_to_path = 3;
    path->raith_data.pitch_scale = 4;
    path->raith_data.periods = 5;
    path->raith_data.grating_type = 6;
    path->raith_data.dots_per_cycle = 7;

    FlexPath* copy = copy_path(path);
    EXPECT_TRUE(copy->raith_data.base_cell_name != path->raith_data.base_cell_name);
    EXPECT_STREQ(copy->raith_data.base_cell_name, "CELL");
    EXPECT_EQ(copy->raith_data.dwelltime_selection, 1);
    EXPECT_NEAR(copy->raith_data.pitch_parallel_to_path, 2, 0);
    EXPECT_NEAR(copy->raith_data.pitch_perpendicular_to_path, 3, 0);
    EXPECT_NEAR(copy->raith_data.pitch_scale, 4, 0);
    EXPECT_EQ(copy->raith_data.periods, 5);
    EXPECT_EQ(copy->raith_data.grating_type, 6);
    EXPECT_EQ(copy->raith_data.dots_per_cycle, 7);

    path->clear();
    free_allocation(path);
    copy->clear();
    free_allocation(copy);
}

TEST(FlexPath, min_length) {
    Library library = {};
    library.init("test", 1e-6, 1e-9);
    const double tolerance = library.precision / library.unit;

    FlexPath* path = new_flexpath(Vec2{0, 0}, 1, 0.01, 0, tolerance, tag(0, 0));
    path->segment(Vec2{tolerance, 0}, NULL, NULL, false);
    Array<Polygon*> polygons = {};
    path->to_polygons(false, 0, polygons);
    EXPECT_TRUE(polygons.count > 0);
    free_polygon_array(polygons);
    path->clear();
    free_allocation(path);
    library.clear();
}
