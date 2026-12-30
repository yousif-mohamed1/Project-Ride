// The choices of the player, kept in a small text file: a name and a value on each line.
#pragma once

#include "play/settings.hpp"

#include <string>

std::wstring optionsFile();  // where they are for this player. Makes the folder
Options loadOptions(const std::wstring& file);
bool saveOptions(const Options& options, const std::wstring& file);  // false: not saved, and the old file is untouched
