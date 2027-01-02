"""The traffic: a saloon, an estate, a tall family car, a van and a truck. No names or logos on them."""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import kit
from kit import *

for name, color, rough, metal, coat in (
        ('paint', (1, 1, 1), .32, .3, 1), ('glass', (.012, .016, .02), .06, 0, 1), ('black', (.012, .012, .013), .5, 0, 0),
        ('grey', (.07, .075, .08), .6, 0, 0), ('chrome', (.55, .57, .6), .15, 1, 0), ('rim', (.36, .37, .39), .3, .8, .4),
        ('rubber', (.012, .012, .012), .85, 0, 0), ('lens', (.10, .11, .12), .08, .2, 1), ('dark red', (.10, .004, .004), .15, 0, 1),
        ('plate', (.75, .76, .75), .5, 0, 0), ('plate blue', (.01, .05, .35), .5, 0, 0), ('box', (.62, .64, .66), .55, 0, 0),
        ('curtain', (.50, .52, .55), .7, 0, 0), ('steel', (.30, .31, .33), .4, .7, 0), ('orange', (.6, .2, .01), .3, 0, 1)):
    material(name, color, rough, metal, coat)
material('front', (.82, .9, 1), .5, glow=5)
material('tail', (1, .02, .005), .5, glow=1.5)


def wheel(x, f, r, rim, wide, truck=False):
    s = 1 if x > 0 else -1
    middle = (x, f, r)
    w = wide / 2
    spin('rubber', [(rim, -w * .9), (r - .03, -w), (r - .006, -w * .86), (r, -w * .6), (r, w * .6), (r - .006, w * .86), (r - .03, w), (rim, w * .9)], middle, sides=40, closed=False)
    out = s * w
    spin('rim', [(rim + .004, out * .92), (rim - .008, out * .96), (rim - .022, out * .86), (rim - .03, out * .2)], middle, sides=40, closed=False)
    spin('black', [(rim - .01, out * .15), (.02, out * .15)], middle, sides=32, closed=False)
    if truck:
        spin('steel', [(rim - .02, out * .7), (rim * .62, out * .2), (rim * .45, out * .35), (rim * .42, out * .9), (.01, out * .95)], middle, sides=32, closed=False)
        for i in range(10):
            a = 2 * math.pi * i / 10
            c, d = f + rim * .54 * math.cos(a), r + rim * .54 * math.sin(a)
            rod('steel', (x + out * .2, c, d), (x + out * .5, c, d), .022, sides=6)
        return
    spin('steel', [(rim * .74, out * .30), (rim * .74, out * .36), (rim * .30, out * .36)], middle, sides=32, closed=False)
    for i in range(5):
        for d in (-.16, .16):
            a = 2 * math.pi * i / 5
            b = a + d
            p0 = Vector((x + out * .82, f + rim * .16 * math.cos(a), r + rim * .16 * math.sin(a)))
            p1 = Vector((x + out * .88, f + (rim - .015) * math.cos(b), r + (rim - .015) * math.sin(b)))
            side = (p1 - p0).normalized().cross(Vector((1, 0, 0))).normalized()
            rows = [[q + side * (k * size) + Vector((s * e, 0, 0)) for k, e in ((-1, -.02), (-.7, .006), (.7, .006), (1, -.02))]
                    for q, size in ((p0, .024), (p1, .017))]
            grid('rim', rows, closed=True, smooth=40)
    spin('rim', [(.065, out * .5), (.062, out * .88), (.03, out * .93), (.0005, out * .93)], middle, sides=24, closed=False)


def plates(front, back, zf, zb):
    for y, z, s in ((front, zf, 1), (back, zb, -1)):
        box('plate', (.52, .014, .115), (0, y, z), bevel=.002, steps=1)
        box('plate blue', (.044, .016, .113), (.236 * s, y + s * .001, z))
        for i in range(7):
            if i != 2:
                box('black', (.034, .016, .068), ((.16 - .055 * i) * s, y + s * .0012, z))


def car(name, body, roof, axles, r, rim, low, belt, doors, glass, hatch):
    """body: {forward, top, half} from back to front. roof: {forward, height above the belt, half, half at the top}."""
    into(name)
    rows = [[] for _ in range(7)]
    last = len(body) - 1
    for i, (f, top, half) in enumerate(body):
        end = max(0, abs(i - last / 2) - last / 2 + 2) / 2  # the ends are rounder
        bottom = low + .10 * end
        shoulder = top - .07 - .05 * end
        h = shoulder - bottom
        for row, (x, z) in zip(rows, ((half * .90, bottom), (half * .975, bottom + .16 * h), (half, bottom + .55 * h), (half * .985, bottom + .88 * h),
                                      (half * .93, shoulder + .045), (half * .55, top + .005), (0, top + .018))):
            row.append((x, f, z))
    skin = Surface(rows)
    n, m = 110, 36
    bm = bmesh.new()
    net = [[bm.verts.new(skin.at(u / n, v / m)) for u in range(n + 1)] for v in range(m + 1)]
    reach = r + .055
    for v in range(m):
        for u in range(n):
            bm.faces.new([net[v][u], net[v][u + 1], net[v + 1][u + 1], net[v + 1][u]])
    other = bm.copy()
    other.transform(Matrix.Scale(-1, 4, (1, 0, 0)))
    left = bpy.data.meshes.new('left')
    other.to_mesh(left)
    other.free()
    bm.from_mesh(left)
    for end in (0, n):  # close the front, the back and the floor
        ring = [net[v][end].co.copy() for v in range(m + 1)]
        bm.faces.new([bm.verts.new(p) for p in ring + [Vector((-p.x, p.y, p.z)) for p in reversed(ring[:-1])]])
    for u in range(n):
        p, q = net[0][u].co.copy(), net[0][u + 1].co.copy()
        bm.faces.new([bm.verts.new(c) for c in (p, q, Vector((-q.x, q.y, q.z)), Vector((-p.x, p.y, p.z)))])
    bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=.0005)
    shell = put(bm, 'paint', 'body')
    for a in axles:  # the wheel arches are cut out of it
        for s in (-1, 1):
            cut = rod('black', (s * .52, a, r), (s * 1.2, a, r), reach, sides=72)
            c = shell.modifiers.new('arch', 'BOOLEAN')
            c.object, c.operation, c.solver = cut, 'DIFFERENCE', 'FLOAT'
            cut.hide_render = cut.hide_viewport = True
    bpy.context.view_layer.update()
    done = bpy.data.meshes.new_from_object(shell.evaluated_get(bpy.context.evaluated_depsgraph_get()))
    shell.modifiers.clear()
    shell.data = done
    for cut in [o for o in kit.group.objects if o.hide_render]:
        bpy.data.objects.remove(cut)
    done.polygons.foreach_set('use_smooth', [True] * len(done.polygons))
    done.set_sharp_from_angle(angle=math.radians(40))
    for a in axles:  # dark wheel houses with a lip
        for s in (-1, 1):
            arch = [Vector((0, math.cos(t), math.sin(t))) for t in [math.pi * (k / 24 * 1.16 - .08) for k in range(25)]]
            w = max(h for f, _, h in body if abs(f - a) < .7)
            ring = lambda x, size: [Vector((s * x, a, r)) + q * size for q in arch]
            grid('black', [ring(w - .020, reach - .004), ring(w - .30, reach - .004)], smooth=60)
            spin('black', [(reach - .004, s * .55), (.0005, s * .55)], (0, a, r), 'x', 40, False)
            wheel(s * (w - .125), a, r, rim, .215)
    box('black', (body[last // 2][2] * 1.7, body[-1][0] - body[0][0] - .9, .14), (0, 0, low + .08))
    # the glass house
    rows = [[] for _ in range(5)]
    for f, up, half, narrow in roof:
        for row, (x, z) in zip(rows, ((half, -.03), (half - (half - narrow) * .45, up * .48), (narrow, up * .88), (narrow * .62, up * .99), (0, up))):
            row.append((x, f, belt + z))
    top = Surface(list(reversed(rows)))
    top.panel('paint', steps=(70, 30), thick=0)
    back, front = glass
    clean = dict(out=.006, thick=0)
    # the windscreen and the back window go over the middle, the side windows between the pillars
    top.panel('glass', ((front[0], 0), (front[1], 0), (front[1] - .006, .56), (front[0] + .012, .52)), steps=(20, 16), **clean)
    top.panel('glass', ((back[0], 0), (back[1], 0), (back[1] - .012, .50), (back[0] + .01, .54)), steps=(18, 16), **clean)
    edges = [back[1] + .025, *doors, front[0] + .005]
    for i, (a, b) in enumerate(zip(edges, edges[1:])):
        slant_a, slant_b = (.055 if i == 0 else 0), (.20 if i == len(edges) - 2 else 0)
        top.panel('glass', ((a + .006 + slant_a, .565), (b - .006, .565), (b - .006 + slant_b, .93), (a + .006, .93)), steps=(18, 12), **clean)
        if i:
            top.panel('black', ((a - .007, .56), (a + .007, .56), (a + .007, .935), (a - .007, .935)), steps=(3, 10), out=.0045, thick=0)
    top.panel('chrome', ((edges[0], .935), (edges[-1] + .20, .935), (edges[-1] + .205, .948), (edges[0], .948)), steps=(40, 1), out=.006, thick=0)
    # gaps between the doors, and handles
    u_of = lambda f: min((abs(skin.at(k / 300, .5).y - f), k / 300) for k in range(301))[1]
    f_of = lambda u: top.at(u, .9).y
    cuts = [axles[1] + reach + .14] + [f_of(d) for d in doors[-1:]] + [axles[0] - reach - .05]
    for f in cuts:
        u = u_of(f)
        skin.panel('black', ((u - .0011, .05), (u + .0011, .05), (u + .0011, .66), (u - .0011, .66)), steps=(1, 20), out=.0015, thick=0)
    for f in cuts[:-1]:
        u = u_of(f + .16)
        skin.panel('paint', ((u, .50), (u + .032, .50), (u + .032, .53), (u, .53)), steps=(8, 3), out=.016, thick=.01)
    a, b = u_of(axles[1] + reach + .02), u_of(axles[0] - reach - .02)
    skin.panel('black', ((a, 0), (b, 0), (b, .11), (a, .11)), steps=(40, 4), out=.004, thick=0)
    nose, rear = body[-1][0], body[0][0]
    zf, zb, wf, wb = body[-1][1], body[0][1], body[-1][2], body[0][2]
    skin.panel('lens', ((u_of(nose - .46), .55), (.997, .47), (.997, .58), (u_of(nose - .40), .66)), steps=(20, 8), out=.006, thick=.006)
    skin.panel('front', ((u_of(nose - .34), .605), (.994, .535), (.994, .575), (u_of(nose - .32), .635)), steps=(20, 4), out=.011, thick=.003)
    skin.panel('dark red', ((.003, .50), (u_of(rear + .36), .545), (u_of(rear + .30), .665), (.003, .63)), steps=(20, 8), out=.006, thick=.006)
    skin.panel('tail', ((.006, .535), (u_of(rear + .30), .575), (u_of(rear + .28), .61), (.006, .575)), steps=(20, 4), out=.011, thick=.003)
    box('tail', (wb * 1.5, .012, .022), (0, rear - .006, zb - .10))
    for s in (-1, 1):
        box('front', (.20, .012, .035), (s * wf * .80, nose + .004, zf - .11), bevel=.004)
    prism('black', [(-wf * .58, low + .26), (-wf * .50, zf - .09), (wf * .50, zf - .09), (wf * .58, low + .26)], nose - .05, nose + .012, axis='y', bevel=.008)
    for i in range(5):
        z = low + .29 + (zf - low - .40) * i / 4
        box('chrome' if i in (0, 4) else 'grey', (wf * 1.02, .01, .012), (0, nose + .015, z))
    box('black', (wf * 1.55, .05, .12), (0, nose - .012, low + .165), bevel=.02, steps=2)
    box('black', (wb * 1.6, .05, .17), (0, rear + .015, low + .18), bevel=.02, steps=2)
    for s in (-1, 1):
        rod('chrome', (s * wb * .68, rear + .05, low + .15), (s * wb * .68, rear - .025, low + .15), .035, sides=16)
        f = f_of(front[0] + .17)
        x = max(h for q, _, h in body if abs(q - f) < .8)
        mirror = loft('paint', [(f - .05, belt + .055, belt + .165, .10, .5), (f, belt + .05, belt + .17, .115, .5), (f + .06, belt + .07, belt + .15, .08, .4)])
        mirror.data.transform(Matrix.Translation((s * (x + .075), 0, 0)))
        box('glass', (.19, .006, .095), (s * (x + .075), f - .066, belt + .11), bevel=.002, steps=1)
        rod('black', (s * (x - .05), f + .02, belt + .03), (s * (x + .03), f, belt + .085), .018, sides=8)
    plates(nose + .024, rear - .014, low + .20, zb - .23)


car('saloon', [(-2.25, .96, .70), (-2.17, 1.045, .80), (-1.9, 1.075, .875), (-1.37, 1.04, .905), (-.6, .97, .905), (.2, .96, .905), (.95, .965, .90), (1.38, .925, .895), (1.85, .83, .855), (2.14, .735, .765), (2.25, .66, .65)],
    [(-1.95, .02, .74, .66), (-1.55, .20, .78, .64), (-1.05, .41, .81, .60), (-.45, .475, .82, .59), (.1, .465, .82, .59), (.5, .36, .815, .61), (.95, .14, .80, .66), (1.25, -.02, .77, .68)],
    (1.38, -1.37), .335, .235, .20, .965, (.50,), ((.03, .30), (.64, .93)), False)
car('estate', [(-2.25, .99, .74), (-2.19, 1.06, .82), (-1.9, 1.06, .88), (-1.37, 1.02, .905), (-.6, .97, .905), (.2, .96, .905), (.95, .965, .90), (1.38, .925, .895), (1.85, .83, .855), (2.14, .735, .765), (2.25, .66, .65)],
    [(-2.20, .03, .74, .66), (-2.02, .27, .77, .62), (-1.72, .44, .80, .60), (-.95, .505, .82, .60), (-.1, .50, .82, .59), (.45, .39, .815, .61), (.95, .14, .80, .66), (1.25, -.02, .77, .68)],
    (1.38, -1.37), .335, .235, .20, .965, (.395, .60), ((.02, .17), (.70, .94)), True)
car('family', [(-2.2, 1.10, .76), (-2.14, 1.17, .85), (-1.85, 1.17, .905), (-1.34, 1.12, .925), (-.6, 1.08, .925), (.2, 1.07, .925), (.85, 1.08, .92), (1.36, 1.05, .915), (1.82, .97, .885), (2.1, .88, .80), (2.2, .80, .69)],
    [(-2.14, .04, .76, .68), (-1.98, .32, .79, .645), (-1.7, .53, .82, .63), (-.95, .605, .84, .625), (-.1, .60, .84, .62), (.4, .48, .835, .64), (.85, .19, .82, .68), (1.12, -.02, .79, .70)],
    (1.36, -1.34), .37, .25, .27, 1.085, (.395, .60), ((.02, .17), (.70, .94)), True)

into('van')  # a tall panel van
side = [(-2.68, .42), (-2.70, 1.1), (-2.64, 2.16), (-2.45, 2.30), (1.05, 2.33), (1.32, 2.26), (2.02, 1.38), (2.52, 1.16), (2.68, .98), (2.72, .60), (2.66, .40)]
prism('paint', side, -.99, .99, axis='x', bevel=.07, steps=4, smooth=40)
for s in (-1, 1):
    for f in (1.72, -1.62):
        wheel(s * .895, f, .36, .24, .225)
        spin('black', [(.43, s * .99), (.43, s * 1.004), (.37, s * 1.006), (.37, s * .99)], (0, f, .37), 'x', 40)
        spin('black', [(.43, s * .992), (.0005, s * .992)], (0, f, .37), 'x', 40, False)
    prism('glass', [(.50, 1.34), (.50, 1.94), (1.20, 1.94), (1.62, 1.44), (1.62, 1.34)], *sorted((s * .97, s * .996)), axis='x', bevel=.006)
    box('black', (.008, .012, 1.5), (s * .990, .42, 1.25))
    box('black', (.008, 2.0, .05), (s * .990, -.6, 1.30))
    box('black', (.008, .012, 1.5), (s * .990, -.72, 1.35))
    box('black', (.03, 2.4, .14), (s * .992, .05, .55), bevel=.01, steps=1)
    box('black', (.13, .09, .30), (s * 1.11, 1.50, 1.50), bevel=.03, steps=2)
    box('black', (.16, .05, .05), (s * 1.03, 1.52, 1.40))
    prism('lens', [(2.30, 1.04), (2.52, 1.13), (2.69, .97), (2.735, .80), (2.58, .78)], *sorted((s * .62, s * .985)), axis='x', bevel=.02, steps=2)
    box('front', (.22, .02, .07), (s * .78, 2.735, .86), bevel=.006)
    box('dark red', (.13, .04, .62), (s * .90, -2.70, 1.22), bevel=.01)
    box('tail', (.09, .05, .30), (s * .90, -2.71, 1.36), bevel=.01)
    box('glass', (.66, .02, .52), (s * .40, -2.675, 1.74), bevel=.01)
box('black', (.012, .03, 1.75), (0, -2.69, 1.28))
grid('glass', [[(x, 1.36, 2.24) for x in (-.84, 0, .84)], [(x, 1.705, 1.805) for x in (-.89, 0, .89)], [(x, 2.03, 1.395) for x in (-.93, 0, .93)]], smooth=60, thick=.02)
box('black', (1.96, .16, .26), (0, 2.66, .50), bevel=.05, steps=3)
box('black', (1.94, .12, .20), (0, -2.68, .46), bevel=.04)
prism('black', [(-.55, .70), (-.60, .90), (.60, .90), (.55, .70)], 2.66, 2.735, axis='y', bevel=.01)
plates(2.75, -2.75, .52, .62)

into('truck')  # a tractor with a long trailer, 13 m
cab = [(4.25, .75), (4.25, 3.35), (4.45, 3.72), (5.3, 3.62), (6.05, 3.22), (6.36, 2.1), (6.46, 1.3), (6.46, .45), (5.95, .40), (5.85, .75)]
prism('paint', cab, -1.23, 1.23, axis='x', bevel=.10, steps=4, smooth=40)
grid('glass', [[(x, 6.15, 3.00) for x in (-1.08, 0, 1.08)], [(x, 6.42, 2.00) for x in (-1.14, 0, 1.14)]], thick=.03, smooth=60)
box('black', (2.1, .22, .07), (0, 6.15, 3.13), turn=Matrix.Rotation(.3, 4, 'X'), bevel=.02)
for z in (.98, 1.18, 1.38, 1.58):
    box('black', (1.9, .05, .13), (0, 6.465 - max(0, z - 1.3) * .12, z), bevel=.02)
box('grey', (2.48, .24, .42), (0, 6.42, .58), bevel=.06, steps=3)
for s in (-1, 1):
    box('lens', (.50, .06, .20), (s * .90, 6.53, .66), bevel=.03)
    box('front', (.34, .03, .09), (s * .92, 6.56, .67), bevel=.01)
    prism('glass', [(5.02, 2.02), (5.02, 2.90), (5.78, 2.90), (6.12, 2.02)], *sorted((s * 1.20, s * 1.238)), axis='x', bevel=.01)
    box('black', (.01, .012, 2.2), (s * 1.230, 4.95, 1.9))
    box('black', (.22, .14, .62), (s * 1.42, 6.16, 2.45), bevel=.04)
    box('black', (.24, .05, .05), (s * 1.28, 6.16, 2.72))
    box('grey', (.12, 2.0, .62), (s * 1.16, 3.2, .78), bevel=.03)
    rod('steel', (s * .95, 3.05, .78), (s * .95, 4.15, .78), .33, sides=28)
    for f in (5.35, 2.35):
        wheel(s * (1.12 if f > 5 else 1.0), f, .50, .30, .30 if f > 5 else .52, True)
        if f > 5:
            spin('black', [(.58, s * 1.236), (.0005, s * 1.236)], (0, f, .50), 'x', 40, False)
    for f in (-3.55, -4.85, -5.95):
        wheel(s * 1.06, f, .50, .30, .36, True)
    box('grey', (.05, 4.6, .55), (s * 1.20, -.35, .82), bevel=.01)
    box('dark red', (.46, .05, .14), (s * .90, -6.50, 1.0), bevel=.01)
    box('tail', (.30, .05, .09), (s * .96, -6.515, 1.0), bevel=.01)
    for i in range(5):
        box('orange', (.012, .09, .045), (s * 1.262, 2.2 - 2 * i, 1.16))
    for i in range(12):  # the straps of the curtain
        box('grey', (.012, .05, 2.5), (s * 1.252, 3.1 - .82 * i, 2.55))
box('curtain', (2.5, 9.9, 2.72), (0, -1.5, 2.56))
box('box', (2.53, 9.95, .12), (0, -1.5, 3.93), bevel=.02)
box('box', (2.53, 9.95, .16), (0, -1.5, 1.18), bevel=.02)
for s in (-1, 1):
    box('box', (.10, .10, 2.8), (s * 1.22, -6.43, 2.56))
    box('box', (1.18, .05, 2.60), (s * .61, -6.47, 2.55), bevel=.01)
    for x in (.25, .95):
        rod('steel', (s * x, -6.51, 1.25), (s * x, -6.51, 3.85), .018, sides=8)
box('black', (1.0, 12, .30), (0, -.3, .88))
box('grey', (2.4, .08, .14), (0, -6.42, .55), bevel=.01)
plates(6.56, -6.53, .42, .78)

if '--photo' in sys.argv:
    out = sys.argv[sys.argv.index('--photo') + 1]
    photo(out + '/c1.png', ['saloon'], (4.6, 5.2, 1.7), (0, .1, .62), lens=52)
    photo(out + '/c2.png', ['saloon'], (4.4, -5.6, 1.9), (0, -.1, .62), lens=52)
    photo(out + '/c3.png', ['estate'], (6.6, -2.8, 1.5), (0, 0, .65), lens=52)
    photo(out + '/c4.png', ['family'], (5.2, 5.0, 1.9), (0, 0, .75), lens=52)
    photo(out + '/c5.png', ['van'], (5.6, 6.4, 2.1), (0, 0, 1.1), lens=50)
    photo(out + '/c6.png', ['truck'], (11, 14, 3.4), (0, .5, 1.8), lens=48)
else:
    save('cars')
