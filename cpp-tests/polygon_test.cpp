/*
Copyright 2020 Lucas Heitzmann Gabrielli.
This file is part of gdstk, distributed under the terms of the
Boost Software License - Version 1.0.  See the accompanying
LICENSE file or <http://www.boost.org/LICENSE_1_0.txt>
*/

// C++ port of tests/polygon_test.py.
//
// The matrix-based Polygon.transform(matrix=...) cases are not ported: that
// variant only exists in the Python wrapper and applies the matrix to the
// point array directly, with no C++ counterpart.

#include <math.h>

#include "test_helpers.hpp"

using namespace gdstk;
using namespace helpers;

static void check_points(const Polygon& polygon, const Vec2* expected, uint64_t count,
                         double tolerance, const char* file, int line) {
    CHECK_EQ((int)polygon.point_array.count, (int)count);
    if (polygon.point_array.count != count) return;
    for (uint64_t i = 0; i < count; i++) {
        if (fabs(polygon.point_array[i].x - expected[i].x) > tolerance ||
            fabs(polygon.point_array[i].y - expected[i].y) > tolerance) {
            char message[256];
            snprintf(message, sizeof(message), "point %" PRIu64 ": expected (%g, %g), got (%g, %g)",
                     i, expected[i].x, expected[i].y, polygon.point_array[i].x,
                     polygon.point_array[i].y);
            testfw::fail(file, line, message);
            return;
        }
    }
}

#define CHECK_POLYGON_POINTS(polygon, tolerance, ...)                                           \
    do {                                                                                        \
        const Vec2 expected_pts[] = {__VA_ARGS__};                                              \
        check_points((polygon), expected_pts, sizeof(expected_pts) / sizeof(Vec2), (tolerance), \
                     __FILE__, __LINE__);                                                       \
    } while (false)

TEST(area_size) {
    Polygon poly = {};
    poly.point_array = make_array<Vec2>({{0, 0}, {1, 0}, {0, 1}});
    CHECK_EQ(get_layer(poly.tag), 0);
    CHECK_EQ(get_type(poly.tag), 0);
    CHECK_EQ(poly.point_array.count, 3);
    CHECK_CLOSE(poly.area(), 0.5, 1e-12);
    CHECK_POLYGON_POINTS(poly, 1e-12, {0, 0}, {1, 0}, {0, 1});
    poly.clear();

    Polygon poly2 = {};
    poly2.tag = tag(1, 2);
    poly2.point_array = make_array<Vec2>({{0, 0}, {0, 1}, {1, 0}});
    CHECK_EQ(get_layer(poly2.tag), 1);
    CHECK_EQ(get_type(poly2.tag), 2);
    CHECK_EQ(poly2.point_array.count, 3);
    CHECK_CLOSE(poly2.area(), 0.5, 1e-12);
    CHECK_POLYGON_POINTS(poly2, 1e-12, {0, 0}, {0, 1}, {1, 0});
    poly2.clear();

    Polygon poly3 = {};
    poly3.point_array = make_array<Vec2>({{0, 0}, {1, 0}, {1, 1}, {0, 1}});
    CHECK_EQ(poly3.point_array.count, 4);
    CHECK_CLOSE(poly3.area(), 1.0, 1e-12);
    CHECK_POLYGON_POINTS(poly3, 1e-12, {0, 0}, {1, 0}, {1, 1}, {0, 1});
    poly3.clear();
}

TEST(perimeter_size) {
    Polygon poly1 = {};
    poly1.point_array = make_array<Vec2>({{0, 0}, {2, 0}, {2, 2}, {0, 2}});
    CHECK_EQ(get_layer(poly1.tag), 0);
    CHECK_EQ(get_type(poly1.tag), 0);
    CHECK_EQ(poly1.point_array.count, 4);
    CHECK_CLOSE(poly1.perimeter(), 8.0, 1e-12);
    CHECK_POLYGON_POINTS(poly1, 1e-12, {0, 0}, {2, 0}, {2, 2}, {0, 2});
    poly1.clear();

    Polygon poly2 = {};
    poly2.tag = tag(1, 2);
    poly2.point_array = make_array<Vec2>({{0, 0}, {1, 0}, {1, 1}, {0, 1}});
    CHECK_EQ(get_layer(poly2.tag), 1);
    CHECK_EQ(get_type(poly2.tag), 2);
    CHECK_EQ(poly2.point_array.count, 4);
    CHECK_CLOSE(poly2.perimeter(), 4.0, 1e-12);
    CHECK_POLYGON_POINTS(poly2, 1e-12, {0, 0}, {1, 0}, {1, 1}, {0, 1});
    poly2.clear();
}

TEST(bounding_box) {
    Polygon poly = {};
    poly.point_array = make_array<Vec2>({{-1, 0}, {0, -2}, {3, 0}, {0, 4}});
    Vec2 min, max;
    poly.bounding_box(min, max);
    CHECK_VEC2(min, -1, -2);
    CHECK_VEC2(max, 3, 4);
    poly.clear();
}

TEST(contain) {
    Polygon r = rectangle(Vec2{0, 0}, Vec2{20, 10}, tag(0, 0));

    CHECK(r.contain(Vec2{1, 1}));
    CHECK(!r.contain(Vec2{-1, -1}));

    const Array<Vec2> pts1 = make_array<Vec2>({{2, 2}, {-2, 2}, {2, -2}});
    CHECK(r.contain(Vec2{2, 2}));
    CHECK(!r.contain(Vec2{-2, 2}));
    CHECK(r.contain_any(pts1));
    CHECK(!r.contain_all(pts1));

    const Array<Vec2> pts2 = make_array<Vec2>({{5, 5}, {10, 5}});
    CHECK(r.contain_any(pts2));
    CHECK(r.contain_all(pts2));

    const Array<Vec2> pts3 = make_array<Vec2>({{-1, -1}, {-2, -2}});
    CHECK(!r.contain_any(pts3));
    CHECK(!r.contain_all(pts3));

    ((Array<Vec2>*)&pts1)->clear();
    ((Array<Vec2>*)&pts2)->clear();
    ((Array<Vec2>*)&pts3)->clear();
    r.clear();
}

TEST(copy) {
    Polygon* p1 = (Polygon*)allocate_clear(sizeof(Polygon));
    p1->tag = tag(5, 6);
    p1->point_array = make_array<Vec2>({{-1, 0}, {0, -2}, {3, 0}, {0, 4}});

    Polygon p2 = {};
    p2.copy_from(*p1);

    CHECK(p1 != &p2);
    CHECK_EQ(get_layer(p1->tag), 5);
    CHECK_EQ(get_layer(p2.tag), 5);
    CHECK_EQ(get_type(p1->tag), 6);
    CHECK_EQ(get_type(p2.tag), 6);
    CHECK_EQ(p1->point_array.count, p2.point_array.count);
    CHECK_POLYGON_POINTS(*p1, 1e-12, {-1, 0}, {0, -2}, {3, 0}, {0, 4});
    CHECK_POLYGON_POINTS(p2, 1e-12, {-1, 0}, {0, -2}, {3, 0}, {0, 4});

    p1->clear();
    free_allocation(p1);
    p2.clear();
}

TEST(deepcopy) {
    Polygon p1 = {};
    p1.tag = tag(5, 6);
    p1.point_array = make_array<Vec2>({{-1, 0}, {0, -2}, {3, 0}, {0, 4}});

    Polygon p2 = {};
    p2.copy_from(p1);

    CHECK(p1.point_array.items != p2.point_array.items);
    CHECK_EQ(get_layer(p1.tag), 5);
    CHECK_EQ(get_layer(p2.tag), 5);
    CHECK_EQ(get_type(p1.tag), 6);
    CHECK_EQ(get_type(p2.tag), 6);
    CHECK_POLYGON_POINTS(p1, 1e-12, {-1, 0}, {0, -2}, {3, 0}, {0, 4});
    CHECK_POLYGON_POINTS(p2, 1e-12, {-1, 0}, {0, -2}, {3, 0}, {0, 4});

    p1.tag = tag(12, 6);
    CHECK_EQ(get_layer(p1.tag), 12);
    CHECK_EQ(get_layer(p2.tag), 5);

    p1.clear();
    p2.clear();
}

TEST(fillet) {
    Cell* proof = proof_cell("Polygon.fillet");

    Polygon p1 = {};
    p1.point_array = make_array<Vec2>({{0, 0}, {1.2, 0}, {1.2, 0.3}, {1, 0.3}, {1.5, 1}, {0, 1.5}});
    Polygon p2 = {};
    p2.copy_from(p1);
    p2.translate(Vec2{2, 0});

    Array<double> radii1 = make_array<double>({0.3});
    Array<double> radii2 = make_array<double>({0.3, 0, 0.1, 0, 0.5, 10});
    p1.fillet(radii1, 1e-3);
    p2.fillet(radii2, 1e-3);

    Array<Polygon*> shapes = {};
    shapes.append(&p1);
    shapes.append(&p2);
    CHECK_SAME_SHAPE(shapes, proof->polygon_array);

    shapes.clear();
    radii1.clear();
    radii2.clear();
    p1.clear();
    p2.clear();
}

TEST(fracture) {
    Polygon poly = racetrack(Vec2{0, 0}, 10, 20, 1, false, 1e-3, tag(0, 0));
    Array<Polygon*> pieces = {};
    poly.fracture(12, 1e-3, pieces);
    CHECK(pieces.count > 1);
    CHECK(helpers::same_shape(&poly, pieces));
    free_polygon_array(pieces);
    poly.clear();

    Polygon poly_v = racetrack(Vec2{0, 50}, 10, 20, 1, true, 1e-3, tag(0, 0));
    Array<Polygon*> pieces_v = {};
    poly_v.fracture(12, 1e-3, pieces_v);
    CHECK(pieces_v.count > 1);
    CHECK(helpers::same_shape(&poly_v, pieces_v));
    free_polygon_array(pieces_v);
    poly_v.clear();
}

TEST(mirror) {
    Polygon poly = {};
    poly.point_array = make_array<Vec2>({{0, 0}, {1, 0}, {0, 1}});
    poly.mirror(Vec2{0, 1}, Vec2{0, 0});
    CHECK_POLYGON_POINTS(poly, 1e-12, {0, 0}, {-1, 0}, {0, 1});
    poly.mirror(Vec2{0, -1}, Vec2{1, 0});
    CHECK_POLYGON_POINTS(poly, 1e-12, {1, -1}, {1, -2}, {2, -1});
    poly.clear();
}

TEST(rotate) {
    Polygon poly = {};
    poly.point_array = make_array<Vec2>({{0, 0}, {1, 0}, {0, 1}});
    poly.rotate(0.5 * M_PI, Vec2{0.5, 0.5});
    CHECK_POLYGON_POINTS(poly, 1e-12, {1, 0}, {1, 1}, {0, 0});
    poly.clear();
}

TEST(scale) {
    Polygon poly = {};
    poly.point_array = make_array<Vec2>({{0, 0}, {1, 0}, {0, 1}});
    poly.scale(Vec2{0.5, 0.5}, Vec2{0, 0});
    CHECK_POLYGON_POINTS(poly, 1e-12, {0, 0}, {0.5, 0}, {0, 0.5});
    poly.clear();

    Polygon poly2 = {};
    poly2.point_array = make_array<Vec2>({{0, 0}, {1, 0}, {0, 1}});
    poly2.scale(Vec2{-2, 3}, Vec2{1, 0});
    CHECK_POLYGON_POINTS(poly2, 1e-12, {3, 0}, {1, 0}, {3, 3});
    poly2.clear();
}

TEST(translate) {
    Polygon poly = {};
    poly.point_array = make_array<Vec2>({{0, 0}, {1, 0}, {0, 1}});
    poly.translate(Vec2{-1, 2});
    CHECK_POLYGON_POINTS(poly, 1e-12, {-1, 2}, {0, 2}, {-1, 3});
    poly.clear();
}

TEST(transform) {
    Polygon poly = {};
    poly.point_array = make_array<Vec2>({{0, 0}, {1, 0}, {0, 1}});
    poly.transform(1, false, 0, Vec2{0, 0});
    CHECK_POLYGON_POINTS(poly, 1e-12, {0, 0}, {1, 0}, {0, 1});
    poly.clear();

    Polygon poly2 = {};
    poly2.point_array = make_array<Vec2>({{0, 0}, {1, 0}, {0, 1}});
    poly2.transform(2, true, 0.5 * M_PI, Vec2{0, -1});
    CHECK_POLYGON_POINTS(poly2, 1e-12, {0, -1}, {0, 1}, {2, -1});
    poly2.clear();
}

TEST_MAIN("polygon")
