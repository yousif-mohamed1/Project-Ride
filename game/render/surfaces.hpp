// What the things from Blender are made of: leather, roof tiles, bark. The pictures are in models/surfaces, and
// models/make/surfaces.py paints them.
#pragma once

#include "render/models.hpp"

// The picture of a material: its colours (128 = as it is), and its height in the alpha. -1: there is none.
int surfacePicture(Graphics& g, const std::string& name);
// A look for a material from Blender, with its surface.
int addMaterial(Graphics& g, const Model::Material& material);
