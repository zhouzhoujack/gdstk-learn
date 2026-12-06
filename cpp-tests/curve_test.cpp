/*
Copyright 2020 Lucas Heitzmann Gabrielli.
This file is part of gdstk, distributed under the terms of the
Boost Software License - Version 1.0.  See the accompanying
LICENSE file or <http://www.boost.org/LICENSE_1_0.txt>
*/

// C++ port of tests/curve_test.py.
//
// Note: the Python accessor Curve.points() hides the closing point when the
// curve is closed, while the C++ API exposes point_array directly.  Assertions
// here check the raw array and the closed() flag instead.

#include "test_helpers.hpp"

using namespace gdstk;
using namespace helpers;

TEST(Curve, init) {
    Curve curve = {};
    curve.init(Vec2{0, 1}, 1e-2);
    EXPECT_NEAR(curve.tolerance, 1e-2, 1e-15);
    curve.tolerance = 1e-1;
    EXPECT_NEAR(curve.tolerance, 1e-1, 1e-15);
    EXPECT_EQ(curve.point_array.count, 1);
    EXPECT_VEC2(curve.point_array[0], 0, 1);
    curve.clear();

    Curve curve2 = {};
    curve2.init(Vec2{4, 5}, 1e-3);
    EXPECT_NEAR(curve2.tolerance, 1e-3, 1e-15);
    EXPECT_EQ(curve2.point_array.count, 1);
    EXPECT_VEC2(curve2.point_array[0], 4, 5);
    curve2.clear();
}

TEST(Curve, points) {
    const Vec2 p0{0, 1};
    const Vec2 p1{1, 0};
    const Vec2 p2{-1, -1};

    Curve curve = {};
    curve.init(p0, 1e-2);
    curve.segment(p1, false);
    EXPECT_EQ(curve.point_array.count, 2);
    EXPECT_VEC2(curve.point_array[0], 0, 1);
    EXPECT_VEC2(curve.point_array[1], 1, 0);
    curve.segment(p2, false);
    EXPECT_EQ(curve.point_array.count, 3);
    EXPECT_VEC2(curve.point_array[2], -1, -1);
    curve.clear();

    // The last point is within tolerance of the first one, so the curve is
    // closed (in Python, points() drops that last point).
    Array<Vec2> segment_points = make_array<Vec2>({{1, 0}, {1, 0}, {-1, -1}, {0.02, 1.02}});
    Curve closed_curve = {};
    closed_curve.init(p0, 1e-1);
    closed_curve.segment(segment_points, false);
    EXPECT_EQ(closed_curve.point_array.count, 5);
    EXPECT_TRUE(closed_curve.closed());
    EXPECT_VEC2(closed_curve.point_array[0], 0, 1);
    EXPECT_VEC2(closed_curve.point_array[1], 1, 0);
    EXPECT_VEC2(closed_curve.point_array[2], 1, 0);
    EXPECT_VEC2(closed_curve.point_array[3], -1, -1);
    EXPECT_VEC2(closed_curve.point_array[4], 0.02, 1.02);
    closed_curve.clear();
    segment_points.clear();
}
