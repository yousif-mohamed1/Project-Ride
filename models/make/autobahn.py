"""Everything beside a German Autobahn. The road itself is flat and is drawn by game/world/highway.cpp."""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import kit
from kit import *
import random

OTHER = -20.5  # m, the middle of the lanes that come towards us

# What they are made of, how many metres the picture covers, and how deep it is.
MADE_OF = {'zinc': ('zinc', .9, 0), 'steel': ('zinc', .9, 0), 'concrete': ('concrete', 3, .006), 'kerb': ('concrete', 2, .005), 'noise': ('concrete', 3.2, .004),
           'plaster': ('plaster', 3.2, .006), 'facade': ('concrete', 5, .004), 'floor': ('plaster', 6, .002), 'roof': ('tiles', 2.2, .055), 'slate': ('slate', 2.8, .022),
           'stone': ('stones', 2.3, .035), 'brick': ('brick', 1.9, .012), 'timber': ('boards', 1.4, .006), 'wood': ('boards', .9, .006), 'barn': ('boards', 1.5, .016),
           'door': ('boards', 1.1, .010), 'shutter': ('boards', .7, .008), 'straw': ('bark', .8, .03), 'yard': ('gravel', 2, .012), 'hedge': ('gravel', .9, .09)}
for name, color, rough, metal in (
        ('zinc', (.52, .55, .57), .5, .25), ('steel', (.20, .22, .24), .6, .3), ('concrete', (.36, .36, .345), .9, 0),
        ('joint', (.12, .12, .115), .95, 0), ('white', (.74, .75, .74), .55, 0), ('black', (.025, .025, .027), .6, 0),
        ('orange', (.85, .20, .02), .5, 0), ('blue', (.004, .055, .30), .5, 0), ('grey back', (.30, .32, .33), .6, .2),
        ('plaster', (.72, .68, .58), .9, 0), ('timber', (.055, .032, .02), .8, 0), ('roof', (.30, .075, .04), .8, 0),
        ('slate', (.07, .078, .088), .6, 0), ('stone', (.33, .29, .22), .95, 0), ('door', (.10, .16, .09), .6, 0),
        ('window', (.03, .045, .06), .12, 0), ('barn', (.20, .10, .05), .9, 0), ('facade', (.50, .50, .48), .8, 0),
        ('brick', (.34, .15, .09), .9, 0), ('tower', (.16, .20, .24), .4, .2), ('floor', (.60, .61, .60), .7, 0),
        ('noise', (.20, .27, .22), .9, 0), ('clear', (.28, .38, .40), .15, 0), ('blade', (.75, .77, .78), .45, 0),
        ('red', (.55, .02, .015), .45, 0), ('tiles', (.44, .43, .40), .55, 0), ('kerb', (.28, .28, .27), .9, 0),
        ('straw', (.48, .36, .14), .95, 0), ('wood', (.17, .12, .08), .9, 0), ('grass', (.09, .14, .04), 1, 0),
        ('yellow', (.75, .48, .02), .5, 0), ('shutter', (.055, .12, .075), .7, 0), ('yard', (.20, .185, .16), 1, 0), ('hedge', (.030, .065, .018), 1, 0),
        ('flower', (.60, .02, .03), .8, 0), ('leaf', (.05, .11, .025), .9, 0), ('curtain', (.62, .60, .55), .9, 0), ('copper', (.16, .30, .24), .6, .2)):
    material(name, color, rough, metal, **dict(zip(('surface', 'size', 'bump'), MADE_OF.get(name, ()))))
material('night window', (1, .68, .34), .2, glow=.8)  # lit at night, dark glass by day
material('tunnel light', (1, .80, .55), .5, glow=6)
material('sos light', (1, .55, .08), .5, glow=1.2)
material('sign left', (1, 1, 1), .5)   # the game paints these
material('sign right', (1, 1, 1), .5)
material('round', (1, 1, 1), .5)
material('triangle', (1, 1, 1), .5)
material('chevron', (1, 1, 1), .5)
material('exit', (1, 1, 1), .5)
material('phone', (1, 1, 1), .5)


def turn(z):
    return Matrix.Rotation(z, 4, 'Z')


# --- Beside the road. x = 0 is where the thing stands, the road is on its left. ---
into('rail')  # 4 m of guard rail with two posts
FACE = [(0, .445), (.018, .46), (.018, .50), (.078, .535), (.078, .565), (.02, .60), (.02, .64), (.078, .675), (.078, .705),
        (.018, .74), (.018, .78), (0, .795)]
for side in (1,):
    rows = [[(.10 - x, y, z + .03) for x, z in FACE] for y in (-2.01, 2.01)]
    grid('zinc', rows, smooth=50, thick=.006)
for y in (-1, 1):
    box('zinc', (.055, .10, 1.35), (.21, y, .14), bevel=.008, steps=1)
    box('zinc', (.11, .07, .24), (.13, y, .64), bevel=.01, steps=1)
    for z in (.60, .70):
        rod('steel', (.045, y, z), (.06, y, z), .013, sides=8)

into('median')  # 4 m of concrete step barrier, 0.9 m high
prism('concrete', [(-.30, -.3), (-.30, .08), (-.225, .13), (-.13, .88), (-.11, .90), (.11, .90), (.13, .88), (.225, .13), (.30, .08), (.30, -.3)],
      -2.0, 1.985, axis='y')
box('joint', (.5, .03, .11), (0, 1.995, .04))
for y in (-1.2, 1.2):
    for s in (-1, 1):
        box('joint', (.05, .28, .07), (s * .29, y, .035))
box('orange', (.09, .03, .07), (0, 0, .935))

into('marker')  # the white post with its slanted black band
for s in (1,):
    prism('white', [(-.06, -.3), (-.06, .97), (.06, 1.05), (.06, -.3)], -.05, .05, axis='y', bevel=.012, smooth=40)
    prism('black', [(-.064, .70), (-.064, .90), (.064, .97), (.064, .77)], -.054, .054, axis='y', bevel=.012, smooth=40)
box('blade', (.045, .012, .15), (0, -.058, .835), bevel=.004)

into('phone box')  # the orange emergency telephone
box('orange', (.30, .26, 1.45), (0, 0, .70), bevel=.05, smooth=40)
box('grey back', (.38, .34, .08), (0, 0, .0), bevel=.01)
box('black', (.20, .02, .26), (0, -.135, 1.02), bevel=.01)
box('sos light', (.28, .24, .12), (0, 0, 1.49), bevel=.03, smooth=40)
picture('phone', [(-.11, -.148, .55), (.11, -.148, .55), (.11, -.148, .77), (-.11, -.148, .77)])

into('gantry')  # a steel bridge with two blue boards over our lanes
for x in (-9.75, 9.75):
    box('zinc', (.42, .42, 7.2), (x, 0, 3.3), bevel=.03)
    box('concrete', (1.0, 1.0, .9), (x, 0, .0), bevel=.05)
for y in (-.55, .55):
    for z in (6.55, 7.75):
        box('zinc', (19.9, .13, .13), (0, y, z), bevel=.015, steps=1)
for i in range(17):
    x = -9.6 + 1.2 * i
    for y in (-.55, .55):
        rod('zinc', (x, y, 6.55), (x + (1.2 if i % 2 else 0), y, 7.75), .035, sides=8)
        if i < 16:
            rod('zinc', (x + (0 if i % 2 else 1.2), y, 6.55), (x + (0 if i % 2 else 1.2), y, 7.75), .03, sides=8)
    box('zinc', (.06, 1.1, .06), (x, 0, 6.55))
    box('zinc', (.06, 1.1, .06), (x, 0, 7.75))
box('steel', (19, .75, .05), (0, -1.0, 6.25))
for name, x in (('sign left', -4.35), ('sign right', 4.35)):
    box('grey back', (7.5, .10, 3.3), (x, -.78, 7.35), bevel=.03)
    picture(name, [(x - 3.7, -.84, 5.75), (x + 3.7, -.84, 5.75), (x + 3.7, -.84, 8.95), (x - 3.7, -.84, 8.95)])

into('round sign')  # a round sign on a post, 1 m wide
rod('zinc', (0, .05, -.6), (0, .05, 3.0), .038)
spin('grey back', [(.001, 0), (.52, 0), (.52, .025), (.001, .025)], (0, -.005, 2.55), 'y', 48, False, smooth=30)
bm = bmesh.new()
layer = bm.loops.layers.uv.new()
ring = [bm.verts.new((.5 * math.cos(2 * math.pi * i / 48), -.012, 2.55 + .5 * math.sin(2 * math.pi * i / 48))) for i in range(48)]
face = bm.faces.new(ring)
for l in face.loops:
    l[layer].uv = (l.vert.co.x + .5, l.vert.co.z - 2.05)
put(bm, 'round', 'disc')

into('triangle sign')
rod('zinc', (0, .05, -.6), (0, .05, 2.9), .038)
bm = bmesh.new()
layer = bm.loops.layers.uv.new()
spots = []
for a in (-90 + 180, 210 + 120, 210):
    for d in (-9, 0, 9):
        spots.append((.62 * math.cos(math.radians(a + d)), .62 * math.sin(math.radians(a + d))))
face = bm.faces.new([bm.verts.new((x, -.012, 2.5 + z)) for x, z in spots])
for l in face.loops:
    l[layer].uv = (l.vert.co.x / 1.3 + .5, (l.vert.co.z - 2.5) / 1.3 + .38)
put(bm, 'triangle', 'triangle')
prism('grey back', [(x * 1.03, 2.5 + z * 1.03) for x, z in spots], -.005, .02, axis='y')

into('chevron sign')  # the red and white board on the outside of a tight corner
for x in (-.5, .5):
    rod('zinc', (x, .05, -.6), (x, .05, 1.9), .035, sides=10)
box('grey back', (1.66, .03, .9), (0, .006, 1.5))
picture('chevron', [(-.8, -.012, 1.08), (.8, -.012, 1.08), (.8, -.012, 1.92), (-.8, -.012, 1.92)])

into('exit sign')  # Ausfahrt
for x in (-1.1, 1.1):
    rod('zinc', (x, .07, -.6), (x, .07, 3.9), .055, sides=12)
box('grey back', (3.5, .05, 1.75), (0, .01, 3.1), bevel=.01)
picture('exit', [(-1.7, -.02, 2.27), (1.7, -.02, 2.27), (1.7, -.02, 3.93), (-1.7, -.02, 3.93)])

into('noise wall')  # 4 m, 4.5 m high, with a clear top
box('steel', (.22, .18, 5.4), (0, 2, 2.1), bevel=.01, steps=1)
for i in range(4):
    box('noise', (.16, 3.84, .78), (0, 0, .35 + .8 * i), bevel=.03, steps=1)
    for k in range(5):
        box('noise', (.05, 3.8, .05), (-.09, 0, .09 + .13 * k + .8 * i))
box('clear', (.05, 3.84, 1.15), (0, 0, 3.93))
box('steel', (.09, 3.9, .06), (0, 0, 4.53))

# --- Houses. The front looks to -y. ---
def piece(mat, size, at, side=0, turn_=None, **more):
    """A box on a wall. side: 0 = in front, 1 = right, 2 = back, 3 = left. y looks into the house."""
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=1)
    bm.transform(turn(math.pi / 2 * side) @ Matrix.Translation(at) @ (turn_ or Matrix()) @ Matrix.Diagonal((*size, 1)))
    return put(bm, mat, 'piece', **more)


def window(x, y, z, w, h, side=0, lit=False, frame='white', wide=.07, shutters=False, flowers=False, sill='stone'):
    """A window that lies deep in its wall, with a frame, a sill, a curtain, and sometimes shutters and flowers."""
    part = lambda mat, size, at, **more: piece(mat, size, at, side, **more)
    part('night window' if lit else 'window', (w, .02, h), (x, y + .01, z))
    for s in (-1, 1):
        part(frame, (wide, .07, h + wide), (x + s * w / 2, y - .015, z))
        part(frame, (w + wide * 1.1, .078, wide), (x, y - .015, z + s * h / 2))
        part('plaster', (.10, .10, h + .32), (x + s * (w / 2 + .10), y - .035, z))  # the plaster around it stands out
    part('plaster', (w + .32, .108, .11), (x, y - .035, z + h / 2 + .105))
    if w > .7:
        part(frame, (wide * .8, .06, h), (x, y - .014, z))
        part(frame, (w, .052, wide * .5), (x, y - .012, z + h * .2))
    part(sill, (w + .34, .22, .07), (x, y - .09, z - h / 2 - .08), bevel=.012, steps=1)
    if shutters:
        for s in (-1, 1):
            at = x + s * (w / 2 + .17 + w / 4)
            part('shutter', (w / 2, .05, h + .1), (at, y - .075, z))
            for d in (-1, 1):
                part('shutter', (w / 2 - .02, .025, .10), (at, y - .11, z + d * h * .34))
    if flowers:
        part('timber', (w + .1, .20, .18), (x, y - .24, z - h / 2 + .06))
        for i in range(int(w / .09)):
            p = (x - w / 2 + .09 * i + .05 * random.random(), y - .26 - .08 * random.random(), z - h / 2 + .20 + .09 * random.random())
            bm = bmesh.new()
            bmesh.ops.create_icosphere(bm, subdivisions=1, radius=.055 + .03 * random.random())
            bm.transform(turn(math.pi / 2 * side) @ Matrix.Translation(p))
            put(bm, 'flower' if random.random() < .62 else 'leaf', 'flower')


def gable(mat, wide, deep, low, high, roof, over=.5, thick=.12, board='timber', gutters=True):
    """The triangle walls and a roof with two sides; the ridge runs along y."""
    prism(mat, [(-wide / 2, low), (0, high), (wide / 2, low)], -deep / 2, deep / 2, axis='y')
    slope = math.atan2(high - low, wide / 2)
    reach = (wide / 2 + over) / math.cos(slope)
    for s in (-1, 1):
        t = Matrix.Translation((s * (wide / 2 + over) / 2, 0, high - (wide / 2 + over) / 2 * math.tan(slope) + thick * .75)) @ Matrix.Rotation(s * slope, 4, 'Y')
        bm = bmesh.new()
        bmesh.ops.create_cube(bm, size=1)
        bm.transform(t @ Matrix.Diagonal((reach, deep + 2 * over, thick, 1)))
        put(bm, roof, 'roof')
        for e in (-1, 1):  # boards along the gable, and the last row of tiles over them
            box(board, (reach, .06, .24), t @ Vector((0, e * (deep / 2 + over + .02), -.05)), turn=Matrix.Rotation(s * slope, 4, 'Y'))
            box(roof, (reach, .16, .07), t @ Vector((0, e * (deep / 2 + over - .02), thick * .7)), turn=Matrix.Rotation(s * slope, 4, 'Y'), bevel=.02, steps=1)
        edge = t @ Vector((s * reach / 2, 0, -.02))
        for k in range(int(deep / .9) + 1):  # the ends of the rafters
            y = -deep / 2 + k * deep / int(deep / .9)
            box(board, (over * 1.1, .10, .14), (s * (wide / 2 + over * .45), y, edge.z + over * .45 * math.tan(slope) - .14), turn=Matrix.Rotation(s * slope, 4, 'Y'))
        if gutters:
            rod('zinc', (edge.x + s * .05, -deep / 2 - over, edge.z - .05), (edge.x + s * .05, deep / 2 + over, edge.z - .05), .065, sides=10)
            for e in (-1, 1):
                pipe('zinc', [(edge.x + s * .05, e * (deep / 2 - .25), edge.z - .05), (s * (wide / 2 + .10), e * (deep / 2 - .25), edge.z - .55), (s * (wide / 2 + .08), e * (deep / 2 - .25), .1)], .042, sides=8, steps=2)
    n = int((deep + 2 * over) / .38)
    for k in range(n):  # ridge tiles
        y = -deep / 2 - over + (k + .5) * (deep + 2 * over) / n
        rod(roof, (0, y - .21, high + thick * 1.05), (0, y + .21, high + thick * 1.05 + .025), .105, .12, sides=10)


def chimney(x, y, z, high, wide=.75, pots=2):
    box('brick', (wide, wide * .8, high), (x, y, z))
    box('concrete', (wide + .16, wide * .8 + .16, .09), (x, y, z + high / 2 + .03))
    box('zinc', (wide + .3, wide * .8 + .3, .10), (x, y, z - high / 2 + .55 * high * .3))
    for i in range(pots):
        rod('roof', (x + (i - (pots - 1) / 2) * .28, y, z + high / 2), (x + (i - (pots - 1) / 2) * .28, y, z + high / 2 + .38), .10, .085, sides=12)


def skylight(s, y, along, wide, over, low, high):
    """A window in the roof. along: how far down from the ridge, 0..1."""
    slope = math.atan2(high - low, wide / 2)
    d = along * wide / 2
    t = Matrix.Rotation(s * slope, 4, 'Y')
    at = Vector((s * d, y, high - d * math.tan(slope) + .2))
    box('zinc', (1.25, .92, .12), at, turn=t)
    box('window', (1.05, .72, .03), at + Vector((0, 0, .06)), turn=t)


def door(x, y, side=0, mat='door', w=1.1, h=2.15, steps_=2):
    piece(mat, (w, .07, h), (x, y - .01, h / 2 + .12), side)
    for s in (-1, 1):
        piece('stone', (.16, .18, h + .2), (x + s * (w / 2 + .08), y - .05, h / 2 + .14), side)
    piece('stone', (w + .5, .20, .18), (x, y - .06, h + .30), side)
    piece('night window', (w * .5, .03, h * .24), (x, y - .05, h * .80), side)
    piece('yellow', (.03, .07, .14), (x + w * .38, y - .07, h * .52), side)
    for i in range(steps_):
        piece('stone', (w + .5 + .3 * i, .34 * (i + 1), .14), (x, y - .17 * (i + 1), .05 - .14 * i), side, bevel=.02, steps=1)


def garden(wide, deep, front, seed):
    """A yard in front, a hedge around the house, and a path to the door."""
    random.seed(seed)
    box('yard', (2.0, front, .5), (0, -deep / 2 - front / 2, -.18))
    for x1, x2 in ((-wide / 2 - 3, -1.5), (1.5, wide / 2 + 3)):
        n = max(2, int((x2 - x1) / .8))
        for i in range(n):  # the hedge is a row of round bushes, cut by hand
            bm = bmesh.new()
            bmesh.ops.create_icosphere(bm, subdivisions=2, radius=.62)
            for v in bm.verts:
                v.co *= .88 + .24 * random.random()
                v.co.z = min(v.co.z, .50 + .05 * random.random())
            bm.transform(Matrix.Translation((x1 + (i + .5) * (x2 - x1) / n, -deep / 2 - front, .42)) @ Matrix.Diagonal((1.0, .72, 1.05, 1)))
            put(bm, 'hedge', 'hedge', smooth=80)
    for s in (-1, 1):
        box('stone', (.38, .38, 1.5), (s * 1.25, -deep / 2 - front, .3), bevel=.02, steps=1)
        box('concrete', (.5, .5, .10), (s * 1.25, -deep / 2 - front, 1.08), bevel=.02, steps=1)


random.seed(4)
into('timber house')  # Fachwerk
box('stone', (9.0, 12.0, 6), (0, 0, -2.55))
box('plaster', (8.8, 11.8, 5.6), (0, 0, 3.1))
gable('plaster', 8.8, 11.8, 5.8, 11.0, 'roof', .65)
beams = 0
def beam(x1, z1, x2, z2, side, w=.20):
    global beams
    beams += 1
    deep = (11.8 if side % 2 == 0 else 8.8) / 2
    a, b = Vector((x1, 0, z1)), Vector((x2, 0, z2))
    way = b - a
    t = turn(math.pi / 2 * side) @ Matrix.Translation(((x1 + x2) / 2, -deep - .03 - .0023 * (beams % 23), (z1 + z2) / 2)) @ Matrix.Rotation(-math.atan2(way.z, way.x), 4, 'Y')
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=1)
    bm.transform(t @ Matrix.Diagonal((way.length, .12, w * (.88 + .22 * random.random()), 1)))
    put(bm, 'timber', 'beam', bevel=.012, steps=1)
for side in range(4):
    half = (8.8 if side % 2 == 0 else 11.8) / 2
    for z in (.5, 3.1, 5.75 if side % 2 == 0 else 5.58):
        beam(-half, z, half, z, side, .24)
    beam(-half, 3.36, half, 3.36, side, .16)
    count = 5 if side % 2 == 0 else 7
    gap = (2 * half - .2) / (count - 1)
    for i in range(count):
        beam(-half + .1 + gap * i, .5, -half + .1 + gap * i, 5.75 if side % 2 == 0 else 5.6, side)
    for z in (.5, 3.4):
        beam(-half + .1, z, -half + .1 + gap, z + 2.3, side, .16)
        beam(half - .1, z, half - .1 - gap, z + 2.3, side, .16)
    for i in range(1, count - 2):
        x = -half + .1 + gap * (i + .5)
        for z in (2.0, 4.6):
            if side == 0 and z < 3 and i == 1:
                continue
            beam(x - gap / 2, z - .78, x + gap / 2, z - .78, side, .13)
            if z > 3:  # crossed beams under the windows
                beam(x - gap / 2 + .1, 3.42, x + gap / 2 - .1, z - .82, side, .11)
            window(x, -(11.8 if side % 2 == 0 else 8.8) / 2, z, .92, 1.15, side, random.random() < .5, flowers=z > 3 and random.random() < .7, sill='timber')
    if side % 2 == 0:
        for z, wide in ((7.5, 2.9), (9.25, 1.45)):
            beam(-wide, z, wide, z, side)
        beam(0, 7.5, 0, 10.6, side)
        beam(-2.9, 7.5, 0, 9.3, side, .16)
        beam(2.9, 7.5, 0, 9.3, side, .16)
        for x in (-2.6, -1.1, 1.1, 2.6):
            beam(x, 5.75, x, 7.5 if abs(x) < 2 else 7.4, side)
        window(0, -5.9, 6.65, .9, 1.05, side, random.random() < .5, flowers=side == 0, sill='timber')
door(-.95, -5.95)
chimney(1.6, 2.5, 10.6, 2.6)
for y in (-2.5, 1.0):
    skylight(-1, y, .55, 8.8, .65, 5.8, 11.0)
garden(8.8, 11.8, 4.2, 2)

into('house')  # a plain village house
box('stone', (8.6, 10.6, 5.5), (0, 0, -2.3))
box('plaster', (8.4, 10.4, 10.6), (0, 0, -.1))
gable('plaster', 8.4, 10.4, 5.2, 9.6, 'roof', .6)
for side in range(4):
    half, deep = ((4.2, 5.2) if side % 2 == 0 else (5.2, 4.2))
    for x in (-half * .58, half * .58):
        for z in (1.75, 4.15):
            window(x, -deep, z, 1.05, 1.25, side, random.random() < .5, shutters=True, flowers=z > 3 and side == 0)
    if side % 2 == 0:
        window(0, -deep, 6.9, 1.0, 1.1, side, True, shutters=True)
        window(0, -deep, 4.15, .7, 1.1, side, random.random() < .5)
door(0, -5.25)
for s in (-1, 1):  # a small roof over the door
    box('timber', (.10, 1.1, .10), (s * .85, -5.75, 2.62), turn=Matrix.Rotation(.45, 4, 'X'))
box('roof', (2.3, 1.35, .08), (0, -5.85, 2.95), turn=Matrix.Rotation(.42, 4, 'X'))
for y in (-2, 2):  # dormers
    box('plaster', (1.7, 1.5, 1.5), (2.6, y, 7.0))
    for e in (-1, 1):
        box('roof', (2.5, 1.15, .09), (2.7, y + e * .48, 8.02), turn=Matrix.Rotation(-e * .62, 4, 'X'))
    prism('plaster', [(y - .75, 7.7), (y, 8.28), (y + .75, 7.7)], 1.8, 3.44, axis='x')
    window(y, -3.46, 7.1, .85, .95, 1, random.random() < .5)
chimney(-1.4, 1.5, 9.3, 2.4)
garden(8.4, 10.4, 4.6, 3)

into('barn')
box('stone', (13, 24, 7), (0, 0, -2.4))
box('barn', (12.9, 23.9, 4.4), (0, 0, 3.1))
gable('barn', 12.9, 23.9, 5.3, 10.4, 'slate', .8)
for s in (-1, 1):
    for i in range(7):
        box('wood', (.16, .22, 4.4), (s * 6.47, -11.7 + 3.9 * i, 3.1), bevel=.02, steps=1)
    for z in (1.1, 5.2):
        box('wood', (.12, 23.8, .22), (s * 6.48, 0, z))
    for i in range(5):
        box('wood', (.22, .14, 4.4), (-6.2 + 3.1 * i, s * 11.98, 3.1), bevel=.02, steps=1)
for x in (-1.2, 1.2):  # a door in two halves that slides
    box('door', (2.35, .12, 4.3), (x, -12.02, 2.9))
    for z in (.95, 2.9, 4.85):
        box('white', (2.3, .07, .16), (x, -12.11, z))
    for z in (1.92, 3.87):
        for e in (-1, 1):
            box('white', (2.75, .045 + .006 * e, .13), (x, -12.105, z), turn=Matrix.Rotation(e * .70, 4, 'Y'))
box('steel', (7.6, .16, .12), (0, -12.10, 5.25))
window(0, -11.96, 7.6, 1.3, 1.2)
for i in range(7):  # bales and wood at its side
    spin('straw', [(.02, -.6), (.70, -.6), (.75, -.5), (.75, .5), (.70, .6), (.02, .6)], (7.6, -8 + 1.55 * i if i < 4 else -7.2 + 1.55 * (i - 4), .78 if i < 4 else 2.08), 'x', 20, False)
box('yard', (15, 7, .5), (0, -15.4, -.2))

into('church')
box('plaster', (9, 18, 14), (0, 5, -.5))
gable('plaster', 9, 18, 6.5, 12.5, 'roof', .5)
for o in list(kit.group.objects)[1:]:
    for v in o.data.vertices:
        v.co.y += 5
box('stone', (9.3, 18.3, 1.6), (0, 5, .2))
box('stone', (5.8, 5.8, 2.4), (0, -6.4, .3))
for s in (-1, 1):
    for y in (-2.3, 1.25, 4.75, 8.25, 11.8):  # buttresses
        prism('stone', [(s * 4.4, -1), (s * 5.5, -1), (s * 5.3, 3.2), (s * 4.4, 5.4)], y - .32, y + .32, axis='y')
    for x in (-1, 1):
        for y in (-1, 1):
            box('stone', (.55, .55, 21), (x * 2.5, -6.4 + y * 2.5, 9.9)) if s > 0 else None
door(0, -9.12, w=1.9, h=3.1)
box('plaster', (5.4, 5.4, 26), (0, -6.4, 7.6))
for z in (6.5, 13.5, 20.3):
    box('stone', (5.8, 5.8, .35), (0, -6.4, z))
rows = []
for r, z in ((2.95, 20.5), (2.1, 22.2), (1.35, 26), (.02, 34)):
    rows.append([(r * math.cos(math.pi / 4 * k + math.pi / 8) * 1.06, -6.4 + r * math.sin(math.pi / 4 * k + math.pi / 8) * 1.06, z) for k in range(8)])
grid('copper', rows, closed=True, caps=True)
rod('yellow', (0, -6.4, 33.5), (0, -6.4, 36), .07)
box('yellow', (1.1, .1, .1), (0, -6.4, 35.2))
for side in range(4):
    bm = bmesh.new()
    bmesh.ops.create_cone(bm, cap_ends=True, segments=32, radius1=1.15, radius2=1.15, depth=.1)
    bm.transform(Matrix.Translation((0, -6.4, 17.3)) @ turn(math.pi / 2 * side) @ Matrix.Translation((0, -2.73, 0)) @ Matrix.Rotation(math.pi / 2, 4, 'X'))
    put(bm, 'white', 'clock')
    for k in range(12):
        bm = bmesh.new()
        bmesh.ops.create_cube(bm, size=1)
        bm.transform(Matrix.Translation((0, -6.4, 17.3)) @ turn(math.pi / 2 * side) @ Matrix.Translation((0, -2.79, 0)) @ Matrix.Rotation(math.pi / 6 * k, 4, 'Y') @ Matrix.Translation((0, 0, .95)) @ Matrix.Diagonal((.07 if k % 3 else .11, .03, .2, 1)))
        put(bm, 'black', 'hour')
    for size, z, tilt in (((.11, .06, .9), .35, 0), ((.13, .06, .7), 0, 1.2)):
        bm = bmesh.new()
        bmesh.ops.create_cube(bm, size=1)
        bm.transform(Matrix.Translation((0, -6.4, 17.3)) @ turn(math.pi / 2 * side) @ Matrix.Translation((0, -2.8, 0)) @ Matrix.Rotation(tilt, 4, 'Y') @ Matrix.Translation((0, 0, .35)) @ Matrix.Diagonal((*size, 1)))
        put(bm, 'black', 'hand')
    for z in (9.5, 11.4):
        bm = bmesh.new()
        bmesh.ops.create_cube(bm, size=1)
        bm.transform(Matrix.Translation((0, -6.4, z)) @ turn(math.pi / 2 * side) @ Matrix.Translation((0, -2.72, 0)) @ Matrix.Diagonal((.7, .1, 1.3, 1)))
        put(bm, 'window', 'slit')
for s in (-1, 1):
    for y in (-.5, 3, 6.5, 10):
        prism('night window', [(y - .55, 1.2), (y + .55, 1.2), (y + .55, 4.3), (y, 5.2), (y - .55, 4.3)], *sorted((s * 4.44, s * 4.53)), axis='x')


def office(name, wide, deep, floors, tall, walls, ribs, across, across_deep, lit, seed):
    """A block with real windows: bands or single ones."""
    random.seed(seed)
    into(name)
    high = floors * tall
    box(walls, (wide - .5, deep - .5, high + 16), (0, 0, high / 2 - 8))
    box('joint', (wide - .2, deep - .2, 1.2), (0, 0, high + .5))
    box(walls, (wide * .35, deep * .35, 3), (wide * .1, 0, high + 2))
    for side in range(4):
        w, d, n = (wide, deep, across) if side % 2 == 0 else (deep, wide, across_deep)
        t = turn(math.pi / 2 * side)
        quads = {'window': bmesh.new(), 'night window': bmesh.new()}
        cell = w / n
        for f in range(floors):
            for i in range(n):
                bm = quads['night window' if random.random() < lit else 'window']
                x, z = -w / 2 + cell * (i + .5), f * tall + tall * .55
                a, b = cell * .5 - .12, tall * .31
                bm.faces.new([bm.verts.new(t @ Vector(p)) for p in
                              ((x - a, -d / 2 + .16, z - b), (x + a, -d / 2 + .16, z - b), (x + a, -d / 2 + .16, z + b), (x - a, -d / 2 + .16, z + b))])
        for mat, bm in quads.items():
            mesh = bpy.data.meshes.new('glass')
            bm.to_mesh(mesh)
            bm.free()
            mesh.materials.append(bpy.data.materials[mat])
            kit.group.objects.link(bpy.data.objects.new('glass', mesh))
        def part(mat, size, at):
            bm = bmesh.new()
            bmesh.ops.create_cube(bm, size=1)
            bm.transform(t @ Matrix.Translation(at) @ Matrix.Diagonal((*size, 1)))
            put(bm, mat, 'front')
        for f in range(floors + 1):
            part(ribs, (w, .36, tall * .36), (0, -d / 2 + .12, f * tall + .05))
        for i in range(n + 1):
            part(walls, (.24, .3, high), (-w / 2 + cell * i, -d / 2 + .12, high / 2))
        for f in range(floors):
            for i in range(n):
                x, z, luck = -w / 2 + cell * (i + .5), f * tall + tall * .55, random.random()
                part('steel', (.06, .10, tall * .62), (x, -d / 2 + .13, z))                      # the frame in the middle
                if luck < .45:  # blinds, each at its own height
                    down = tall * .62 * (.25 + .6 * random.random())
                    part('curtain', (cell - .30, .03, down), (x, -d / 2 + .13, z + tall * .31 - down / 2))
        for f in range(floors):
            part('joint', (w, .05, .05), (0, -d / 2 - .08, f * tall + tall * .22))
        if name == 'flats' and side % 2 == 0:  # balconies
            for f in range(1, floors):
                for i in range(1, n, 2):
                    x, z = -w / 2 + cell * i + cell * .5, f * tall + .02
                    part('concrete', (cell * .96, 1.4, .18), (x, -d / 2 - .68, z))
                    part('clear' if (f + i) % 3 else 'white', (cell * .92, .05, .95), (x, -d / 2 - 1.33, z + .58))
                    part('steel', (cell * .96, .07, .06), (x, -d / 2 - 1.33, z + 1.09))
                    for s in (-1, 1):
                        part('steel', (.05, 1.3, .05), (x + s * cell * .46, -d / 2 - .70, z + 1.09))
                        part('steel', (.05, .05, 1.05), (x + s * cell * .46, -d / 2 - 1.33, z + .55))
        part('stone' if name == 'flats' else 'steel', (w + .15, .5, .55), (0, -d / 2 + .1, .2))      # the foot of the house
        part(ribs, (w + .5, .6, .30), (0, -d / 2 + .05, high + .75))                                  # the edge of the roof
    part = lambda mat, size, at: box(mat, size, at)
    for k in range(5):  # machines for the air
        part('zinc', (1.8 + random.random(), 1.4 + random.random(), 1.1), (wide * (random.random() - .5) * .7, deep * (random.random() - .5) * .7, high + 1.5))
    rod('zinc', (wide * .2, deep * .2, high + 1), (wide * .2, deep * .2, high + 6.5), .05, sides=6)
    if name != 'tower':
        for s in (-1, 1):
            box('night window', (wide * .28, .06, 2.3), (0, s * (deep / 2 + .02), 1.3))
            box('steel', (wide * .32, 2.0, .18), (0, s * (deep / 2 + .8), 2.75))

office('office', 27, 17, 6, 3.4, 'facade', 'floor', 9, 6, .35, 1)
office('flats', 17, 15, 9, 3.0, 'brick', 'plaster', 6, 5, .45, 2)
office('tower', 23, 23, 17, 3.5, 'tower', 'tower', 8, 8, .35, 3)
box('zinc', (.3, .3, 14), (3, 3, 17 * 3.5 + 8))

into('filling station')
box('white', (17, 9, .9), (0, -4, 5.6), bevel=.05)
box('blue', (17.1, 9.1, .35), (0, -4, 5.5), bevel=.05)
for x in (-5.5, 5.5):
    for y in (-6.5, -1.5):
        rod('zinc', (x, y, -2), (x, y, 5.3), .2)
    box('concrete', (1.3, 6.5, .2), (x, -4, .05), bevel=.05)
    for y in (-5.5, -2.5):
        box('white', (.75, .55, 1.9), (x, y, 1.0), bevel=.06)
        box('blue', (.78, .58, .4), (x, y, 1.75), bevel=.03)
        box('black', (.5, .6, .35), (x, y, 1.25))
box('facade', (18, 9, 8), (0, 8, 0))
box('night window', (15, .1, 2.2), (0, 3.44, 1.6))
for i in range(7):
    box('steel', (.1, .16, 2.3), (-7.5 + 2.5 * i, 3.42, 1.6))
box('blue', (18.2, 9.2, .6), (0, 8, 3.9), bevel=.03)
box('concrete', (40, 30, 3), (0, 0, -1.55))

into('mast')  # a wind turbine, 96 m to the hub
rod('blade', (0, 0, -14), (0, 0, 94), 2.3, 1.25, sides=28)
box('blade', (3.6, 10.5, 3.8), (0, 1.2, 95.6), bevel=.9, steps=3, smooth=50)
box('red', (3.64, 1.2, 1.0), (0, 5.4, 95.8))
into('blades')  # around its hub, the blades in the plane that faces -y
spin('blade', [(.02, -2.6), (.9, -2.2), (1.55, -1.2), (1.75, 0), (1.75, 1.0), (.02, 1.0)], (0, 0, 0), 'y', 28, False, smooth=60)
for i in range(3):
    rows = []
    for r, chord, thick, twist in ((1.2, 1.5, 1.4, 0), (4, 1.9, 1.1, .35), (9, 3.3, .6, .25), (18, 2.5, .36, .14), (30, 1.6, .2, .05), (41, .8, .09, 0), (44, .15, .03, 0)):
        ring = []
        for k in range(14):
            a = 2 * math.pi * k / 14
            x, y = chord * .5 * math.cos(a) + chord * .12, thick * .5 * math.sin(a) * (1 - .45 * math.cos(a))
            ring.append(Matrix.Rotation(2 * math.pi / 3 * i, 4, 'Y') @ Vector((x * math.cos(twist) - y * math.sin(twist), x * math.sin(twist) + y * math.cos(twist), r)))
        rows.append(ring)
    grid('blade', rows, closed=True, caps=True, smooth=60)

into('bale')
spin('straw', [(.02, -.60), (.20, -.63), (.45, -.60), (.70, -.61), (.76, -.54), (.755, 0), (.76, .54), (.70, .61), (.45, .60), (.20, .63), (.02, .60)], (0, 0, .7), 'x', 36, False)
into('fence')
rod('wood', (.02, 0, -.6), (-.02, .03, 1.28), .075, .062, sides=9)
for z, tilt in ((.52, .03), (1.02, -.02)):  # split rails
    rod('wood', (-.09, -2.12, z - tilt), (-.07, 2.12, z + tilt), .055, .045, sides=7)

# --- The viaduct over the lake, both carriageways. Its deck repeats every 2 m. ---
into('deck')
for middle in (0, OTHER):
    prism('concrete', [(middle - 9.3, -.12), (middle - 9.3, -.75), (middle - 4.5, -1.15), (middle - 3.6, -3.1), (middle + 3.6, -3.1), (middle + 4.5, -1.15),
                       (middle + 9.3, -.75), (middle + 9.3, -.12)], -1.06, 1.06, axis='y')
for x in (9.05, OTHER - 9.05):
    box('zinc', (.06, 2.1, .06), (x, 0, 1.05))
    box('zinc', (.05, 2.1, .04), (x, 0, .5))
    box('zinc', (.06, .06, 1.2), (x, 0, .45))
into('pier')
for middle in (0, OTHER):
    prism('concrete', [(middle - 3.9, -3.0), (middle - 3.9, -4.2), (middle - 2.5, -6), (middle - 2.9, -32), (middle + 2.9, -32), (middle + 2.5, -6), (middle + 3.9, -4.2), (middle + 3.9, -3.0)],
          -1.3, 1.3, axis='y', bevel=.25, smooth=40)

# --- A road bridge across everything. ---
into('bridge')
M = OTHER / 2
box('concrete', (104, 9.4, .4), (M, 0, 7.5))
for y in (-4.55, 4.55):
    box('concrete', (104, .35, .75), (M, y, 7.75), bevel=.04)
    for i in range(53):
        box('zinc', (.05, .05, .95), (M - 52 + 2 * i, y, 8.5))
    for z in (8.45, 8.95):
        box('zinc', (104, .06, .05), (M, y, z))
for y in (-3, -1, 1, 3):
    box('steel', (104, .45, .85), (M, y, 6.9))
for x in (11.6, M, OTHER - 11.6):
    for y in (-2.9, 0, 2.9):
        rod('concrete', (x, y, -2), (x, y, 6.3), .48, sides=24)
    box('concrete', (1.3, 8.6, .75), (x, 0, 6.15), bevel=.06)

# --- The tunnel: two tubes side by side. Each piece is 2 m long. ---
def arch(middle, out=0):
    line = [(middle - 9.15 - out, -.4), (middle - 9.15 - out, 3.3)]
    line += [(middle - (9.15 + out) * math.cos(math.pi * i / 16), 3.3 + (4.2 + out) * math.sin(math.pi * i / 16)) for i in range(1, 16)]
    return line + [(middle + 9.15 + out, 3.3), (middle + 9.15 + out, -.4)]
into('tube')
def inside(mat, line, look_at, y0=-1.06, y1=1.06):
    bm = bmesh.new()
    a, b = [[bm.verts.new((x, y, z)) for x, z in line] for y in (y0, y1)]
    for i in range(len(line) - 1):
        bm.faces.new((a[i], a[i + 1], b[i + 1], b[i]))
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    mesh = bpy.data.meshes.new('lining')
    bm.to_mesh(mesh)
    bm.free()
    # the faces must look at the road
    middle = Vector((look_at, 0, 1.5))
    for p in mesh.polygons:
        if (middle - p.center).dot(p.normal) < 0:
            p.flip()
    mesh.materials.append(bpy.data.materials[mat])
    for p in mesh.polygons:
        p.use_smooth = True
    thing = bpy.data.objects.new('lining', mesh)
    kit.group.objects.link(thing)
    mesh.set_sharp_from_angle(angle=math.radians(40))
for middle in (0, OTHER):
    line = arch(middle)
    inside('tiles', line[:2], middle)
    inside('tiles', line[-2:], middle)
    inside('concrete', line[1:-1], middle)
    for s in (-1, 1):
        box('kerb', (.75, 2.12, .32), (middle + s * 8.8, 0, 0))
        box('steel', (.06, 2.12, .16), (middle + s * 9.10, 0, 3.0))
into('ring')  # the seam between two pieces of the lining
for middle in (0, OTHER):
    a, b = arch(middle), arch(middle, -.02)
    grid('joint', [[(x, -.05, z) for x, z in b], [(x, .05, z) for x, z in b]])
into('tunnel lamps')
for middle in (0, OTHER):
    for x in (-3, 3):
        box('tunnel light', (.28, 1.5, .06), (middle + x, 0, 6.95))
        box('steel', (.4, 1.7, .14), (middle + x, 0, 7.06))
into('escape')  # a green way out, every 150 m
box('door', (.06, 1.6, 2.3), (9.1, 0, 1.3))
box('night window', (.08, .7, .3), (9.05, 0, 2.75))
into('cover')
hill = [(M + 33 * (i / 12 - .5) * 2, 8.4 + 5.2 * (1 - (i / 6 - 1) ** 2)) for i in range(13)]
prism('grass', hill, -1.06, 1.06, axis='y')
into('portal')
for middle in (0, OTHER):  # the wall around both openings, 1.8 m thick
    line = arch(middle)
    for (x1, z1), (x2, z2) in zip(line[1:-2], line[2:-1]):
        prism('concrete', [(x1, z1), (x2, z2), (x2, 11), (x1, 11)], -1.15, 1.15, axis='y')
    edge = arch(middle, .35)
    grid('tiles', [[(x, -1.22, z) for x, z in line], [(x, -1.22, z) for x, z in edge], [(x, -1.15, z) for x, z in edge]], thick=0)
for x1, x2 in ((9.15, 27), (OTHER + 9.15, -9.15), (OTHER - 27, OTHER - 9.15)):
    box('concrete', (x2 - x1, 2.3, 19), ((x1 + x2) / 2, 0, 1.5))
box('concrete', (76, 2.6, .8), (M, 0, 11.3), bevel=.06)
for i in range(25):
    box('joint', (.06, .05, 3), (M - 36 + 3 * i, -1.16, 9.4))

if '--photo' in sys.argv:
    out = sys.argv[sys.argv.index('--photo') + 1]
    views = {'a': (['timber house'], (14, -19, 7), (0, 0, 4), 50), 'b': (['house'], (14, -18, 6), (0, 0, 4), 50), 'c': (['church'], (30, -36, 9), (0, 0, 14), 35), 'd': (['barn'], (22, -32, 8), (0, -2, 4), 45),
             'e': (['flats'], (26, -38, 14), (0, 0, 13), 35), 'f': (['office'], (32, -40, 12), (0, 0, 9), 35)}
    for k in (sys.argv[-1] if sys.argv[-1] in views else 'abcdef'):
        photo(f'{out}/a_{k}.png', views[k][0], views[k][1], views[k][2], lens=views[k][3], size=(760, 560))
else:
    save('autobahn')
