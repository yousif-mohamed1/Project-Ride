# Project Ride

A night highway superbike game for Windows, built around real motorcycle physics. You lean to turn, you countersteer, you shift by hand, and if you ask too much of the tyres, you fall off.

![The start menu: a Ninja H2R in a ray traced garage](images/start-menu.jpg)

The whole game is now one C++ program with DirectX 12 and ray tracing. The bikes, the road and the garage are built in code: there are no 3D model files.

## Download

> The download is still version 0.30, the older one without ray tracing and without the two new bikes. To play the new version, [build it yourself](#build-it-yourself).

**[Download Project Ride for Windows](https://github.com/yousif-mohamed1/Project-Ride/releases/latest)**

1. Open the link and download the `.exe` file under **Assets** (about 100 MB).
2. Double-click it. There is nothing to install. The first start takes a few seconds.
3. Windows may say "Windows protected your PC", because the file is not signed. Press **More info**, then **Run anyway**.

You need 64-bit Windows 10 or 11. The game is made and tested on a laptop with an RTX 3060. It has not been tested on slower computers.

## Photos

![S 1000 RR in a corner](images/s1000rr-corner.jpg)

| Ninja H2R on the road | Its dashboard works: needle, speed, gear and boost |
|---|---|
| ![Ninja H2R from the side](images/h2r-road.jpg) | ![Helmet camera with the dashboard](images/h2r-helmet.jpg) |
| **Low camera** | **Rain** |
| ![Leaning, seen from the low camera](images/h2r-corner.jpg) | ![Riding on a wet road](images/rain.jpg) |
| **The garage** | **Loading, with real progress** |
| ![Choosing the S 1000 RR](images/garage-s1000rr.jpg) | ![The loading screen](images/loading.jpg) |

<details>
<summary>Photos of version 0.30, the one you can download</summary>

![Leaning through a corner at 162 km/h](images/lean.jpg)
![Passing a truck](images/traffic.jpg)
![Riding in the rain](images/wet-road.jpg)
![View from the helmet](images/helmet.jpg)
![The bike slides away with sparks](images/crash.jpg)
![The hairpin, with arrow boards](images/corner.jpg)
![The menu](images/menu.jpg)
![The garage](images/garage.jpg)

</details>

## What is in the game

- **Real bike physics.** Engine, clutch, gearbox, suspension, wind and tyres, calculated 240 times a second in C++. The fastest bike does 0-100 km/h in about 2.5 seconds and reaches about 350 km/h.
- **Real leaning.** The bike turns because it leans, up to 52 degrees. You steer with the keyboard, the mouse or both. Steering help is only for the mouse, and you can switch it off.
- **Ray traced light** (on cards that can do it): soft shadows, mirror images in the paint and the wet road. There is also a Fast setting without it.
- **Two real bikes:** the Kawasaki Ninja H2R and the BMW S 1000 RR, with the power, weight, gears and geometry their makers publish, their own shape and sound, and working dashboards.
- **A garage** with five bikes (those two, a supercharged 1000, a superbike 1000 and a sport 600), soft or hard suspension, gearing and engine power. The menu measures every set-up with the real physics.
- **Tyres that let go.** Brake too hard in a deep lean and the front washes out. Too much gas and the back slides.
- **Crashes.** Low sides, high sides and hits, with the bike and the rider sliding apart.
- **Traffic.** Cars, vans and trucks that keep their distance, brake, signal and change lanes.
- **A wet road** with rain, puddles, reflections and less grip.
- **A calculated engine sound**, with a supercharger. No recordings.
- **Corner signs** with a safe speed, and arrow boards that show the bend at night.
- **Three cameras:** chase, low and helmet. They look into the bend.

The rider is still a simple figure, and the road is always at night.

## Controls

| Key | Action |
|---|---|
| W / Up | Throttle |
| S / Down | Brake |
| A / D or Left / Right, or the mouse | Lean. Choose keyboard, mouse or both in the menu; with the mouse you get steering assist Off, Light or Strong |
| Shift (held) | Half throttle or half brake |
| Space (held) | Lift a wheel. With gas in a low gear: a wheelie. With the brake: the back wheel. Full (W or S) climbs, half (Shift) holds, letting go brings it down |
| F (held) | Clutch: rev the engine freely, let go to launch |
| E / Q | Gear up / down, as many times as you like |
| C | Change camera: chase, low, helmet |
| Esc | Menu: pause, steering, garage, road, camera, sound |
| T | Road wet / dry |
| M | Sound on / off |
| R | Restart, or get up after a crash |
| F11 | Full screen |

On a wet road, use half gas (Shift) in corners, or the back slides out.

## Build it yourself

You need [Node.js](https://nodejs.org).

**The new C++ game.** You also need the zig 0.17.1 compiler from ziglang.org in `tools/zig`.

- Play: double-click `play.bat`. The first time it builds the game, or run `npm run game` to build it again
- The program appears as `build/ProjectRide.exe`. It needs Windows 10 or 11 and a DirectX 12 graphics card

**The older version 0.30**

- Play: double-click `start.bat` (or run `npm install`, then `npm start`)
- Test the physics: `npm test`
- Make the exe: `npm run exe`. It appears in `release/`
- After changing a `.cpp` or `.hpp` file: `npm run build`. It needs the zig 0.17.1 compiler from ziglang.org in `tools/zig`. Playing does not need it, and neither does changing numbers in `src/config.js`

## Files

The new game, in `game/`:

- `settings.cpp`: the numbers of every bike
- `bodies.cpp`, `shapes.cpp`: the shapes of the two bikes, and the tools to build them
- `motorcycle.cpp`, `dash.cpp`: the moving bike, its rider and the dashboards
- `graphics.cpp`, `shaders.hlsl`: DirectX 12 and the ray tracing
- `garage.cpp`, `menu.cpp`: the room behind the start menu, the menu and the loading screen
- `synth.cpp`: the engine sound
- `main.cpp`: the window and the game loop

The physics, used by both versions, and the older version:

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
- `src/garage.js`: the three bikes and their set-ups
- `src/menu.js`: loading screen, menu and options
- `src/rain.js`: the rain
- `src/cars.js`: draws the cars, vans and trucks
- `src/sparks.js`: sparks from scraping metal
- `src/input.js`: keyboard and mouse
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
- `src/corners.js`, `src/signs.js`: find the tight corners, and draw their speed signs and arrow boards
- `electron/main.js`: the desktop window
- `src/dashboard.js`: speed, gear, rpm, records
- `src/main.js`: the game loop

## Engine sound
`src/engine.js` calculates the engine sound. The menu can also play a recording of a real engine, if you put
your own `sounds/engine.wav` and `sounds/engine.json` in the folder. No recording is included here.

## Plan
1. [x] Straight-line speed
2. [x] Leaning and steering
3. [x] Road and cameras (low, helmet)
4. [x] Traffic and crashes
5. [ ] Sound (done), music, near-miss score
6. [x] C++ game with ray tracing, two real bikes, start menu
7. [ ] A realistic rider and real cities, starting with Cairo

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
- How hard the bike pulls and slows down: read from the dashboard of the Ninja H2 in a RIDE 5 video. Its brakes on a dry road and its weight on the wheels: MOTORRAD's tests of the real one. `tests/ride5.test.js` checks the game against the video
- What sliding and falling off feels like: Code, "A Twist of the Wrist"
- How to build an engine sound: Farnell, "Designing Sound", the chapter about cars
- Glare and fog: Akenine-Möller, Haines and Hoffman, "Real-Time Rendering", 3rd edition
- Ninja H2R: [Kawasaki's specifications](https://www.kawasaki.com.au/en-au/products/ProductSpecSheetPDF/2024-ninja-h2r). S 1000 RR: [BMW's technical data](https://www.bmw-motorrad.com.au/en/models/sport/s1000rr/technicaldata.html) and [press information](https://newsroom.bmwgroup.com/global/the-new-bmw-s-1000-rr). Their shapes are measured from photos. Our estimates for them: the power between the published points, the drag, the H2R's rev limit and downforce, the grip of its slicks, and the angle of BMW's slide control. In the game both do 0-100 km/h in about 2.5 s; BMW says 3.2 s
- Our own estimates: the numbers of the superbike 1000 and the sport 600 (typical for their class, not one real model), grip on wet asphalt (0.95), the speed where a motorcycle tyre floats (130 km/h), and how much water the front tyre clears (40%), the rider's strength (270 Nm), weight (75 kg) and how far and fast the body moves, the fork's inertia, trail and front tyre stiffness (chosen to give the wobble in the book), the lift and the height of the wind (0.03 and 0.05 m), how tyres warm up and what heat does to their grip, the air behind cars, and side gusts

## License

The code is [MIT](LICENSE). Project Ride is a student project and is not connected to any motorcycle maker or other game. Kawasaki, Ninja, BMW and S 1000 RR are names of their owners, used here only to say which bikes the numbers describe.
