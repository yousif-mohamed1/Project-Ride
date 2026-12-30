// The sound without speakers: the tone of the tyres after a long ride, and damaged recordings.
#include "check.hpp"
#include "sound/synth.hpp"

#include <cmath>
#include <cstring>

static const double RATE = 48000, PI = 3.141592653589793;

// How loud the notes from low to high are together in this second of sound.
static double loudness(const std::vector<float>& sound, int low, int high) {
  double all = 0;
  for (int hz = low; hz <= high; hz++) {
    double a = 0, b = 0;
    for (size_t i = 0; i < sound.size(); i++) {
      a += sound[i] * std::cos(2 * PI * hz * double(i) / RATE);
      b += sound[i] * std::sin(2 * PI * hz * double(i) / RATE);
    }
    all += a * a + b * b;
  }
  return all;
}

// A sliding tyre is noise around 850 Hz with a tone of 840 Hz in it. How far that tone stands out.
static double toneAfter(int seconds) {
  Synth synth(RATE);
  synth.engineLevel = synth.windLevel = 0;
  SoundState slide;
  slide.slip = 1;
  synth.set(slide);
  std::vector<float> left(static_cast<size_t>(RATE)), right = left;
  double tone = 0, beside = 0;
  for (int second = 0; second < seconds + 5; second++) {
    for (int at = 0; at < int(RATE); at += 128) synth.render(&left[size_t(at)], &right[size_t(at)], 128);
    if (second < seconds) continue;
    tone += loudness(left, 815, 865);
    beside += loudness(left, 740, 765) + loudness(left, 915, 940);
  }
  return tone / beside;
}

static std::string number(unsigned value, int bytes) {
  return std::string(reinterpret_cast<const char*>(&value), size_t(bytes));
}
static const std::string INFO =
    R"({"step": 0.01, "clips": [{"kind": "idle", "start": 0, "length": 0.4, "rpm": [1200, 1250, 1300]}, )"
    R"({"kind": "on", "start": 0.4, "length": 0.5, "rpm": [4000, 6000, 9000]}]})";
static std::string wave(unsigned channels = 1, unsigned rate = 8000, unsigned bits = 16) {
  std::string sound;
  for (int i = 0; i < 8000; i++) sound += number(unsigned(i * 37 % 9000), 2);
  return "RIFF" + number(36 + 16000, 4) + "WAVEfmt " + number(16, 4) + number(1, 2) + number(channels, 2) +
         number(rate, 4) + number(rate * 2, 4) + number(2, 2) + number(bits, 2) + "data" + number(16000, 4) + sound;
}

// Reads it, and plays a little when it was taken. Damaged or not, this has to come back with real numbers.
static bool plays(const std::string& info, const std::string& sound) {
  const auto recording = readRecording(info, sound);
  if (!recording) return false;
  Synth synth(RATE, recording.get());
  synth.useRecording(true);
  SoundState state;
  state.rpm = 7000;
  state.load = 1;
  synth.set(state);
  float left[128], right[128];
  for (int i = 0; i < 40; i++) {
    synth.render(left, right, 128);
    for (const float value : left) CHECK(std::isfinite(value));
  }
  return true;
}
static std::string with(std::string text, const std::string& old, const std::string& now) {
  return text.replace(text.find(old), old.size(), now);
}

int main() {
  const double early = toneAfter(1), late = toneAfter(60);
  std::printf("the tone stands out %.1f times after 1 s and %.1f times after 60 s\n", early, late);
  CHECK(early > 8);
  CHECK(late > 8);

  CHECK(plays(INFO, wave()));
  CHECK(readRecording(INFO, wave())->clips.size() == 2);
  CHECK(readRecording(INFO, wave())->samples.size() == 8000);

  // Numbers that would divide by nothing, or never end.
  CHECK(!plays(INFO, wave(0)));
  CHECK(!plays(INFO, wave(1, 0)));
  CHECK(!plays(INFO, wave(1, 8000, 0)));
  for (const char* step : {"0", "-1", "1e-12", "nan", "inf", "true", ""})
    CHECK(!plays(with(INFO, "0.01", step), wave()));
  for (const char* length : {"1e30", "-1", "nan", "inf", "99"})
    CHECK(readRecording(with(INFO, "0.4", length), wave())->clips.size() == 1);
  for (const char* rpm : {"0", "-5", "nan", "1e300", "x"})
    CHECK(readRecording(with(INFO, "1250", rpm), wave())->clips.size() == 1);
  // A clip without its own start must not take the start of the next one.
  CHECK(readRecording(with(INFO, "\"start\": 0,", ""), wave())->clips.size() == 1);
  // A piece of the file that says it is much longer than the file.
  for (const char* part : {"fmt ", "data"}) {
    std::string longer = wave();
    longer.replace(longer.find(part) + 4, 4, number(0xFFFFFFFF, 4));
    plays(INFO, longer);
  }

  // Files that end too early, and files with wrong letters in them.
  for (size_t size = 0; size < INFO.size(); size++) plays(INFO.substr(0, size), wave());
  for (size_t size = 0; size < 60; size++) plays(INFO, wave().substr(0, size));
  unsigned seed = 7;
  const auto random = [&](size_t below) { return size_t((seed = seed * 1103515245 + 12345) >> 8) % below; };
  for (int i = 0; i < 1500; i++) {
    std::string info = INFO, sound = wave();
    for (int k = 0; k < 3; k++) info[random(info.size())] = char(random(256));
    sound[random(44)] = char(random(256));
    plays(info, sound);
  }
  return done();
}
