"""A superbike with the sizes of a BMW S 1000 RR: wheelbase 1.457 m, 1.205 m high, 320 and 220 mm discs."""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import kit
from kit import *

for name, color, rough, metal, coat in (
        ('paint', (.55, .02, .02), .28, .35, 1), ('frame', (.05, .055, .06), .4, .2, .5), ('dark', (.012, .013, .015), .5, 0, 0),
        ('carbon', (.011, .012, .014), .3, 0, 1), ('metal', (.24, .25, .27), .5, .7, 0), ('steel', (.48, .50, .52), .18, 1, 0),
        ('pipe', (.39, .30, .21), .22, 1, 0), ('gold', (.43, .25, .045), .22, .9, 0), ('rubber', (.01, .01, .011), .75, 0, 0),
        ('tread', (1, 1, 1), .8, 0, 0), ('spokes', (.012, .013, .015), .4, .2, .4), ('glass', (.016, .025, .056), .08, 0, 0),
        ('tail', (.05, 0, 0), 1, 0, 0), ('silver', (.37, .40, .43), .5, .15, 0), ('red', (.68, .007, .01), .45, 0, 0),
        ('mirror', (.76, .79, .82), .03, 1, 0), ('satin', (.028, .030, .034), .6, 0, 0), ('blue', (.01, .08, .42), .35, .3, .6),
        ('white', (.72, .74, .76), .3, 0, 1), ('plate', (.38, .385, .38), .7, 0, 0), ('headlight', (.03, .035, .04), .06, .3, 1), ('amber', (.7, .22, .01), .3, 0, .6)):
    material(name, color, rough, metal, coat)
material('lamp', (.82, .9, 1), .5, glow=8)

HALF, RIM, LEAN = .7275, .2159, math.tan(.36)  # half the wheelbase, a 17 inch wheel, and how the fork leans
STEER = Vector((0, .5, .98))
RADIUS, ROUND = (.30, .326), (.0605, .0955)
EYE = Vector((0, .06, 1.27))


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
outline = []
for x, f0, f1 in ((-.142, -.016, .030), (-.118, -.038, .040), (-.085, -.040, .032), (-.055, -.030, .024), (-.034, -.052, .030), (0, -.072, .036),
                  (.034, -.052, .030), (.055, -.030, .024), (.085, -.040, .032), (.118, -.038, .040), (.142, -.016, .030)):
    outline.append((x, f0, f1))
ring = [(x, f0) for x, f0, _ in outline] + [(x, f1) for x, _, f1 in reversed(outline)]
ring = [(v.x, v.y) for v in curve([Vector((a, b, 0)) for a, b in ring], 3)]
prism('silver', [(a, b + STEER.y) for a, b in ring], STEER.z + top - .060, STEER.z + top - .030, axis='z', bevel=.004, steps=3, smooth=40)
def nut(x, f, size, z, color='blue'):
    c = Vector(q(f, z, x))
    spin('satin', [(size, 0), (size, .010), (size * .9, .013), (size * .68, .013), (size * .68, 0)], c, 'z', 40, True)
    spin('steel', [(size * .66, 0), (size * .66, .015), (size * .6, .0165), (.0005, .0165), (.0005, 0)], c, 'z', 6, True, smooth=20)
    spin(color, [(size * .34, .016), (size * .34, .021), (size * .28, .0225), (.0005, .0225)], c, 'z', 24, False)
    box('dark', (size * .45, .0016, .001), c + Vector((0, 0, .0227)))
nut(0, -.034, .027, top - .030, 'steel')
nut(-.105, 0, .0285, top - .030)
nut(.105, 0, .0285, top - .030)
for s in (-1, 1):
    rod('steel', q(-.012, top - .030, s * .070), q(-.012, top - .025, s * .070), .0055, sides=6)
    rod('steel', q(.030, top - .030, s * .105), q(.030, top - .024, s * .105), .0045, sides=6)
rod('dark', q(.022, top - .032, 0), q(.022, top - .018, 0), .013, sides=24)  # the key
box('steel', (.0026, .010, .022), q(.022, top - .008, 0), bevel=.001, steps=1)
box('satin', (.014, .012, .020), q(.022, top + .010, 0), bevel=.004, smooth=40)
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
    box('satin', (.040, .040, .036), q(-.012, -.095, s * .188), bevel=.009, steps=3, smooth=45)
    rod('satin', q(.012, -.095, s * .172), q(.028, -.097, s * .205), .014, sides=18)
    for dx, dz, mat, size in ((.192, -.0745, 'red' if s > 0 else 'silver', (.016, .014, .008)), (.176, -.0745, 'dark', (.010, .018, .006)),
                              (.200, -.0745, 'blue' if s < 0 else 'dark', (.009, .012, .007))):
        box(mat, size, q(-.012 if mat != 'dark' else -.014, dz, s * dx), bevel=.002, smooth=40)
    pipe('rubber', [q(.0, -.09, s * .165), q(.055, -.045, s * .10), q(.085, -.07, s * .02)], .0042, sides=8)
    pipe('rubber', [q(.018, -.10, s * .17), q(.06, -.075, s * .11), q(.07, -.16, s * .05), q(.06, -.27, s * .045)], .0036, sides=8)
spin('satin', [(.0005, -.02), (.019, -.02), (.021, .012), (.0225, .013), (.0225, .020), (.0005, .021)], q(.038, -.045, .158), 'z', 28, False)  # brake fluid
spin('glass', [(.0202, -.014), (.0218, .010)], q(.038, -.045, .158), 'z', 28, False)
rod('satin', q(.01, -.09, .17), q(.036, -.065, .16), .006, sides=8)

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
    grid('metal', rows, closed=True, caps=True, smooth=35)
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
for s in (-1, 1):  # the seat rails
    pipe('metal', [(s * .125, -.15, .69), (s * .13, -.38, .745), (s * .10, -.53, .80)], [.014, .013, .012])
    pipe('metal', [(s * .122, -.19, .60), (s * .13, -.38, .705), (s * .10, -.52, .79)], [.013, .012, .011])

# --- The skin ---
# The tank, half of it from the top line outwards. Your knees fit in the hollow at the back.
tank = Surface([
    [p(-.205, .800, 0), p(-.165, .885, 0), p(-.08, .962, 0), p(.04, .996, 0), p(.16, .998, 0), p(.27, .968, 0), p(.385, .905, 0)],
    [p(-.200, .797, .045), p(-.158, .878, .062), p(-.075, .955, .078), p(.04, .990, .090), p(.16, .992, .090), p(.27, .960, .080), p(.38, .898, .058)],
    [p(-.190, .792, .078), p(-.145, .860, .104), p(-.06, .930, .130), p(.05, .966, .152), p(.165, .966, .153), p(.27, .935, .138), p(.375, .880, .100)],
    [p(-.180, .785, .092), p(-.130, .832, .120), p(-.045, .885, .150), p(.06, .915, .178), p(.17, .915, .182), p(.27, .892, .168), p(.37, .855, .128)],
    [p(-.172, .780, .090), p(-.118, .805, .116), p(-.035, .838, .140), p(.06, .858, .166), p(.17, .862, .178), p(.27, .850, .170), p(.365, .828, .136)],
    [p(-.168, .775, .086), p(-.112, .782, .110), p(-.03, .795, .134), p(.06, .805, .158), p(.17, .810, .172), p(.27, .808, .168), p(.36, .800, .138)],
])
tank.panel('paint', steps=(44, 30))
tank.panel('satin', ((.02, .60), (.50, .66), (.46, .97), (.02, .97)), out=.0015, thick=.0025, steps=(20, 8))  # grip for the knees
tank.panel('satin', ((.0, .0), (.30, .0), (.20, .40), (.0, .46)), out=.0015, thick=.0025, steps=(14, 10))  # and for the chest
spin('satin', [(.052, -.004), (.052, .004), (.046, .007), (.040, .007), (.038, .003), (.0005, .003)], p(.165, .999, 0), 'z', 48, False)  # filler cap
for i in range(8):
    a = math.pi / 4 * i
    rod('steel', p(.165 + .045 * math.cos(a), 1.003, .045 * math.sin(a)), p(.165 + .045 * math.cos(a), 1.0075, .045 * math.sin(a)), .0034, sides=6)
box('steel', (.022, .010, .002), p(.165, 1.003, 0), bevel=.0008, steps=1)
under = Surface([
    [p(-.16, .785, .100), p(-.05, .800, .146), p(.10, .812, .176), p(.27, .815, .176), p(.43, .845, .128)],
    [p(-.16, .755, .122), p(-.05, .748, .160), p(.10, .748, .186), p(.27, .758, .190), p(.41, .790, .160)],
    [p(-.16, .720, .124), p(-.05, .695, .156), p(.10, .680, .178), p(.26, .695, .186), p(.385, .735, .172)],
])
under.panel('satin', steps=(30, 12))
under.panel('paint', ((.24, .28), (.72, .22), (.70, .56), (.30, .64)), out=.004, thick=.006, steps=(20, 8))
# the seat, with a seam, and the step in front of the passenger's hump
seat = Surface([
    [p(-.165, .815, 0), p(-.24, .806, 0), p(-.34, .808, 0), p(-.44, .822, 0), p(-.52, .862, 0)],
    [p(-.160, .812, .05), p(-.24, .802, .085), p(-.34, .804, .095), p(-.44, .820, .090), p(-.52, .860, .075)],
    [p(-.155, .800, .082), p(-.24, .786, .124), p(-.34, .786, .135), p(-.44, .803, .126), p(-.52, .845, .102)],
    [p(-.155, .770, .090), p(-.24, .752, .130), p(-.34, .750, .140), p(-.44, .768, .130), p(-.52, .805, .106)],
])
seat.panel('satin', steps=(28, 18), thick=.02)
seat.panel('red', ((.06, .655), (.97, .655), (.97, .672), (.06, .672)), out=.0008, thick=0, steps=(30, 1))
# the tail: rises to the back, with a wind tunnel under it
tail = Surface([
    [p(-.500, .880, 0), p(-.56, .952, 0), p(-.66, .992, 0), p(-.76, 1.006, 0), p(-.84, 1.000, 0), p(-.885, .988, 0)],
    [p(-.495, .872, .055), p(-.555, .945, .058), p(-.66, .987, .054), p(-.76, 1.002, .045), p(-.84, .996, .034), p(-.885, .985, .022)],
    [p(-.480, .845, .100), p(-.545, .905, .106), p(-.655, .955, .098), p(-.755, .978, .082), p(-.835, .978, .062), p(-.882, .974, .042)],
    [p(-.465, .800, .112), p(-.535, .845, .120), p(-.645, .900, .110), p(-.745, .938, .090), p(-.825, .955, .068), p(-.875, .962, .046)],
    [p(-.455, .765, .104), p(-.525, .795, .108), p(-.635, .855, .094), p(-.735, .906, .072), p(-.815, .938, .052), p(-.868, .954, .034)],
])
tail.panel('paint', steps=(36, 20))
tail.panel('satin', ((.10, .0), (.66, .0), (.58, .40), (.14, .46)), out=.004, thick=.006, steps=(48, 24))  # passenger seat
tail.panel('white', ((.20, .60), (.90, .52), (.90, .57), (.20, .68)), out=.0008, thick=.001, steps=(24, 3))
tail.panel('blue', ((.24, .70), (.88, .59), (.88, .63), (.28, .77)), out=.0008, thick=.001, steps=(24, 3))
grid('dark', [[p(-.47, .765, -.10), p(-.47, .775, 0), p(-.47, .765, .10)], [p(-.64, .855, -.088), p(-.64, .875, 0), p(-.64, .855, .088)], [p(-.865, .955, -.034), p(-.865, .962, 0), p(-.865, .955, .034)]], thick=.003, smooth=60)
tail.panel('tail', ((.86, .44), (.995, .36), (.995, .60), (.86, .74)), out=.002, thick=.004, steps=(10, 6))
loft('satin', [(-.985, .665, .700, .045, .6), (-.93, .76, .80, .030, .6), (-.84, .90, .935, .028, .6), (-.78, .925, .945, .03, .6)])  # the plate holder
box('plate', (.18, .004, .18), p(-.985, .70, 0), turn=rx(-.42), bevel=.002, steps=1)
for i, (x, z, w) in enumerate(((-.055, .035, .030), (-.015, .035, .030), (.035, .035, .030), (-.05, -.035, .024), (-.015, -.035, .024), (.02, -.035, .024), (.055, -.035, .024))):
    box('dark', (w, .003, .048), Vector(p(-.985, .70, 0)) + rx(-.42) @ Vector((x, -.0016, z)), turn=rx(-.42))
box('satin', (.196, .004, .216), p(-.981, .702, 0), turn=rx(-.42), bevel=.002, steps=1)
box('tail', (.05, .010, .020), p(-.945, .815, 0), turn=rx(-.42))
for s in (-1, 1):
    pipe('satin', [p(-.91, .815, s * .025), p(-.915, .818, s * .07), p(-.92, .82, s * .10)], .005, sides=8)
    loft('amber', [(-.935, .811, .829, .004), (-.925, .808, .832, .010), (-.905, .812, .828, .006)])
    kit.group.objects[-1].data.transform(Matrix.Translation((s * .115, 0, 0)) @ Matrix.Diagonal((2.2, 1, 1, 1)))

# The side: a big upper panel with a sharp belt line, gills behind it, and the belly pan.
side = Surface([
    [p(.115, .640, .172), p(.27, .728, .186), p(.42, .776, .196), p(.56, .790, .190), p(.70, .765, .152), p(.845, .700, .082)],
    [p(.110, .625, .196), p(.27, .692, .222), p(.42, .722, .240), p(.56, .728, .236), p(.70, .715, .196), p(.850, .675, .112)],
    [p(.115, .608, .204), p(.27, .655, .236), p(.42, .668, .256), p(.56, .668, .252), p(.70, .665, .212), p(.850, .650, .124)],
    [p(.125, .592, .200), p(.27, .590, .230), p(.42, .580, .248), p(.56, .585, .246), p(.70, .605, .208), p(.840, .625, .124)],
    [p(.140, .575, .190), p(.27, .512, .212), p(.41, .470, .226), p(.54, .490, .226), p(.67, .555, .194), p(.825, .605, .116)],
])
side.panel('paint', steps=(50, 26), thick=.005)
side.panel('dark', ((.10, .17), (.50, .09), (.53, .26), (.14, .37)), out=.0015, thick=.003, steps=(20, 6))  # the gills
for i in range(3):
    u = .17 + .115 * i
    side.panel('carbon', ((u, .175 - .03 * i), (u + .050, .165 - .03 * i), (u + .075, .285 - .03 * i), (u + .025, .31 - .03 * i)), out=.009, thick=.004, steps=(6, 6))
side.panel('white', ((.12, .60), (.96, .545), (.96, .585), (.16, .68)), out=.0008, thick=.001, steps=(40, 3))
side.panel('blue', ((.17, .70), (.94, .60), (.94, .635), (.23, .775)), out=.0008, thick=.001, steps=(40, 3))
side.panel('red', ((.25, .795), (.92, .65), (.92, .68), (.32, .865)), out=.0008, thick=.001, steps=(40, 3))
for u, v in ((.09, .55), (.93, .30), (.40, .93), (.62, .93)):  # fasteners
    c, n = side.at(u, v), side.normal(u, v)
    for s in (-1, 1):
        a, b = Vector((c.x * s, c.y, c.z)), Vector((n.x * s, n.y, n.z))
        rod('steel', a - b * .002, a + b * .003, .0065, sides=16)
belly = Surface([
    [p(.00, .400, .168), p(.13, .492, .186), p(.26, .512, .200), p(.37, .480, .212), p(.46, .478, .214), p(.535, .500, .208)],
    [p(.01, .315, .176), p(.13, .365, .196), p(.25, .375, .206), p(.36, .375, .206), p(.44, .395, .198), p(.52, .440, .190)],
    [p(.02, .225, .160), p(.13, .235, .176), p(.25, .235, .180), p(.355, .250, .174), p(.425, .300, .162), p(.495, .380, .154)],
    [p(.03, .172, .110), p(.13, .140, .112), p(.25, .125, .108), p(.35, .132, .098), p(.41, .180, .090), p(.475, .300, .090)],
    [p(.03, .160, .040), p(.13, .118, .038), p(.25, .104, .036), p(.345, .108, .030), p(.40, .150, .026), p(.460, .270, .024)],
])
belly.panel('satin', steps=(36, 26), thick=.005)
belly.panel('paint', ((.02, .05), (.97, .05), (.93, .33), (.04, .44)), out=.002, thick=.003, steps=(34, 10))
belly.panel('white', ((.045, .47), (.90, .36), (.89, .395), (.06, .53)), out=.0015, thick=.0015, steps=(30, 2))

# The nose, half of it from the middle outwards.
nose = Surface([
    [p(.400, .965, 0), p(.52, .978, 0), p(.64, .945, 0), p(.74, .878, 0), p(.815, .795, 0), p(.862, .718, 0), p(.872, .668, 0)],
    [p(.398, .958, .070), p(.52, .970, .074), p(.64, .936, .066), p(.74, .868, .055), p(.812, .788, .043), p(.858, .714, .031), p(.868, .666, .028)],
    [p(.392, .930, .125), p(.51, .936, .134), p(.63, .902, .122), p(.73, .838, .101), p(.80, .765, .080), p(.845, .702, .060), p(.856, .662, .054)],
    [p(.388, .885, .150), p(.50, .875, .166), p(.615, .845, .157), p(.715, .792, .134), p(.785, .735, .108), p(.828, .688, .082), p(.840, .655, .074)],
    [p(.388, .825, .156), p(.50, .805, .176), p(.605, .775, .172), p(.705, .735, .150), p(.772, .700, .122), p(.815, .670, .094), p(.828, .648, .084)],
])
nose.panel('paint', steps=(44, 26), thick=.004)
nose.panel('satin', ((.0, .0), (.42, .0), (.36, .42), (.0, .5)), out=.001, thick=.002, steps=(20, 10))  # under the screen
nose.panel('headlight', ((.50, .36), (.83, .22), (.87, .62), (.56, .80)), out=.0016, thick=.003, steps=(18, 10))
nose.panel('lamp', ((.56, .435), (.80, .345), (.805, .385), (.565, .485)), out=.0035, thick=.002, steps=(14, 2))
nose.panel('lamp', ((.60, .64), (.80, .53), (.81, .56), (.61, .68)), out=.0035, thick=.002, steps=(14, 2))
for u, v in ((.70, .50), (.77, .47)):
    c, n = nose.at(u, v), nose.normal(u, v)
    for s in (-1, 1):
        a, b = Vector((c.x * s, c.y, c.z)), Vector((n.x * s, n.y, n.z))
        rod('steel', a, a + b * .006, .0125, sides=24)
        rod('lamp', a + b * .006, a + b * .0068, .0095, sides=24)
prism('dark', [(-.026, .678), (-.034, .706), (-.020, .752), (.020, .752), (.034, .706), (.026, .678)], .78, .868, axis='y', bevel=.004)  # the air intake
for z in (.697, .715, .733):
    box('satin', (.06, .004, .003), (0, .869, z))
nose.panel('white', ((.44, .0), (.62, .0), (.60, .10), (.42, .16)), out=.001, thick=.001, steps=(14, 5))
inner = Surface([[p(.39, .955, .0), p(.55, .965, 0), p(.70, .90, 0)], [p(.39, .90, .135), p(.55, .90, .15), p(.70, .82, .12)], [p(.39, .80, .14), p(.55, .78, .155), p(.70, .72, .13)]])
inner.panel('dark', steps=(16, 12), out=-.014, thick=.002)
for s in (-1, 1):  # winglets that bend down at their ends
    rows = []
    for x, f0, f1, z, t in ((.190, .815, .620, .690, .012), (.235, .792, .618, .684, .011), (.275, .768, .612, .668, .010), (.303, .745, .605, .640, .009), (.318, .722, .598, .600, .008), (.316, .705, .592, .560, .006)):
        row = []
        for k in range(12):
            a = 2 * math.pi * k / 12
            c = .5 + .5 * math.cos(a)
            row.append((s * (x + (t * .6 * math.sin(a) if z < .65 else 0)), f1 + (f0 - f1) * c, z + .012 * (1 - c) + t * .5 * math.sin(a) * (.5 + .5 * math.sin(math.pi * min(1, c + .15)))))
        rows.append(row)
    grid('paint', rows, closed=True, caps=True, smooth=60)
# It ends at the top with a lip, so the wind goes over the rider.
screen = Surface([
    [p(.475, 1.172, 0), p(.570, 1.120, 0), p(.652, 1.030, 0), p(.706, .922, 0)],
    [p(.465, 1.162, .045), p(.560, 1.110, .058), p(.643, 1.020, .062), p(.697, .914, .056)],
    [p(.430, 1.112, .095), p(.523, 1.062, .112), p(.606, .982, .116), p(.666, .892, .102)],
    [p(.360, 1.010, .135), p(.440, .975, .150), p(.530, .925, .158), p(.615, .862, .148)],
])
screen.panel('glass', steps=(18, 20), thick=.003)
line = [screen.at(0, v) for v in [k / 14 for k in range(15)]]
line = [Vector((-v.x, v.y, v.z)) for v in reversed(line[1:])] + line
pipe('dark', line, .0032, sides=8, steps=2)
for s in (-1, 1):
    for u, v in ((.45, .93), (.80, .93), (.96, .45)):
        c, n = screen.at(u, v), screen.normal(u, v)
        a, b = Vector((c.x * s, c.y, c.z)), Vector((n.x * s, n.y, n.z))
        rod('steel', a - b * .002, a + b * .003, .005, sides=12)

# The housing of the dashboard: the game draws the picture on it. 0.15 x 0.08 m, tipped back.
place = Matrix.Translation(p(.57, 1.0)) @ rx(-.62 + 0)
def dash(mat, size, at, **more):
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=1)
    bm.transform(place @ Matrix.Translation((at[0], -at[2], at[1])) @ Matrix.Diagonal((size[0], size[2], size[1], 1)))
    put(bm, mat, 'dash', **more)
dash('satin', (.166, .096, .018), (0, 0, -.0105), bevel=.004, smooth=40)
dash('satin', (.166, .006, .013), (0, .044, .001), bevel=.002, smooth=40)
dash('satin', (.166, .006, .008), (0, -.044, -.001), bevel=.002, smooth=40)
for s in (-1, 1):
    dash('satin', (.006, .094, .008), (s * .0805, 0, -.001), bevel=.002, smooth=40)
    pipe('satin', [p(.58, .98, s * .05), p(.62, .90, s * .06)], .006, sides=8)

# Mirrors, turned so that the camera on the helmet sees the road behind in them.
at = Vector(p(.50, 1.105, .345))
to_eye = (EYE - at).normalized()
facing = (to_eye + Vector((.24, -1, -.06))).normalized()
across = Vector((0, 0, 1)).cross(facing).normalized()
frame = Matrix((across, facing.cross(across), facing)).transposed().to_4x4()
frame.translation = at
edge = [(v.x, v.y) for v in curve([Vector((*c, 0)) for c in ((-.082, -.012), (-.066, -.036), (-.01, -.0405), (.050, -.040), (.080, -.020), (.085, .014), (.062, .038), (.008, .0405), (-.046, .040), (-.078, .022), (-.082, -.012))], 4)[:-1]]
made = []
bm = bmesh.new()
bm.faces.new([bm.verts.new(frame @ Vector((x, y, .002))) for x, y in edge])
made.append(put(bm, 'mirror', 'mirror'))
bm = None
rows = [[frame @ Vector((x * k, y * k, z)) for x, y in edge] for k, z in ((1.0, .0005), (1.05, .004), (1.085, .002), (1.09, -.006), (1.03, -.022), (.82, -.036), (.45, -.044), (.02, -.046))]
made.append(grid('satin', rows, closed=True, smooth=50))
foot = Vector(p(.56, .95, .135))
made.append(pipe('satin', [foot, foot.lerp(at, .45) + Vector((0, 0, .020)), at + frame.to_3x3() @ Vector((-.05, -.012, -.026))], [.0135, .0085, .010], sides=14))
made.append(rod('satin', foot + Vector((-.012, 0, -.012)), foot + Vector((.01, 0, .008)), .021, .016, sides=24))
other_side(made)
# the mirror must look at the eye, whichever way its face was made
for o in kit.group.objects:
    if o.name.startswith('mirror'):
        f = o.data.polygons[0]
        if f.normal.y > 0:
            f.flip()

if '--photo' in sys.argv:
    out = sys.argv[sys.argv.index('--photo') + 1]
    all_parts = ['body', 'steering', 'fork', 'swingarm', 'front wheel', 'rear wheel']
    photo(out + '/b1.png', all_parts, (4.2, .0, .75), (0, 0, .6), lens=70)
    photo(out + '/b2.png', all_parts, (2.1, 2.9, 1.1), (0, .05, .6), lens=65)
    photo(out + '/b3.png', all_parts, (2.0, -2.9, 1.2), (0, -.05, .62), lens=65)
    photo(out + '/b4.png', all_parts, EYE + Vector((0, -.25, .12)), (0, .9, .75), lens=22)
else:
    save('s1000rr')
