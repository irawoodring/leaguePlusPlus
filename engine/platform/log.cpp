// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: engine/platform/log.cpp
//
// The bodies of the two functions promised in log.hpp.

// A source file includes its own header first. If the two ever disagree, the
// compiler tells us at once.
#include "platform/log.hpp"

#include <iostream>

namespace eng {

// std::cout is the terminal's normal output. "<<" sends things to it, one after
// another. std::endl ends the line, and makes sure that it appears immediately,
// even if the program crashes straight afterwards.
void logInfo(const std::string& message) { std::cout << "[info]  " << message << std::endl; }

// std::cerr is a second channel, kept for errors. It also shows up in the
// terminal, but other programs can tell the two apart.
void logError(const std::string& message) { std::cerr << "[error] " << message << std::endl; }

}  // namespace eng
