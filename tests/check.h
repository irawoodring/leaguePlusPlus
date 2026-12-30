// Copyright 2026 Ira Woodring
// SPDX-License-Identifier: MIT
//
// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: tests/check.h
//
// Our own tiny test framework.
//
// WHY WRITE TESTS?
// A test is a small program that uses the engine and checks the result. You
// write it once, and run it after every change. If you break something, you
// find out in seconds, and not weeks later in front of your players.
//
// Large projects use a ready-made framework, such as Catch2 or GoogleTest. Ours
// has about thirty lines, so that you can see there is no magic in it.

#ifndef LEAGUE_TESTS_CHECK_H_
#define LEAGUE_TESTS_CHECK_H_

// The macros at the end of this file need these two. A tool that looks for
// unused headers does not see that, so "keep" tells it to leave them alone.
#include <cmath>  // IWYU pragma: keep
#include <functional>
#include <iostream>  // IWYU pragma: keep
#include <string>
#include <utility>
#include <vector>

namespace league {

// One test: the group it belongs to, its name, and the code to run.
// std::function can hold any function, and here it is one without parameters.
struct Test {
  std::string suite, name;
  std::function<void()> body;
};

// Returns the list of all tests. Being "static", it is created the first time
// that somebody asks for it, and is then kept until the program ends.
//
// "new" without a "delete" is normally a mistake. Here it is on purpose: the
// list is never destroyed, so it cannot disappear while something still uses it
// at the very end of the program.
inline std::vector<Test>& AllTests() {
  static std::vector<Test>& tests = *new std::vector<Test>;
  return tests;
}

// How many checks have failed so far.
inline int failures = 0;

// Puts a test on the list, simply by being created.
//
// The TEST macro below makes one for each test, before main() begins. So we
// never need to write a list of all the tests ourselves.
struct AddTest {
  AddTest(const char* suite, const char* name, std::function<void()> body) {
    // std::move gives the function to the list, instead of copying it.
    AllTests().push_back({suite, name, std::move(body)});
  }
};

}  // namespace league

// Defines a test, and puts it on the list. Example:
//
//     LEAGUE_TEST(Math, Adding) { LEAGUE_CHECK(1 + 1 == 2); }
//
// A MACRO is text that is replaced before the compiler sees it. "##" joins two
// words together, and "#" puts quotation marks around one. Avoid macros when
// you can, because they are hard to read, as you see. They are useful here,
// since a function cannot create another function.
//
// The names begin with LEAGUE_, because macros ignore namespaces. Without that,
// they might clash with the macros of another library.
//
// The backslashes say that the macro continues on the next line.
#define LEAGUE_TEST(suite, name)                                     \
  static void suite##name##Test();                                   \
  static const league::AddTest kAdd##suite##name(#suite, #name,      \
                                                 suite##name##Test); \
  static void suite##name##Test()

// Checks that something is true. If not, it prints the line and carries on, so
// that one run can show several problems. The "do ... while (false)" is a
// well-known trick that lets us use the macro like an ordinary statement.
#define LEAGUE_CHECK(condition)                  \
  do {                                           \
    if (!(condition)) {                          \
      ++league::failures;                        \
      std::cerr << __FILE__ << ":" << __LINE__   \
                << ": failed: " #condition "\n"; \
    }                                            \
  } while (false)

// Checks that two numbers differ by no more than `tolerance`.
//
// Computers cannot store most fractions exactly: 0.1 + 0.2 is not quite 0.3. So
// never compare floats with ==. Ask whether they are close enough.
#define LEAGUE_CHECK_NEAR(a, b, tolerance) \
  LEAGUE_CHECK(std::abs((a) - (b)) <= (tolerance))

#endif  // LEAGUE_TESTS_CHECK_H_
