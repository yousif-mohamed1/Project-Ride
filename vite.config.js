// Only the game itself matters to the hidden server. The C++ compiler in tools/ has thousands
// of files, and watching them all keeps the game stuck on the loading screen.
export default {
  build: { license: { fileName: 'licenses.md' }, target: 'esnext' },
  worker: { format: 'es' },
  optimizeDeps: { entries: 'index.html' },
  // A plain address: on some PCs Windows refuses the newer kind (::1) that "localhost" can mean.
  server: { host: '127.0.0.1', watch: { ignored: ['**/tools/**', '**/books/**', '**/native/**', '**/tests/**'] } },
};
