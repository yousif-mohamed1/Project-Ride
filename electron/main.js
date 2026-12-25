// Opens the game in its own desktop window.
// Vite runs hidden inside, so saving a file still updates the game instantly.
import { app, BrowserWindow, Menu } from 'electron';
import { createServer } from 'vite';
import { fileURLToPath } from 'node:url';

app.commandLine.appendSwitch('force_high_performance_gpu');  // use the RTX card, not the built-in one
app.on('window-all-closed', () => app.quit());

async function openGame() {
  Menu.setApplicationMenu(null);
  const server = await createServer({ root: fileURLToPath(new URL('..', import.meta.url)) });
  await server.listen();

  const win = new BrowserWindow({ width: 1280, height: 720, backgroundColor: '#05070d', title: 'Moto Game' });
  win.maximize();
  win.webContents.on('before-input-event', (event, key) => {
    if (key.type === 'keyDown' && key.code === 'F11' && !key.isAutoRepeat) {
      win.setFullScreen(!win.isFullScreen());
      event.preventDefault();
    }
  });
  await win.loadURL(server.resolvedUrls.local[0]);
}

// Do not "await" this at the top level: Electron only becomes ready after this file has finished.
app.whenReady().then(openGame).catch((error) => {
  console.error(error);
  app.exit(1);
});
