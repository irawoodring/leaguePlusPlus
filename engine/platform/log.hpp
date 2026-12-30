// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: engine/platform/log.hpp
//
// Writes messages to the terminal, for the programmer to read.
//
// HEADER AND SOURCE FILES
// Most code comes in pairs. The header (.hpp) lists what is available, like a
// menu. The source file (.cpp) holds the instructions, like the kitchen. Other
// files include only the header, so they need not care how the work is done.

#ifndef LEAGUE_ENGINE_PLATFORM_LOG_HPP_
#define LEAGUE_ENGINE_PLATFORM_LOG_HPP_
#include <string>

namespace eng {

// Writes an ordinary message to the terminal, on a line of its own.
//
// This is a DECLARATION. It ends with a semicolon instead of a { body }. It
// promises the compiler that such a function exists somewhere.
//
// "void" means that the function gives nothing back. std::string is a piece of
// text, and passing it by const reference avoids copying all its letters.
void logInfo(const std::string& message);

// Writes a message about something that went wrong. It is separate from
// logInfo() so that errors stand out, and so that the tests can search for
// them.
void logError(const std::string& message);

}  // namespace eng

#endif  // LEAGUE_ENGINE_PLATFORM_LOG_HPP_
