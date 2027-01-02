"""Everything beside a German Autobahn. The road itself is flat and is drawn by game/world/highway.cpp."""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import kit
from kit import *
import random

OTHER = -20.5  # m, the middle of the lanes that come towards us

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
        ('yellow', (.75, .48, .02), .5, 0)):
    material(name, color, rough, metal)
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
def window(x, y, z, w, h, side=0, lit=False, frame='white', wide=.07):
    """A window in a wall. side: 0 = in front, 1 = right, 2 = back, 3 = left."""
    t = turn(math.pi / 2 * side)
    bm_at = lambda at: t @ Vector(at)
    glass = 'night window' if lit else 'window'
    def part(mat, size, at):
        bm = bmesh.new()
        bmesh.ops.create_cube(bm, size=1)
        bm.transform(t @ Matrix.Translation(at) @ Matrix.Diagonal((*size, 1)))
        put(bm, mat, 'window')
    part(glass, (w, .04, h), (x, y - .01, z))
    for s in (-1, 1):
        part(frame, (wide, .09, h + wide), (x + s * w / 2, y - .03, z))
        part(frame, (w + wide * 1.04, .094, wide), (x, y - .03, z + s * h / 2))
    if w > .7:
        part(frame, (wide * .7, .07, h), (x, y - .03, z))


def gable(mat, wide, deep, low, high, roof, over=.5, thick=.18):
    """The triangle walls and a roof with two sides; the ridge runs along y."""
    prism(mat, [(-wide / 2, low), (0, high), (wide / 2, low)], -deep / 2, deep / 2, axis='y')
    slope = math.atan2(high - low, wide / 2)
    for s in (-1, 1):
        reach = (wide / 2 + over) / math.cos(slope)
        at = (s * (wide / 2 + over) / 2, 0, high - (wide / 2 + over) / 2 * math.tan(slope) + thick * .6)
        box(roof, (reach, deep + 2 * over, thick), at, turn=Matrix.Rotation(s * slope, 4, 'Y'))
        for k in range(1, int(reach / .9)):
            x = s * k * .9 * math.cos(slope)
            box(roof, (.08, deep + 2 * over, .06), (x, 0, high - k * .9 * math.sin(slope) + thick * 1.3), turn=Matrix.Rotation(s * slope, 4, 'Y'))
    box(roof, (.3, deep + 2 * over, .14), (0, 0, high + thick * 1.3), bevel=.04)


random.seed(4)
into('timber house')  # Fachwerk
box('stone', (9.0, 12.0, 6), (0, 0, -2.6))
box('plaster', (8.8, 11.8, 5.6), (0, 0, 3.1))
gable('plaster', 8.8, 11.8, 5.8, 11.0, 'roof')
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
    bm.transform(t @ Matrix.Diagonal((way.length, .12, w, 1)))
    put(bm, 'timber', 'beam')
for side in range(4):
    half = (8.8 if side % 2 == 0 else 11.8) / 2
    for z in (.5, 3.1, 5.75):
        beam(-half, z, half, z, side)
    count = 5 if side % 2 == 0 else 7
    for i in range(count):
        x = -half + .1 + (2 * half - .2) * i / (count - 1)
        beam(x, .5, x, 5.75, side)
    for z in (.5, 3.1):
        beam(-half + .1, z, -half + (2 * half) / (count - 1), z + 2.6, side, .16)
        beam(half - .1, z, half - (2 * half) / (count - 1), z + 2.6, side, .16)
    for i in range(1, count - 2):
        x = -half + .1 + (2 * half - .2) * (i + .5) / (count - 1)
        for z in (1.95, 4.5):
            if side == 0 and z < 3 and i == 1:
                continue
            window(x, -(11.8 if side % 2 == 0 else 8.8) / 2, z, .95, 1.2, side, random.random() < .5)
    if side % 2 == 0:
        beam(-2.9, 7.5, 2.9, 7.5, side)
        beam(0, 7.5, 0, 10.6, side)
        beam(-2.9, 7.5, 0, 9.3, side, .16)
        beam(2.9, 7.5, 0, 9.3, side, .16)
        for x in (-1.5, 1.5):
            beam(x, 5.75, x, 7.5, side)
        window(0, -5.9, 6.6, .9, 1.1, side, random.random() < .5)
box('door', (1.1, .1, 2.2), (-.9, -5.96, 1.45), bevel=.02)
box('brick', (.8, .8, 2.6), (1.6, 2.5, 10.6))

into('house')  # a plain village house
box('plaster', (8.4, 10.4, 11), (0, 0, -.3))
gable('plaster', 8.4, 10.4, 5.2, 9.6, 'roof')
for side in range(4):
    half, deep = ((4.2, 5.2) if side % 2 == 0 else (5.2, 4.2))
    for x in (-half * .55, half * .55):
        for z in (1.5, 4.1):
            window(x, -deep, z, 1.1, 1.3, side, random.random() < .5)
    if side % 2 == 0:
        window(0, -deep, 6.7, 1.0, 1.1, side, True)
box('door', (1.1, .1, 2.1), (0, -5.24, 1.0), bevel=.02)
box('stone', (1.8, 1.4, .5), (0, -5.8, -.1))
for y in (-2, 2):  # dormers
    box('plaster', (1.6, 1.5, 1.5), (3.0, y, 7.0))
    box('roof', (2.3, 1.9, .14), (3.0, y, 7.85), turn=Matrix.Rotation(.2, 4, 'Y'))
    window(y, -3.82, 7.1, .9, .9, 1, random.random() < .5)
box('brick', (.7, .7, 2.2), (-1.4, 1.5, 9.5))

into('barn')
box('stone', (13, 24, 7), (0, 0, -2.6))
box('barn', (12.9, 23.9, 4.6), (0, 0, 3.0))
gable('barn', 12.9, 23.9, 5.3, 10.4, 'slate', .7)
for s in (-1, 1):
    for i in range(24):
        box('wood', (.05, .07, 4.4), (s * 6.47, -11.5 + i, 3.0))
    for i in range(14):
        box('wood', (.07, .05, 4.4), (-6 + 12 / 13 * i, s * 11.98, 3.0))
box('wood', (4.6, .15, 4.3), (0, -12.0, 2.8))
for x in (-2.3, 0, 2.3):
    box('white', (.14, .05, 4.3), (x, -12.1, 2.8))
for z in (.7, 2.8, 4.9):
    box('white', (4.7, .05, .14), (0, -12.1, z))

into('church')
box('plaster', (9, 18, 14), (0, 5, -.5))
gable('plaster', 9, 18, 6.5, 12.5, 'roof')
for o in list(kit.group.objects)[1:]:
    for v in o.data.vertices:
        v.co.y += 5
box('plaster', (5.4, 5.4, 26), (0, -6.4, 7.6))
for z in (6.5, 13.5, 20.3):
    box('stone', (5.8, 5.8, .35), (0, -6.4, z))
rows = []
for r, z in ((2.95, 20.5), (2.1, 22.2), (1.35, 26), (.02, 34)):
    rows.append([(r * math.cos(math.pi / 4 * k + math.pi / 8) * 1.06, -6.4 + r * math.sin(math.pi / 4 * k + math.pi / 8) * 1.06, z) for k in range(8)])
grid('slate', rows, closed=True, caps=True)
rod('yellow', (0, -6.4, 33.5), (0, -6.4, 36), .07)
box('yellow', (1.1, .1, .1), (0, -6.4, 35.2))
for side in range(4):
    bm = bmesh.new()
    bmesh.ops.create_cone(bm, cap_ends=True, segments=32, radius1=1.15, radius2=1.15, depth=.1)
    bm.transform(Matrix.Translation((0, -6.4, 17.3)) @ turn(math.pi / 2 * side) @ Matrix.Translation((0, -2.73, 0)) @ Matrix.Rotation(math.pi / 2, 4, 'X'))
    put(bm, 'white', 'clock')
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
spin('straw', [(.02, -.62), (.70, -.62), (.76, -.55), (.76, .55), (.70, .62), (.02, .62)], (0, 0, .7), 'x', 28, False)
for r in (.25, .45, .62):
    spin('wood', [(r, -.635), (r + .025, -.635), (r + .025, .635), (r, .635)], (0, 0, .7), 'x', 28)
into('fence')
box('wood', (.12, .12, 1.9), (0, 0, .3), bevel=.015, steps=1)
for z in (.55, .85, 1.1):
    rod('zinc', (-.07, -2.05, z), (-.07, 2.05, z), .012, sides=5)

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
    photo(out + '/a1.png', ['timber house'], (13, -17, 6), (0, 0, 4))
    photo(out + '/a2.png', ['church'], (26, -34, 9), (0, 0, 13), lens=35)
    photo(out + '/a3.png', ['gantry', 'bridge'], (-3, -26, 2), (0, 0, 5.5), lens=35)
    photo(out + '/a4.png', ['portal', 'tube', 'cover', 'tunnel lamps'], (-3, -34, 3), (-8, 0, 5), lens=28)
else:
    save('autobahn')
