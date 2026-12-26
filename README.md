# Moto Game

Night highway superbike game. Current stage: **real bike physics, crashes, traffic and our own engine sound**. It runs in its own desktop window.

- Play: double-click `start.bat` (or run `npm start`). Close its window to stop.
- Test the physics: `npm test`
- After changing a `.cpp` or `.hpp` file: `npm run build`. It needs the zig 0.17.1 compiler from ziglang.org in `tools/zig`. Playing does not need it, and neither does changing numbers in `src/config.js`
- On a wet road there is less grip: use half gas (Shift) in corners, or the back slides out

| Key | Action |
|---|---|
| W / Up | Throttle |
| S / Down | Brake |
| A / D or Left / Right | Lean |
| Shift (held) | Half throttle or half brake |
| Space (held) | Pull a wheelie, with the throttle open in a low gear |
| F (held) | Clutch: rev the engine freely, let go to launch |
| E / Q | Gear up / down, as many times as you like |
| C | Change camera: chase, low, helmet |
| Esc | Menu: pause, road, camera, sound |
| T | Road wet / dry |
| M | Sound on / off |
| R | Restart, or get up after a crash |
| F11 | Full screen |

## Files
- `src/config.js`: the numbers to play with (mass, power, gears...)
- `native/physics.cpp`: C++. Engine, gearbox, brakes, leaning, grip, suspension
- `native/physics.hpp`: C++. Every value of the bike and what it means
- `native/tyre.hpp`: C++. How a tyre grips and lets go
- `native/traffic.cpp`: C++. The other drivers: they follow, brake, change lanes and can be hit
- `native/crash.cpp`: C++. How the bike and the rider fall, slide and stop
- `native/road.cpp`: C++. The corners, hills, bumps and puddles
- `native/wasm.cpp`, `src/native.js`: connect the C++ to the game window
- `native/check.cpp`: the same physics as a normal Windows program, to prove it does not need the window
- `src/physics.wasm`: the compiled C++. Never edit it, build it
- `src/physics.js`, `src/road.js`: pass numbers to the C++
- `src/menu.js`: loading screen, menu and options
- `src/rain.js`: the rain
- `src/cars.js`: draws the cars, vans and trucks
- `src/sparks.js`: sparks from scraping metal
- `src/input.js`: keyboard
- `src/engine.js`: our own engine sound: cylinders, pipes, air box and supercharger
- `src/synth.js`: mixes the engine with wind, tyres and passing cars
- `src/recording.js`: plays the recorded engine at any rpm
- `src/sound.js`, `src/soundWorklet.js`: connect the bike to that sound
- `src/scene.js`: puts the picture together
- `src/bike.js`: the bike, suspension and wheels
- `src/rider.js`: the rider's body
- `src/cameras.js`: the three views and camera shake
- `src/motionBlur.js`: blur at speed
- `src/glare.js`: the glow of bright lamps, and the final picture
- `src/highway.js`: draws the road and lamps
- `electron/main.js`: the desktop window
- `src/dashboard.js`: speed, gear, rpm, records
- `src/main.js`: the game loop

## Engine sound
The engine sound is our own: `src/engine.js` calculates it, so it can be shared with the game.
The menu can also play a recording of a real Ninja H2, if `sounds/engine.wav` and `sounds/engine.json` exist.
Those clips come from a YouTube video, are for private use only, and are not saved in git. Remove the
`sounds` folder before sharing or selling the game. `sounds/cut_clips.py` shows how they were made.

## Ideas
1. [x] Straight-line speed
2. [x] Leaning and steering
3. [x] Road and cameras (low, helmet)
4. [x] Traffic and crashes
5. [ ] Sound (done), music, near-miss score
6. [ ] Realistic graphics and Cairo

## Where the physics comes from

- Dry tyres: Bartolozzi, Savino and Pierini (2021), "Novel high-fidelity tyre model for motorcycles"; Sharp, Evangelou and Limebeer (2004), "Advances in the Modelling of Motorcycle Dynamics"
- Wet tyres: Klinger and others (2024), "Towards Friction Potential Estimation for Motorcycles" (AVEC 2024, page 550)
- Puddles: Montini and others (2024), "Development and Experimental Assessment of a Control Logic for Hydroplaning Prevention" (AVEC 2024, page 293)
- Tyres need a short distance to build grip: Sharp 2004; Puscul and others (AVEC 2024, page 968)
- Engine braking: O'Kane (2018), "High Fidelity Modelling of Motorcycle Dynamics", measured on a Honda CBR600RR and scaled up by us
- V. Cossalter, "Motorcycle Dynamics", 2nd edition: rolling resistance, lean with wide tyres, wheels that resist a corner, chain and squat, lower suspension in corners, weave, wobble and kick back, high side, how far a tyre rolls before it grips, the split between the brakes, and typical wind and lift areas, a rider who hangs off, tyres that are smaller at the edge, and the speed a deep corner costs. `tests/book.test.js` checks the game against numbers from the book
- Spinning wheels as gyroscopes, balance with round tyres, and the power it takes to spin up the engine: Serway and Jewett, "Physics for Scientists and Engineers", 11th edition, chapters 10 and 11. The wheel and tyre sizes come from Sharp 2004
- Drivers who follow each other: Treiber and Kesting, "Traffic Flow Dynamics", chapter 11 (the Intelligent Driver Model). Lane changes use MOBIL, by the same authors
- Leaned tyres hold less: Pacejka, "Tyre and Vehicle Dynamics", 2nd edition, table 11.1
- What sliding and falling off feels like: Code, "A Twist of the Wrist"
- How to build an engine sound: Farnell, "Designing Sound", the chapter about cars
- Glare and fog: Akenine-Möller, Haines and Hoffman, "Real-Time Rendering", 3rd edition
- Our own estimates: grip on wet asphalt (0.95), the speed where a motorcycle tyre floats (130 km/h), and how much water the front tyre clears (40%), the rider's strength (270 Nm), the fork's inertia, trail and front tyre stiffness (chosen to give the wobble in the book), and the small lift of the H2 (0.02)

The PDFs stay in this folder but are not saved in git, because they are very large.
