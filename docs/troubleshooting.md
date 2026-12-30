# When something goes wrong

## Playing

| What you see | What to do |
|---|---|
| "Windows protected your PC" | The file is not signed. Press **More info**, then **Run anyway** |
| "This game needs Windows 10 or newer and a graphics card with DirectX 12" | Update the driver of your graphics card. On a laptop, choose the fast card for the game in Windows' graphics settings |
| The game is slow | **Settings > Graphics > Fast** turns ray tracing off |
| There is no Graphics choice | Your card cannot trace rays. The game already uses Fast |
| No sound | Press M, and look at **Settings > Sound volume** |
| The game closes by itself | Open an issue with the file `%LOCALAPPDATA%\Project Ride\log.txt` |
| You want to start with fresh settings | **Settings > Normal settings**, or delete `%LOCALAPPDATA%\Project Ride\options.txt` |

## Building

| What you see | What to do |
|---|---|
| "CMake and Ninja are missing" or "The compiler is missing" | Run `setup.bat`. It needs [Python](https://www.python.org) |
| "This is zig ..., but the game is built with ..." | Move the folder `tools/zig` away and run `setup.bat` |
| A strange error after changing branches | Delete the `build` folder and build again |
| The test `node_is_missing` fails | Install [Node.js](https://nodejs.org) 22 or newer, then delete `build` and build again |
| The build cannot write `ProjectRide.exe` | The game is still open. Close it |
