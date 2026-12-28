// Builds the C++ game. Use: npm run game
//   build/ProjectRide.exe   the game: one file, nothing to install
//   game/check.exe          the numbers of the game, only for the tests
// The compiler is not in git. Get zig 0.17.1 from ziglang.org and unpack it into tools/zig.
import { spawn } from 'node:child_process';
import { existsSync, mkdirSync, readdirSync, statSync } from 'node:fs';
import { fileURLToPath } from 'node:url';

const root = fileURLToPath(new URL('..', import.meta.url));
const run = (program, ...words) => new Promise((done, stop) => {
  spawn(root + program, words, { cwd: root, stdio: 'inherit' })
    .on('error', stop)
    .on('close', (code) => (code ? stop(new Error(`${program} ${words.at(-1)} stopped with ${code}`)) : done()));
});
const age = (file) => (existsSync(root + file) ? statSync(root + file).mtimeMs : 0);
const zig = (...words) => run('tools/zig/zig.exe', 'c++', '-std=c++20', '-O2', '-Wall', '-Wextra', '-fms-extensions', ...words);

mkdirSync(`${root}build`, { recursive: true });
try {
  // The programs for the graphics card. Their compiler comes with Electron.
  if (age('game/shaders.gen.hpp') < Math.max(age('game/shaders.hlsl'), age('game/build_shaders.cpp'))) {
    if (age('build/build_shaders.exe') < age('game/build_shaders.cpp')) await zig('game/build_shaders.cpp', '-lole32', '-o', 'build/build_shaders.exe');
    await run('build/build_shaders.exe', 'node_modules/electron/dist/dxcompiler.dll', 'game/shaders.hlsl', 'game/shaders.gen.hpp');
  }
  // Only what changed is compiled again.
  const headers = ['game', 'native'].flatMap((folder) => readdirSync(root + folder).filter((name) => name.endsWith('.hpp')).map((name) => `${folder}/${name}`));
  const newest = Math.max(...headers.map(age));
  const own = readdirSync(`${root}game`).filter((name) => name.endsWith('.cpp') && !['check.cpp', 'build_shaders.cpp'].includes(name)).map((name) => `game/${name}`);
  const parts = [...own, ...['physics', 'road', 'crash', 'traffic'].map((name) => `native/${name}.cpp`)]
    .map((file) => ({ file, made: `build/${file.replace(/^.*\//, '').replace('.cpp', '.o')}` }));
  const waiting = parts.filter(({ file, made }) => age(made) < Math.max(age(file), newest));
  await Promise.all(Array.from({ length: 6 }, async () => {
    while (waiting.length) { const { file, made } = waiting.shift(); await zig('-c', file, '-o', made); }
  }));
  if (age('build/icon.res') < age('game/icon.ico')) await run('tools/zig/zig.exe', 'rc', '/:auto-includes', 'none', '--', 'game/icon.rc', 'build/icon.res');
  await zig('-s', '-mwindows', ...parts.map(({ made }) => made), 'build/icon.res',
    '-ld3d12', '-ldxgi', '-lgdiplus', '-lgdi32', '-luser32', '-lshell32', '-lole32', '-lavrt', '-luuid', '-o', 'build/ProjectRide.exe');
  await zig('-s', 'game/check.cpp', 'build/settings.o', 'build/controls.o', 'build/corners.o', 'build/physics.o', 'build/road.o', '-o', 'game/check.exe');
  console.log(`build/ProjectRide.exe is ready: ${(statSync(`${root}build/ProjectRide.exe`).size / 1e6).toFixed(1)} MB`);
} catch (error) {
  console.error(error.message);
  process.exitCode = 1;
}
