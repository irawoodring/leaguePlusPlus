// Copyright 2026 Ira Woodring
// SPDX-License-Identifier: MIT
//
// L.E.A.G.U.E (Laker Educationally Accessible Game Unraveling Engine)
// File: tests/temporary_folder.h
//
// A folder for the files of one test, which cleans up after itself.

#ifndef LEAGUE_TESTS_TEMPORARY_FOLDER_H_
#define LEAGUE_TESTS_TEMPORARY_FOLDER_H_

#include <string>
#include <vector>

namespace league {

// Returns everything inside a folder, including what is in the folders inside
// it. The names are relative to the folder, such as "scripts/player.lua".
std::vector<std::string> ListFolder(const std::string& folder);

// Creates a new folder, and deletes it with everything in it at the end.
// Example:
//
//     TemporaryFolder folder;
//     folder.Write("scripts/thing.lua", "return {}");
class TemporaryFolder {
 public:
  // Makes a folder with a name that nobody else is using.
  TemporaryFolder();

  // Deletes the folder. As this is a destructor, it happens even if the test
  // fails.
  ~TemporaryFolder();

  // There must only be one owner of the folder. See window.h.
  TemporaryFolder(const TemporaryFolder&) = delete;
  TemporaryFolder& operator=(const TemporaryFolder&) = delete;

  // Copies another folder into this one, with everything that is in it.
  void CopyFrom(const std::string& original) const;

  // Writes a file, and replaces it if it is already there. If its name
  // contains a folder, such as "levels/one.lua", that is created too.
  void Write(const std::string& file, const std::string& text) const;

  // Deletes one file.
  void Remove(const std::string& file) const;

  // Returns where the folder is.
  const std::string& path() const { return path_; }

 private:
  std::string path_;
};

}  // namespace league

#endif  // LEAGUE_TESTS_TEMPORARY_FOLDER_H_
