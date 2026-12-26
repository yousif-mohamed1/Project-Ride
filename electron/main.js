// Opens the game in its own desktop window.
// While we build the game, Vite runs hidden inside, so saving a file updates the game instantly.
// The finished exe has no Vite: it reads the files that `npm run exe` put in dist/.
import { app, BrowserWindow, Menu, net, protocol } from 'electron';
import path from 'node:path';
import { fileURLToPath, pathToFileURL } from 'node:url';

const root = fileURLToPath(new URL('..', import.meta.url));
protocol.registerSchemesAsPrivileged([
  { scheme: 'game', privileges: { standard: true, secure: true, supportFetchAPI: true } },
]);

app.commandLine.appendSwitch('force_high_performance_gpu');  // use the RTX card, not the built-in one
app.on('window-all-closed', () => app.quit());

// Returns the address of the game.
async function serveGame() {
  if (!app.isPackaged) {
    const { createServer } = await import('vite');
    const server = await createServer({ root });
    await server.listen();
    return server.resolvedUrls.local[0];
  }
  const files = path.join(root, 'dist');
  protocol.handle('game', ({ url }) => {
    const file = path.join(files, decodeURIComponent(new URL(url).pathname));
    if (!file.startsWith(files + path.sep)) return new Response('Not found', { status: 404 });
    return net.fetch(pathToFileURL(file).href).catch(() => new Response('Not found', { status: 404 }));
  });
  return 'game://ride/index.html';
}

async function openGame() {
  Menu.setApplicationMenu(null);
  const address = await serveGame();

  const win = new BrowserWindow({ width: 1280, height: 720, backgroundColor: '#05070d', title: 'Moto Game' });
  win.maximize();
  win.webContents.on('before-input-event', (event, key) => {
    if (key.type === 'keyDown' && key.code === 'F11' && !key.isAutoRepeat) {
      win.setFullScreen(!win.isFullScreen());
      event.preventDefault();
    }
  });
  await win.loadURL(address);
}

// Do not "await" this at the top level: Electron only becomes ready after this file has finished.
app.whenReady().then(openGame).catch((error) => {
  console.error(error);
  app.exit(1);
});
