#include "ui/options.hpp"

#include <windows.h>
#include <io.h>
#include <shlobj.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>

static const struct {
  const char* name;
  int Options::* value;
  int low, high;
} SAVED[] = {{"steering", &Options::steering, 0, 2},
             {"assist", &Options::assist, 0, 2},
             {"sensitivity", &Options::sensitivity, 10, 150},
             {"wet", &Options::wet, 0, 1},
             {"night", &Options::night, 0, 3},
             {"hud", &Options::hud, 0, 1},
             {"traffic", &Options::traffic, 0, 2},
             {"crashes", &Options::crashes, 0, 2},
             {"camera", &Options::camera, 0, 2},
             {"shakeOff", &Options::shakeOff, 0, 1},
             {"recorded", &Options::recorded, 0, 1},
             {"volume", &Options::volume, 0, 100},
             {"rays", &Options::rays, 0, 1},
             {"suspension", &Options::suspension, 0, 2},
             {"gearing", &Options::gearing, 0, 2},
             {"power", &Options::power, 0, 2}};

// Until version 0.31 the bike was saved as its place in this list. Do not change it.
static const char* const OLD_BIKES[] = {"supercharged-1000", "superbike-1000", "sport-600", "ninja-h2r", "s-1000-rr"};

std::wstring optionsFile() {
  wchar_t folder[MAX_PATH] = {};
  if (FAILED(SHGetFolderPathW(nullptr, CSIDL_LOCAL_APPDATA, nullptr, 0, folder))) return L"";
  const std::wstring mine = std::wstring(folder) + L"\\Project Ride";
  CreateDirectoryW(mine.c_str(), nullptr);
  return mine + L"\\options.txt";
}

// A line that makes no sense changes nothing.
static void readLine(Options& options, const char* line) {
  char name[32], word[32], more;
  if (sscanf(line, "%31s %31s %c", name, word, &more) != 2) return;
  char* end;
  const long value = strtol(word, &end, 10);
  const bool isNumber = *end == 0;
  if (!strcmp(name, "bike")) {
    const char* id = word;
    if (isNumber) {
      if (value < 0 || value >= long(std::size(OLD_BIKES))) return;
      id = OLD_BIKES[value];
    }
    for (int i = 0; i < bikeCount(); i++)
      if (!strcmp(id, bikeAt(i).id)) options.bike = i;
    return;
  }
  for (int i = 0; i < ACTION_COUNT; i++)
    if (isNumber && !strcmp(name, ACTIONS[i].id) && KeyMap::allowed(int(value))) options.keys.give(i, int(value));
  for (const auto& s : SAVED)
    if (isNumber && !strcmp(name, s.name) && value >= s.low && value <= s.high) options.*s.value = int(value);
}

Options loadOptions(const std::wstring& path) {
  Options options;
  if (FILE* file = _wfopen(path.c_str(), L"r")) {
    char line[200];
    while (fgets(line, sizeof line, file)) readLine(options, line);
    fclose(file);
  }
  return options;
}

// Writes a second file and then swaps them, so there is always one whole file, also when the PC stops halfway.
bool saveOptions(const Options& options, const std::wstring& path) {
  const std::wstring fresh = path + L".new";
  FILE* file = _wfopen(fresh.c_str(), L"w");
  if (!file) return false;
  fprintf(file, "bike %s\n", chosenBike(options).id);
  for (const auto& s : SAVED) fprintf(file, "%s %d\n", s.name, options.*s.value);
  for (int i = 0; i < ACTION_COUNT; i++) fprintf(file, "%s %d\n", ACTIONS[i].id, options.keys.of(i));
  const bool written = !ferror(file) && !fflush(file) && !_commit(_fileno(file));
  const bool closed = !fclose(file);
  if (written && closed && MoveFileExW(fresh.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
    return true;
  DeleteFileW(fresh.c_str());
  return false;
}
