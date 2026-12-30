#!/usr/bin/env python3
"""Checks that our C++ follows Google's style guide.

L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
File: tools/check_style.py

The README explains how to install what this needs. Then, from any folder:
    python tools/check_style.py          shows the problems
    python tools/check_style.py --fix    first repairs the spaces and lines

The project must have been built once, because clang-tidy reads the code in the
same way as the compiler, and needs to know the same settings.
"""

import os
import platform
import re
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

# The folder of the whole project, found from the place where this file is.
PROJECT = Path(__file__).resolve().parent.parent

# The first lines of every C++ file. The third line depends on the file.
HEADER = """\
// Copyright 2026 Ira Woodring
// SPDX-License-Identifier: MIT
//
// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: {path}
//
"""


# Finds a program that was installed together with this Python.
def tool(name):
    folder = Path(sys.executable).parent
    for file in (folder / name, folder / f"{name}.exe"):
        if file.exists():
            return str(file)
    return name


# Runs a program. Gives back what it printed, or nothing if it was satisfied.
def run(*command):
    result = subprocess.run(
        command, cwd=PROJECT, capture_output=True, text=True, encoding="utf-8"
    )
    return result.stdout + result.stderr if result.returncode else ""


# Returns the include guard that a header should have. For example,
# engine/math/vec2.h has LEAGUE_ENGINE_MATH_VEC2_H_.
def guard_name(path):
    return "LEAGUE_" + re.sub(r"[^A-Z0-9]", "_", path.upper()) + "_"


# Checks the first lines and the include guard, which the other programs cannot
# do, because they do not know our project.
def check_own_rules(path):
    text = (PROJECT / path).read_text(encoding="utf-8")
    problems = []
    if not text.startswith(HEADER.format(path=path)):
        problems.append(f"{path}:1: the first lines should be:\n{HEADER.format(path=path)}")

    if path.endswith(".h"):
        guard = guard_name(path)
        start = f"\n#ifndef {guard}\n#define {guard}\n"
        if start not in text or not text.endswith(f"\n#endif  // {guard}\n"):
            problems.append(f"{path}:1: the include guard should be {guard}\n")
    return "".join(problems)


# Runs clang-tidy on one file. This is the slow part.
def check_with_clang_tidy(path):
    command = [tool("clang-tidy"), "-p", "build", "--quiet"]

    # On a Mac, tell it where Apple keeps the headers of C++.
    if platform.system() == "Darwin":
        sdk = subprocess.check_output(["xcrun", "--show-sdk-path"], text=True)
        command += ["--extra-arg=-isysroot", f"--extra-arg={sdk.strip()}"]
    return run(*command, path)


def main():
    if not (PROJECT / "build" / "compile_commands.json").exists():
        sys.exit("Build the project first: cmake --preset debug, and then "
                 "cmake --build --preset debug")

    # Ask Git for our files, so that we do not check those of the libraries.
    # The two options add new files that have not been committed yet.
    listed = subprocess.check_output(
        ["git", "ls-files", "--cached", "--others", "--exclude-standard",
         "*.cc", "*.h"],
        cwd=PROJECT, text=True,
    )
    files = [f for f in listed.splitlines() if (PROJECT / f).exists()]
    sources = [f for f in files if f.endswith(".cc")]

    if "--fix" in sys.argv:
        run(tool("clang-format"), "-i", *files)

    results = {
        "our own rules": "".join(check_own_rules(f) for f in files),
        "clang-format": run(tool("clang-format"), "--dry-run", "--Werror", *files),
        "cpplint": run(tool("cpplint"), "--quiet", "--extensions=cc,h", *files),
    }

    # Check several files at the same time, one on each core of the processor.
    with ThreadPoolExecutor(os.cpu_count()) as pool:
        results["clang-tidy"] = "".join(pool.map(check_with_clang_tidy, sources))

    for name, problems in results.items():
        print(f"{'FAIL' if problems else 'ok  '}  {name}")
        if problems:
            print(problems)
    print(f"{len(files)} files checked")

    # Zero means success. Anything else makes the check on GitHub fail.
    return 1 if any(results.values()) else 0


if __name__ == "__main__":
    sys.exit(main())
