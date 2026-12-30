// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: tests/temporary_folder.cc
//
// Creates, copies and deletes files with the help of SDL.
//
// C++ has a library of its own for this, called <filesystem>. Google's style
// guide does not allow it, partly because it has had security problems.

#include "temporary_folder.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <chrono>
#include <fstream>
#include <string>
#include <vector>

namespace league {

std::vector<std::string> ListFolder(const std::string& folder) {
    // SDL makes the list, and we have to give it back with SDL_free(). So copy
    // the names into a vector, which looks after itself.
    int count = 0;
    char** names = SDL_GlobDirectory(folder.c_str(), nullptr, 0, &count);
    std::vector<std::string> result;
    for (int i = 0; i < count; ++i) {
        result.push_back(names[i]);
    }
    SDL_free(names);

    // In alphabetical order, a folder comes before the things inside it.
    std::ranges::sort(result);
    return result;
}

// Use the time to make up a name. TEMPORARY_FOLDER comes from CMakeLists.txt,
// and is inside the build folder.
TemporaryFolder::TemporaryFolder() {
    const auto stamp =
        std::chrono::steady_clock::now().time_since_epoch().count();
    path_ = std::string(TEMPORARY_FOLDER) + "/test_" + std::to_string(stamp);
    SDL_CreateDirectory(path_.c_str());
}

// Only an empty folder can be deleted. So go through the list backwards, and
// delete the things in a folder before the folder itself.
TemporaryFolder::~TemporaryFolder() {
    std::vector<std::string> names = ListFolder(path_);
    std::ranges::reverse(names);
    for (const std::string& name : names) {
        SDL_RemovePath((path_ + "/" + name).c_str());
    }
    SDL_RemovePath(path_.c_str());
}

void TemporaryFolder::CopyFrom(const std::string& original) const {
    for (const std::string& name : ListFolder(original)) {
        const std::string from = original + "/" + name;
        const std::string to = path_ + "/" + name;

        // Is it a folder, or a file?
        SDL_PathInfo info;
        if (SDL_GetPathInfo(from.c_str(), &info) &&
            info.type == SDL_PATHTYPE_DIRECTORY) {
            SDL_CreateDirectory(to.c_str());
        } else {
            SDL_CopyFile(from.c_str(), to.c_str());
        }
    }
}

void TemporaryFolder::Write(const std::string& file,
                            const std::string& text) const {
    // Everything before the last / is the folder. npos means "not found".
    const size_t slash = file.rfind('/');
    if (slash != std::string::npos) {
        SDL_CreateDirectory((path_ + "/" + file.substr(0, slash)).c_str());
    }

    // An ofstream is a file that you write to with "<<", like std::cout.
    std::ofstream(path_ + "/" + file) << text;
}

void TemporaryFolder::Remove(const std::string& file) const {
    SDL_RemovePath((path_ + "/" + file).c_str());
}

}  // namespace league
