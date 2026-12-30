#include "sound/synth.hpp"

#include <algorithm>
#include <cmath>
#include <optional>

static const double PI = 3.141592653589793;
using std::clamp;

static double chance() {  // 0..1, quick enough to call for every sample
  static thread_local unsigned state = 2463534242u;
  state ^= state << 13;
  state ^= state >> 17;
  state ^= state << 5;
  return state / 4294967296.0;
}

// A filter that lets one band of notes through.
struct BandPass {
  double f, damping, low = 0, band = 0;
  BandPass(double rate, double hz, double sharpness)
      : f(2 * sin(PI * std::min(hz, rate / 7) / rate)), damping(1 / sharpness) {}
  double operator()(double input) {
    low += f * band;
    band += f * (input - low - damping * band);
    return band * damping;
  }
};
// A filter that removes everything above a certain note.
struct LowPass {
  double value = 0;
  double operator()(double input, double amount) { return value += amount * (input - value); }
};

// A pipe: what goes in comes out later.
class Delay {
 public:
  Delay(double rate, double seconds)
      : samples(size_t(std::ceil(seconds * rate)) + 2),
        whole(size_t(seconds * rate)),
        part(seconds * rate - double(whole)) {}
  double read() const {
    const size_t a = (at + samples.size() - whole) % samples.size(), b = (a + samples.size() - 1) % samples.size();
    return samples[a] * (1 - part) + samples[b] * part;
  }
  void write(double value) {
    samples[at] = float(value);
    at = (at + 1) % samples.size();
  }

 private:
  std::vector<float> samples;
  size_t whole, at = 0;
  double part;
};

// Our own engine. Each cylinder fires a pulse of gas into its own pipe, the pipes meet and ring,
// the air box breathes in, and the gears and the supercharger sing. The way of building it (pulses
// made from a phased cosine, changes that travel from cylinder to cylinder, pipes as delays)
// follows Farnell, "Designing Sound", the chapter about cars.
static const double SOUND_SPEED = 540;                   // m/s, in hot exhaust gas
static const double PIPES[] = {0.62, 0.66, 0.64, 0.67};  // m, one per cylinder. Not equal: that is the growl
static const double COLLECTOR = 0.78;                    // m, from where they meet to the open end
// No two cylinders are exactly alike. {strength, timing error in parts of a cycle}
static const double CYLINDERS[][2] = {{1, 0}, {0.9, 0.004}, {1.05, -0.003}, {0.95, 0.003}};
// The silencer and the body let some notes through better. {Hz, sharpness, loudness}
static const double BODY[][3] = {
    {200, 0.9, 0.35}, {440, 1.6, 1.0}, {980, 1.5, 3.4}, {1900, 1.5, 2.2}, {3300, 1.5, 0.9}};
static const double GEAR_TEETH = 21;  // the gears that turn the supercharger

class Engine {
 public:
  Engine(double rate, const Voice& voice)
      : rate(rate),
        voice(voice),
        collector(rate, voice.pipes * 2 * COLLECTOR / SOUND_SPEED),  // there and back
        intake(rate, 520, 1.4),
        intakeAir(rate, 1500, 0.8),
        chirpLow(rate, 1900, 4),
        chirpHigh(rate, 3300, 5),
        wall(amount(3800)),
        slow(amount(18)) {
    for (const double length : PIPES) pipes.emplace_back(rate, voice.pipes * length / SOUND_SPEED);
    for (const auto& [hz, sharpness, gain] : BODY) body.push_back({BandPass(rate, hz / voice.pipes, sharpness), gain});
    for (int c = 0; c < 4; c++) {
      strength[c] = CYLINDERS[c][0];
      late[c] = CYLINDERS[c][1];
    }
  }

  // Once per block of sound: the things that change slowly.
  void prepare(double rpm, double load) {
    revsNow = clamp(rpm / 14000, 0.0, 1.1);
    const double gas = clamp(load, 0.0, 1.0);
    sharp = 14 + 60 * (1 - revsNow) * (1 - revsNow) + 26 * gas;  // short, hard pulses when slow or on the gas
    average = 1 / sqrt(1 + sharp);
    cut = amount((850 + 1500 * revsNow + 2400 * gas * revsNow) * (1 + 0.5 * voice.open));
    // The second cam opens the valves further: the intake suddenly breathes louder.
    cam += 0.3 * ((voice.camAt > 0 && rpm > voice.camAt ? 1.0 : 0.0) - cam);
    // Gas closed at high boost: the air has nowhere to go and chirps back out.
    if (gasNow - gas > 0.35 && boost > 0.35) chirp = boost;
    gasNow += 0.12 * (gas - gasNow);
  }

  // burning: 0 = gas closed or ignition cut, 1 = full gas. noise: -1..1
  double next(double rpm, double burning, double noise) {
    turn += rpm / 120 / rate;
    if (turn >= 1) turn -= 1;
    const double idle = clamp((3200 - rpm) / 1900, 0.0, 1.0);
    const double power = 0.42 + 0.25 * revsNow * (1 - burning) + 0.58 * burning + 1.6 * idle;
    wander += slow * (noise - wander);

    double gas = 0, breath = 0;
    for (size_t c = 0; c < 4; c++) {
      double since = turn - voice.fires[c] - late[c];
      since -= floor(since);
      // Between two bangs of this cylinder: choose how strong the next one is.
      if (since > 0.5 && ready[c]) {
        ready[c] = false;
        const double uneven = 0.07 + 0.16 * idle + 0.1 * (1 - burning);
        strength[c] = CYLINDERS[c][0] * (1 + uneven * (2 * chance() - 1));
        late[c] = CYLINDERS[c][1] + (0.0012 + 0.004 * idle) * (2 * chance() - 1);
      } else if (since < 0.5)
        ready[c] = true;
      const double wave = sin(PI * since);
      const double pulse = 1 / (1 + sharp * wave * wave);
      // Burning gas is rough: noise that is only there during the bang.
      const double push = strength[c] * (pulse - average + 0.17 * pulse * noise * (0.35 + 0.65 * burning));
      gas += pipes[c].read();
      pipes[c].write(push);
      breath += pulse * pulse;
    }

    // The pulses run to the open end; there a part turns around and comes back upside down.
    const double echo = collector.read();
    back += wall * (echo - back);
    const double inside = gas - 0.52 * back;
    collector.write(inside);
    // An open end sends out changes of pressure, more than the pressure itself.
    const double out = 0.35 * inside + 2.2 * (inside - before) * (rate / 48000);
    before = inside;

    double exhaust = 0.1 * inside;
    for (auto& [filter, gain] : body) exhaust += gain * filter(out);
    dull += cut * (exhaust - dull);
    dull2 += cut * (dull - dull2);

    // Intake: the air box roars in time with the cylinders, only with the gas open.
    const double roar =
        burning * (0.35 + 0.65 * revsNow) * (1 + 0.7 * cam) * (0.5 * intake(gas) + 0.16 * intakeAir(noise * breath));

    // Supercharger: a whine from its gears, and a chirp when the gas closes.
    boost += (voice.charger * revsNow * revsNow * (0.25 + 0.75 * burning) - boost) * 6 / rate;
    gears += rpm / 60 * GEAR_TEETH / rate;
    gears -= floor(gears);
    const double whine = boost * 0.045 * (sin(2 * PI * gears + 2 * wander) + 0.4 * sin(4 * PI * gears));
    flutter += 34 / rate;
    if (flutter >= 1) flutter -= 1;
    chirp *= 1 - 7 / rate;
    const double pulsing = pow(sin(PI * flutter), 4);
    const double blowOff = chirp * pulsing * (1.6 * chirpLow(noise) + 1.2 * chirpHigh(noise));
    return tanh(2.6 * (1 + 0.4 * voice.open) * power * dull2 + 0.6 * roar) + whine + 1.2 * blowOff;
  }

 private:
  double amount(double hz) const { return 1 - exp(-2 * PI * hz / rate); }
  struct Resonance {
    BandPass filter;
    double gain;
  };
  double rate;
  Voice voice;
  std::vector<Delay> pipes;
  std::vector<Resonance> body;
  Delay collector;
  BandPass intake, intakeAir, chirpLow, chirpHigh;
  double wall, slow;  // the pipe swallows the high notes first
  double strength[4], late[4];
  bool ready[4] = {};
  double turn = 0;  // the engine's cycle, 0..1 (two turns of the crankshaft)
  double gears = 0, back = 0, before = 0, dull = 0, dull2 = 0;
  double boost = 0;  // follows the revs and the gas a little later
  double chirp = 0, flutter = 0, wander = 0, sharp = 60, average = 0, cut = 1, gasNow = 0, revsNow = 0, cam = 0;
};

// Plays a recorded engine at any rpm. The recording is cut into short pieces, we pick pieces that
// were recorded near the rpm we need, and blend each one into the next. A piece is also played a
// little faster or slower, so its note always matches the engine exactly.
class Player {
 public:
  Player(const Recording& r, const std::string& kind, double rate) : r(r), rate(rate) {
    // Every place a piece can start, sorted by rpm. The end of a clip is left out, so there is
    // always something left to play.
    for (const auto& clip : r.clips) {
      if (clip.kind != kind && clip.kind != "light" && clip.kind != "idle") continue;
      const double last = clip.length - std::min(0.12, clip.length * 0.4);
      for (double t = 0.03; t < last; t += r.step) starts.push_back({&clip, t, rpmIn(clip, t)});
    }
    std::sort(starts.begin(), starts.end(), [](const Start& a, const Start& b) { return a.rpm < b.rpm; });
  }

  // Call once per block of sound, before next().
  void prepare(double rpm) {
    if (starts.empty()) return;
    if (!now) now = start(rpm);
    const double end = (now->clip->start + now->clip->length) * r.rate;
    const double overlap = clamp(0.7 * 120 / rpm, 0.012, 0.06) * rate;
    const double left = (end - now->position) / now->pace;
    const double recorded = rpmIn(*now->clip, now->position / r.rate - now->clip->start);
    const bool drifted = std::abs(recorded / rpm - 1) > 0.08 && now->age > overlap;  // left behind when it is 8% away
    if (!old && (now->age > now->life || drifted || left < overlap + 300)) {
      old = now;
      old->pace = pace(*old, rpm);
      now = start(rpm);
      now->pace = pace(*now, rpm);
      lineUp(*now, *old, rpm);
      fade = 0;
      fadeStep = 1 / overlap;
    }
    now->pace = pace(*now, rpm);
    if (old) old->pace = pace(*old, rpm);
  }

  double next() {
    if (!now) return 0;
    double out = read(now->position);
    now->position += now->pace;
    now->age++;
    if (old) {
      fade += fadeStep;
      if (fade >= 1)
        old.reset();
      else {
        out = out * fade + read(old->position) * (1 - fade);
        old->position += old->pace;
      }
    }
    return out;
  }

 private:
  struct Start {
    const Recording::Clip* clip;
    double t, rpm;
  };
  struct Piece {
    const Recording::Clip* clip;
    double position, pace, age, life;
  };
  const Recording& r;
  double rate;
  std::vector<Start> starts;
  std::optional<Piece> now, old;  // the piece playing, and the one fading out
  double fade = 1, fadeStep = 0;

  double rpmIn(const Recording::Clip& clip, double seconds) const {
    const double at = clamp(seconds / r.step, 0.0, double(clip.rpm.size()) - 1.001);
    const size_t i = size_t(at);
    return clip.rpm[i] + (clip.rpm[i + 1] - clip.rpm[i]) * (at - double(i));
  }
  double read(double position) const {
    const double whole = floor(position);
    const auto at = [&](double i) {
      return i >= 0 && i < double(r.samples.size()) ? double(r.samples[size_t(i)]) : 0.0;
    };
    return at(whole) + (at(whole + 1) - at(whole)) * (position - whole);
  }
  double pace(const Piece& p, double rpm) const {
    return r.rate / rate * rpm / rpmIn(*p.clip, p.position / r.rate - p.clip->start);
  }
  Piece start(double rpm) const {
    const auto first = [&](double value) {
      return size_t(
          std::lower_bound(starts.begin(), starts.end(), value, [](const Start& s, double v) { return s.rpm < v; }) -
          starts.begin());
    };
    const size_t from = first(rpm * 0.965), to = first(rpm * 1.035);  // within 3.5% of the rpm we need
    const Start& s =
        to > from ? starts[from + size_t(chance() * double(to - from))] : starts[std::min(from, starts.size() - 1)];
    return {s.clip, (s.clip->start + s.t) * r.rate, 1, 0, (0.16 + 0.2 * chance()) * rate};
  }
  // Slide the new piece until its pulses line up with the old one. Without this the two would
  // cancel each other out for a moment, and the engine would seem to flutter.
  void lineUp(Piece& piece, const Piece& before, double rpm) const {
    const double cycle = 120 / rpm * rate;  // samples in one full engine cycle
    const double hop = std::max(1.0, std::round(cycle / 160));
    double wanted[128];
    for (int i = 0; i < 128; i++) wanted[i] = read(before.position + i * hop * 1.5 * before.pace);
    double best = -1e300, bestShift = 0;
    for (double shift = 0; shift < cycle; shift += hop) {
      double match = 0;
      for (int i = 0; i < 128; i++) match += wanted[i] * read(piece.position + (shift + i * hop * 1.5) * piece.pace);
      if (match > best) {
        best = match;
        bestShift = shift;
      }
    }
    piece.position += bestShift * piece.pace;
  }
};

struct Synth::Parts {
  double rate;
  Engine own;
  LowPass bright, bottom, road, road2;
  struct Side {
    LowPass a, b, low, rushA, rushB, rushLow;
    BandPass hiss, splash;
  } sides[2];
  BandPass squeal, squeal2, metal, metal2, crack;
  // Two real engines run side by side, one on full gas and one with the gas closed.
  std::optional<Player> gasOn, gasOff;
  double turn = 0;  // position in the engine cycle, 0..1
  double pop = 0;   // a bang in the exhaust, dying away
  double time = 0, gust = 0;
  double buzz = 0;  // position in the wave of the squeal, 0..1

  Parts(double rate, const Recording* recording)
      : rate(rate),
        own(rate, {}),
        sides{{{}, {}, {}, {}, {}, {}, BandPass(rate, 1300, 0.6), BandPass(rate, 3200, 0.7)},
              {{}, {}, {}, {}, {}, {}, BandPass(rate, 1300, 0.6), BandPass(rate, 3200, 0.7)}},
        squeal(rate, 850, 9),
        squeal2(rate, 1270, 9),
        metal(rate, 2600, 5),
        metal2(rate, 4100, 6),
        crack(rate, 700, 1.2) {
    if (recording) {
      gasOn.emplace(*recording, "on", rate);
      gasOff.emplace(*recording, "off", rate);
    }
  }
  double amount(double hz) const { return 1 - exp(-2 * PI * hz / rate); }
};

Synth::Synth(double rate, const Recording* recording) : parts(new Parts(rate, recording)) {}
Synth::~Synth() = default;
void Synth::setVoice(const Voice& voice) { parts->own = Engine(parts->rate, voice); }
void Synth::bang(double strength) { parts->pop = std::max(parts->pop, strength); }

void Synth::render(float* left, float* right, int count) {
  Parts& p = *parts;
  const double rate = p.rate;
  // Everything glides towards the new values, so there are no clicks. {what, seconds}
  static const struct {
    double SoundState::* value;
    double seconds;
  } GLIDE[] = {{&SoundState::rpm, 0.018},     {&SoundState::load, 0.025},    {&SoundState::speed, 0.1},
               {&SoundState::slip, 0.04},     {&SoundState::scrape, 0.03},   {&SoundState::cut, 0.006},
               {&SoundState::helmet, 0.1},    {&SoundState::wet, 0.2},       {&SoundState::off, 0.15},
               {&SoundState::carsLeft, 0.03}, {&SoundState::carsRight, 0.03}};
  double glide[std::size(GLIDE)];
  for (size_t i = 0; i < std::size(GLIDE); i++) glide[i] = 1 - exp(-1 / (GLIDE[i].seconds * rate));

  // These change slowly, so once per block is enough.
  const double revs = clamp(now.rpm / 10000, 0.0, 1.0), speed = clamp(now.speed / 83, 0.0, 1.2);
  const double windCut = p.amount(250 + 420 * speed), roadCut = p.amount(90 + 120 * speed), bottomCut = p.amount(70),
               windLow = p.amount(110);
  const double rushCut = p.amount(750), rushLow = p.amount(140);
  // Loudness of the recording: more gas and more revs are louder. Closed is also duller.
  const double onLevel = 1.5 + 1.1 * revs, offLevel = 0.75 + 0.75 * revs, offBright = p.amount(1500 + 2500 * revs);
  const bool real = recorded && p.gasOn;
  p.own.prepare(now.rpm, now.load * (1 - now.cut));
  if (real) {
    p.gasOn->prepare(std::max(now.rpm, 1000.0));
    p.gasOff->prepare(std::max(now.rpm, 1000.0));
  }

  for (int i = 0; i < count; i++) {
    for (size_t g = 0; g < std::size(GLIDE); g++)
      now.*GLIDE[g].value += glide[g] * (goal.*GLIDE[g].value - now.*GLIDE[g].value);
    p.time += 1 / rate;
    const double burning = now.load * (1 - now.cut);

    // 1. Engine.
    const double noise = chance() * 2 - 1;
    const double before = p.turn;
    p.turn += now.rpm / 120 / rate;
    if (p.turn >= 1) p.turn -= 1;
    // With the gas closed the exhaust sometimes crackles at high revs, once per cylinder.
    if (floor(before * 4) != floor(p.turn * 4) && burning < 0.08 && now.rpm > 6000 && chance() < 0.018)
      p.pop = std::max(p.pop, 0.55);
    p.pop *= 1 - 45 / rate;

    double engine;
    if (real) {
      const double open = sin(PI / 2 * pow(clamp(burning, 0.0, 1.0), 0.6)),
                   closed = sqrt(std::max(0.0, 1 - open * open));
      const double quiet = 1 - 0.45 * now.cut;  // the short gap while changing gear
      const double on = p.gasOn->next(), off = p.gasOff->next();
      engine = tanh(1.25 * quiet * (onLevel * open * on + offLevel * closed * p.bright(off, offBright)));
    } else
      engine = 1.15 * p.own.next(now.rpm, burning, noise);
    engine -= p.bottom(engine, bottomCut);  // small speakers cannot play what is below this
    engine += (real ? 0.45 : 0.7) * p.crack(noise * p.pop);

    // 2. Wind: noise that gets louder and higher with speed, with slow gusts.
    p.gust += (chance() - 0.5) * 0.02 - p.gust * 0.00004;
    const double blow = pow(speed, 1.25) * (1 + clamp(p.gust * 0.12, -0.25, 0.25)) * (0.75 + 0.5 * now.helmet);
    // 3. Tyres: a low hum, a squeal at the limit of grip, and metal on the guard rail.
    const double hum = 0.8 * p.road2(p.road(noise, roadCut), roadCut) * std::min(1.0, speed * 2.5);
    p.buzz += (840 + 25 * sin(p.time * 31)) / rate;
    p.buzz -= floor(p.buzz);
    const double buzz = sin(2 * PI * p.buzz);
    const double tyre = now.slip * (0.5 * p.squeal(noise) + 0.35 * p.squeal2(noise) + 0.03 * buzz);
    const double scrape =
        now.scrape * (1.1 * p.metal(noise) + 0.8 * p.metal2(noise)) * (0.75 + 0.25 * sin(p.time * 95));

    const double shared =
        engineLevel * 0.42 * engine * (1 - now.off) * (1 - 0.15 * now.helmet) + tyreLevel * (hum + tyre + scrape);
    for (int side = 0; side < 2; side++) {
      Parts::Side& s = p.sides[side];
      const double raw = chance() * 2 - 1;
      const double air = s.b(s.a(raw, windCut), windCut);
      // Cars going by: tyres and air, a deeper rush than our own wind.
      const double passing = s.rushB(s.rushA(raw, rushCut), rushCut);
      const double others = 1.5 * (side ? now.carsRight : now.carsLeft) * (passing - 0.6 * s.rushLow(passing, rushLow));
      const double wind = tyreLevel * others +
                          windLevel * blow * (2.1 * (air - s.low(air, windLow)) + 0.03 * s.hiss(raw)) +
                          tyreLevel * 0.09 * now.wet * (0.12 + std::min(1.0, speed * 2)) *
                              s.splash(raw);  // rain, and water off the tyres
      (side ? right : left)[i] = float(tanh(shared + wind));
    }
  }
}
