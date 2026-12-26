// Compiles the C++ twice. Use: npm run build
//   src/physics.wasm   the physics the game window runs
//   native/check.exe   the same physics as a normal Windows program, only for the tests
// The compiler is not in git. Get zig 0.17.1 from ziglang.org and unpack it into tools/zig.
import { spawn } from 'node:child_process';
import { fileURLToPath } from 'node:url';

const root = fileURLToPath(new URL('..', import.meta.url));
const compile = (...options) => new Promise((done) => {
  const run = spawn(`${root}tools/zig/zig.exe`, [
    'c++', '-std=c++20', '-O2', '-Wall', '-Wextra', '-s', '-fno-exceptions',
    'native/physics.cpp', 'native/road.cpp', ...options,
  ], { cwd: root, stdio: 'inherit' });
  run.on('error', (error) => { console.error('Could not start the C++ compiler:', error.message); done(1); });
  run.on('close', (code) => done(code ?? 1));
});

const results = await Promise.all([
  compile('-target', 'wasm32-wasi', '-mexec-model=reactor', 'native/crash.cpp', 'native/traffic.cpp', 'native/wasm.cpp', '-o', 'src/physics.wasm'),
  compile('native/check.cpp', '-o', 'native/check.exe'),
]);
process.exit(Math.max(...results));
