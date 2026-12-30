#include "ui/xinput.hpp"

#include <windows.h>
#include <xinput.h>

// Looked up while the game runs, so the game also starts where the library is missing.
static decltype(&XInputGetState) findReader() {
  for (const wchar_t* name : {L"xinput1_4.dll", L"xinput1_3.dll", L"xinput9_1_0.dll"})
    if (const HMODULE library = LoadLibraryExW(name, nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32))
      if (const FARPROC found = GetProcAddress(library, "XInputGetState"))
        return reinterpret_cast<decltype(&XInputGetState)>(reinterpret_cast<void*>(found));
  return nullptr;
}

bool readPad(int place, PadState& state) {
  static const auto reader = findReader();
  XINPUT_STATE raw = {};
  if (!reader || reader(DWORD(place), &raw) != ERROR_SUCCESS) return false;
  const XINPUT_GAMEPAD& pad = raw.Gamepad;
  state = {pad.wButtons, pad.bLeftTrigger, pad.bRightTrigger, pad.sThumbLX, pad.sThumbLY};
  return true;
}
