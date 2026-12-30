#include "ui/key_names.hpp"

#include <windows.h>

#include <cstdio>
#include <cwctype>

// Windows writes some names in capitals and some not: SPACE, Shift.
static std::string tidy(const wchar_t* name, int length) {
  std::string word;
  bool first = true;
  for (int i = 0; i < length; i++) {
    const wchar_t letter = wchar_t(first ? towupper(name[i]) : towlower(name[i]));
    if (letter < 32 || (letter > 126 && letter < 161) || letter > 255) return "";  // we cannot draw it, as in Arabic
    word += char(letter);
    first = name[i] == L' ';
  }
  return word;
}

std::string keyName(int key) {
  wchar_t name[32];
  const int length = GetKeyNameTextW(LONG(key) << 16, name, int(std::size(name)));
  if (const std::string word = tidy(name, length); !word.empty()) return word;
  // The name on an English keyboard.
  static const char ROWS[] = "1234567890-=\0\0QWERTYUIOP[]\0\0ASDFGHJKL;'`\0\\ZXCVBNM,./";
  if (key >= 2 && key < 2 + int(sizeof ROWS) - 1 && ROWS[key - 2]) return std::string(1, ROWS[key - 2]);
  char number[16];
  snprintf(number, sizeof number, "Key %d", key);
  return number;
}
