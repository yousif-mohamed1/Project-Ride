// Only the game itself matters to the hidden server. The C++ compiler in tools/ has thousands
// of files, and watching them all keeps the game stuck on the loading screen.
export default {
  optimizeDeps: { entries: 'index.html' },
  server: { watch: { ignored: ['**/tools/**', '**/books/**', '**/native/**', '**/tests/**'] } },
};
