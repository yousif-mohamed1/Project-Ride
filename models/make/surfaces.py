"""Paints what things are made of: leather, tiles, bark. Every picture fits next to itself on all sides.

    blender --background --python models/make/surfaces.py

Red, green and blue say how the colour of the material changes (128 = it stays), alpha says how high the surface is."""
import numpy as np, os, struct, sys, zlib

OUT = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'surfaces')
luck = np.random.default_rng(7)


def noise(n, rough=1.6, low=1, high=None, stretch=(1, 1)):
    """Clouds that repeat: 0..1. rough: bigger = softer. low, high: how many lumps fit across."""
    fx, fy = np.meshgrid(np.fft.fftfreq(n, 1 / n) * stretch[0], np.fft.fftfreq(n, 1 / n) * stretch[1])
    f = np.hypot(fx, fy)
    size = np.where(f >= low, 1 / np.maximum(f, 1) ** rough, 0)
    if high:
        size *= np.exp(-(f / high) ** 2)
    a = np.fft.ifft2(np.fft.fft2(luck.standard_normal((n, n))) * size).real
    return np.clip((a - a.mean()) / (a.std() * 5) + .5, 0, 1)


def cells(n, across, down=None, messy=.9):
    """Pebbles: how far to the nearest and the second nearest middle, and a number for each pebble."""
    down = down or across
    px, py, own = luck.random((down, across)), luck.random((down, across)), luck.random((down, across))
    y, x = np.mgrid[0:n, 0:n] / n
    x, y = x * across, y * down
    first, second, which = np.full((n, n), 9.), np.full((n, n), 9.), np.zeros((n, n))
    for dy in range(-2, 3):
        for dx in range(-2, 3):
            cx, cy = np.floor(x).astype(int) + dx, np.floor(y).astype(int) + dy
            i, j = cy % down, cx % across
            d = np.hypot(cx + .5 + messy * (px[i, j] - .5) - x, cy + .5 + messy * (py[i, j] - .5) - y)
            near = d < first
            second = np.where(near, first, np.minimum(second, d))
            which = np.where(near, own[i, j], which)
            first = np.where(near, d, first)
    return first, second, which


def soft(a, b, x):
    t = np.clip((x - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def save(name, color, height):
    """color: 1 = as the material is. One number, or three."""
    color = np.broadcast_to(np.asarray(color)[..., None], (*height.shape, 3)) if np.ndim(color) == 2 else color
    color = color / color.mean()
    height = (height - height.min()) / max(np.ptp(height), 1e-6)
    pixels = (np.clip(np.dstack([color * .5, height]), 0, 1) * 255 + .5).astype(np.uint8)
    h, w = height.shape
    raw = np.hstack([np.zeros((h, 1), np.uint8), pixels.reshape(h, -1)])
    raw[1:, 1:] = pixels[1:].reshape(h - 1, -1) - pixels[:-1].reshape(h - 1, -1)   # as the difference to the row above it packs better
    raw[1:, 0] = 2
    part = lambda kind, data: struct.pack('>I', len(data)) + kind + data + struct.pack('>I', zlib.crc32(kind + data))
    with open(os.path.join(OUT, name + '.png'), 'wb') as f:
        f.write(b'\x89PNG\r\n\x1a\n' + part(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 6, 0, 0, 0)) + part(b'IDAT', zlib.compress(raw.tobytes(), 9)) + part(b'IEND', b''))
    print('SURFACE', name)


def tint(a, warm):
    """Three colours out of one: bright parts get warmer, dark ones colder."""
    d = .45 * (a - a.mean())
    return np.dstack([a + warm * d, a, a - warm * d])


N = 512
y, x = np.mgrid[0:N, 0:N] / N
os.makedirs(OUT, exist_ok=True)

# Leather: pebbles with valleys between them, and creases.
a, b, own = cells(N, 46)
grain = soft(.0, .35, b - a)
crease = 1 - soft(.0, .03, abs(noise(N, 1.3, 2, 14) - .5))
h = .75 * grain + .15 * own - .5 * crease
save('leather', .80 + .22 * grain - .15 * crease + .25 * (noise(N, 1.5, 1) - .5), h)
# The same with small holes, for the air.
cx, cy = (x * 16) % 1 - .5, ((y * 16 + .5 * (np.floor(x * 16) % 2)) % 1) - .5
hole = soft(.27, .18, np.hypot(cx, cy))
save('perforated', (.85 + .2 * grain) * (1 - .85 * hole), h * .35 - 1.3 * hole)
# Stretch cloth: soft ribs across, woven.
rib = np.abs(np.sin(np.pi * y * 12)) ** .6
save('stretch', .6 + .5 * rib + .1 * np.sin(2 * np.pi * x * 64) * np.sin(2 * np.pi * y * 96), rib + .06 * np.sin(2 * np.pi * x * 64))
# Carbon: two and two.
k = 16
u, v = np.floor(x * k), np.floor(y * k)
over = ((u + v) % 4) < 2
thread = np.where(over, np.sin(np.pi * ((x * k) % 1)), np.sin(np.pi * ((y * k) % 1)))
save('carbon', np.where(over, 1.35, .65) * (.75 + .35 * thread), thread)
# Zinc: flakes of crystal, and the rain runs down it.
a, b, own = cells(N, 26)
run = noise(N, 1.2, 1, 60, (.12, 1))
save('zinc', .72 + .30 * own + .55 * (run - .5) + .25 * (noise(N, 1.3) - .5), .1 * own + .4 * noise(N, 1.2))
# Plaster: rough, with dirt that ran down.
fine = noise(N, .7, 30)
run = noise(N, 1.5, 1, 40, (.15, 1))
save('plaster', tint(1 + .5 * (noise(N, 1.9) - .5) + .35 * (run - .5) + .25 * (fine - .5), .3), fine + .4 * noise(N, 1.4))
# Concrete: clouds, holes of bubbles, and the seams of the boards it was poured into.
a, b, own = cells(N, 22)
bubble = soft(.16, .08, a) * (own > .82)
seam = 1 - soft(0, .006, np.minimum(y % .25, .25 - y % .25))
save('concrete', tint(1 + .55 * (noise(N, 1.7) - .5) + .6 * (run - .5) + .2 * (fine - .5) - .3 * bubble - .25 * seam, .15), .5 * fine + .3 * noise(N, 1.5) - .9 * bubble - .7 * seam)
# Bricks, 8 long and 24 high, in a running bond.
row = np.floor(y * 24)
bx, by = x * 8 + .5 * (row % 2), y * 24
edge = np.minimum(np.minimum(bx % 1, 1 - bx % 1) * 3, np.minimum(by % 1, 1 - by % 1))
brick = soft(.06, .14, edge)
one = luck.random((24, 8))[row.astype(int), np.floor(bx).astype(int) % 8]
tone = .72 + .55 * one + .3 * (fine - .5)
save('brick', np.dstack([np.where(brick > .5, tone, 1.15), np.where(brick > .5, tone * .93, 1.5), np.where(brick > .5, tone * .9, 1.75)]), brick + .3 * fine)
# Clay roof tiles: 8 across and 6 up. Each one is a wave and lies over the one below.
row, col = np.floor(y * 6).astype(int), np.floor(x * 8).astype(int)
tx, ty = (x * 8) % 1, (y * 6) % 1
bow = .5 + .5 * np.cos(2 * np.pi * (tx - .3))
lap = 1 - ty                                                 # v goes down the picture, so the lower edge of a tile is at ty = 1
one = luck.random((6, 8))[row, col]
moss = soft(.56, .72, noise(N, 1.4))
shadow = soft(0, .12, ty)
tone = (.68 + .5 * one) * (.5 + .5 * shadow) * (.72 + .36 * bow) * (1 + .4 * (noise(N, 1.2) - .5))
save('tiles', np.dstack([tone * (1 - .40 * moss), tone * (1 - .22 * moss), tone * (1 - .32 * moss)]), bow * .6 - .5 * lap * 1.0 + .05 * fine)
# Slate: thin dark plates.
row = np.floor(y * 12)
sx = x * 10 + .5 * (row % 2)
ty = (y * 12) % 1
one = luck.random((12, 10))[row.astype(int), np.floor(sx).astype(int) % 10]
gap = soft(0, .04, np.minimum(sx % 1, 1 - sx % 1))
save('slate', (.65 + .7 * one) * (.55 + .45 * soft(0, .14, ty)) * (.6 + .4 * gap) * (1 + .4 * (noise(N, 1.1) - .5)), .7 * ty + .2 * one + .15 * fine - .5 * (1 - gap))
# Old boards, 8 across.
bx = x * 8
one = luck.random(8)[np.floor(bx).astype(int) % 8]
long_ = noise(N, 1.0, 1, 130, (.5, 8)).T.copy()
gap = soft(0, .05, np.minimum(bx % 1, 1 - bx % 1))
save('boards', tint((.65 + .6 * one) * (.45 + 1.1 * long_) * (.25 + .75 * gap), .15), gap + .35 * long_)
# Bark: long plates with deep cracks.
a, b, own = cells(N, 14, 5)
warp = noise(N, 1.3, 2, 40, (1, .4))
crack = soft(.02, .30, (b - a) + .35 * (warp - .5))
save('bark', tint((.35 + .75 * crack) * (.75 + .5 * own) * (1 + .7 * (noise(N, 1.0, 4, 200, (.3, 1)) - .5)), .15), crack + .35 * noise(N, .9, 8, 200, (.35, 1)))
# The white bark of a birch, with black scars across.
scar = soft(.60, .72, noise(N, 1.1, 1, 60, (.22, 1.6)).T)
patch = soft(.66, .76, noise(N, 1.6, 2))
save('birch', tint((1 - .78 * scar) * (1 - .82 * patch) * (1 + .3 * (noise(N, 1.2) - .5)), .1), .5 * noise(N, 1.2) - .5 * scar - .4 * patch)
# Rock.
ridge = 1 - 2 * abs(noise(N, 1.5, 2, None, (.6, 1.5)) - .5)
split = soft(.93, .995, ridge)
save('rock', tint((1 - .5 * split) * (.5 + noise(N, 1.3)) * (.75 + .5 * noise(N, .9, 6)), .25), 1.1 * noise(N, 1.5, 1, None, (.6, 1.5)) + .3 * noise(N, .9, 6) - .45 * split)
# Stones with mortar between them.
a, b, own = cells(N, 7, 11, .7)
stone = soft(.05, .18, b - a)
save('stones', tint(np.where(stone > .5, .65 + .65 * own, 1.15) * (1 + .6 * (noise(N, 1.1) - .5)), .35), stone + .4 * noise(N, 1.1))
# A field from close by: grass lies every way, clover, and earth between.
blade = np.zeros((N, N))
for turn in range(7):
    s = (1, .10) if turn % 2 else (.10, 1)
    blade = np.maximum(blade, np.roll(noise(N, .5, 20, 170, s), turn * 71, turn % 2))
leaf, _, own = cells(N, 40)
clover = soft(.40, .25, leaf) * (own > .72) * soft(.5, .6, noise(N, 1.6))
g = .30 + 1.35 * soft(.45, .95, blade) + .2 * clover
save('meadow', np.dstack([g * (1.05 - .35 * clover), g, g * (.85 + .1 * clover)]), blade + .3 * clover)
# Asphalt-like gravel for paths and yards.
a, b, own = cells(N, 60)
save('gravel', .6 + .7 * own * soft(0, .25, b - a) + .3 * (noise(N, 1.6) - .5), soft(0, .4, b - a) * (.4 + .6 * own))
