#include "sound/sound.hpp"

#include <initguid.h>
#include <windows.h>
#include <audioclient.h>
#include <avrt.h>
#include <mmdeviceapi.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstring>
#include <mutex>
#include <thread>

SoundState soundState(const Ride& ride, const Options& options, double time) {
  const Bike& bike = ride.bike;
  const Config& cfg = ride.cfg;
  const double throttle = ride.controls.input.throttle;
  const bool limiter = bike.clutch == 0 && bike.rpm >= cfg.redlineRpm * 0.995 && throttle > 0.1;
  SoundState s;
  s.rpm = std::min(bike.rpm, cfg.redlineRpm);
  s.load = throttle;
  s.speed = bike.speed;
  s.off = bike.fallen != 0;  // the engine dies when the bike lies on its side
  // The rev limiter cuts the engine many times a second: brap-brap-brap.
  s.cut = bike.shiftTimer > 0 || bike.fuelCut != 0 || (limiter && int(time / 0.032) % 2);
  // A wet tyre slides quietly.
  s.slip = bike.speed < 3
               ? 0
               : (options.wet ? 0.25 : 1) * std::max(std::min(1.0, (std::abs(bike.slide) + bike.frontSlide) * 5),
                                                     bike.gripLimited != 0      ? 0.8
                                                     : bike.stoppieLimited != 0 ? 0.3
                                                                                : 0.0);
  s.scrape = bike.touchingRail != 0 || bike.fallen != 0 ? std::min(1.0, bike.speed / 20) : 0;
  s.helmet = options.camera == HELMET;
  s.wet = options.wet;
  // How loud the traffic is on each side: close cars, and the more the speeds differ, the more they rush.
  for (int i = 0; i < int(ride.traffic.count); i++) {
    const Car& car = ride.traffic.cars[i];
    const double across = car.x - bike.x,
                 along = std::max(0.0, std::abs(car.distance - bike.distance) - car.length / 2);
    const double loud = std::min(1.0, (0.25 * car.speed + std::abs(car.speed - bike.speed)) / 30) /
                        (1 + along * along / 16 + across * across / 9) * (car.kind == 2 ? 1.6 : 1);
    const double side = std::clamp(across / 2.5, -1.0, 1.0);
    s.carsLeft += loud * (1 - 0.7 * side);
    s.carsRight += loud * (1 + 0.7 * side);
  }
  s.carsLeft = std::min(1.5, s.carsLeft);
  s.carsRight = std::min(1.5, s.carsRight);
  return s;
}

static std::string readFile(const std::wstring& name) {
  std::string all;
  if (FILE* file = _wfopen(name.c_str(), L"rb")) {
    char part[65536];
    for (size_t got; (got = fread(part, 1, sizeof part, file)) > 0;) all.append(part, got);
    fclose(file);
  }
  return all;
}

std::unique_ptr<Recording> loadRecording() {
  // Next to the game, or one folder up when it is still in the build folder.
  wchar_t path[MAX_PATH] = {};
  GetModuleFileNameW(nullptr, path, MAX_PATH);
  std::wstring folder = path;
  folder.resize(folder.find_last_of(L'\\') + 1);
  std::string info, wave;
  for (const wchar_t* place : {L"sounds\\", L"..\\sounds\\"}) {
    info = readFile(folder + place + L"engine.json");
    wave = readFile(folder + place + L"engine.wav");
    if (!info.empty() && !wave.empty()) break;
  }
  if (info.empty() || wave.size() < 44 || wave.compare(0, 4, "RIFF") != 0) return nullptr;

  auto r = std::make_unique<Recording>();
  // The list of clips: {"step": 0.01, "clips": [{"kind": "idle", "start": 0, "length": 3.7, "rpm": [1254, ...]}, ...]}
  const auto numberAfter = [&](const char* name, size_t from) {
    const size_t at = info.find(name, from);
    return at == std::string::npos ? 0 : strtod(info.c_str() + info.find(':', at) + 1, nullptr);
  };
  r->step = numberAfter("\"step\"", 0);
  for (size_t at = 0; (at = info.find("\"kind\"", at)) != std::string::npos; at++) {
    Recording::Clip clip;
    const size_t open = info.find('"', info.find(':', at)) + 1;
    clip.kind = info.substr(open, info.find('"', open) - open);
    clip.start = numberAfter("\"start\"", at);
    clip.length = numberAfter("\"length\"", at);
    const char* next = info.c_str() + info.find('[', info.find("\"rpm\"", at)) + 1;
    for (char* end;; next = end + 1) {
      const double value = strtod(next, &end);
      if (end == next) break;
      clip.rpm.push_back(value);
      if (*end != ',') break;
    }
    if (clip.rpm.size() > 1) r->clips.push_back(clip);
  }
  // The sound: 16 bit samples.
  int channels = 1, bits = 16;
  for (size_t at = 12; at + 8 <= wave.size();) {
    unsigned size;
    memcpy(&size, &wave[at + 4], 4);
    const char* data = wave.data() + at + 8;
    if (!wave.compare(at, 4, "fmt ")) {
      unsigned short c, b;
      unsigned rate;
      memcpy(&c, data + 2, 2);
      memcpy(&rate, data + 4, 4);
      memcpy(&b, data + 14, 2);
      channels = c;
      bits = b;
      r->rate = rate;
    } else if (!wave.compare(at, 4, "data") && bits == 16) {
      const size_t count = std::min(size_t(size), wave.size() - at - 8) / size_t(2 * channels);
      for (size_t i = 0; i < count; i++) {
        short s;
        memcpy(&s, data + 2 * size_t(channels) * i, 2);
        r->samples.push_back(float(s) / 32768);
      }
    }
    at += 8 + size + (size & 1);
  }
  return r->samples.empty() || r->clips.empty() || r->step <= 0 || r->rate <= 0 ? nullptr : std::move(r);
}

static std::wstring nameOf(IMMDevice* speakers) {
  wchar_t* id = nullptr;
  if (FAILED(speakers->GetId(&id))) return L"";
  const std::wstring name = id;
  CoTaskMemFree(id);
  return name;
}
// Has the player chosen other speakers in Windows, or plugged in headphones? Then the old ones often keep working, so
// nothing else tells us. No speakers at all is not a change: there is nothing better to play on.
static bool choseOthers(IMMDeviceEnumerator* list, const std::wstring& playing) {
  IMMDevice* chosen = nullptr;
  if (FAILED(list->GetDefaultAudioEndpoint(eRender, eConsole, &chosen))) return false;
  const std::wstring name = nameOf(chosen);
  chosen->Release();
  return !name.empty() && name != playing;
}

// Runs the sound on its own thread, so a slow picture can never make it stutter.
struct Sound::Player {
  std::unique_ptr<Recording> recording;
  std::thread thread;
  std::atomic<bool> stop = false;
  std::atomic<float> level = 0;
  std::mutex lock;  // for what is below
  SoundState state;
  double bang = 0;
  bool recorded = false, newVoice = false;
  Voice voice;

  void run() {
    CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    DWORD task = 0;
    AvSetMmThreadCharacteristicsW(L"Pro Audio", &task);
    // Again when the speakers change, for example when headphones are plugged in.
    while (!stop) {
      play();
      for (int i = 0; i < 10 && !stop; i++) Sleep(50);
    }
    CoUninitialize();
  }

  void play() {
    IMMDeviceEnumerator* list = nullptr;
    IMMDevice* speakers = nullptr;
    IAudioClient* client = nullptr;
    IAudioRenderClient* out = nullptr;
    WAVEFORMATEX* format = nullptr;
    const HANDLE hungry = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    UINT32 room = 0;
    REFERENCE_TIME period = 0;
    const bool good =
        SUCCEEDED(CoCreateInstance(CLSID_MMDeviceEnumerator, nullptr, CLSCTX_ALL, IID_IMMDeviceEnumerator,
                                   reinterpret_cast<void**>(&list))) &&
        SUCCEEDED(list->GetDefaultAudioEndpoint(eRender, eConsole, &speakers)) &&
        SUCCEEDED(speakers->Activate(IID_IAudioClient, CLSCTX_ALL, nullptr, reinterpret_cast<void**>(&client))) &&
        SUCCEEDED(client->GetMixFormat(&format)) && format->wBitsPerSample == 32  // Windows mixes in floating point
        && SUCCEEDED(client->GetDevicePeriod(&period, nullptr)) &&
        SUCCEEDED(client->Initialize(AUDCLNT_SHAREMODE_SHARED, AUDCLNT_STREAMFLAGS_EVENTCALLBACK, 200000, 0, format,
                                     nullptr)) &&
        SUCCEEDED(client->SetEventHandle(hungry)) && SUCCEEDED(client->GetBufferSize(&room)) &&
        SUCCEEDED(client->GetService(IID_IAudioRenderClient, reinterpret_cast<void**>(&out))) &&
        SUCCEEDED(client->Start());
    if (good) {
      const double rate = format->nSamplesPerSec;
      const int channels = format->nChannels;
      Synth synth(rate, recording.get());
      synth.engineLevel = feel::engine;
      synth.windLevel = feel::wind;
      synth.tyreLevel = feel::tyres;
      {
        const std::lock_guard guard(lock);
        newVoice = true;
      }
      float left[128], right[128], volume = 0;
      const float glide = float(1 - exp(-1 / (0.02 * rate)));
      const std::wstring playing = nameOf(speakers);
      ULONGLONG looked = GetTickCount64();
      while (!stop) {
        // Look once a second, right after the buffer was filled, so there is time for it.
        if (GetTickCount64() - looked >= 1000) {
          if (choseOthers(list, playing)) break;
          looked = GetTickCount64();
        }
        if (WaitForSingleObject(hungry, 500) != WAIT_OBJECT_0) continue;
        UINT32 waiting = 0;
        BYTE* data = nullptr;
        if (FAILED(client->GetCurrentPadding(&waiting)) || FAILED(out->GetBuffer(room - waiting, &data)))
          break;  // the speakers are gone
        auto* samples = reinterpret_cast<float*>(data);
        const int need = int(room - waiting);
        for (int done = 0; done < need;) {
          const int count = std::min(128, need - done);
          {
            const std::lock_guard guard(lock);
            if (newVoice) {
              synth.setVoice(voice);
              newVoice = false;
            }
            synth.set(state);
            synth.useRecording(recorded);
            if (bang > 0) {
              synth.bang(bang);
              bang = 0;
            }
          }
          const float want = level;
          if (want > 0 || volume > 0.0005f)
            synth.render(left, right, count);
          else {
            std::fill(left, left + count, 0.0f);
            std::fill(right, right + count, 0.0f);
          }
          for (int i = 0; i < count; i++) {
            volume += glide * (want - volume);
            for (int c = 0; c < channels; c++) *samples++ = c == 0 ? volume * left[i] : c == 1 ? volume * right[i] : 0;
          }
          done += count;
        }
        out->ReleaseBuffer(UINT32(need), 0);
      }
      client->Stop();
    }
    if (format) CoTaskMemFree(format);
    if (out) out->Release();
    if (client) client->Release();
    if (speakers) speakers->Release();
    if (list) list->Release();
    CloseHandle(hungry);
  }
};

bool Sound::open() {
  player = new Player;
  player->recording = loadRecording();
  player->thread = std::thread([this] { player->run(); });
  return player->recording != nullptr;
}
void Sound::close() {
  if (!player) return;
  player->stop = true;
  player->thread.join();
}
void Sound::setLevel() {
  if (player) player->level = float(muted || paused ? 0 : level);
}
void Sound::setVolume(double value) {
  level = value;
  setLevel();
}
void Sound::pause(bool value) {
  paused = value;
  setLevel();
}
bool Sound::toggleMute() {
  muted = !muted;
  setLevel();
  return muted;
}
void Sound::useRecording(bool value) {
  const std::lock_guard guard(player->lock);
  player->recorded = value;
}
void Sound::useBike(const Voice& wanted) {
  if (voice == &wanted) return;
  voice = &wanted;
  const std::lock_guard guard(player->lock);
  player->voice = wanted;
  player->newVoice = true;
}

void Sound::update(const Ride& ride, const Options& options, double time) {
  const Bike& bike = ride.bike;
  double bang = 0;
  if (bike.gear != gear && bike.speed > 0) bang = bike.gear > gear ? 1 : 0.6;
  if (bike.fallen != 0 && !down) bang = 1;
  down = bike.fallen != 0;
  gear = bike.gear;
  const SoundState state = soundState(ride, options, time);
  const std::lock_guard guard(player->lock);
  player->state = state;
  player->bang = std::max(player->bang, bang);
}
