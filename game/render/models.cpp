#include "render/models.hpp"

#include "log.hpp"

#include <windows.h>

#include <cstring>

Model readModel(const void* data, size_t size) {
  const char *at = static_cast<const char*>(data), *end = at + size;
  const auto take = [&](void* to, size_t count) {
    if (size_t(end - at) < count) return false;
    if (count) memcpy(to, at, count);
    at += count;
    return true;
  };
  const auto name = [&](std::string& to) {
    char text[33] = {};
    if (!take(text, 32)) return false;
    to = text;
    return true;
  };
  Model model;
  char mark[4];
  unsigned version = 0, count = 0;
  if (!take(mark, 4) || memcmp(mark, "RIDE", 4) != 0 || !take(&version, 4) || version != 2 || !take(&count, 4))
    return {};
  for (unsigned i = 0; i < count; i++) {
    Model::Material m;
    float v[8];
    if (!name(m.name) || !take(v, sizeof(v)) || !name(m.surface)) return {};
    m.color = {v[0], v[1], v[2]};
    m.roughness = v[3];
    m.metalness = v[4];
    m.coat = v[5];
    m.glow = v[6];
    m.bump = v[7];
    model.materials.push_back(m);
  }
  if (!take(&count, 4)) return {};
  for (unsigned i = 0; i < count; i++) {
    Model::Piece p;
    unsigned numbers[3];  // material, points, corners
    static_assert(sizeof(Vertex) == 32);
    if (!name(p.thing) || !take(numbers, sizeof(numbers)) || numbers[0] >= model.materials.size()) return {};
    if (size_t(end - at) / sizeof(Vertex) < numbers[1] || size_t(end - at) / sizeof(unsigned) < numbers[2]) return {};
    p.material = int(numbers[0]);
    p.shape.points.resize(numbers[1]);
    p.shape.corners.resize(numbers[2]);
    if (!take(p.shape.points.data(), numbers[1] * sizeof(Vertex)) ||
        !take(p.shape.corners.data(), numbers[2] * sizeof(unsigned)))
      return {};
    for (const unsigned corner : p.shape.corners)
      if (corner >= numbers[1]) return {};
    model.pieces.push_back(std::move(p));
  }
  return model;
}

Model loadModel(const char* name) {
  const HRSRC found = FindResourceA(nullptr, name, MAKEINTRESOURCEA(10));  // 10: plain data
  const HGLOBAL data = found ? LoadResource(nullptr, found) : nullptr;
  Model model = data ? readModel(LockResource(data), SizeofResource(nullptr, found)) : Model{};
  if (model.pieces.empty()) logLine("Model %s is missing or broken", name);
  return model;
}

Look lookOf(const Model::Material& m) {
  Look look;
  look.color = m.glow > 0 ? m.color * m.glow : m.color;
  look.plain = m.glow > 0;
  look.roughness = m.roughness;
  look.metalness = m.metalness;
  look.coat = m.coat;
  look.mirror = m.coat > 0 || m.roughness < 0.35f ? 0.55f : 0.0f;
  return look;
}
