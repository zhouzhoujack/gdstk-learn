/*
Copyright 2020 Lucas Heitzmann Gabrielli.
This file is part of gdstk, distributed under the terms of the
Boost Software License - Version 1.0.  See the accompanying
LICENSE file or <http://www.boost.org/LICENSE_1_0.txt>
*/

// Helpers shared by the C++ test suite.  They mirror the utilities from
// tests/conftest.py (shape comparison, proof library access) and add small
// factories because the C++ API, unlike the Python interface, does not have
// convenience constructors such as Library.new_cell or Cell.add.

#ifndef GDSTK_TESTS_TEST_HELPERS_HPP
#define GDSTK_TESTS_TEST_HELPERS_HPP

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include <gdstk/gdstk.hpp>
#include <initializer_list>
#include <string>

#include "test_framework.hpp"

#ifndef GDSTK_TESTS_DIR
#define GDSTK_TESTS_DIR "."
#endif

namespace helpers {

using namespace gdstk;

inline Tag tag(uint32_t layer, uint32_t type) { return make_tag(layer, type); }

template <class T>
inline Array<T> make_array(std::initializer_list<T> values) {
    Array<T> array = {};
    for (typename std::initializer_list<T>::const_iterator it = values.begin(); it != values.end();
         it++) {
        array.append(*it);
    }
    return array;
}

// ---------------------------------------------------------------------------
// Object factories
// ---------------------------------------------------------------------------

inline Cell* new_cell(const char* name) {
    Cell* cell = (Cell*)allocate_clear(sizeof(Cell));
    cell->init(name);
    return cell;
}

inline Cell* new_cell(Library& library, const char* name) {
    Cell* cell = new_cell(name);
    library.cell_array.append(cell);
    return cell;
}

inline Polygon* add_polygon(Cell* cell, Polygon polygon) {
    Polygon* ptr = (Polygon*)allocate_clear(sizeof(Polygon));
    *ptr = polygon;
    cell->polygon_array.append(ptr);
    return ptr;
}

inline Label* add_label(Cell* cell, Label label) {
    Label* ptr = (Label*)allocate_clear(sizeof(Label));
    *ptr = label;
    cell->label_array.append(ptr);
    return ptr;
}

inline Reference* add_reference(Cell* cell, Reference reference) {
    Reference* ptr = (Reference*)allocate_clear(sizeof(Reference));
    *ptr = reference;
    cell->reference_array.append(ptr);
    return ptr;
}

inline FlexPath* add_flexpath(Cell* cell, FlexPath* path) {
    cell->flexpath_array.append(path);
    return path;
}

inline RobustPath* add_robustpath(Cell* cell, RobustPath* path) {
    cell->robustpath_array.append(path);
    return path;
}

// Creates a FlexPath with num_elements identical widths, initialized at origin.
inline FlexPath* new_flexpath(Vec2 origin, uint64_t num_elements, double width, double offset,
                              double tolerance, Tag tag_) {
    FlexPath* path = (FlexPath*)allocate_clear(sizeof(FlexPath));
    path->init(origin, num_elements, width, offset, tolerance, tag_);
    return path;
}

inline FlexPath* new_flexpath(Vec2 origin, const double* widths, const double* offsets,
                              double tolerance, const Tag* tags, uint64_t num_elements) {
    FlexPath* path = (FlexPath*)allocate_clear(sizeof(FlexPath));
    path->init(origin, num_elements, widths, offsets, tolerance, tags);
    return path;
}

inline RobustPath* new_robustpath(Vec2 origin, uint64_t num_elements, double width, double offset,
                                  double tolerance, uint64_t max_evals, Tag tag_) {
    RobustPath* path = (RobustPath*)allocate_clear(sizeof(RobustPath));
    path->init(origin, num_elements, width, offset, tolerance, max_evals, tag_);
    return path;
}

inline RobustPath* new_robustpath(Vec2 origin, const double* widths, const double* offsets,
                                  double tolerance, uint64_t max_evals, const Tag* tags,
                                  uint64_t num_elements) {
    RobustPath* path = (RobustPath*)allocate_clear(sizeof(RobustPath));
    path->init(origin, num_elements, widths, offsets, tolerance, max_evals, tags);
    return path;
}

// Appends polygons created by factory functions (text, ellipse, ...) to the
// cell, taking ownership of the pointers.
inline void take_polygons(Cell* cell, Array<Polygon*>& polygons) {
    for (uint64_t i = 0; i < polygons.count; i++) cell->polygon_array.append(polygons[i]);
    polygons.clear();
}

// Appends the polygonal representation of every path in the cell to its
// polygon array (the Python test suite does the same to compare a flattened
// cell against a library written to disk, where paths become polygons).
inline void add_path_polygons(Cell* cell) {
    for (uint64_t i = 0; i < cell->flexpath_array.count; i++) {
        cell->flexpath_array[i]->to_polygons(false, 0, cell->polygon_array);
    }
    for (uint64_t i = 0; i < cell->robustpath_array.count; i++) {
        cell->robustpath_array[i]->to_polygons(false, 0, cell->polygon_array);
    }
}

// Applies a reference-like transformation (magnification, x reflection,
// rotation, translation) to every element of the cell, as the Python wrapper
// does for Cell.copy with transformation arguments.
inline void transform_cell(Cell* cell, double magnification, bool x_reflection, double rotation,
                           Vec2 origin) {
    for (uint64_t i = 0; i < cell->polygon_array.count; i++) {
        Polygon* polygon = cell->polygon_array[i];
        polygon->transform(magnification, x_reflection, rotation, origin);
        polygon->repetition.transform(magnification, x_reflection, rotation);
    }
    for (uint64_t i = 0; i < cell->label_array.count; i++) {
        Label* label = cell->label_array[i];
        label->transform(magnification, x_reflection, rotation, origin);
        label->repetition.transform(magnification, x_reflection, rotation);
    }
    for (uint64_t i = 0; i < cell->reference_array.count; i++) {
        Reference* reference = cell->reference_array[i];
        reference->transform(magnification, x_reflection, rotation, origin);
        reference->repetition.transform(magnification, x_reflection, rotation);
    }
    for (uint64_t i = 0; i < cell->flexpath_array.count; i++) {
        FlexPath* path = cell->flexpath_array[i];
        path->transform(magnification, x_reflection, rotation, origin);
        path->repetition.transform(magnification, x_reflection, rotation);
    }
    for (uint64_t i = 0; i < cell->robustpath_array.count; i++) {
        RobustPath* path = cell->robustpath_array[i];
        path->transform(magnification, x_reflection, rotation, origin);
        path->repetition.transform(magnification, x_reflection, rotation);
    }
}

inline void set_flexpath_tags(FlexPath* path, uint32_t first_layer, uint32_t datatype) {
    for (uint64_t i = 0; i < path->num_elements; i++) {
        path->elements[i].tag = tag(first_layer + (uint32_t)i, datatype);
    }
}

inline void set_flexpath_tags(FlexPath* path, const Tag* tags) {
    for (uint64_t i = 0; i < path->num_elements; i++) path->elements[i].tag = tags[i];
}

inline void set_robustpath_tags(RobustPath* path, uint32_t first_layer, uint32_t datatype) {
    for (uint64_t i = 0; i < path->num_elements; i++) {
        path->elements[i].tag = tag(first_layer + (uint32_t)i, datatype);
    }
}

// ---------------------------------------------------------------------------
// Memory management
// ---------------------------------------------------------------------------

inline void free_polygon_array(Array<Polygon*>& array) {
    for (uint64_t i = 0; i < array.count; i++) {
        array[i]->clear();
        free_allocation(array[i]);
    }
    array.clear();
}

inline void free_label_array(Array<Label*>& array) {
    for (uint64_t i = 0; i < array.count; i++) {
        array[i]->clear();
        free_allocation(array[i]);
    }
    array.clear();
}

inline void free_reference_array(Array<Reference*>& array) {
    for (uint64_t i = 0; i < array.count; i++) {
        array[i]->clear();
        free_allocation(array[i]);
    }
    array.clear();
}

inline void free_flexpath_array(Array<FlexPath*>& array) {
    for (uint64_t i = 0; i < array.count; i++) {
        array[i]->clear();
        free_allocation(array[i]);
    }
    array.clear();
}

inline void free_robustpath_array(Array<RobustPath*>& array) {
    for (uint64_t i = 0; i < array.count; i++) {
        array[i]->clear();
        free_allocation(array[i]);
    }
    array.clear();
}

// Frees the cell and every element it owns.
inline void free_cell(Cell* cell) {
    cell->free_all();
    free_allocation(cell);
}

// ---------------------------------------------------------------------------
// Shape comparisons (equivalent to conftest.assert_same_shape)
// ---------------------------------------------------------------------------

// Compares two sets of polygons allowing a tolerance given by growing one set
// before subtracting from the other.  Returns true when the two sets are
// geometrically identical within the tolerance.
inline bool same_shape(const Array<Polygon*>& shape1, const Array<Polygon*>& shape2,
                       double tolerance = 3e-3, double scaling = 1e6) {
    Array<Polygon*> grown2 = {};
    offset(shape2, tolerance, OffsetJoin::Round, tolerance, scaling, true, grown2);
    Array<Polygon*> diff12 = {};
    boolean(shape1, grown2, Operation::Not, scaling, diff12);
    free_polygon_array(grown2);

    Array<Polygon*> grown1 = {};
    offset(shape1, tolerance, OffsetJoin::Round, tolerance, scaling, true, grown1);
    Array<Polygon*> diff21 = {};
    boolean(shape2, grown1, Operation::Not, scaling, diff21);
    free_polygon_array(grown1);

    const bool result = diff12.count == 0 && diff21.count == 0;
    free_polygon_array(diff12);
    free_polygon_array(diff21);
    return result;
}

inline bool same_shape(const Polygon* polygon, const Array<Polygon*>& shape2,
                       double tolerance = 3e-3, double scaling = 1e6) {
    const Array<Polygon*> shape1 = {1, 1, (Polygon**)&polygon};
    return same_shape(shape1, shape2, tolerance, scaling);
}

inline void check_same_shape(const Array<Polygon*>& shape1, const Array<Polygon*>& shape2,
                             const char* file, int line, double tolerance = 3e-3) {
    if (!same_shape(shape1, shape2, tolerance)) {
        testfw::fail(file, line, "shapes do not match");
    }
}

// Checks whether a repetition describes the grid v1 x v2 (rectangular
// repetitions store the axes as a spacing vector).
inline bool repetition_matches(const Repetition& repetition, Vec2 v1, Vec2 v2,
                               double tolerance = 1e-9) {
    switch (repetition.type) {
        case RepetitionType::Rectangular:
            if (fabs(v1.y) > tolerance || fabs(v2.x) > tolerance) return false;
            return fabs(repetition.spacing.x - v1.x) <= tolerance &&
                   fabs(repetition.spacing.y - v2.y) <= tolerance;
        case RepetitionType::Regular:
            return fabs(repetition.v1.x - v1.x) <= tolerance &&
                   fabs(repetition.v1.y - v1.y) <= tolerance &&
                   fabs(repetition.v2.x - v2.x) <= tolerance &&
                   fabs(repetition.v2.y - v2.y) <= tolerance;
        default:
            return false;
    }
}

#define CHECK_SAME_SHAPE(actual, expected) \
    ::helpers::check_same_shape((actual), (expected), __FILE__, __LINE__)

// Collects the polygonal representation of every path in a cell hierarchy and
// compares it with a shape.  Shapes are compared pairwise in the order given.
inline void collect_path_polygons(const Array<FlexPath*>& flexpaths,
                                  const Array<RobustPath*>& robustpaths, Array<Polygon*>& result) {
    for (uint64_t i = 0; i < flexpaths.count; i++) {
        flexpaths[i]->to_polygons(false, 0, result);
    }
    for (uint64_t i = 0; i < robustpaths.count; i++) {
        robustpaths[i]->to_polygons(false, 0, result);
    }
}

// ---------------------------------------------------------------------------
// Proof library (tests/proof_lib.gds)
// ---------------------------------------------------------------------------

inline Library& proof_library() {
    static Library library = {};
    static bool loaded = false;
    if (!loaded) {
        const std::string filename = std::string(GDSTK_TESTS_DIR) + "/proof_lib.gds";
        library = read_gds(filename.c_str());
        loaded = true;
    }
    return library;
}

inline Cell* proof_cell(const char* name) {
    Cell* cell = proof_library().get_cell(name);
    CHECK(cell != NULL);
    return cell;
}

// ---------------------------------------------------------------------------
// Temporary files
// ---------------------------------------------------------------------------

inline std::string temp_path(const char* suffix) {
    static uint64_t counter = 0;
    char buffer[256];
    snprintf(buffer, sizeof(buffer), "gdstk_cpp_%s_%" PRIu64 "_%" PRIu64 "%s",
             testfw::suite_name().c_str(), (uint64_t)time(NULL), counter++, suffix);
    return std::string(buffer);
}

inline void remove_file(const std::string& filename) { remove(filename.c_str()); }

inline bool file_exists(const std::string& filename) {
    FILE* file = fopen(filename.c_str(), "rb");
    if (file == NULL) return false;
    fclose(file);
    return true;
}

inline uint64_t file_size(const std::string& filename) {
    FILE* file = fopen(filename.c_str(), "rb");
    if (file == NULL) return 0;
    fseek(file, 0, SEEK_END);
    const long size = ftell(file);
    fclose(file);
    return (uint64_t)(size > 0 ? size : 0);
}

}  // namespace helpers

#endif  // GDSTK_TESTS_TEST_HELPERS_HPP
