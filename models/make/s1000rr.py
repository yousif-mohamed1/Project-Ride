"""A superbike with the sizes of a BMW S 1000 RR: wheelbase 1.457 m, 1.205 m high, 320 and 220 mm discs.
The outlines of the bodywork are measured in a side view of the real one (2025), with the wheelbase as the ruler."""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import kit
from kit import *

MADE_OF = {'paint': ('carbon', .045, .00015), 'button': ('leather', .04, .00008), 'cover': ('carbon', .05, .0003), 'cast': ('leather', .05, .00012), 'carbon': ('carbon', .05, .0002), 'satin': ('leather', .10, .00018), 'seat': ('leather', .22, .0007), 'grip': ('perforated', .10, .0007)}
for name, color, rough, metal, coat in (
        ('paint', (.55, .02, .02), .28, .35, 1), ('frame', (.05, .055, .06), .4, .2, .5), ('dark', (.012, .013, .015), .5, 0, 0),
        ('carbon', (.011, .012, .014), .3, 0, 1), ('metal', (.24, .25, .27), .5, .7, 0), ('steel', (.48, .50, .52), .18, 1, 0),
        ('pipe', (.39, .30, .21), .22, 1, 0), ('gold', (.43, .25, .045), .22, .9, 0), ('rubber', (.01, .01, .011), .75, 0, 0),
        ('tread', (1, 1, 1), .8, 0, 0), ('spokes', (.012, .013, .015), .4, .2, .4), ('glass', (.016, .025, .056), .08, 0, 0),
        ('tail', (.05, 0, 0), 1, 0, 0), ('silver', (.37, .40, .43), .5, .15, 0), ('clamp', (.27, .275, .29), .5, .55, 0), ('rim', (.40, .38, .48), .55, 0, 0), ('button', (.030, .032, .035), .5, 0, 0), ('red', (.68, .007, .01), .45, 0, 0),
        ('mirror', (.76, .79, .82), .03, 1, 0), ('satin', (.040, .042, .046), .55, 0, 0), ('cast', (.060, .062, .067), .42, .35, 0), ('cover', (.115, .12, .13), .38, 0, .6), ('blue', (.01, .08, .42), .35, .3, .6),
        ('white', (.72, .74, .76), .3, 0, 1), ('plate', (.38, .385, .38), .7, 0, 0), ('headlight', (.03, .035, .04), .06, .3, 1), ('amber', (.7, .22, .01), .3, 0, .6), ('sky', (.012, .20, .62), .3, .1, 1),
        ('seat', (.016, .017, .019), .62, 0, 0), ('grip', (.018, .019, .021), .7, 0, 0), ('fluid', (.50, .24, .02), .08, 0, 1), ('copper', (.60, .25, .12), .3, .9, 0),
        ('olive', (.17, .165, .14), .42, .6, .2)):
    material(name, color, rough, metal, coat, **dict(zip(('surface', 'size', 'bump'), MADE_OF.get(name, ()))))
material('lamp', (.82, .9, 1), .5, glow=8)

LATER = []  # stickers for a panel that is made further down
HALF, RIM, LEAN = .7275, .2159, math.tan(.36)  # half the wheelbase, a 17 inch wheel, and how the fork leans
STEER = Vector((0, .5, .98))
RADIUS, ROUND = (.30, .326), (.0605, .0955)
EYE = Vector((0, -.01, 1.325))


def p(forward, up, right=0):
    return (right, forward, up)


def rx(a):
    return Matrix.Rotation(a, 4, 'X')


# --- Wheels: a round crown, a rim, ten thin spokes in pairs, discs that hang on their own carrier ---
def wheel(name, back, disc, discs):
    r, crown, inner = RADIUS[back], ROUND[back], .076 if back else .0445
    middle = (0, -HALF if back else HALF, r)
    into(name, middle)
    at = lambda a, deep: (r - crown + (crown - deep) * math.cos(a), (crown - deep) * math.sin(a))
    EDGE, n, sides, picture_wide, blocks = 1.12, 20, 96, .24, 11
    # the tread carries the picture of the rubber
    bm = bmesh.new()
    layer = bm.loops.layers.uv.new()
    ring = []
    for k in range(sides + 1):
        t = 2 * math.pi * k / sides
        ring.append([(Vector((x, d * math.cos(t), d * math.sin(t))) + Vector(middle), x / picture_wide + .5, blocks * k / sides)
                     for d, x in (at(EDGE * (i / (n / 2) - 1), 0) for i in range(n + 1))])
    spots = [[bm.verts.new(q[0]) for q in row] for row in ring[:-1]]
    for k in range(sides):
        for i in range(n):
            j = (k + 1) % sides
            f = bm.faces.new((spots[k][i], spots[k][i + 1], spots[j][i + 1], spots[j][i]))
            for l, (a, b) in zip(f.loops, ((k, i), (k, i + 1), (k + 1, i + 1), (k + 1, i))):
                l[layer].uv = ring[a][b][1], ring[a][b][2]
    put(bm, 'tread', 'tread', smooth=60)
    for s in (-1, 1):
        line = [at(s * EDGE, 0), at(s * 1.3, .0015), at(s * 1.5, 0)]
        d, x = line[-1]
        low = RIM + .012
        for part, side, bump in ((.25, .05, 0), (.34, .09, .0012), (.38, .1, 0), (.42, .12, .0014), (.55, .25, 0)):
            line.append((d + (low - d) * part, s * (abs(x) + (inner - abs(x)) * side + bump)))
        line += [(low, s * (inner + .006)), (RIM + .002, s * inner), (RIM, s * inner * .8), (r - crown, s * .01)]
        spin('rubber', line, middle, sides=72, closed=False, smooth=50)
    w = inner + .004
    spin('spokes', [(RIM + .008, -w), (RIM + .009, -w + .004), (RIM - .002, -w + .012), (RIM - .002, w - .012), (RIM + .009, w - .004),
                    (RIM + .008, w), (RIM - .004, w + .0005), (RIM - .010, w * .86), (RIM - .026, w * .5), (RIM - .026, -w * .5), (RIM - .010, -w * .86), (RIM - .004, -w - .0005)],
         middle, sides=96, smooth=40)
    for s in (-1, 1):
        spin('frame', [(RIM + .0078, s * (w + .0006)), (RIM + .003, s * (w + .0012)), (RIM - .0022, s * (w + .0006))], middle, sides=96, closed=False)
    hub = .060 if back else .048
    spin('dark', [(.030, -hub), (.040, -hub + .004), (.044, -.022), (.052, -.012), (.052, .012), (.044, .022), (.040, hub - .004), (.030, hub), (.012, hub), (.012, -hub)],
         middle, sides=48)
    for i in range(5):  # a pair of spokes that share one foot
        for s in (-1, 1):
            rows = []
            for t in range(9):
                k = t / 8
                d, side = .046 + (RIM - .020 - .046) * k, s * (.010 + .036 * k ** .8)
                wide, deep = .0105 - .0035 * math.sin(math.pi * k) + .003 * max(0, k - .8) * 5, .021 - .006 * k
                row = []
                for c, z in ((-1, -.72), (-.72, -1), (.72, -1), (1, -.72), (1, .72), (.72, 1), (-.72, 1), (-1, .72)):
                    row.append(Matrix.Translation(middle) @ rx(2 * math.pi / 5 * i) @ Vector((z * deep, side + c * wide, d)))
                rows.append(row)
            grid('spokes', rows, closed=True, caps=True, smooth=35)
    for s in (-1, 1):
        if s < 0 and discs == 1:
            continue
        x = s * (.072 if discs == 2 else .085)
        bm = bmesh.new()  # the disc, with real holes
        count, wide = 60, .036
        for y in (-.0024, .0024):
            for k in range(count):
                a0, a1 = 2 * math.pi * k / count, 2 * math.pi * (k + 1) / count
                edges = [disc, disc - wide * .3, disc - wide * .62, disc - wide]
                for e in range(3):
                    if (e == 1 and k % 3 == 0) or (e == 0 and k % 6 == 2) or (e == 2 and k % 6 == 4):
                        o, q = edges[e], edges[e + 1]  # leave a hole in the middle of this piece
                        m = [(o, a0), (o, a1), (q, a1), (q, a0)]
                        c, ac = (o + q) / 2, (a0 + a1) / 2
                        ring = [(c + .0042 * math.sin(math.pi / 4 * h + math.pi * .25), ac + .0042 / c * math.cos(math.pi / 4 * h + math.pi * .25)) for h in range(8)]
                        V = lambda q: bm.verts.new((x + y, middle[1] + q[0] * math.cos(q[1]), middle[2] + q[0] * math.sin(q[1])))
                        outer = [V(q) for q in ((o, a1), (o, ac), (o, a0), (c, a0), (q, a0), (q, ac), (q, a1), (c, a1))]
                        inner_ring = [V(q) for q in ring]
                        for h in range(8):
                            bm.faces.new((outer[h], outer[(h + 1) % 8], inner_ring[(h + 1) % 8], inner_ring[h]))
                    else:
                        bm.faces.new([bm.verts.new((x + y, middle[1] + d * math.cos(a), middle[2] + d * math.sin(a))) for d, a in ((edges[e], a0), (edges[e], a1), (edges[e + 1], a1), (edges[e + 1], a0))])
        mesh = bpy.data.meshes.new('disc')
        bm.normal_update()
        for f in bm.faces:
            if f.normal.x * (f.calc_center_median().x - x) < 0:
                f.normal_flip()
        bm.to_mesh(mesh)
        bm.free()
        mesh.materials.append(bpy.data.materials['steel'])
        kit.group.objects.link(bpy.data.objects.new('disc', mesh))
        for d in (disc, disc - wide):
            spin('steel', [(d, x - .0024), (d, x + .0024)], middle, sides=60, closed=False)
        spin('satin', [(disc - .036, x - .003), (disc - .036, x + .003), (disc - .046, x + .003), (disc - .046, x - .003)], middle, sides=60)
        for i in range(10):  # the carrier and its round buttons
            a = 2 * math.pi * (i + .5) / 10
            c = Vector(middle) + Vector((x, (disc - .039) * math.cos(a), (disc - .039) * math.sin(a)))
            rod('metal', c - Vector((.005, 0, 0)), c + Vector((.005, 0, 0)), .0065, sides=12)
            if i % 2:
                b = Vector(middle) + Vector((x - s * .012, .040 * math.cos(a), .040 * math.sin(a)))
                rod('satin', b, c, .008, .0055, sides=8)
        spin('satin', [(.050, x - s * .016 - .004), (.050, x - s * .016 + .004), (.02, x - s * .016 + .004), (.02, x - s * .016 - .004)], middle, sides=36)
    for s in (-1, 1):  # coloured stripes on the rim, on two sides of it
        for k, mat in enumerate(('sky', 'blue', 'red')):
            for turn_ in (0, math.pi):
                rows = []
                for i in range(13):
                    a = .5 + turn_ + .36 * k + .33 * i / 12
                    rows.append([Vector(middle) + Vector((s * (inner + .0032 + d), g * math.cos(a), g * math.sin(a))) for g, d in ((RIM + .0055, 0), (RIM + .0005, .0004))])
                grid(mat, rows, thick=.0008, smooth=60)
    return middle


wheel('front wheel', 0, .16, 2)
hub = wheel('rear wheel', 1, .11, 1)
bm = bmesh.new()  # the sprocket on the left, with teeth and holes to save weight
x = -.1
teeth = [(.0905 if k % 4 in (1, 2) else .0835, 2 * math.pi * k / 184) for k in range(184)]
for y in (-.003, .003):
    ring = [bm.verts.new((x + y, hub[1] + r * math.cos(a), hub[2] + r * math.sin(a))) for r, a in teeth]
    inner = [bm.verts.new((x + y, hub[1] + .066 * math.cos(a), hub[2] + .066 * math.sin(a))) for _, a in teeth]
    for k in range(184):
        bm.faces.new((ring[k], ring[(k + 1) % 184], inner[(k + 1) % 184], inner[k]))
put(bm, 'metal', 'sprocket')
for i in range(5):
    a = 2 * math.pi * i / 5
    rod('satin', (x, hub[1] + .03 * math.cos(a), hub[2] + .03 * math.sin(a)), (x, hub[1] + .07 * math.cos(a), hub[2] + .07 * math.sin(a)), .009, .006, sides=8)

# --- Steering: the cockpit the rider looks down on ---
into('steering', STEER)
def q(forward, up, right=0):  # compared with the top clamp
    return Vector((right, forward, up)) + STEER
def down(up, right):
    return q(-up * LEAN - .005, up, right)
top = .0235
UP = top - .030  # the upper face of the clamp
# It is milled from one piece of aluminium: a wing between the fork legs that comes to a point, with two windows in it.
half = [(0, -.080), (.018, -.077), (.052, -.050), (.078, -.038), (.105, -.036), (.105, .030), (.072, .028), (.046, .016), (.036, .030), (.024, .042), (0, .047)]
ring = corners(half[:1] + half[1:-1] + half[-1:] + [(-x, f) for x, f in reversed(half[1:-1])], .006, 3)
clamp = prism('clamp', [(a, b + STEER.y) for a, b in ring], STEER.z + UP - .030, STEER.z + UP, axis='z', bevel=.0026, steps=3, smooth=35)
for s in (-1, 1):
    window = [(.034, .006), (.066, .014), (.076, -.004), (.050, -.034), (.038, -.022)]
    cut(clamp, prism('dark', [(s * a, b + STEER.y) for a, b in corners(window, .005, 3)], STEER.z + UP - .050, STEER.z + UP + .02, axis='z'))
def nut(x, f, size, z, hole='dark'):
    """An aluminium hexagon with a hole, on a thin ring."""
    c = Vector(q(f, z, x))
    spin('steel', [(size * 1.02, .0), (size * 1.02, .0060), (size * .95, .0085), (size * .60, .0095), (size * .54, .0075), (size * .54, .0)], c, 'z', 6, True, smooth=20, bevel=.0009, steps=2)
    spin(hole, [(size * .55, .001), (size * .55, .0055), (size * .47, .0065), (size * .30, .0055), (size * .28, .0025), (.0005, .0025)], c, 'z', 32, False)
spin('satin', [(.0285, 0), (.0285, .0016), (.0270, .0030), (.0005, .0030)], q(-.040, UP, 0), 'z', 48, False)
nut(0, -.040, .0215, UP + .002)
for s in (-1, 1):  # the top of a fork leg: a black boss, a gold ring, a silver dial with a scale, and the knob in it
    c = Vector(q(0, UP, s * .105))
    spin('satin', [(.0410, -.034), (.0410, .0005), (.0395, .0025), (.0345, .0025), (.0345, -.034)], c, 'z', 64, True)
    spin('clamp', [(.0398, .0024), (.0392, .0031), (.0362, .0031), (.0356, .0024)], c, 'z', 64, False)
    spin('gold', [(.0343, 0), (.0343, .0085), (.0330, .0100), (.0300, .0100)], c, 'z', 64, False)
    for z in (.0035, .0062):  # grooves
        spin('dark', [(.0346, z), (.0346, z + .0007)], c, 'z', 64, False)
    spin('steel', [(.0315, .0095), (.0315, .0135), (.0305, .0148), (.0215, .0148), (.0205, .0135)], c, 'z', 64, False)
    for k in range(36):
        a = 2 * math.pi * k / 36
        long = .0052 if k % 3 == 0 else .0028
        r = .0298 - long / 2
        box('dark', (long, .0007 if k % 3 else .0011, .0004), c + Vector((r * math.cos(a), r * math.sin(a), .0149)), turn=Matrix.Rotation(a, 4, 'Z'))
    spin('button', [(.0208, .0100), (.0208, .0142), (.0195, .0155), (.0110, .0155), (.0100, .0145), (.0005, .0145)], c, 'z', 48, False)
    for k in range(3):  # the two holes for the tool, and the mark
        a = .6 + 2 * math.pi * k / 3
        rod('white' if k == 0 else 'dark', c + Vector((.0152 * math.cos(a), .0152 * math.sin(a), .0153)), c + Vector((.0152 * math.cos(a), .0152 * math.sin(a), .0158)), .0016, sides=14)
    spin('steel', [(.0078, .0140), (.0078, .0245), (.0068, .0256), (.0005, .0256)], c, 'z', 32, False)
    box('dark', (.0125, .0016, .0008), c + Vector((0, 0, .0257)))
    for f in (-.0405, .0405):
        rod('steel', q(f * .55, UP - .002, s * .0665), q(f * .55, UP + .0035, s * .0665), .0048, sides=6) if f < 0 else None
# the ignition lock: a thick black ring with a scale, and the key in it
c = Vector(q(.022, UP, 0))
spin('satin', [(.0300, -.020), (.0300, .0110), (.0280, .0135), (.0235, .0135), (.0225, .0120)], c, 'z', 64, False)
for k in range(40):  # its ribbed edge
    a = 2 * math.pi * k / 40
    box('satin', (.0016, .0022, .0100), c + Vector((.0303 * math.cos(a), .0303 * math.sin(a), .0045)), turn=Matrix.Rotation(a, 4, 'Z'))
spin('button', [(.0228, .0105), (.0200, .0118), (.0135, .0118), (.0130, .0100)], c, 'z', 48, False)
spin('steel', [(.0128, .0100), (.0128, .0118), (.0118, .0124), (.0005, .0124)], c, 'z', 40, False)
for k in range(5):
    a = math.pi * (.15 + .175 * k)
    box('white', (.0038, .0007, .0004), c + Vector((.0168 * math.cos(a), .0168 * math.sin(a), .0120)), turn=Matrix.Rotation(a, 4, 'Z'))
box('steel', (.0026, .010, .012), q(.022, UP + .016, 0), bevel=.001, steps=1)
box('satin', (.016, .010, .010), q(.022, UP + .024, 0), bevel=.0035, smooth=40)
loft('satin', [(f + STEER.y, lo + STEER.z, hi + STEER.z, w, .7) for f, lo, hi, w in ((-.05, -.235, -.2, .09), (-.01, -.240, -.195, .135), (.035, -.240, -.195, .135), (.055, -.235, -.2, .1))])
for s in (-1, 1):
    spin('gold', [(.027, -.42), (.0282, -.414), (.0282, -.25), (.0265, -.245), (.0265, -.19), (.0275, -.185), (.0275, -.045), (.022, -.045), (.022, -.42)], (0, 0, 0), 'z', 32, True)
    tube = kit.group.objects[-1]
    tube.data.transform(Matrix.Translation(down(0, s * .105)) @ rx(-.0) @ Matrix(((1, 0, 0, 0), (0, 1, -LEAN, 0), (0, 0, 1, 0), (0, 0, 0, 1))))
    # the bar under the clamp, the grip, its end, and the lever
    a, b = Vector(q(0, -.095, s * .1)), Vector(q(-.085, -.115, s * .355))
    way = (b - a).normalized()
    rod('satin', a, b, .0112, sides=20)
    rod('dark', a + way * .105, a + way * .112, .021, sides=28)
    for k in range(15):  # ribs of the grip
        rod('rubber', a + way * (.115 + .0092 * k), a + way * (.1232 + .0092 * k), .0172, .0166, sides=24)
    rod('rubber', a + way * .11, b - way * .01, .0162, sides=24)
    rod('satin', b - way * .012, b + way * .014, .0165, .0145, sides=24, bevel=.002)
    pipe('satin', [q(.016, -.098, s * .195), q(.042, -.108, s * .235), q(.030, -.117, s * .29), q(-.022, -.121, s * .345)], [.0075, .0062, .0056, .0062], sides=10)
    pipe('satin', [b + way * .006, q(-.03, -.112, s * .368), q(.03, -.113, s * .362), q(.055, -.112, s * .335)], [.006, .0055, .0055, .004], sides=10)  # lever guard
    # The switches, as on the real one. X runs to the right along the bar, Y away from him, Z towards his eyes.
    X = way * s
    Z = Vector((0, -.50, .86))
    Z = (Z - X * Z.dot(X)).normalized()
    Y = Z.cross(X)
    side_ = Matrix((X, Y, Z)).transposed().to_4x4()
    side_.translation = a + way * .081 + Y * .002
    def key(mat, size, at, lift=.0, tip=0.0, **more):
        bm = bmesh.new()
        bmesh.ops.create_cube(bm, size=1)
        bm.transform(side_ @ Matrix.Translation((at[0] * s, at[1], .0215 + lift + size[2] / 2 - .003)) @ Matrix.Rotation(tip * s, 4, 'Z') @ Matrix.Diagonal((*size, 1)))
        return put(bm, mat, 'key', **{'bevel': .0014, 'steps': 2, 'smooth': 40, **more})
    def label(text, at, high, lift, mat='white'):
        mesh = words(text, high)
        bm = bmesh.new()
        bm.from_mesh(mesh)
        bm.transform(side_ @ Matrix.Translation((at[0] * s, at[1], .0215 + lift - .0026)))
        put(bm, mat, 'label')
    bm = bmesh.new()  # the block: two halves with a seam between them
    bmesh.ops.create_cube(bm, size=1)
    bm.transform(side_ @ Matrix.Translation((0, 0, .002)) @ Matrix.Diagonal((.060, .062, .034, 1)))
    put(bm, 'satin', 'switches', bevel=.007, steps=3, smooth=40)
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=1)
    bm.transform(side_ @ Matrix.Translation((0, -.002, -.016)) @ Matrix.Diagonal((.054, .050, .030, 1)))
    put(bm, 'dark', 'switches', bevel=.009, steps=3, smooth=40)
    if s < 0:  # left: hazard lights, menu, the rocker, the indicators and the horn (x counts away from the middle)
        key('red', (.0165, .0120, .0070), (-.014, .022))
        bm = bmesh.new()
        bm.faces.new([bm.verts.new(side_ @ Vector((.014 + x, .022 + y, .0256))) for x, y in ((-.0036, -.0026), (.0036, -.0026), (0, .0036))])
        put(bm, 'white', 'mark')
        key('button', (.0165, .0100, .0065), (.013, .0215)); label('INFO', (.013, .0215), .0036, .0067)
        key('button', (.0200, .0110, .0070), (.0125, .0080)); label('MENU', (.0125, .0080), .0040, .0072)
        key('button', (.0200, .0180, .0080), (.0125, -.0085)); label('+', (.0125, -.0040), .0050, .0082); label('-', (.0125, -.0130), .0050, .0082)
        key('button', (.0190, .0260, .0060), (-.0130, .0010)); label('ABS', (-.0130, .0060), .0036, .0062); label('DTC', (-.0130, -.0040), .0036, .0062)
        key('button', (.0210, .0090, .0120), (-.0120, -.0195)); label('< >', (-.0120, -.0195), .0044, .0122)
        key('red', (.0190, .0100, .0090), (.0120, -.0245), tip=.12)
    else:  # right: the mode, the emergency call, the engine switch and the heated grips
        key('button', (.0180, .0120, .0065), (.006, .0200)); label('MODE', (.006, .0200), .0036, .0067)
        label('SOS', (.006, .0085), .0052, .0032, 'red')
        key('satin', (.0240, .0210, .0050), (.006, -.0075))
        key('red', (.0165, .0145, .0100), (.006, -.0075)); label('O', (.006, -.0075), .0060, .0102)
        key('button', (.0180, .0090, .0065), (.006, -.0245)); label('START', (.006, -.0245), .0030, .0067)
    for x, y in ((-.025, .026), (.025, .026), (-.025, -.026)):
        rod('steel', side_ @ Vector((x * s, y, .0170)), side_ @ Vector((x * s, y, .0200)), .0026, sides=6)
    # the clamps that hold the bar and the lever, each with two bolts
    for k, size in ((.022, .0165), (.044, .0155)):
        c = a + way * k
        rod('clamp' if k < .03 else 'satin', c - way * .008, c + way * .008, size, sides=28, bevel=.0015)
        for y in (-1, 1):
            rod('steel', c + Y * (.0135 * y) + Z * .008, c + Y * (.0135 * y) + Z * .0175, .0042, sides=6)
    pipe('rubber', [q(.0, -.09, s * .165), q(.055, -.045, s * .10), q(.085, -.07, s * .02)], .0042, sides=8)
    pipe('rubber', [q(.018, -.10, s * .17), q(.06, -.075, s * .11), q(.07, -.16, s * .05), q(.06, -.27, s * .045)], .0036, sides=8)
pot = q(.052, -.002, .131)  # the brake fluid, in a clear amber pot with a big ribbed lid
spin('fluid', [(.0005, -.030), (.0225, -.030), (.0255, -.025), (.0255, .006), (.0005, .006)], pot, 'z', 48, False)
for z in (-.019, -.004):
    spin('steel', [(.0258, z), (.0258, z + .0009), (.0253, z + .0009), (.0253, z)], pot, 'z', 48)
spin('button', [(.0262, .004), (.0285, .006), (.0285, .0215), (.0265, .0240), (.0225, .0240), (.0215, .0228), (.0005, .0228)], pot, 'z', 48, False)
for k in range(32):
    a = 2 * math.pi * k / 32
    rod('satin', Vector(pot) + Vector((.0285 * math.cos(a), .0285 * math.sin(a), .007)), Vector(pot) + Vector((.0285 * math.cos(a), .0285 * math.sin(a), .0205)), .0016, sides=6)
for text, y, high in (('DOT 4', .004, .0060), ('BRAKE FLUID ONLY', -.006, .0030)):
    bm = bmesh.new()
    bm.from_mesh(words(text, high))
    bm.transform(Matrix.Translation(Vector(pot) + Vector((0, y, .0233))))
    put(bm, 'silver', 'label')
box('metal', (.011, .0035, .030), Vector(pot) + Vector((-.008, -.0285, -.014)), bevel=.001, steps=1)
pipe('rubber', [Vector(pot) + Vector((.004, 0, -.030)), q(.040, -.060, .140), q(.018, -.090, .158)], .0055, sides=10)
rod('satin', q(.0, -.088, .150), q(.040, -.040, .135), .006, sides=8)

# --- The fork that slides, the calipers and the mudguard ---
into('fork', STEER)
AXLE = .30 - .98
for s in (-1, 1):
    rod('steel', down(-.30, s * .105), down(AXLE + .03, s * .105), .0215, sides=28)
    foot = down(AXLE + .01, s * .105)
    box('satin', (.046, .075, .085), foot + Vector((0, -.005, .012)), bevel=.012, steps=3, smooth=45)
    rod('satin', foot + Vector((-s * .025, .012, -.01)), foot + Vector((s * .028, .012, -.01)), .019, sides=24)
    rod('steel', foot + Vector((s * .026, .012, -.01)), foot + Vector((s * .031, .012, -.01)), .011, sides=6)
    c = q(HALF - .5 - .16 * .80, AXLE + .093, s * .076)
    turned = Matrix.Translation(c) @ rx(.62)
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=1)
    bm.transform(turned @ Matrix.Diagonal((.054, .060, .112, 1)))
    put(bm, 'satin', 'caliper', smooth=40, bevel=.010, steps=3)
    for z in (-.030, 0, .030):
        rod('blue' if z == 0 else 'steel', turned @ Vector((s * .024, 0, z)), turned @ Vector((s * .0305, 0, z)), .0125, sides=24)
    for z in (-.05, .05):
        rod('steel', turned @ Vector((s * .012, -.028, z)), turned @ Vector((s * .012, -.036, z)), .007, sides=6)
    pipe('rubber', [turned @ Vector((s * .01, -.03, .05)), q(.02, -.45, s * .09), q(.05, -.30, s * .05)], .0042, sides=8)
axle = Vector((0, HALF, .30))
def guard(mat, middle, radius, half, a0, a1, flat=.030):
    rows = []
    for i in range(19):
        t = i / 18
        a = a0 + (a1 - a0) * t
        w = half * (.55 + .45 * math.sin(math.pi * min(1, max(0, t * .85 + .12))))
        rows.append([middle + Vector((w * x, math.cos(a) * (radius - d), math.sin(a) * (radius - d))) for x, d in
                     ((-1, .050), (-.97, .022), (-.80, .007), (-.4, .001), (0, 0), (.4, .001), (.80, .007), (.97, .022), (1, .050))])
    return grid(mat, rows, smooth=50, thick=.003)
guard('carbon', axle, .326, .077, .50, 2.35)
for s in (-1, 1):  # blades beside the fork legs
    grid('carbon', [[q(.31, -.39, s * .078), q(.24, -.38, s * .088), q(.175, -.385, s * .09)], [q(.315, -.50, s * .09), q(.245, -.50, s * .128), q(.18, -.50, s * .13)],
                    [q(.30, -.625, s * .096), q(.25, -.64, s * .134), q(.20, -.63, s * .136)]], smooth=60, thick=.004, subdivide=2)

# --- Swingarm, chain, hugger ---
PIVOT = Vector((0, -.13, .43))
into('swingarm', PIVOT)
for s in (-1, 1):
    top_line = [(-.03, .06), (-.14, .055), (-.28, .042), (-.44, .046), (-.56, .052), (-.645, .040)]
    low_line = [(-.03, -.055), (-.14, -.085), (-.28, -.100), (-.44, -.072), (-.56, -.050), (-.645, -.044)]
    rows = []
    for (f, hi), (_, lo) in zip(curve([Vector((a, b, 0)) for a, b in top_line], 4) and [(v.x, v.y) for v in curve([Vector((a, b, 0)) for a, b in top_line], 4)],
                                [(v.x, v.y) for v in curve([Vector((a, b, 0)) for a, b in low_line], 4)]):
        w = .017 + .006 * (f > -.2)
        rows.append([PIVOT + Vector((s * (.128 + .006 * math.sin(min(1, -f / .5) * math.pi)) + dx * w, f, z)) for dx, z in
                     ((-1, lo + .012), (-.6, lo), (.6, lo), (1, lo + .012), (1, (lo + hi) / 2 + .015), (.72, (lo + hi) / 2 + .01), (.72, (lo + hi) / 2 - .01), (1, (lo + hi) / 2 - .015), (1, hi - .012), (.6, hi), (-.6, hi), (-1, hi - .012))])
    for r in rows:
        r[4], r[7] = r[7], r[4]
        r[5], r[6] = r[6], r[5]
    grid('olive', rows, closed=True, caps=True, smooth=35)
    rod('satin', PIVOT + Vector((s * .10, -.5975, -.104)), PIVOT + Vector((s * .158, -.5975, -.104)), .020, sides=6)
    rod('satin', PIVOT + Vector((s * .116, 0, 0)), PIVOT + Vector((s * .158, 0, 0)), .026, sides=28, bevel=.004)
    box('satin', (.040, .085, .050), PIVOT + Vector((s * .134, -.600, -.100)), bevel=.008, smooth=40)
    rod('red', PIVOT + Vector((s * .136, -.60, -.15)), PIVOT + Vector((s * .172, -.60, -.15)), .010, sides=20)  # for the stand
loft('satin', [(PIVOT.y + f, PIVOT.z + lo, PIVOT.z + hi, w, .6) for f, lo, hi, w in ((-.19, -.045, .045, .11), (-.12, -.06, .058, .124), (-.02, -.05, .055, .124))])
rear = Vector((0, -HALF, .326))
guard('carbon', rear, .350, .098, .55, 2.05)
def link(a, b, n):  # a chain of plates
    a, b = Vector(a), Vector(b)
    step, turned = (b - a) / n, math.atan2((b - a).z, (b - a).y)
    for i in range(n):
        c = a + step * (i + .5)
        for x in (-.0055, .0055):
            box('steel' if i % 2 else 'gold', (.0018, step.length * .96, .0125), c + Vector((x + (.001 if i % 2 else -.001) * (1 if x > 0 else -1), 0, 0)), turn=rx(turned))
        rod('steel', c + Vector((-.006, step.y * .5, step.z * .5)), c + Vector((.006, step.y * .5, step.z * .5)), .0045, sides=6)
link((-.1, -.045, .475), (-.1, -HALF, .326 + .088), 40)
link((-.1, -.045, .40), (-.1, -HALF, .326 - .088), 40)
grid('satin', [[(-.118, -.13, .505), (-.118, -.35, .495), (-.118, -.60, .44)], [(-.092, -.13, .508), (-.092, -.35, .498), (-.092, -.60, .443)]], thick=.003)
pipe('rubber', [(.10, -.20, .47), (.125, -.42, .50), (.10, -.62, .42)], .0042, sides=8)
box('satin', (.045, .075, .05), (.085, -HALF + .085, .326 + .065), bevel=.01, smooth=40)  # the back caliper

# --- Body: first the engine and the frame ---
into('body')
def block(mat, half, outline, bevel=.02, steps=3):
    return prism(mat, outline, -half, half, axis='x', bevel=bevel, steps=steps, smooth=40)
block('satin', .150, [(-.14, .28), (.05, .20), (.26, .23), (.31, .36), (.20, .47), (-.02, .54), (-.15, .48)], .03, 4)
block('dark', .125, [(-.05, .19), (.12, .165), (.22, .19), (.24, .25), (-.04, .25)], .015)
tilt = [(.09, .47), (.26, .42), (.345, .62), (.18, .68)]  # the cylinders lean forwards 32 degrees
block('metal', .168, tilt, .012)
for i in range(7):
    t = .1 + .12 * i
    a, b = Vector(tilt[0]).lerp(Vector(tilt[3]), t), Vector(tilt[1]).lerp(Vector(tilt[2]), t)
    block('satin', .171, [(a.x, a.y), (b.x, b.y), (b.x + .003, b.y + .008), (a.x + .003, a.y + .008)], .001, 1)
block('satin', .172, [(.175, .665), (.355, .60), (.375, .655), (.20, .72)], .014)
for s in (-1, 1):
    def cover(f, u, r, deep, mat='satin'):
        spin(mat, [(r, 0), (r, s * deep * .55), (r * .95, s * deep * .8), (r * .82, s * deep), (r * .45, s * deep * 1.04), (r * .42, s * deep * .9), (.0005, s * deep * .9)], (s * .15, f, u), 'x', 48, False, smooth=30)
        count = max(5, int(r * 90))
        for i in range(count):
            a = 2 * math.pi * (i + .3) / count
            c = Vector((s * .15, f + (r + .006) * math.cos(a), u + (r + .006) * math.sin(a)))
            rod('satin', c, c + Vector((s * deep * .5, 0, 0)), .0085, sides=12)
            rod('steel', c + Vector((s * deep * .5, 0, 0)), c + Vector((s * (deep * .5 + .004), 0, 0)), .0048, sides=6)
    cover(.13, .355, .082, .022)
    cover(-.03, .40, .095 if s > 0 else .060, .052)
pipe('steel', [(-.155, -.05, .33), (-.165, -.17, .345), (-.172, -.235, .375)], .006)  # gear lever
rod('rubber', (-.165, -.235, .375), (-.205, -.235, .375), .009, sides=14)
pipe('steel', [(.165, -.27, .40), (.172, -.22, .345), (.175, -.175, .345)], .006)
rod('satin', (.165, -.175, .345), (.20, -.175, .345), .009, sides=14)
for s in (-1, 1):  # the aluminium frame goes around the engine
    path = [(.46, .84, .045, .05), (.33, .735, .130, .062), (.15, .655, .165, .056), (-.03, .605, .160, .054), (-.135, .52, .148, .060), (-.165, .36, .136, .045)]
    line = curve([Vector((a, b, 0)) for a, b, _, _ in path], 6)
    size = curve([Vector((c, d, 0)) for _, _, c, d in path], 6)
    rows = []
    for i, (v, w) in enumerate(zip(line, size)):
        way = (line[min(i + 1, len(line) - 1)] - line[max(i - 1, 0)]).normalized()
        n = Vector((-way.y, way.x, 0))
        rows.append([(s * (w.x + x * .016), v.x + n.x * w.y * .5 * y, v.y + n.y * w.y * .5 * y) for x, y in
                     ((-1, -.8), (-.7, -1), (.7, -1), (1, -.8), (1, -.3), (.8, -.2), (.8, .2), (1, .3), (1, .8), (.7, 1), (-.7, 1), (-1, .8))])
    grid('frame', rows, closed=True, caps=True, smooth=35)
    for f, u in ((.33, .735), (-.03, .605), (-.15, .43), (.22, .69)):
        rod('steel', (s * .13, f, u), (s * .187, f, u), .010, sides=6)
# radiators: fins you can see between the wheel and the fairing
block('dark', .145, [(.345, .30), (.392, .30), (.452, .60), (.405, .60)], .006, 2)
for i in range(44):
    t = i / 43
    box('metal', (.272, .002, .0035), (0, .395 + .06 * t, .312 + .276 * t))
for x in (-.07, .07):
    spin('satin', [(.062, -.004), (.062, .004), (.054, .004), (.054, -.004)], (x, .40, .44), 'y', 36)
for s in (-1, 1):
    pipe('rubber', [(s * .12, .40, .585), (s * .155, .33, .63), (s * .13, .25, .66)], .016)
# exhaust: four pipes, the box under the engine, and the short silencer on the right
for i in range(4):
    x = -.114 + .076 * i
    pipe('pipe', [(x, .32, .49), (x, .385, .43), (x, .400, .32), (x * .95, .365, .215), (x * .72, .26, .165), (x * .35, .12, .150)], .0195, sides=16, steps=6)
    spin('steel', [(.027, 0), (.027, .006), (.019, .006), (.019, 0)], (x, .315, .49), 'y', 24)
pipe('pipe', [(0, .14, .150), (.015, .0, .150), (.04, -.09, .160)], [.040, .036, .036], sides=24)
prism('satin', [(-.07, .215), (-.30, .235), (-.345, .205), (-.335, .150), (-.28, .112), (-.07, .112)], .0, .168, axis='x', bevel=.026, steps=4, smooth=50)
prism('steel', [(-.10, .200), (-.29, .218), (-.318, .196), (-.31, .158), (-.27, .130), (-.10, .130)], .165, .1745, axis='x', bevel=.004, smooth=50)
pipe('steel', [(.115, -.315, .178), (.125, -.345, .186), (.133, -.372, .196)], [.033, .033, .035], sides=28)
spin('dark', [(.030, .0), (.030, .008), (.0005, .008)], (.1335, -.377, .1965), 'y', 28, False)
for s in (-1, 1):  # foot pegs on their plates
    prism('satin', [(-.16, .43), (-.25, .515), (-.315, .50), (-.345, .455), (-.30, .355), (-.20, .33)], *sorted((s * .146, s * .156)), axis='x', bevel=.004, smooth=40)
    prism('carbon', [(-.25, .505), (-.325, .535), (-.36, .47), (-.30, .385), (-.26, .42)], *sorted((s * .158, s * .162)), axis='x', bevel=.002, smooth=40)
    rod('metal', (s * .155, -.295, .42), (s * .245, -.300, .42), .0115, .0100, sides=16)
    for k in range(7):
        rod('satin', (s * (.175 + .010 * k), -.2975, .42), (s * (.179 + .010 * k), -.2975, .42), .0125, sides=16)
rod('steel', (.02, -.25, .645), (.02, -.285, .44), .020, sides=20)  # the shock absorber and its spring
rows = [(.02 + .034 * math.cos(a), -.255 - .028 * a / 40, .615 - .145 * a / 40 + 0) for a in [k * .5 for k in range(81)]]
pipe('gold', [(x, y + .034 * math.sin(k * .5), z) for k, (x, y, z) in enumerate(rows)], .0055, sides=8, steps=1)
loft('dark', [(-.52, .62, .78, .07), (-.42, .63, .78, .10), (-.30, .69, .78, .11), (-.2, .70, .79, .12), (.0, .68, .80, .14), (.25, .70, .82, .13)])
for s in (-1, 1):  # the welded frame under the seat
    a1, a2, b1, b2 = (s * .135, -.13, .628), (s * .108, -.500, .765), (s * .138, -.165, .512), (s * .104, -.475, .712)
    pipe('olive', [a1, (s * .134, -.31, .690), a2], .0125, sides=14)
    pipe('olive', [b1, (s * .134, -.31, .622), b2], .0125, sides=14)
    for u, v in (((s * .134, -.315, .692), (s * .1345, -.290, .612)), ((s * .134, -.318, .692), (s * .115, -.425, .686)), ((s * .120, -.455, .748), (s * .115, -.430, .690))):
        rod('olive', u, v, .0095, sides=12)
    for c in (a1, b1):
        rod('steel', (c[0] - s * .012, c[1], c[2]), (c[0] + s * .018, c[1], c[2]), .0115, sides=6)
        spin('olive', [(.020, -.010), (.020, .010), (.011, .010), (.011, -.010)], c, 'x', 24)

# --- The skin ---
# Nets of points, half the bike, from the middle or the top outwards. Folds are real edges in the panels.
tank = cage('paint', [
    [p(-.165, .795, 0), p(-.125, .862, 0), p(-.070, .934, 0), p(.020, .978, 0), p(.110, .981, 0), p(.205, .944, 0), p(.360, .850, 0)],
    [p(-.160, .794, .050), p(-.118, .860, .066), p(-.060, .929, .080), p(.020, .972, .090), p(.110, .975, .093), p(.208, .940, .088), p(.355, .848, .070)],
    [p(-.150, .788, .086), p(-.100, .848, .110), p(-.040, .906, .137), p(.030, .938, .156), p(.120, .940, .163), p(.215, .910, .154), p(.345, .838, .120)],
    [p(-.142, .772, .096), p(-.088, .812, .114), p(-.025, .850, .134), p(.040, .872, .153), p(.130, .875, .168), p(.220, .862, .167), p(.340, .815, .142)],
    [p(-.135, .750, .094), p(-.080, .760, .110), p(-.015, .776, .130), p(.050, .793, .149), p(.140, .810, .167), p(.225, .813, .168), p(.335, .790, .148)],
], folds={2: .75}, ribs={5: .7}, mats={'grip': [(2, 0), (2, 1), (2, 2), (3, 0), (3, 1), (3, 2)], 'satin': [(1, 5), (2, 4), (2, 5), (3, 4), (3, 5)]})
for s in (-1, 1):  # three colours along the front edge of the tank
    for k, mat in enumerate(('sky', 'blue', 'red')):
        d = .0135 * k
        sticker(mat, [(s * (.052 + d), .318), (s * (.0645 + d), .318), (s * (.1290 + d * .5), .135), (s * (.1165 + d * .5), .135)], [tank], way=(0, 0, -1), left=False)
for k, mat in enumerate(('sky', 'blue', 'red', 'white')):  # and across the middle
    x = -.050 + .0245 * k
    sticker(mat, [(x, .165), (x + .0235, .165), (x + .0325, .222), (x + .0090, .222)], [tank], way=(0, 0, -1), left=False)
cover_ = cage('cover', [[p(.345, .853, 0), p(.430, .868, 0), p(.530, .872, 0), p(.620, .915, 0)], [p(.345, .851, .070), p(.430, .862, .085), p(.530, .866, .095), p(.620, .910, .095)],
              [p(.340, .825, .130), p(.430, .838, .150), p(.530, .838, .170), p(.620, .880, .165)], [p(.340, .800, .150), p(.430, .800, .190), p(.530, .800, .205), p(.610, .840, .200)]], folds={1: .6, 2: .5})  # between the tank and the clamp
def raised(mat, outline, on, high=.007, **more):
    t = sticker(mat, outline, on, way=(0, 0, -1), out=high, left=False, **more)
    m = t.modifiers.new('thick', 'SOLIDIFY')
    m.thickness, m.offset = high + .002, -1
    m = t.modifiers.new('bevel', 'BEVEL')
    m.width, m.segments, m.limit_method, m.angle_limit, m.harden_normals = .003, 3, 'ANGLE', math.radians(50), True
raised('paint', [(-.046, .235), (.046, .235), (.066, .36), (.060, .47), (.034, .585), (-.034, .585), (-.060, .47), (-.066, .36)], [tank, cover_])
for s in (-1, 1):  # a rib on each side of it
    raised('carbon', [(s * .083, .30), (s * .094, .30), (s * .100, .42), (s * .084, .52), (s * .076, .52), (s * .088, .42)], [tank, cover_], high=.005)
for s in (-1, 1):
    for f, u, x in ((.375, .8535, .118), (.50, .8600, .118)):
        rod('steel', p(f, u - .004, s * x), p(f, u + .004, s * x), .0062, sides=16)
        rod('dark', p(f, u + .004, s * x), p(f, u + .0045, s * x), .0030, sides=6)
spin('satin', [(.052, -.006), (.052, .003), (.046, .006), (.040, .006), (.038, .002), (.0005, .002)], p(.085, .9815, 0), 'z', 48, False)  # filler cap
for i in range(8):
    a = math.pi / 4 * i
    rod('steel', p(.085 + .045 * math.cos(a), .984, .045 * math.sin(a)), p(.085 + .045 * math.cos(a), .9895, .045 * math.sin(a)), .0034, sides=6)
box('steel', (.022, .010, .002), p(.085, .985, 0), bevel=.0008, steps=1)
under = cage('satin', [
    [p(.420, .835, .126), p(.335, .792, .150), p(.225, .815, .171), p(.140, .812, .171), p(.050, .795, .153), p(-.015, .778, .134), p(-.080, .762, .114), p(-.140, .750, .096)],
    [p(.550, .765, .200), p(.385, .742, .203), p(.250, .750, .200), p(.140, .760, .193), p(.050, .755, .177), p(-.020, .745, .158), p(-.090, .733, .137), p(-.150, .718, .116)],
    [p(.560, .735, .212), p(.385, .690, .211), p(.250, .665, .204), p(.140, .655, .195), p(.050, .648, .184), p(-.030, .632, .168), p(-.100, .632, .148), p(-.160, .655, .126)],
], folds={1: .8})
shoulder = cage('paint', [
    [p(.225, .703, .213), p(.110, .733, .204), p(.000, .739, .184), p(-.100, .723, .156), p(-.165, .690, .134)],
    [p(.205, .690, .219), p(.100, .694, .211), p(.000, .690, .193), p(-.100, .676, .167), p(-.190, .655, .139)],
    [p(.180, .676, .212), p(.090, .652, .202), p(.000, .636, .184), p(-.090, .622, .158), p(-.195, .640, .132)],
], folds={1: .9}, thick=.006)
for i in range(3):  # slots where the warm air leaves
    sticker('dark', [(-.005 - .030 * i, .664), (.014 - .030 * i, .664), (.006 - .030 * i, .640), (-.013 - .030 * i, .640)], [shoulder], out=.0012)
# the seat, with a seam, and the step in front of the passenger's hump
seat = Surface([
    [p(-.165, .815, 0), p(-.24, .806, 0), p(-.34, .808, 0), p(-.44, .822, 0), p(-.52, .862, 0)],
    [p(-.160, .812, .05), p(-.24, .802, .085), p(-.34, .804, .095), p(-.44, .820, .090), p(-.52, .860, .075)],
    [p(-.155, .800, .082), p(-.24, .786, .124), p(-.34, .786, .135), p(-.44, .803, .126), p(-.52, .845, .102)],
    [p(-.155, .770, .090), p(-.24, .752, .130), p(-.34, .750, .140), p(-.44, .768, .130), p(-.52, .805, .106)],
])
seat.panel('seat', steps=(28, 18), thick=.02)
seat.panel('red', ((.06, .655), (.97, .655), (.97, .672), (.06, .672)), out=.0008, thick=0, steps=(30, 1))
# the tail: a sharp wedge that rises to the back, black below
tail = cage('paint', [
    [p(-.505, .872, 0), p(-.585, .950, 0), p(-.700, .972, 0), p(-.800, .988, 0), p(-.878, .983, 0)],
    [p(-.505, .868, .058), p(-.580, .944, .066), p(-.700, .966, .060), p(-.800, .982, .046), p(-.878, .980, .028)],
    [p(-.500, .850, .104), p(-.575, .914, .119), p(-.700, .936, .105), p(-.800, .959, .077), p(-.880, .971, .043)],
    [p(-.500, .812, .110), p(-.600, .868, .111), p(-.700, .898, .095), p(-.800, .931, .067), p(-.877, .957, .035)],
    [p(-.495, .748, .104), p(-.585, .800, .096), p(-.700, .866, .078), p(-.800, .914, .054), p(-.872, .949, .027)],
], folds={1: .55, 2: .95, 3: .8}, mats={'satin': [(3, 0), (3, 1), (3, 2), (3, 3), (0, 0), (1, 0)], 'seat': [(0, 1), (0, 2)]})
for outline, mat in (([(.475, .988), (.600, .922), (.632, .870), (.612, .905), (.480, .972)], 'red'), ([(.480, .970), (.610, .903), (.630, .868), (.600, .895), (.486, .955)], 'sky')):
    LATER.append((mat, outline))
sticker('blue', [(-.655, .884), (-.695, .897), (-.690, .925), (-.645, .914)], [tail])
sticker('red', [(-.698, .898), (-.738, .911), (-.733, .936), (-.693, .926)], [tail])
sticker('sky', [(-.625, .875), (-.652, .883), (-.642, .913), (-.612, .905)], [tail])
prism('satin', [(-.395, .750), (-.505, .775), (-.640, .865), (-.620, .810), (-.545, .700), (-.515, .618), (-.430, .622), (-.395, .670)], -.072, .072, axis='x', bevel=.014, steps=3, smooth=45)
grid('dark', [[p(-.50, .765, -.10), p(-.50, .775, 0), p(-.50, .765, .10)], [p(-.66, .845, -.082), p(-.66, .862, 0), p(-.66, .845, .082)], [p(-.868, .950, -.026), p(-.868, .955, 0), p(-.868, .950, .026)]], thick=.003, smooth=60)
box('tail', (.074, .008, .012), p(-.882, .966, 0), bevel=.003, steps=2)
loft('satin', [(-.985, .665, .700, .045, .6), (-.93, .76, .80, .030, .6), (-.84, .90, .935, .028, .6), (-.78, .925, .945, .03, .6)])  # the plate holder
box('plate', (.18, .004, .18), p(-.985, .70, 0), turn=rx(-.42), bevel=.002, steps=1)
for text, up, high in (('M', .043, .058), ('RD 26', -.036, .058)):  # a German plate
    letters = bpy.data.curves.new('words', 'FONT')
    letters.body, letters.size, letters.align_x, letters.align_y, letters.extrude = text, high * 1.32, 'CENTER', 'CENTER', .0006
    thing = bpy.data.objects.new('words', letters)
    bpy.context.scene.collection.objects.link(thing)
    bpy.context.view_layer.update()
    mesh = bpy.data.meshes.new_from_object(thing.evaluated_get(bpy.context.evaluated_depsgraph_get()))
    bpy.data.objects.remove(thing)
    bm = bmesh.new()
    bm.from_mesh(mesh)
    bm.transform(Matrix.Translation(p(-.985, .70, 0)) @ rx(-.42) @ Matrix.Translation((.012 if up > 0 else 0, -.0030, up)) @ Matrix.Rotation(math.pi / 2, 4, 'X') @ Matrix.Diagonal((.76, 1, 1, 1)))
    put(bm, 'dark', 'letters')
box('blue', (.020, .0048, .060), Vector(p(-.985, .70, 0)) + rx(-.42) @ Vector((-.072, 0, .048)), turn=rx(-.42))
box('satin', (.196, .004, .216), p(-.981, .702, 0), turn=rx(-.42), bevel=.002, steps=1)
box('tail', (.05, .010, .020), p(-.945, .815, 0), turn=rx(-.42))
for s in (-1, 1):
    pipe('satin', [p(-.91, .815, s * .025), p(-.915, .818, s * .07), p(-.92, .82, s * .10)], .005, sides=8)
    loft('amber', [(-.935, .811, .829, .004), (-.925, .808, .832, .010), (-.905, .812, .828, .006)])
    kit.group.objects[-1].data.transform(Matrix.Translation((s * .115, 0, 0)) @ Matrix.Diagonal((2.2, 1, 1, 1)))

# The side: a sharp belt line from the chin to the engine, and a leg that reaches down behind the front wheel.
side = cage('paint', [
    [p(.845, .646, .082), p(.772, .676, .166), p(.668, .742, .222), p(.575, .752, .229), p(.385, .695, .223), p(.190, .653, .208), p(-.050, .610, .187)],
    [p(.848, .634, .094), p(.790, .646, .181), p(.680, .668, .248), p(.575, .673, .259), p(.420, .664, .252), p(.190, .626, .226), p(-.055, .604, .191)],
    [p(.836, .614, .100), p(.775, .612, .181), p(.670, .602, .236), p(.560, .602, .245), p(.410, .602, .237), p(.210, .592, .213), p(-.045, .598, .185)],
    [p(.800, .586, .106), p(.745, .556, .172), p(.665, .535, .205), p(.575, .505, .213), p(.385, .408, .203), p(.285, .530, .204), p(-.035, .592, .181)],
], folds={1: .92, 2: .45}, ribs={4: .25})
# The wing: out from the chin, then it folds down and comes back to the side.
wing = cage('paint', [
    [p(.858, .650, .050), p(.830, .655, .070), p(.800, .660, .090)],
    [p(.846, .641, .150), p(.790, .655, .175), p(.730, .668, .205)],
    [p(.812, .614, .262), p(.738, .630, .262), p(.665, .642, .262)],
    [p(.800, .598, .288), p(.724, .612, .285), p(.650, .622, .281)],
    [p(.748, .502, .266), p(.690, .512, .262), p(.628, .520, .256)],
    [p(.726, .490, .232), p(.676, .500, .226), p(.624, .506, .220)],
], folds={3: .95, 4: .9}, thick=.007)
for outline, mat in (([(.800, .657), (.690, .647), (.545, .540), (.615, .512)], 'sky'), ([(.790, .664), (.430, .668), (.520, .570), (.600, .565), (.690, .648)], 'blue'),
                     ([(.428, .666), (.235, .612), (.175, .566), (.350, .594), (.518, .571)], 'red')):
    sticker(mat, outline, [side])
mesh = words('1000', .030, .25)
mesh.transform(Matrix.Translation((.10, .603, 0)) @ Matrix.Rotation(.13, 4, 'Z'))
sticker('white', mesh, [side], left=False)
mesh = words('1000', .030, .25)
mesh.transform(Matrix.Translation((.10, .603, 0)) @ Matrix.Rotation(.13, 4, 'Z') @ Matrix.Diagonal((-1, 1, 1, 1)))
sticker('white', mesh, [o for o in kit.group.objects if o.name.startswith('cage') and o.name.endswith('left')], way=(1, 0, 0), left=False)
def screw(f, u, on=side, r=.006):
    for s in (-1, 1):
        t = sticker('steel', [(f + r * math.cos(k * math.pi / 8), u + r * math.sin(k * math.pi / 8)) for k in range(16)], [on], out=.0016, left=False)
        if s < 0:
            t.data.transform(Matrix.Scale(-1, 4, (1, 0, 0)))
            t.data.flip_normals()
for f, u in ((.385, .440), (.235, .600), (.02, .606), (.700, .700), (.545, .725)):
    screw(f, u)
belly = cage('satin', [
    [p(.418, .402, .196), p(.300, .368, .194), p(.190, .334, .185), p(.050, .252, .170)],
    [p(.436, .270, .182), p(.310, .255, .190), p(.190, .240, .182), p(.060, .230, .164)],
    [p(.446, .150, .120), p(.340, .135, .126), p(.230, .135, .124), p(.100, .168, .120)],
    [p(.405, .112, .030), p(.335, .106, .030), p(.230, .106, .030), p(.100, .140, .030)],
], folds={1: .85, 2: .6})
sticker('paint', [(.405, .255), (.260, .225), (.090, .222), (.190, .175), (.380, .160)], [belly], out=.0012)
sticker('dark', [(.385, .370), (.300, .345), (.315, .300), (.400, .320)], [belly], out=.0012)
for k in range(3):  # vanes in front of the radiator that lead the air out
    both(box, 'carbon', (.004, .055, .15), (.168 + .012 * k, .432 - .030 * k, .470), turn=Matrix.Rotation(-.35, 4, 'Z'), bevel=.0015, steps=1)

# The nose: a cheek on each side of the air intake, and the lamps deep below its edge.
cheek = cage('paint', [
    [p(.495, .982, .122), p(.650, .905, .107), p(.755, .832, .060), p(.815, .745, .050), p(.852, .674, .046)],
    [p(.489, .988, .142), p(.630, .918, .140), p(.727, .842, .112), p(.790, .768, .098), p(.815, .712, .100)],
    [p(.481, .986, .164), p(.612, .930, .172), p(.690, .848, .181), p(.725, .788, .182), p(.742, .750, .174)],
    [p(.472, .980, .184), p(.595, .938, .200), p(.648, .858, .238), p(.655, .814, .254), p(.648, .782, .246)],
    [p(.455, .967, .176), p(.560, .922, .188), p(.600, .845, .222), p(.602, .802, .236), p(.600, .778, .232)],
], folds={1: .35, 2: .6, 3: .95})
for mat, outline in LATER:
    sticker(mat, outline, [cheek])
mesh = words('RR', .070, .30, 1.15)
mesh.transform(Matrix.Translation((.138, .815, 0)) @ Matrix.Rotation(-.42, 4, 'Z') @ Matrix.Diagonal((-1, 1, 1, 1)))
sticker('white', mesh, [cheek], way=(0, -1, 0), left=False)
lamps = Surface([
    [p(.846, .672, .058), p(.805, .706, .108), p(.735, .742, .172), p(.655, .770, .232)],
    [p(.846, .660, .066), p(.812, .680, .118), p(.752, .710, .172), p(.668, .756, .228)],
    [p(.846, .648, .074), p(.818, .655, .124), p(.770, .678, .164), p(.672, .742, .222)],
])
lamps.panel('dark', out=-.016, thick=.002, steps=(24, 8))
lamps.panel('headlight', ((.05, .06), (.74, .06), (.70, .94), (.05, .94)), out=-.004, thick=.002, steps=(24, 10))
lamps.panel('lamp', ((.06, .74), (.66, .74), (.66, .90), (.06, .90)), out=-.001, thick=.0015, steps=(24, 2))  # the line of light
lamps.panel('lamp', ((.60, .26), (.68, .26), (.66, .74), (.60, .74)), out=-.001, thick=.0015, steps=(3, 8))
c, n = lamps.at(.36, .42), lamps.normal(.36, .42)
for s in (-1, 1):
    at, way = Vector((c.x * s, c.y, c.z)), Vector((n.x * s, n.y, n.z))
    rod('steel', at - way * .004, at + way * .0005, .0165, sides=6)
    rod('lamp', at, at + way * .0015, .0125, sides=24)
chin = cage('olive', [
    [p(.838, .705, 0), p(.838, .705, .030), p(.836, .704, .043)],
    [p(.862, .668, 0), p(.860, .668, .034), p(.853, .669, .052)],
    [p(.872, .652, 0), p(.868, .652, .050), p(.852, .651, .092)],
    [p(.852, .640, 0), p(.848, .640, .050), p(.832, .641, .092)],
], folds={1: .7, 2: .95}, thick=.005)
def intake(f, u, half, deep=.05):
    return [p(f, u, -half), p(f, u, half), p(f - deep, u, half * .8), p(f - deep, u, -half * .8)]
grid('dark', [intake(.768, .838, .056, .09), intake(.822, .745, .048, .10), intake(.846, .692, .043, .09)], closed=True, smooth=30)
for f, u, w in ((.782, .812, .051), (.806, .772, .049), (.828, .728, .045)):
    box('satin', (2 * w, .034, .005), p(f - .006, u, 0), turn=rx(-.25), bevel=.0015, steps=1)
inner = Surface([[p(.545, .930, .184), p(.59, .900, .190), p(.64, .865, .200)], [p(.550, .880, .180), p(.59, .855, .188), p(.63, .82, .196)], [p(.555, .800, .165), p(.59, .785, .172), p(.62, .775, .18)]])
inner.panel('carbon', steps=(16, 12), thick=.002)
sill = Surface([[p(.50, .985, 0), p(.62, .940, 0), p(.74, .846, 0)], [p(.49, .970, .08), p(.61, .925, .085), p(.73, .842, .045)], [p(.45, .930, .160), p(.57, .890, .150), p(.70, .835, .085)]])
sill.panel('satin', steps=(16, 14), out=-.02, thick=.002)
# The screen: a tall bubble, with ears at the sides that keep the wind off his hands.
screen = Surface([
    [p(.505, 1.164, 0), p(.610, 1.062, 0), p(.704, .936, 0), p(.770, .830, 0)],
    [p(.499, 1.152, .062), p(.602, 1.052, .076), p(.696, .931, .070), p(.760, .838, .038)],
    [p(.478, 1.112, .122), p(.570, 1.026, .134), p(.665, .922, .112), p(.737, .858, .062)],
    [p(.428, 1.036, .176), p(.525, .985, .170), p(.645, .910, .136), p(.717, .866, .078)],
])
screen.panel('glass', steps=(26, 32), thick=.003)
screen.panel('dark', ((.64, 0), (1, 0), (1, 1), (.52, 1)), out=-.0045, thick=.001, steps=(14, 20))  # black behind its foot
# the carbon ears at the sides, that keep the wind off his hands
ears = cage('carbon', [[p(.436, 1.042, .172), p(.480, 1.014, .172), p(.530, .985, .168)], [p(.388, 1.020, .210), p(.440, 1.006, .204), p(.490, .982, .194)], [p(.335, .978, .240), p(.395, .986, .230), p(.450, .972, .214)]], folds={1: .5}, thick=.006)
line = [screen.at(0, v) for v in [k / 20 for k in range(21)]]
line = [Vector((-v.x, v.y, v.z)) for v in reversed(line[1:])] + line
pipe('rim', line, .0036, sides=8, steps=2)  # light runs along the cut edge of the clear plastic
for s in (-1, 1):
    a = [Vector(p(.436, 1.042, s * .172)), Vector(p(.388, 1.020, s * .210)), Vector(p(.335, .978, s * .240))]
    pipe('dark', a, [.003, .0045, .006], sides=10)
for s in (-1, 1):
    for u, v in ((.45, .93), (.72, .93), (.93, .55)):
        c, n = screen.at(u, v), screen.normal(u, v)
        a, b = Vector((c.x * s, c.y, c.z)), Vector((n.x * s, n.y, n.z))
        rod('steel', a - b * .002, a + b * .003, .0052, sides=12)
        rod('dark', a + b * .003, a + b * .0034, .0024, sides=6)

# The housing of the dashboard: the game draws the picture on it. 0.15 x 0.08 m, tipped back.
place = Matrix.Translation(p(.57, 1.0)) @ rx(-.62 + 0)
def dash(mat, size, at, **more):
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=1)
    bm.transform(place @ Matrix.Translation((at[0], -at[2], at[1])) @ Matrix.Diagonal((size[0], size[2], size[1], 1)))
    put(bm, mat, 'dash', **more)
def frame_of(mat, outline, low, high, **more):  # an outline on the dashboard, made thick
    bm = bmesh.new()
    a, b = [[bm.verts.new((x, -z, y)) for x, y in outline] for z in (low, high)]
    bm.faces.new(a)
    bm.faces.new(b)
    for i in range(len(outline)):
        j = (i + 1) % len(outline)
        bm.faces.new((a[i], a[j], b[j], b[i]))
    bm.transform(place)
    return put(bm, mat, 'dash', **more)
corner = lambda w, h, c: [(-w + c, -h), (w - c, -h), (w, -h + c), (w, h - c), (w - c, h), (-w + c, h), (-w, h - c), (-w, -h + c)]
frame_of('satin', corner(.108, .059, .034), -.022, -.0045, bevel=.005, steps=3, smooth=40)
frame_of('dark', corner(.1045, .0555, .0325), -.006, -.0012, bevel=.0012, steps=2, smooth=40)  # the black glass around the picture
frame_of('satin', [(-.062, .054), (.062, .054), (.050, .064), (-.050, .064)], -.008, .020, bevel=.004, steps=2, smooth=40)  # a hood against the sun
for k, mat in enumerate(('amber', 'amber', 'silver')):
    dash(mat, (.005, .004, .001), (.0885, .012 - .014 * k, -.0006))
for s in (-1, 1):
    pipe('satin', [p(.58, .965, s * .07), p(.63, .90, s * .075)], .006, sides=8)
    rod('steel', place @ Vector((s * .096, .002, -.044)), place @ Vector((s * .096, -.002, -.044)), .0035, sides=6)

# Mirrors, turned so that the camera on the helmet sees the road behind in them.
at = Vector(p(.50, 1.085, .355))
to_eye = (EYE - at).normalized()
facing = (to_eye + Vector((.24, -1, -.06))).normalized()
across = Vector((0, 0, 1)).cross(facing).normalized()
frame = Matrix((across, facing.cross(across), facing)).transposed().to_4x4()
frame.translation = at
edge = corners([(-.080, .012), (-.050, .041), (.046, .042), (.092, .008), (.068, -.030), (-.040, -.041)], .010, 4)[::-1]
made = []
bm = bmesh.new()
bm.faces.new([bm.verts.new(frame @ Vector((x, y, .002))) for x, y in edge])
made.append(put(bm, 'mirror', 'mirror'))
bm = None
rows = [[frame @ Vector((x * k, y * k, z)) for x, y in edge] for k, z in ((1.0, .0005), (1.05, .004), (1.095, .002), (1.11, -.006), (1.05, -.024), (.84, -.038), (.45, -.047), (.02, -.049))]
made.append(grid('satin', rows, closed=True, smooth=50))
foot = Vector(p(.56, .95, .135))
made.append(pipe('satin', [foot, foot.lerp(at, .45) + Vector((0, 0, .020)), at + frame.to_3x3() @ Vector((-.05, -.012, -.026))], [.0160, .0115, .0165], sides=18))
made.append(rod('satin', foot + Vector((-.012, 0, -.012)), foot + Vector((.01, 0, .008)), .021, .016, sides=24))
other_side(made)
# the mirror must look at the eye, whichever way its face was made
for o in kit.group.objects:
    if o.name.startswith('mirror'):
        a, b, c = (o.data.vertices[i].co for i in list(o.data.polygons[0].vertices)[:9:4])
        if (b - a).cross(c - a).y > 0:
            o.data.flip_normals()
        o.data.update()

if '--photo' in sys.argv:
    out = sys.argv[sys.argv.index('--photo') + 1]
    all_parts = ['body', 'steering', 'fork', 'swingarm', 'front wheel', 'rear wheel']
    only = sys.argv[-1] if sys.argv[-1] in ('b1', 'b2', 'b3', 'b4', 'b5') else ''
    photo_, photo = photo, lambda path, *a, **k: photo_(path, *a, **k) if only in path else None
    photo(out + '/b1.png', all_parts, (4.2, .0, .75), (0, 0, .6), lens=70)
    photo(out + '/b2.png', all_parts, (2.1, 2.9, 1.1), (0, .05, .6), lens=65)
    photo(out + '/b3.png', all_parts, (2.0, -2.9, 1.2), (0, -.05, .62), lens=65)
    photo(out + '/b4.png', all_parts, EYE + Vector((0, -.25, .12)), (0, .9, .75), lens=22)
    photo(out + '/b5.png', all_parts, (0, .02, 1.38), (0, .47, .98), lens=33, size=(1200, 800))
else:
    for name, far in (('body', .05), ('steering', .03), ('fork', .04), ('swingarm', .04)):
        bpy.data.collections[name]['shade'] = far
    save('s1000rr')
