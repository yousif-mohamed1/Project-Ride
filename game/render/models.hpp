// The models made in Blender. models/export.py writes them, and they are built into the exe.
#pragma once

#include "render/graphics.hpp"

#include <string>

struct Model {
  struct Material {
    std::string name;
    Color color;
    float roughness, metalness, coat, glow;  // glow: how strongly it shines. 0 = not at all
    std::string surface;                     // a picture in models/surfaces, or nothing
    float bump;                              // m, how deep it goes
  };
  struct Piece {
    std::string thing;  // the collection in Blender
    int material;
    Shape shape;
  };
  std::vector<Material> materials;
  std::vector<Piece> pieces;
};

Model readModel(const void* data, size_t size);  // nothing in it if the file is broken
Model loadModel(const char* name);               // models/<name>.mesh
Look lookOf(const Model::Material& material);
