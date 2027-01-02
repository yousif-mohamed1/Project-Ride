// The models from Blender: the game must find every part it moves, and must not crash on a broken file.
#include "check.hpp"
#include "render/models.hpp"

#include <cmath>
#include <fstream>
#include <iterator>

static std::vector<char> file(const std::string& name) {
  std::ifstream in(MODELS + name + ".mesh", std::ios::binary);
  return {std::istreambuf_iterator<char>(in), {}};
}

static void has(const char* name, std::vector<std::string> things) {
  const std::vector<char> data = file(name);
  const Model model = readModel(data.data(), data.size());
  CHECK(!model.pieces.empty());
  for (const auto& thing : things) {
    bool found = false;
    for (const auto& p : model.pieces) found |= p.thing == thing;
    if (!found) std::printf("%s has no %s\n", name, thing.c_str());
    CHECK(found);
  }
  for (const auto& p : model.pieces) CHECK(p.material >= 0 && p.material < int(model.materials.size()));
  for (const auto& m : model.materials)  // what it is made of must be there as a picture
    CHECK(m.surface.empty() || std::ifstream(MODELS "surfaces/" + m.surface + ".png").good());

  // Cut off anywhere: nothing may be read past the end.
  for (size_t i = 0; i < 40; i++) {
    const std::vector<char> part(data.begin(), data.begin() + std::ptrdiff_t(data.size() * i / 40));
    readModel(part.data(), part.size());
  }
}

int main() {
  has("autobahn", {"rail", "median", "gantry", "bridge", "tunnel lamps", "portal"});
  has("s1000rr", {"body", "steering", "fork", "swingarm", "front wheel", "rear wheel"});
  has("cars", {"saloon", "estate", "family", "van", "truck"});
  std::vector<std::string> rider = {"torso", "helmet"};
  for (const char* part : {"upper arm", "forearm", "hand", "thigh", "shin", "boot leg", "boot"})
    for (const char* side : {" left", " right"}) rider.push_back(std::string(part) + side);
  has("rider", rider);
  has("showroom", {"showroom"});
  std::vector<std::string> plants = {"grass", "tall grass", "poppies", "daisies", "cornflowers"};
  for (const char* tree : {"oak", "beech", "birch", "pine", "spruce", "young spruce", "hazel", "bush"})
    for (const char* far : {" near", " mid", " far"}) plants.push_back(std::string(tree) + far);
  has("trees", plants);
  CHECK(readModel(nullptr, 0).pieces.empty());
  return done();
}
