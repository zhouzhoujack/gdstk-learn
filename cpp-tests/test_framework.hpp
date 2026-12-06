/*
Copyright 2020 Lucas Heitzmann Gabrielli.
This file is part of gdstk, distributed under the terms of the
Boost Software License - Version 1.0.  See the accompanying
LICENSE file or <http://www.boost.org/LICENSE_1_0.txt>
*/

// Minimal self-contained test framework for the C++ test suite.  The project
// has no external testing dependency (no Catch2/GoogleTest), so this header
// provides just enough: test registration, assertions with file:line reports,
// and a runner.  Each test executable defines its main with TEST_MAIN(name).

#ifndef GDSTK_TESTS_TEST_FRAMEWORK_HPP
#define GDSTK_TESTS_TEST_FRAMEWORK_HPP

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <sstream>
#include <string>
#include <type_traits>
#include <vector>

namespace testfw {

struct TestCase {
    const char* name;
    void (*function)();
};

inline std::vector<TestCase>& registry() {
    static std::vector<TestCase> tests;
    return tests;
}

inline std::string& suite_name() {
    static std::string name = "tests";
    return name;
}

// Messages collected during the execution of a single test.
inline std::vector<std::string>& messages() {
    static std::vector<std::string> m;
    return m;
}

struct Registrar {
    Registrar(const char* name, void (*function)()) {
        registry().push_back(TestCase{name, function});
    }
};

inline void fail(const char* file, int line, const std::string& message) {
    std::ostringstream os;
    os << file << ":" << line << ": " << message;
    messages().push_back(os.str());
}

inline void check_true(bool condition, const char* expression, const char* file, int line) {
    if (!condition) fail(file, line, std::string("check failed: ") + expression);
}

template <class A, class B>
inline void check_equal(const A& actual, const B& expected, const char* expression,
                        const char* file, int line) {
    typedef typename std::common_type<A, B>::type Common;
    if (!(static_cast<Common>(actual) == static_cast<Common>(expected))) {
        std::ostringstream os;
        os << expression << ": expected " << expected << ", got " << actual;
        fail(file, line, os.str());
    }
}

inline void check_str_equal(const char* actual, const char* expected, const char* file, int line) {
    const bool ok = (actual == NULL && expected == NULL) ||
                    (actual != NULL && expected != NULL && strcmp(actual, expected) == 0);
    if (!ok) {
        std::ostringstream os;
        os << "expected \"" << (expected ? expected : "(null)") << "\", got \""
           << (actual ? actual : "(null)") << "\"";
        fail(file, line, os.str());
    }
}

inline void check_close(double actual, double expected, double tolerance, const char* expression,
                        const char* file, int line) {
    if (!(fabs(actual - expected) <= tolerance)) {
        std::ostringstream os;
        os.precision(12);
        os << expression << ": expected " << expected << " +/- " << tolerance << ", got " << actual;
        fail(file, line, os.str());
    }
}

inline void check_vec2(const double* actual, double x, double y, double tolerance,
                       const char* expression, const char* file, int line) {
    if (!(fabs(actual[0] - x) <= tolerance) || !(fabs(actual[1] - y) <= tolerance)) {
        std::ostringstream os;
        os.precision(12);
        os << expression << ": expected (" << x << ", " << y << ") +/- " << tolerance << ", got ("
           << actual[0] << ", " << actual[1] << ")";
        fail(file, line, os.str());
    }
}

inline int run_all(const char* suite) {
    suite_name() = suite;
    uint64_t failed_tests = 0;
    for (size_t i = 0; i < registry().size(); i++) {
        const TestCase& test = registry()[i];
        messages().clear();
        test.function();
        if (messages().empty()) {
            printf("[ OK ] %s.%s\n", suite, test.name);
        } else {
            failed_tests++;
            printf("[FAIL] %s.%s\n", suite, test.name);
            for (size_t j = 0; j < messages().size(); j++)
                printf("       %s\n", messages()[j].c_str());
        }
        fflush(stdout);
    }
    printf("%s: %zu tests, %" PRIu64 " failed\n", suite, registry().size(), failed_tests);
    return failed_tests == 0 ? 0 : 1;
}

}  // namespace testfw

#define TEST(name)                                                                 \
    static void testfw_test_##name();                                              \
    static ::testfw::Registrar testfw_registrar_##name(#name, testfw_test_##name); \
    static void testfw_test_##name()

#define CHECK(condition) ::testfw::check_true((bool)(condition), #condition, __FILE__, __LINE__)

#define CHECK_EQ(actual, expected) \
    ::testfw::check_equal((actual), (expected), #actual " == " #expected, __FILE__, __LINE__)

#define CHECK_STR_EQ(actual, expected) \
    ::testfw::check_str_equal((actual), (expected), __FILE__, __LINE__)

#define CHECK_CLOSE(actual, expected, tolerance)                                                \
    ::testfw::check_close((double)(actual), (double)(expected), (tolerance), #actual, __FILE__, \
                          __LINE__)

#define CHECK_VEC2(actual, x, y) \
    ::testfw::check_vec2((actual).e, (x), (y), 1e-9, #actual, __FILE__, __LINE__)

#define CHECK_VEC2_CLOSE(actual, x, y, tolerance) \
    ::testfw::check_vec2((actual).e, (x), (y), (tolerance), #actual, __FILE__, __LINE__)

#define TEST_MAIN(suite) \
    int main() { return ::testfw::run_all(suite); }

#endif  // GDSTK_TESTS_TEST_FRAMEWORK_HPP
