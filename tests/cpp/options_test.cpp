// Saving the choices of the player and reading them back.
#include "check.hpp"
#include "ui/menu.hpp"
#include "ui/options.hpp"

#include <windows.h>

#include <string>

static const std::wstring FILE_NAME = L"options_test.txt";

static void write(const char* text) {
  if (FILE* file = _wfopen(FILE_NAME.c_str(), L"w")) {
    fputs(text, file);
    fclose(file);
  }
}
static bool exists(const std::wstring& file) { return GetFileAttributesW(file.c_str()) != INVALID_FILE_ATTRIBUTES; }

static void everythingComesBack() {
  Options o;
  o.steering = MOUSE;
  o.assist = 2;
  o.sensitivity = 95;
  o.wet = 1;
  o.night = DUSK;
  o.hud = 0;
  o.volume = 0;
  o.power = 0;
  o.keys.give(DO_GAS, KEY_UP);
  o.keys.give(DO_HALF, KEY_ENTER);
  o.keys.give(DO_SOUND, KEY_R);
  for (o.bike = 0; o.bike < bikeCount(); o.bike++) {
    CHECK(saveOptions(o, FILE_NAME));
    const Options back = loadOptions(FILE_NAME);
    CHECK(back.steering == o.steering && back.assist == o.assist && back.sensitivity == o.sensitivity);
    CHECK(back.wet == o.wet && back.night == o.night && back.hud == o.hud && back.volume == o.volume &&
          back.power == o.power && back.bike == o.bike);
    for (int i = 0; i < ACTION_COUNT; i++) CHECK(back.keys.of(i) == o.keys.of(i));
  }
  CHECK(!exists(FILE_NAME + L".new"));
}

static void aBadLineIsSkipped() {
  write("steering 1\nwet\nassist two\ntraffic 1 2\n\n\x01\xff%%\ncrashes 99\nsensitivity 40x\nvolume 35\ncamera 2");
  const Options o = loadOptions(FILE_NAME), normal;
  CHECK(o.steering == 1 && o.volume == 35 && o.camera == 2);
  CHECK(o.wet == normal.wet && o.assist == normal.assist && o.traffic == normal.traffic);
  CHECK(o.crashes == normal.crashes && o.sensitivity == normal.sensitivity);
}

static void damagedKeysNeverShareAKey() {
  write("key.gas 31\nkey.brake oops\nkey.left 1\nkey.right 99999\nkey.clutch 31\n");
  const Options o = loadOptions(FILE_NAME);
  for (int a = 0; a < ACTION_COUNT; a++) {
    CHECK(KeyMap::allowed(o.keys.of(a)));
    for (int b = 0; b < a; b++) CHECK(o.keys.of(a) != o.keys.of(b));
  }
  CHECK(o.keys.of(DO_CLUTCH) == KEY_S && o.keys.of(DO_LEFT) == KEY_A);
}

static void oldFilesKeepTheirBike() {
  write("bike 3\nvolume 20\n");
  CHECK(loadOptions(FILE_NAME).bike == 3 && !strcmp(bikeAt(3).id, "ninja-h2r"));
  for (const char* wrong : {"bike 99\n", "bike -1\n", "bike moped\n"}) {
    write(wrong);
    CHECK(loadOptions(FILE_NAME).bike == 0);
  }
}

static void aFailedSaveIsToldAndKeepsTheOldFile() {
  write("volume 35\n");
  Options o;
  CHECK(!saveOptions(o, L"no such folder/options.txt"));
  CHECK(!saveOptions(o, L""));
  SetFileAttributesW(FILE_NAME.c_str(), FILE_ATTRIBUTE_READONLY);
  CHECK(!saveOptions(o, FILE_NAME));
  SetFileAttributesW(FILE_NAME.c_str(), FILE_ATTRIBUTE_NORMAL);
  CHECK(loadOptions(FILE_NAME).volume == 35);
  CHECK(!exists(FILE_NAME + L".new"));
  Menu menu;
  bool works = false;
  menu.onSave = [&] { return works; };
  menu.save();
  CHECK(menu.saveFailed);
  works = true;
  menu.save();
  CHECK(!menu.saveFailed);
}

int main() {
  everythingComesBack();
  aBadLineIsSkipped();
  oldFilesKeepTheirBike();
  damagedKeysNeverShareAKey();
  aFailedSaveIsToldAndKeepsTheOldFile();
  CHECK(loadOptions(L"no such file").volume == Options().volume);
  DeleteFileW(FILE_NAME.c_str());
  return done();
}
