// One small text file that says what happened, for when the game closes by itself.
#pragma once

#include <string>

std::wstring logFolder();  // where the game keeps its files for this player
// Starts the file anew. old: where the last one is kept, or empty. Without this call nothing is ever written.
void openLog(const std::wstring& file, const std::wstring& old);
// One line, with the time in front of it.
void logLine(const char* format, ...) __attribute__((format(printf, 1, 2)));
void logWindows();  // the version of Windows
void logCrashes();  // from now on a crash is written down before the game closes
