/*
Copyright 2020 Lucas Heitzmann Gabrielli.
This file is part of gdstk, distributed under the terms of the
Boost Software License - Version 1.0.  See the accompanying
LICENSE file or <http://www.boost.org/LICENSE_1_0.txt>
*/

// C++ port of tests/property_test.py.
//
// The C++ API exposes properties as linked lists, so the assertions walk the
// list instead of comparing Python-style nested lists.  As in the Python
// wrapper, each call to set_property with create_new == true prepends a new
// property, which defines the order checked below.

#include <string.h>

#include <string>
#include <vector>

#include "test_helpers.hpp"

using namespace gdstk;
using namespace helpers;

namespace {

// Appends a value at the tail of the value list of properties, so that tests
// can express values in their natural order.
void append_value(PropertyValue*& head, PropertyValue* value) {
    value->next = NULL;
    if (head == NULL) {
        head = value;
    } else {
        PropertyValue* tail = head;
        while (tail->next) tail = tail->next;
        tail->next = value;
    }
}

void add_property(Property*& properties, const char* name, std::vector<PropertyValue*> values) {
    Property* property = (Property*)allocate_clear(sizeof(Property));
    property->name = copy_string(name, NULL);
    property->next = properties;
    properties = property;
    for (size_t i = 0; i < values.size(); i++) append_value(property->value, values[i]);
}

PropertyValue* new_uint_value(uint64_t value) {
    PropertyValue* result = (PropertyValue*)allocate_clear(sizeof(PropertyValue));
    result->type = PropertyType::UnsignedInteger;
    result->unsigned_integer = value;
    return result;
}

PropertyValue* new_int_value(int64_t value) {
    PropertyValue* result = (PropertyValue*)allocate_clear(sizeof(PropertyValue));
    result->type = PropertyType::Integer;
    result->integer = value;
    return result;
}

PropertyValue* new_real_value(double value) {
    PropertyValue* result = (PropertyValue*)allocate_clear(sizeof(PropertyValue));
    result->type = PropertyType::Real;
    result->real = value;
    return result;
}

PropertyValue* new_bytes_value(const uint8_t* bytes, uint64_t count) {
    PropertyValue* result = (PropertyValue*)allocate_clear(sizeof(PropertyValue));
    result->type = PropertyType::String;
    result->count = count;
    result->bytes = (uint8_t*)allocate(count);
    memcpy(result->bytes, bytes, count);
    return result;
}

std::vector<std::string> property_names(Property* properties) {
    std::vector<std::string> names;
    for (Property* property = properties; property; property = property->next) {
        names.push_back(std::string(property->name));
    }
    return names;
}

void check_string_value(const PropertyValue* value, const char* expected, uint64_t count,
                        const char* file, int line) {
    if (value == NULL) {
        ADD_FAILURE_AT(file, line) << "expected a property value, got NULL";
        return;
    }
    if (value->type != PropertyType::String) {
        ADD_FAILURE_AT(file, line) << "expected a string property value";
        return;
    }
    if (value->count != count || memcmp(value->bytes, expected, count) != 0) {
        ADD_FAILURE_AT(file, line) << "string value mismatch, expected \"" << expected << "\"";
    }
}

#define EXPECT_STRING_VALUE(value, expected, count) \
    check_string_value((value), (expected), (count), __FILE__, __LINE__)

void test_gds_properties(Property*& properties) {
    EXPECT_TRUE(get_gds_property(properties, 12) == NULL);
    EXPECT_TRUE(!remove_gds_property(properties, 12));

    const char* text = "Property text";
    set_gds_property(properties, 13, text, strlen(text));
    EXPECT_TRUE(get_gds_property(properties, 12) == NULL);
    EXPECT_STRING_VALUE(get_gds_property(properties, 13), text, strlen(text));

    EXPECT_TRUE(remove_gds_property(properties, 13));
    EXPECT_TRUE(get_gds_property(properties, 13) == NULL);

    const char* second = "Second text";
    const char* third = "Third text";
    const char* fourth = "Fourth text";
    set_gds_property(properties, 13, second, strlen(second));
    set_gds_property(properties, 13, third, strlen(third));
    set_gds_property(properties, 14, fourth, strlen(fourth));
    EXPECT_STRING_VALUE(get_gds_property(properties, 13), third, strlen(third));

    // The most recently created GDS property is the first in the list.
    const std::vector<std::string> names = property_names(properties);
    EXPECT_EQ((int)names.size(), 2);
    if (names.size() == 2) {
        EXPECT_STREQ(names[0].c_str(), "S_GDS_PROPERTY");
        EXPECT_STREQ(names[1].c_str(), "S_GDS_PROPERTY");
        EXPECT_STRING_VALUE(get_gds_property(properties, 14), fourth, strlen(fourth));
        EXPECT_STRING_VALUE(get_gds_property(properties, 13), third, strlen(third));
    }
}

void test_properties(Property*& properties) {
    EXPECT_TRUE(properties == NULL);
    EXPECT_TRUE(get_property(properties, "None") == NULL);

    set_property(properties, "FIRST", (uint64_t)1, true);
    set_property(properties, "SECOND", 2.0, true);
    set_property(properties, "THIRD", (int64_t)-3, true);

    const uint8_t raw[] = {'U', 'R', 0, 'T', 'H', 0};
    std::vector<PropertyValue*> fourth_values;
    fourth_values.push_back(new_uint_value(1));
    fourth_values.push_back(new_real_value(2.0));
    fourth_values.push_back(new_int_value(-3));
    fourth_values.push_back(new_bytes_value((const uint8_t*)"FO", 2));
    fourth_values.push_back(new_bytes_value(raw, sizeof(raw)));
    add_property(properties, "FOURTH", fourth_values);

    set_property(properties, "FIRST", (int64_t)-1, true);

    const PropertyValue* first = get_property(properties, "FIRST");
    EXPECT_TRUE(first != NULL);
    if (first) {
        EXPECT_TRUE(first->type == PropertyType::Integer);
        EXPECT_EQ(first->integer, (int64_t)-1);
        EXPECT_TRUE(first->next == NULL);
    }

    EXPECT_EQ(remove_property(properties, "THIRD", false), (uint64_t)1);
    EXPECT_TRUE(get_property(properties, "THIRD") == NULL);

    const std::vector<std::string> names = property_names(properties);
    EXPECT_EQ((int)names.size(), 4);
    if (names.size() == 4) {
        EXPECT_STREQ(names[0].c_str(), "FIRST");
        EXPECT_STREQ(names[1].c_str(), "FOURTH");
        EXPECT_STREQ(names[2].c_str(), "SECOND");
        EXPECT_STREQ(names[3].c_str(), "FIRST");
    }

    // FOURTH holds all of its values, in insertion order.
    Property* fourth_property = properties;
    while (fourth_property && strcmp(fourth_property->name, "FOURTH") != 0)
        fourth_property = fourth_property->next;
    EXPECT_TRUE(fourth_property != NULL);
    if (fourth_property) {
        const PropertyValue* value = fourth_property->value;
        EXPECT_TRUE(value && value->type == PropertyType::UnsignedInteger);
        if (value) {
            EXPECT_EQ(value->unsigned_integer, (uint64_t)1);
        }
        value = value ? value->next : NULL;
        EXPECT_TRUE(value && value->type == PropertyType::Real);
        if (value) {
            EXPECT_NEAR(value->real, 2.0, 1e-15);
        }
        value = value ? value->next : NULL;
        EXPECT_TRUE(value && value->type == PropertyType::Integer);
        if (value) {
            EXPECT_EQ(value->integer, (int64_t)-3);
        }
        value = value ? value->next : NULL;
        EXPECT_STRING_VALUE(value, "FO", 2);
        value = value ? value->next : NULL;
        EXPECT_STRING_VALUE(value, (const char*)raw, sizeof(raw));
    }

    // Adding a value to an existing property prepends it to the value list.
    set_property(properties, "SECOND", (int64_t)7, false);
    const PropertyValue* second = get_property(properties, "SECOND");
    EXPECT_TRUE(second != NULL);
    if (second) {
        EXPECT_TRUE(second->type == PropertyType::Integer);
        EXPECT_EQ(second->integer, (int64_t)7);
        EXPECT_TRUE(second->next != NULL);
        EXPECT_TRUE(second->next->type == PropertyType::Real);
    }
}

void test_delete_gds_property(Property*& properties) {
    set_gds_property(properties, 100, "ba\0r", 4);
    set_gds_property(properties, 101, "baz", 3);
    set_gds_property(properties, 102, "quux", 4);

    std::vector<std::string> names = property_names(properties);
    EXPECT_EQ((int)names.size(), 3);

    EXPECT_TRUE(remove_gds_property(properties, 102));
    EXPECT_TRUE(get_gds_property(properties, 100) != NULL);
    EXPECT_STRING_VALUE(get_gds_property(properties, 100), "ba\0r", 4);
    EXPECT_STRING_VALUE(get_gds_property(properties, 101), "baz", 3);
    EXPECT_TRUE(get_gds_property(properties, 102) == NULL);
    EXPECT_EQ((int)property_names(properties).size(), 2);

    properties_clear(properties);

    set_gds_property(properties, 100, "ba\0r", 4);
    set_gds_property(properties, 101, "baz", 3);
    set_gds_property(properties, 102, "quux", 4);
    EXPECT_TRUE(remove_gds_property(properties, 101));
    EXPECT_TRUE(get_gds_property(properties, 101) == NULL);
    EXPECT_STRING_VALUE(get_gds_property(properties, 100), "ba\0r", 4);
    EXPECT_STRING_VALUE(get_gds_property(properties, 102), "quux", 4);
    EXPECT_EQ((int)property_names(properties).size(), 2);

    properties_clear(properties);

    set_gds_property(properties, 100, "ba\0r", 4);
    set_gds_property(properties, 101, "baz", 3);
    set_gds_property(properties, 102, "quux", 4);
    EXPECT_TRUE(remove_gds_property(properties, 100));
    EXPECT_TRUE(get_gds_property(properties, 100) == NULL);
    EXPECT_STRING_VALUE(get_gds_property(properties, 101), "baz", 3);
    EXPECT_STRING_VALUE(get_gds_property(properties, 102), "quux", 4);
    EXPECT_EQ((int)property_names(properties).size(), 2);
}

}  // namespace

TEST(Property, gds_properties) {
    Polygon* polygon = (Polygon*)allocate_clear(sizeof(Polygon));
    polygon->point_array = make_array<Vec2>({{-1, 0}, {0, -2}, {3, 0}, {0, 4}});
    test_gds_properties(polygon->properties);
    EXPECT_EQ((int)property_names(polygon->properties).size(), 2);
    polygon->clear();
    free_allocation(polygon);

    FlexPath* flexpath = new_flexpath(Vec2{0, 0}, 1, 0.1, 0, 1e-2, tag(0, 0));
    flexpath->segment(Vec2{0, 1}, NULL, NULL, false);
    test_gds_properties(flexpath->properties);
    flexpath->clear();
    free_allocation(flexpath);

    RobustPath* robustpath = new_robustpath(Vec2{0, 0}, 1, 0.1, 0, 1e-2, 1000, tag(0, 0));
    test_gds_properties(robustpath->properties);
    robustpath->clear();
    free_allocation(robustpath);

    Label* label = (Label*)allocate_clear(sizeof(Label));
    label->init("Label");
    test_gds_properties(label->properties);
    label->clear();
    free_allocation(label);

    Reference* reference = (Reference*)allocate_clear(sizeof(Reference));
    reference->init("EMPTY");
    test_gds_properties(reference->properties);
    reference->clear();
    free_allocation(reference);
}

TEST(Property, properties) {
    Polygon* polygon = (Polygon*)allocate_clear(sizeof(Polygon));
    polygon->point_array = make_array<Vec2>({{-1, 0}, {0, -2}, {3, 0}, {0, 4}});
    test_properties(polygon->properties);
    polygon->clear();
    free_allocation(polygon);

    FlexPath* flexpath = new_flexpath(Vec2{0, 0}, 1, 0.1, 0, 1e-2, tag(0, 0));
    flexpath->segment(Vec2{0, 1}, NULL, NULL, false);
    test_properties(flexpath->properties);
    flexpath->clear();
    free_allocation(flexpath);

    RobustPath* robustpath = new_robustpath(Vec2{0, 0}, 1, 0.1, 0, 1e-2, 1000, tag(0, 0));
    test_properties(robustpath->properties);
    robustpath->clear();
    free_allocation(robustpath);

    Label* label = (Label*)allocate_clear(sizeof(Label));
    label->init("Label");
    test_properties(label->properties);
    label->clear();
    free_allocation(label);

    Reference* reference = (Reference*)allocate_clear(sizeof(Reference));
    reference->init("EMPTY");
    test_properties(reference->properties);
    reference->clear();
    free_allocation(reference);

    Cell* cell = new_cell("CELL");
    test_properties(cell->properties);
    free_cell(cell);

    Library library = {};
    library.init("Name", 1e-6, 1e-9);
    test_properties(library.properties);
    library.clear();
}

TEST(Property, delete_gds_property) {
    FlexPath* flexpath = new_flexpath(Vec2{0, 0}, 1, 2, 0, 1e-2, tag(0, 0));
    test_delete_gds_property(flexpath->properties);
    flexpath->clear();
    free_allocation(flexpath);

    Label* label = (Label*)allocate_clear(sizeof(Label));
    label->init("foo");
    test_delete_gds_property(label->properties);
    label->clear();
    free_allocation(label);

    Polygon* polygon = (Polygon*)allocate_clear(sizeof(Polygon));
    *polygon = rectangle(Vec2{0, 0}, Vec2{1, 1}, tag(0, 0));
    test_delete_gds_property(polygon->properties);
    polygon->clear();
    free_allocation(polygon);

    Reference* reference = (Reference*)allocate_clear(sizeof(Reference));
    reference->init("foo");
    test_delete_gds_property(reference->properties);
    reference->clear();
    free_allocation(reference);

    RobustPath* robustpath = new_robustpath(Vec2{0.5, 50}, 1, 0, 0, 1e-2, 1000, tag(0, 0));
    test_delete_gds_property(robustpath->properties);
    robustpath->clear();
    free_allocation(robustpath);
}
