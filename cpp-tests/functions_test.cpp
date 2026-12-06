/*
Copyright 2020 Lucas Heitzmann Gabrielli.
This file is part of gdstk, distributed under the terms of the
Boost Software License - Version 1.0.  See the accompanying
LICENSE file or <http://www.boost.org/LICENSE_1_0.txt>
*/

// C++ port of tests/functions_test.py.

#include <math.h>

#include "test_helpers.hpp"

using namespace gdstk;
using namespace helpers;

TEST(Functions, inside) {
    Polygon ring = ellipse(Vec2{0, 0}, 1, 1, 0.5, 0.5, 0, 2 * M_PI, 1e-3, tag(0, 0));
    Polygon circle = ellipse(Vec2{0, 0}, 0.5, 0.5, 0, 0, 0, 2 * M_PI, 1e-3, tag(0, 0));

    const Vec2 point_list[] = {{0, 0}, {0.2, 0}, {-0.1, -0.8}, {0.9, 0.7}, {-0.4, 0.4}};
    const uint64_t count = sizeof(point_list) / sizeof(Vec2);

    bool truth_ring[5];
    bool truth_circle[5];
    for (uint64_t i = 0; i < count; i++) {
        const double r_sq = point_list[i].x * point_list[i].x + point_list[i].y * point_list[i].y;
        truth_ring[i] = r_sq >= 0.25 && r_sq <= 1;
        truth_circle[i] = r_sq <= 0.25;
    }

    const Array<Vec2> points = {count, count, (Vec2*)point_list};

    for (uint64_t i = 0; i < count; i++) {
        EXPECT_EQ(ring.contain(point_list[i]), truth_ring[i]);
    }
    EXPECT_EQ(ring.contain_all(points),
              truth_ring[0] && truth_ring[1] && truth_ring[2] && truth_ring[3] && truth_ring[4]);
    EXPECT_EQ(ring.contain_any(points),
              truth_ring[0] || truth_ring[1] || truth_ring[2] || truth_ring[3] || truth_ring[4]);
    for (uint64_t i = 0; i < count; i++) {
        EXPECT_EQ(circle.contain(point_list[i]), truth_circle[i]);
    }

    Array<Polygon*> shapes = {};
    shapes.append(&ring);
    shapes.append(&circle);

    bool result[5];
    inside(points, shapes, result);
    bool all = true;
    bool any = false;
    for (uint64_t i = 0; i < count; i++) {
        const bool expected = truth_ring[i] || truth_circle[i];
        EXPECT_EQ(result[i], expected);
        all = all && expected;
        any = any || expected;
    }
    EXPECT_EQ(all_inside(points, shapes), all);
    EXPECT_EQ(any_inside(points, shapes), any);

    shapes.clear();
    ring.clear();
    circle.clear();
}

TEST(Functions, inside_polygons) {
    Polygon rect1 = rectangle(Vec2{0, 0}, Vec2{10, 10}, tag(0, 0));
    Polygon rect2 = rectangle(Vec2{10, 0}, Vec2{20, 10}, tag(0, 0));
    Array<Polygon*> polygons = {};
    polygons.append(&rect1);
    polygons.append(&rect2);

    struct Case {
        Vec2 points[3];
        uint64_t count;
        bool any;
        bool all;
    };
    const Case cases[] = {
        {{{1, 1}, {-1, -1}, {0, 0}}, 2, true, false},
        {{{2, 2}, {-2, 2}, {2, -2}}, 3, true, false},
        {{{5, 5}, {10, 5}, {0, 0}}, 2, true, true},
        {{{-1, -1}, {-2, -2}, {0, 0}}, 2, false, false},
        {{{2, 3}, {0, 0}, {0, 0}}, 1, true, true},
    };

    for (uint64_t i = 0; i < COUNT(cases); i++) {
        const Array<Vec2> points = {cases[i].count, cases[i].count, (Vec2*)cases[i].points};
        EXPECT_EQ(any_inside(points, polygons), cases[i].any);
        EXPECT_EQ(all_inside(points, polygons), cases[i].all);
    }

    polygons.clear();
    rect1.clear();
    rect2.clear();
}
