// What the words after the name of the program ask for.
#pragma once

#include <cwchar>

// The hidden test ride needs --picture <file>. Anything else starts the game: Windows passes the name of a file that
// is dropped on the program, and that file must stay as it is. Returns the file to write, or nullptr.
inline const wchar_t* pictureFile(int count, const wchar_t* const* words) {
  return count > 2 && !std::wcscmp(words[1], L"--picture") ? words[2] : nullptr;
}
