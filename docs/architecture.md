# How the parts fit

The game is one C++20 program for Windows. Parts only use what stands to their left:

`native` (physics) → `game/play` (rules) → `game/render`, `game/sound`, `game/world`, `game/ui` → `game` (window and loop)

| Folder | What it does | What it must not know |
|---|---|---|
| `native/` | The bike, tyres, road, traffic and falls. Always 240 steps a second | Windows, pictures, sound, the player's choices |
| `game/play/` | The numbers of each bike, the controls, the corners, and the ride with its falls, times and hints | Windows, pictures, sound |
| `models/` | The Blender files (`.blend`), the scripts that made them (`make/`), and `export.py`, which writes the `.mesh` files that are built into the game. After changing a `.blend`, export it again: `blender --background models/cars.blend --python models/export.py` | |
| `game/render/` | DirectX 12, the shaders, and tools to make shapes and pictures | The ride |
| `game/world/` | Everything you see: bikes, highway, the land and the places beside it, cars, garage, rain, cameras | The menu |
| `game/ui/` | The menu, dashboard, loading screen and saved options | DirectX |
| `game/sound/` | The calculated engine, wind and tyres | Pictures |
| `game/tools/` | Programs for the build and the tests. They are not in the game | |
| `tests/` | Tests in C++ (`tests/cpp`) and in JavaScript, which run the same physics as WebAssembly | |

## One picture

1. Windows gives keys, mouse and controller to the controls.
2. The ride takes as many steps of 1/240 s as real time asks for. The frame rate never changes the physics.
3. The picture is drawn between the last two steps, so motion stays smooth on every screen.
4. The sound gets a copy of what the bike does. It runs on its own thread, so a slow picture cannot make it stutter.

## Rules worth keeping

- A number has one home: bikes in `game/play/settings.cpp`, the meaning of every value in `native/physics.hpp`, the version in `CMakeLists.txt`.
- `shaders.gen.hpp` is made from `shaders.hlsl` by the build. Never change it by hand.
- Structs that the shaders read must have the same layout on both sides. The compiler checks their size.
