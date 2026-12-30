// Reads the private recording of a real engine. A damaged file must never stop the game, so nothing the files say is
// used before it is checked.
#include "sound/synth.hpp"

#include <algorithm>
#include <cstdlib>
#include <cstring>

static bool within(double value, double low, double high) { return value >= low && value <= high; }  // false for "nan"

// The number behind "name": in this piece of text, or -1.
static double numberAfter(const std::string& text, const char* name) {
  const size_t at = text.find(name), colon = text.find(':', at);
  return at == std::string::npos || colon == std::string::npos ? -1 : strtod(text.c_str() + colon + 1, nullptr);
}

// One clip: {"kind": "idle", "start": 0, "length": 3.7, "rpm": [1254, ...]}. Without rpm when something is wrong.
static Recording::Clip readClip(const std::string& text) {
  Recording::Clip clip;
  const size_t open = text.find('"', text.find(':')),
               close = open == std::string::npos ? open : text.find('"', open + 1);
  const size_t list = text.find('[', text.find("\"rpm\""));
  clip.start = numberAfter(text, "\"start\"");
  clip.length = numberAfter(text, "\"length\"");
  if (close == std::string::npos || list == std::string::npos || !(clip.start >= 0) || !(clip.length > 0)) return clip;
  clip.kind = text.substr(open + 1, close - open - 1);
  const char* next = text.c_str() + list + 1;
  for (char* end;; next = end + 1) {
    const double rpm = strtod(next, &end);
    if (end == next || !within(rpm, 100, 30000)) {
      clip.rpm.clear();
      break;
    }
    clip.rpm.push_back(rpm);
    if (*end != ',') break;
  }
  return clip;
}

// The first channel of a wave file with samples of 16 bits.
static void readWave(const std::string& wave, Recording& r) {
  if (wave.size() < 12 || wave.compare(0, 4, "RIFF") || wave.compare(8, 4, "WAVE")) return;
  size_t channels = 0;
  for (size_t at = 12; at + 8 <= wave.size();) {
    unsigned size;
    memcpy(&size, &wave[at + 4], 4);
    const char* data = wave.data() + at + 8;
    const size_t there = std::min(size_t(size), wave.size() - at - 8);  // the file can end too early
    if (!wave.compare(at, 4, "fmt ") && there >= 16) {
      unsigned short count, bits;
      unsigned rate;
      memcpy(&count, data + 2, 2);
      memcpy(&rate, data + 4, 4);
      memcpy(&bits, data + 14, 2);
      channels = bits == 16 ? count : 0;
      r.rate = rate;
    } else if (!wave.compare(at, 4, "data") && channels) {
      for (size_t i = 0; i < there / (2 * channels); i++) {
        short s;
        memcpy(&s, data + 2 * channels * i, 2);
        r.samples.push_back(float(s) / 32768);
      }
    }
    at += 8 + size_t(size) + (size & 1);
  }
}

std::unique_ptr<Recording> readRecording(const std::string& info, const std::string& wave) {
  auto r = std::make_unique<Recording>();
  readWave(wave, *r);
  r->step = numberAfter(info, "\"step\"");
  if (r->samples.empty() || !within(r->rate, 8000, 200000) || !within(r->step, 0.001, 1)) return nullptr;
  const double seconds = double(r->samples.size()) / r->rate;
  // The list of clips: {"step": 0.01, "clips": [clip, clip, ...]}
  for (size_t at = info.find("\"kind\""), next; at != std::string::npos; at = next) {
    next = info.find("\"kind\"", at + 1);
    const Recording::Clip clip = readClip(info.substr(at, next - at));
    if (clip.rpm.size() > 1 && clip.start + clip.length <= seconds + 0.05) r->clips.push_back(clip);
  }
  return r->clips.empty() ? nullptr : std::move(r);
}
