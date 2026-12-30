// Copyright 2026 Ira Woodring
// SPDX-License-Identifier: MIT
//
// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: engine/platform/log.h
//
// Writes messages to the terminal, for the programmer to read.
//
// HEADER AND SOURCE FILES
// Most code comes in pairs. The header (.h) lists what is available, like a
// menu. The source file (.cc) holds the instructions, like the kitchen. Other
// files include only the header, so they need not care how the work is done.

#ifndef LEAGUE_ENGINE_PLATFORM_LOG_H_
#define LEAGUE_ENGINE_PLATFORM_LOG_H_
#include <string>

namespace league {

// Writes an ordinary message to the terminal, on a line of its own.
//
// This is a DECLARATION. It ends with a semicolon instead of a { body }. It
// promises the compiler that such a function exists somewhere.
//
// "void" means that the function gives nothing back. std::string is a piece of
// text, and passing it by const reference avoids copying all its letters.
void LogInfo(const std::string& message);

// Writes a message about something that went wrong. It is separate from
// LogInfo() so that errors stand out, and so that the tests can search for
// them.
void LogError(const std::string& message);

}  // namespace league

#endif  // LEAGUE_ENGINE_PLATFORM_LOG_H_
