// check.hpp: our own tiny test framework.
//
// WHY WRITE TESTS?
// A test is a small program that uses the engine and checks the
// result. You write it once, and run it after every change. If
// you break something, you find out in seconds, and not weeks
// later in front of your players.
//
// Large projects use a ready-made framework, such as Catch2
// or GoogleTest. Ours has about thirty lines, so that you
// can see there is no magic in it.

#pragma once
// A very small test framework. TEST(suite, name) { CHECK(...); }
#include <cmath>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

// One test: the group it belongs to, its name, and the
// code to run. std::function can hold any function, and
// here it is one without parameters.
struct Test {
    std::string suite, name;
    std::function<void()> body;
};

// The list of all tests. Being "static", it is created the first time
// that somebody asks for it, and is then kept until the program ends.
inline std::vector<Test>& allTests() {
    static std::vector<Test> tests;
    return tests;
}

// How many checks have failed so far.
inline int failures = 0;

// A trick: creating an AddTest object puts a test on the list. The TEST
// macro below makes one for each test, before main() begins. So we never
// need to write a list of all the tests ourselves.
struct AddTest {
    AddTest(const char* suite, const char* name, std::function<void()> body) {
        allTests().push_back({suite, name, std::move(body)});
    }
};

// MACROS A macro is text that is replaced before the compiler sees it.
// "##" joins two words together, and "#" puts quotation marks around one.
// Avoid macros when you can, because they are hard to read, as you see.
// They are useful here, since a function cannot create another function.
//
// The backslashes say that the macro continues on the next line.
#define TEST(suite, name)                                               \
    static void suite##_##name();                                       \
    static const AddTest add_##suite##_##name(#suite, #name, suite##_##name); \
    static void suite##_##name()

// Checks that something is true. If not, it prints the line and
// carries on, so that one run can show several problems. The "do
// ... while (false)" is a well-known trick that lets us use the
// macro like an ordinary statement.
#define CHECK(condition)                                                              \
    do {                                                                              \
        if (!(condition)) {                                                           \
            ++failures;                                                               \
            std::cerr << __FILE__ << ":" << __LINE__ << ": failed: " #condition "\n"; \
        }                                                                             \
    } while (false)

// Computers cannot store most fractions exactly: 0.1 + 0.2
// is not quite 0.3. So never compare floats with ==. Ask
// whether they are close enough.
#define CHECK_NEAR(a, b, tolerance) CHECK(std::abs((a) - (b)) <= (tolerance))
