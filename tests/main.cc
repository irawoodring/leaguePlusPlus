// Copyright 2026 Ira Woodring
// SPDX-License-Identifier: MIT
//
// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: tests/main.cc
//
// Runs the tests, and reports how it went.

// You can start this program by hand, too:
//
//     ./build/tests/engine_tests            runs everything
//     ./build/tests/engine_tests physics    runs one group
//
// Each line of the output begins with "ok" or "FAIL". When a check fails, you
// also see the file and the line, so you know where to look.
#include <exception>
#include <iostream>
#include <ostream>
#include <string>

#include "tests/check.h"

// Runs one suite, or every test if no suite is named.
int main(int argc, char** argv) {
  // The name of a group may be given on the command line: engine_tests
  // physics
  const std::string suite = argc > 1 ? argv[1] : "";

  // Count the tests that we have run.
  int ran = 0;

  // By now, every TEST in every file has put itself on this list.
  for (const league::Test& test : league::AllTests()) {
    // A group was asked for, and this test is not in it, so skip it.
    if (!suite.empty() && test.suite != suite) {
      continue;
    }

    // If the number goes up while the test runs, the test has failed.
    const int before = league::failures;

    // A test might throw an error that it did not expect. Catch it here, so
    // that the remaining tests still get their turn.
    try {
      test.body();
    } catch (const std::exception& e) {
      ++league::failures;
      std::cerr << "unexpected exception: " << e.what() << "\n";
    }

    // One line for every test.
    std::cout << (league::failures == before ? "ok    " : "FAIL  ")
              << test.suite << "." << test.name << std::endl;
    ++ran;
  }

  // Running no tests at all is probably a spelling mistake, so that counts as
  // a failure too.
  if (ran == 0) {
    std::cerr << "no tests in suite '" << suite << "'\n";
  }

  // 0 means success. CTest looks at this number.
  return league::failures == 0 && ran > 0 ? 0 : 1;
}
