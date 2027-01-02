#include "render/surfaces.hpp"

#include "log.hpp"
#include "render/pictures.hpp"

#include <windows.h>

#include <map>

int surfacePicture(Graphics& g, const std::string& name) {
  static std::map<std::string, int> known;  // every picture once, also when several models use it
  if (name.empty()) return -1;
  if (const auto found = known.find(name); found != known.end()) return found->second;
  int& slot = known[name] = -1;
  const HRSRC file = FindResourceA(nullptr, ("surface_" + name).c_str(), MAKEINTRESOURCEA(10));
  const HGLOBAL data = file ? LoadResource(nullptr, file) : nullptr;
  const Picture p = data ? openPicture(LockResource(data), SizeofResource(nullptr, file)) : Picture{};
  if (p.pixels.empty())
    logLine("Surface %s is missing or broken", name.c_str());
  else
    slot = g.addPicture(p.width, p.height, p.pixels.data(), false);
  return slot;
}

int addMaterial(Graphics& g, const Model::Material& material) {
  Look look = lookOf(material);
  look.surface = surfacePicture(g, material.surface);
  look.bump = material.bump;
  return g.addLook(look);
}
