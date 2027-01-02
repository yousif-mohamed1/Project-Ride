# Project Ride

A highway superbike game for Windows, in sunshine, in the rain, at dusk or at night, built around real motorcycle physics. You lean to turn, you countersteer, you shift by hand, and if you ask too much of the tyres, you fall off.

![Helmet camera of the S 1000 RR on the Autobahn in the evening](images/evening-helmet.jpg)

The whole game is one C++ program with DirectX 12 and ray tracing. The Autobahn with its houses, the trees and flowers, the BMW, the showroom, most of the traffic and the rider are modelled in Blender, and so are the pictures of what they are made of: leather, roof tiles, bark (see `models/`). The Ninja H2R, the cruiser and the shape of the land are built in code.

## Download

**[Download Project Ride for Windows](https://github.com/yousif-mohamed1/Project-Ride/releases/latest)**

1. Open the link and download the `.exe` file under **Assets** (about 1 MB).
2. Double-click it. There is nothing to install.
3. Windows may say "Windows protected your PC", because the file is not signed. Press **More info**, then **Run anyway**.

You need 64-bit Windows 10 or 11 and a DirectX 12 graphics card. If it is slow, choose **Settings > Graphics > Fast**. The game is made and tested on a laptop with an RTX 3060. It has not been tested on slower computers. If something goes wrong, see [troubleshooting](docs/troubleshooting.md).

## Photos

![The start menu: the S 1000 RR in the showroom](images/showroom.jpg)

| The S 1000 RR, in carbon | The garage, with the Ninja H2R |
|---|---|
| ![The S 1000 RR on the road in the evening](images/evening-s1000rr.jpg) | ![Choosing a bike in the garage](images/showroom-garage.jpg) |
| **At speed he lies on the tank** | **On the brakes his body is a parachute** |
| ![The rider behind the screen at 240 km/h](images/tuck.jpg) | ![The rider sits up under braking](images/brake.jpg) |
| **Day** | **Leaning into a bend** |
| ![Helmet camera by day](images/autobahn-helmet.jpg) | ![Helmet camera in a bend](images/evening-corner.jpg) |
| **A gloomy day in the rain** | **The city at night** |
| ![Helmet camera in the rain](images/autobahn-rain.jpg) | ![Helmet camera at night](images/autobahn-night.jpg) |
| **Past a village** | **Evening traffic** |
| ![The Ninja H2R beside half-timbered houses](images/autobahn-village.jpg) | ![Passing cars in the evening](images/evening-traffic.jpg) |

<details>
<summary>Photos from before the Autobahn was modelled in Blender</summary>

![A wet road at night: the lamp breaks up over the stones](images/wet-night.jpg)

| Other riders lean into the bend with you | New cars, vans and trucks, and a bridge |
|---|---|
| ![Three other motorcycles in a bend](images/riders-corner.jpg) | ![Behind a coupe, a van and a truck](images/traffic-bridge.jpg) |
| **Dusk, seen from the helmet** | **The cruiser, with its phone and round dial** |
| ![Helmet camera of the S 1000 RR at dusk](images/dusk-helmet.jpg) | ![Helmet camera of the cruiser at dusk](images/cruiser-dusk.jpg) |
| **A gloomy day in the rain** | **Brake lights in the wet road** |
| ![Helmet camera in heavy rain](images/gloomy-rain.jpg) | ![S 1000 RR on a wet road at dusk](images/wet-dusk.jpg) |
| **The garage** | **The start menu** |
| ![Choosing the S 1000 RR](images/garage-s1000rr.jpg) | ![The start menu with the Ninja H2R](images/start-menu.jpg) |

![The loading screen](images/loading.jpg)

</details>

<details>
<summary>Photos of the first version with daylight</summary>

![Riding in the rain by day, seen from the helmet](images/day-rain-helmet.jpg)
![Helmet camera, passing a car](images/day-dry-helmet.jpg)
![Helmet camera of the S 1000 RR](images/day-s1000rr-helmet.jpg)
![S 1000 RR in a corner by day](images/day-corner.jpg)
![Ninja H2R in a wet corner](images/day-wet-corner.jpg)
![Ninja H2R in front of a bridge](images/day-bridge.jpg)
![Helmet camera at night in the rain](images/night-helmet.jpg)

</details>

<details>
<summary>Photos of version 0.31, before there was daylight</summary>

![S 1000 RR in a corner](images/s1000rr-corner.jpg)
![Ninja H2R from the side](images/h2r-road.jpg)
![Helmet camera with the dashboard](images/h2r-helmet.jpg)
![Leaning, seen from the low camera](images/h2r-corner.jpg)
![Riding on a wet road](images/rain.jpg)

</details>

<details>
<summary>Photos of the older version 0.30</summary>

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
- **Real leaning.** The bike turns because it leans, up to 52 degrees, and 54 on the Ninja H2R. You steer with the keyboard, the mouse, both or a controller. Steering help is only for the mouse, and you can switch it off.
- **Ray traced light** (on cards that can do it): soft shadows, mirror images in the paint and the wet road. On those cards you can also choose Fast, without it. Other cards always use Fast.
- **Two real bikes:** the Kawasaki Ninja H2R and the BMW S 1000 RR, with the power, weight, gears and geometry their makers publish, their own shape and sound, and working dashboards.
- **A showroom**, modelled in Blender, with lines of light, a shiny floor, helmets and other bikes on a stage. **A garage** with six bikes (those two, a supercharged 1000, a superbike 1000, a sport 600 and a cruiser 1800), soft or hard suspension, gearing and engine power. The menu measures every set-up with the real physics.
- **Tyres that let go.** Brake too hard in a deep lean and the front washes out. Too much gas and the back slides.
- **Crashes.** Low sides, high sides and hits, with the bike and the rider sliding apart.
- **A wet road** with rain and less grip. The asphalt is a physically based material: soaked tar turns darker, a film of water fills the gaps between the stones, and puddles are smooth mirrors with rings from the rain.
- **Traffic.** Seven kinds of cars, vans, trucks and other riders. They keep their distance, brake, signal and change lanes. The riders lean into bends, and fall over if you run into them.
- **A calculated engine sound**, with a supercharger. The game comes without recordings, but it can play your own (see [Engine sound](#engine-sound)).
- **A lap of 13 km on a German Autobahn:** the city, a bridge over the lake, the forest, the mountain, a tunnel, and fields with villages and wind turbines. Traffic also comes towards you on the other side.
- **Five times of day:** Day, Night, Gloomy, Dusk and Evening, under **Settings > Time of day**. In the evening the sun stands low over the road and everything turns golden. By day the sun shines through the clouds, unless it rains, over farm fields, woods, villages, bridges and birds. The shadows of the trees lie on the road. Gloomy is darker, with noise walls along the road. At dusk the windows are lit, and there are fields of wheat, power lines and mountains far away.
- **Corner signs** with a safe speed, and arrow boards that show the bend at night.
- **Three cameras:** chase, low and helmet. They look into the bend. The helmet camera goes where his head goes, and bumps reach it through the springs and the rider's body. It is a small wide lens: it tips with the bike, things close to it are out of focus, and in the rain drops land on it.
- **A rider with weight.** At speed he lies flat on the tank behind the screen. He comes up into the wind when you close the gas, and under the brakes his body is a parachute: 44% more drag than tucked in, as measured in a wind tunnel. The helmet camera goes down and up with him. The brakes tip him forwards, the wind pushes him back when he sits up, and his chest stays behind when the bike flips over. He looks into the bend, and his foot moves for the gear lever. When he falls, his body is loose: it tumbles, slides and comes to rest by itself.
- **A cruiser:** a long, low V-twin that is not a real model. It has a round dial on the tank, round mirrors, and a phone on the bars that shows the road ahead and how far it is to the next bend. It leans 40 degrees at most.
- **A ribbon on the key** of the sport bikes that flaps in the wind.
- **A clean picture:** switch off **Settings > Numbers on screen** and read the speed from the dashboard of the bike.
- **Mirrors that work,** with ray tracing on: they show the road and the traffic behind you. With Fast graphics they only show the sky and the ground.

The land beside the road is not there at night, only the road and the buildings next to it.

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

You can choose other keys under **Keys** in the menu.

A controller works too, if Windows knows it as an Xbox controller: right and left trigger for gas and brake, left stick to lean, A / X for the gears, LB for the clutch, RB to lift a wheel, Y for the camera, Back to restart and Start for the menu.

On a wet road, use half gas (Shift) in corners, or the back slides out.

## Build it yourself

You need 64-bit Windows 10 or 11 and [Python](https://www.python.org).

1. Double-click `setup.bat`, once. It puts the zig compiler, CMake, Ninja and clang-format into `tools/`. Windows itself stays as it is.
2. Double-click `play.bat`. It builds what changed and starts the game.

Or by hand, with `tools\python\Scripts` in your `PATH`:

```powershell
cmake --preset release
cmake --build --preset release
ctest --preset release
```

The game appears as `build/ProjectRide.exe`. The tests also need [Node.js](https://nodejs.org) 22 or newer. If you change a shader, the build downloads Microsoft's shader compiler by itself.

Version 0.30, made with JavaScript, is no longer in this folder. It is still under the tag [`v0.30.0`](https://github.com/yousif-mohamed1/Project-Ride/tree/v0.30.0).

## Files

- `game/play/settings.cpp`: the numbers of every bike. Start here if you want to play with them
- `game/play/`: the rules of a ride, the controls and the corner signs
- `game/world/`: the bikes, the highway, the land and the places beside it, the cars, the garage and the cameras
- `game/render/`: DirectX 12 and the ray tracing
- `game/ui/`: the menu, the dashboard and the saved options
- `game/sound/`: the engine sound
- `native/`: the physics of the bike, the tyres, the road, the traffic and the falls
- `tests/`: checks the physics against books and measurements, and the rules of the game

More: [how the parts fit](docs/architecture.md), [when something goes wrong](docs/troubleshooting.md), [making a release](docs/releasing.md).

## Engine sound

`game/sound/synth.cpp` calculates the engine sound. The menu can also play a recording of a real engine, if you put your own `sounds/engine.wav` and `sounds/engine.json` in a folder next to the game. No recording is included here.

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
- How bumps reach you: the springs are checked against a published motorcycle model (bounce at 1.96 Hz), and the head against studies of sitting people, who swing most at 4 to 6 Hz. `tests/cpp/head_test.cpp` checks both
- Spinning wheels as gyroscopes, balance with round tyres, and the power it takes to spin up the engine: Serway and Jewett, "Physics for Scientists and Engineers", 11th edition, chapters 10 and 11. The wheel and tyre sizes come from Sharp 2004
- Drivers who follow each other: Treiber and Kesting, "Traffic Flow Dynamics", chapter 11 (the Intelligent Driver Model). Lane changes use MOBIL, by the same authors
- Leaned tyres hold less: Pacejka, "Tyre and Vehicle Dynamics", 2nd edition, table 11.1
- How hard the bike pulls and slows down: read from the dashboard of the Ninja H2 in a RIDE 5 video. Its brakes on a dry road and its weight on the wheels: MOTORRAD's tests of the real one. `tests/ride5.test.js` checks the game against the video
- What sliding and falling off feels like: Code, "A Twist of the Wrist"
- How to build an engine sound: Farnell, "Designing Sound", the chapter about cars
- Glare and fog: Akenine-Möller, Haines and Hoffman, "Real-Time Rendering", 3rd edition
- Ninja H2R: [Kawasaki's specifications](https://www.kawasaki.com.au/en-au/products/ProductSpecSheetPDF/2024-ninja-h2r). The wind on a rider who lies down or sits up: [University of Warwick, 2023](https://wrap.warwick.ac.uk/180779/). S 1000 RR: [BMW's technical data](https://www.bmw-motorrad.com.au/en/models/sport/s1000rr/technicaldata.html) and [press information](https://newsroom.bmwgroup.com/global/the-new-bmw-s-1000-rr). Their shapes are measured from photos. Our estimates for them: the power between the published points, the drag, the H2R's rev limit and downforce, the grip of its slicks, and the angle of BMW's slide control. In the game both do 0-100 km/h in about 2.5 s; BMW says 3.2 s
- Our own estimates: the numbers of the superbike 1000 and the sport 600 (typical for their class, not one real model), grip on wet asphalt (0.95), the speed where a motorcycle tyre floats (130 km/h), and how much water the front tyre clears (40%), the rider's strength (270 Nm), weight (75 kg) and how far and fast the body moves, the fork's inertia, trail and front tyre stiffness (chosen to give the wobble in the book), the lift and the height of the wind (0.03 and 0.05 m), how tyres warm up and what heat does to their grip, the air behind cars, and side gusts

## License

The code is [MIT](LICENSE). Project Ride is a student project and is not connected to any motorcycle maker or other game. Kawasaki, Ninja, BMW and S 1000 RR are names of their owners, used here only to say which bikes the numbers describe.
