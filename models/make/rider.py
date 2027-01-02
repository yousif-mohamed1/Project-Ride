"""The rider, in pieces that the game moves. Every piece starts at its joint (0, 0, 0) and reaches up along z to the
next joint. y is the side a knee or the chest points to. Lengths: upper arm 0.31, forearm 0.30, thigh and shin 0.42,
back 0.46 m. They belong to game/world/motorcycle.cpp.

He wears a racing suit. The leather folds where he bends, and every panel is sewn on: it follows the body below it."""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import kit
from kit import *
from bisect import bisect_right
from mathutils import noise

LEATHER = dict(surface='leather', size=.085, bump=.0007)
for name, color, rough, metal, coat, more in (
        ('suit', (.017, .018, .021), .50, 0, 0, LEATHER), ('suit red', (.40, .012, .014), .44, 0, 0, LEATHER),
        ('suit white', (.62, .63, .64), .46, 0, 0, LEATHER), ('perforated', (.021, .022, .025), .58, 0, 0, dict(surface='perforated', size=.055, bump=.0008)),
        ('stretch', (.020, .021, .024), .88, 0, 0, dict(surface='stretch', size=.07, bump=.0016)),
        ('armor', (.022, .023, .026), .30, 0, .6, {}), ('carbon', (.030, .031, .034), .34, .1, 1, dict(surface='carbon', size=.05, bump=.0)),
        ('titanium', (.42, .43, .45), .30, .9, 0, {}), ('glove', (.014, .014, .016), .58, 0, 0, LEATHER),
        ('seam', (.006, .006, .007), .7, 0, 0, {}), ('thread', (.30, .30, .31), .8, 0, 0, {}),
        ('shell', (.72, .74, .77), .22, 0, 1, {}), ('shell red', (.50, .012, .015), .22, 0, 1, {}), ('shell black', (.012, .013, .015), .25, 0, 1, {}),
        ('visor', (.006, .008, .012), .05, .2, 1, {}), ('vent', (.008, .008, .009), .6, 0, 0, {}), ('sole', (.02, .02, .021), .9, 0, 0, {})):
    material(name, color, rough, metal, coat, **more)


def bump(x, middle, wide):
    """A soft hill: 1 in the middle, 0 from "wide" away on."""
    d = abs(x - middle) / wide
    return 0 if d >= 1 else (1 - d * d) ** 2


def around(a, b):
    """How far two places around a limb are apart, in turns."""
    return abs((a - b + .5) % 1 - .5)


class Limb:
    """Rings along z: {z, half width, reach to the front, reach to the back, how far its middle moves to the front}.
    folds: a function of the place around it and of z, in metres. turn: lays the limb down, for a foot."""
    def __init__(self, rings, folds=None, turn=None):
        self.a = curve([Vector(r[:3]) for r in rings], 10)
        self.b = curve([Vector((r[3], r[4] if len(r) > 4 else 0, r[5] if len(r) > 5 else 1)) for r in rings], 10)
        self.z = [p.x for p in self.a]
        self.folds, self.turn = folds, turn

    def ring(self, a, i, out=0):
        n = len(self.a) - 1
        k = min(max(int(i), 0), n - 1)
        z, w, front = self.a[k].lerp(self.a[k + 1], i - k)
        back, shift, round_ = self.b[k].lerp(self.b[k + 1], i - k)
        s, c = math.sin(2 * math.pi * a), math.cos(2 * math.pi * a)
        if self.folds:
            out += self.folds(a % 1, z)
        p = Vector(((w + out) * math.copysign(abs(s) ** round_, s), shift + ((front if c > 0 else back) + out) * math.copysign(abs(c) ** round_, c), z))
        return self.turn @ p if self.turn else p

    def at(self, a, z, out=0):
        k = min(max(bisect_right(self.z, z) - 1, 0), len(self.z) - 2)
        return self.ring(a, k + (z - self.z[k]) / max(self.z[k + 1] - self.z[k], 1e-6), out)

    def skin(self, mat, sides=36, steps=40):
        n = len(self.a) - 1
        return grid(mat, [[self.ring(k / sides, n * i / steps) for k in range(sides)] for i in range(steps + 1)], closed=True, caps=True, smooth=80)

    def panel(self, mat, left, right, out=.0028, steps=(14, 22), edge=.10, sewn=True, hollow=0):
        """A piece of leather sewn on, between two lines of {around, z}. Its edges go down into the seam.
        hollow: it is deeper in the middle than at its edges, for the holes of vents."""
        (n, m), rows = steps, []
        left, right = [[Vector(p) for p in side] for side in (left, right)]
        low = edge * max(1, m / n * .6)
        for j in range(m + 1):
            v = j / m
            a, b = bent(left, v), bent(right, v)
            row = []
            for i in range(n + 1):
                u = i / n
                p = a.lerp(b, u)
                high = min(1, min(u, 1 - u) / edge, min(v, 1 - v) / low)
                high = math.sin(high * math.pi / 2)
                row.append(self.at(p.x, p.y, -.0012 + (out + .0012) * high - hollow * bump(u, .5, .5) * bump(v, .5, .5)))
            rows.append(row)
        thing = grid(mat, rows, smooth=75)
        f = thing.data.polygons[len(thing.data.polygons) // 2 + n // 2]
        u, v = bent(left, .5).lerp(bent(right, .5), .5)
        if f.normal.dot(self.at(u, v, .02) - self.at(u, v)) < 0:
            thing.data.flip_normals()
        if sewn:
            for inset, r, mat2, lift in ((0, .0013, 'seam', .0004), (.055, .00055, 'thread', out)):
                line = []
                for j in range(0, m + 1):
                    v = inset + (1 - 2 * inset) * j / m
                    line.append(bent(left, v).lerp(bent(right, v), inset))
                for i in range(1, n):
                    line.append(bent(left, 1 - inset).lerp(bent(right, 1 - inset), inset + (1 - 2 * inset) * i / n))
                for j in range(m, -1, -1):
                    v = inset + (1 - 2 * inset) * j / m
                    line.append(bent(left, v).lerp(bent(right, v), 1 - inset))
                for i in range(n - 1, 0, -1):
                    line.append(bent(left, inset).lerp(bent(right, inset), inset + (1 - 2 * inset) * i / n))
                cord(mat2, [self.at(p.x, p.y, lift) for p in line], r)
        return thing

    def line(self, mat, points, r=.0013, out=.0004, steps=6):
        cord(mat, [self.at(p.x, p.y, out) for p in curve([Vector((*p, 0)) for p in points], steps)], r, False)

    def belt(self, mat, z, wide=.02, out=.0015, sides=40):
        grid(mat, [[self.at(k / sides, z + d, out * e - .0008 * (1 - e)) for k in range(sides)] for d, e in ((-wide / 2, 0), (-wide * .36, 1), (wide * .36, 1), (wide / 2, 0))], closed=True, smooth=60)

    def write(self, mat, text, a, z, high, out=.0035, turn=0, wide=.30):
        """Letters on the leather. a, z: their middle. wide: how many metres one turn around it is here."""
        words = bpy.data.curves.new('words', 'FONT')
        words.body, words.size, words.align_x, words.align_y, words.resolution_u = text, high * 1.4, 'CENTER', 'CENTER', 3
        thing = bpy.data.objects.new('words', words)
        bpy.context.scene.collection.objects.link(thing)
        bpy.context.view_layer.update()
        mesh = bpy.data.meshes.new_from_object(thing.evaluated_get(bpy.context.evaluated_depsgraph_get()))
        bpy.data.objects.remove(thing)
        bm = bmesh.new()
        bm.from_mesh(mesh)
        bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=.0002)
        bmesh.ops.triangulate(bm, faces=bm.faces)
        for _ in range(3):
            long_ = [e for e in bm.edges if e.calc_length() > .012]
            if long_:
                bmesh.ops.subdivide_edges(bm, edges=long_, cuts=1)
                bmesh.ops.triangulate(bm, faces=bm.faces)
        c, s = math.cos(turn), math.sin(turn)
        for v in bm.verts:
            x, y = v.co.x * 1.15, v.co.y
            v.co = self.at(a - (x * c - y * s) / wide, z + x * s + y * c, out)
        thing = put(bm, mat, 'words')
        thing.data.polygons.foreach_set('use_smooth', [True] * len(thing.data.polygons))
        f = max(thing.data.polygons, key=lambda q: q.area)
        if f.normal.dot(self.at(a, z, .02) - self.at(a, z)) < 0:
            thing.data.flip_normals()


def cord(mat, line, r, closed=True):
    """A thin thread along points that are close together."""
    rows, n, side = [], len(line), None
    for i, p in enumerate(line):
        way = line[(i + 1) % n if closed else min(i + 1, n - 1)] - line[i - 1 if closed else max(i - 1, 0)]
        if way.length < 1e-6:
            continue
        way.normalize()
        side = (side - way * side.dot(way)).normalized() if side else way.orthogonal().normalized()
        other = way.cross(side)
        rows.append([p + (side * math.cos(q) + other * math.sin(q)) * r for q in (0, math.pi / 2, math.pi, math.pi * 1.5)])
    if closed:
        rows.append(rows[0])
    return grid(mat, rows, closed=True, smooth=180)


def creases(*places, loose=.0034, seed=0, big=15):
    """Folds of leather. places: {around, z, how wide around, how far along, how deep, metres from fold to fold, slant}."""
    def folds(a, z):
        s, c = math.sin(2 * math.pi * a), math.cos(2 * math.pi * a)
        # The leather hangs a little loose everywhere.
        out = loose * (noise.noise(Vector((s * 1.3 + seed, c * 1.3, z * big))) + .7 * noise.noise(Vector((s * 2.6 + seed, c * 2.6 + z * 9, z * big * 2.4 + 5))))
        for where, middle, wide, long, deep, gap, slant in places:
            part = bump(around(a, where), 0, wide) * bump(z, middle, long)
            if part > 0:
                off = (a - where + .5) % 1 - .5
                wave = z / gap + slant * off + .35 * noise.noise(Vector((off * 7 + seed, z * 14, seed))) + .12 * math.cos(off * 9)
                out += part * deep * 1.45 * (abs(math.sin(math.pi * wave)) ** .8 - .55)  # round on top, sharp below
        return out
    return folds


def two(name, make):
    """The same piece for the right and, mirrored, for the left."""
    into(name + ' right')
    kit.group['shade'] = .07
    make()
    things = list(kit.group.objects)
    into(name + ' left')
    kit.group['shade'] = .07
    for t in things:
        copy = t.copy()
        copy.data = t.data.copy()
        copy.data.transform(Matrix.Scale(-1, 4, (1, 0, 0)))
        copy.data.flip_normals()
        kit.group.objects.link(copy)


# --- From the hips to between the shoulders. He leans forward, so his back is long and round. ---
into('torso')
kit.group['shade'] = .09
belly = creases((0, .10, .26, .17, .0075, .046, .5), (.25, .13, .15, .12, .004, .040, 1.2), (.75, .13, .15, .12, .004, .040, -1.2),
                (.19, .40, .12, .10, .005, .034, 4), (.81, .40, .12, .10, .005, .034, -4), loose=.0046, seed=3, big=11)


def body(a, z):
    out = belly(a, z)
    for side in (-1, 1):
        out += .017 * bump(around(a, .5 + side * .085), 0, .105) * bump(z, -.045, .115)     # what he sits on
        out += .010 * bump(around(a, .5 + side * .115), 0, .11) * bump(z, .385, .12)         # shoulder blades
        out += .008 * bump(around(a, side * .09), 0, .10) * bump(z, .36, .10)                # chest
        out += .006 * bump(around(a, .5 + side * .055), 0, .05) * bump(z, .16, .20)          # the long muscles of the back
    return out - .006 * bump(around(a, .5), 0, .035) * bump(z, .14, .26)                      # his spine between them


back = Limb([(-.16, .040, .035, .045, .02, .9), (-.135, .115, .080, .100, .012, .86), (-.08, .166, .104, .122, .004, .84), (-.02, .172, .112, .124, 0, .84), (.05, .156, .112, .112, 0, .84),
             (.13, .145, .104, .102, -.004, .85), (.22, .157, .108, .110, -.010, .85), (.32, .182, .117, .122, -.016, .84), (.40, .197, .112, .124, -.020, .82), (.455, .193, .098, .116, -.022, .82),
             (.50, .160, .078, .100, -.026, .86), (.535, .104, .062, .078, -.040, .92), (.57, .072, .056, .062, -.060, 1), (.61, .064, .054, .058, -.082, 1)], body)
back.skin('suit', 84, 96)
for s in (-1, 1):
    at = lambda a: .5 + s * a
    front = lambda a: s * a
    def wing(mat, inner, outer, **more):
        l, r = [(at(a), z) for a, z in inner], [(at(a), z) for a, z in outer]
        return back.panel(mat, *((l, r) if s > 0 else (r, l)), **more)
    def chest_piece(mat, inner, outer, **more):
        l, r = [(front(a), z) for a, z in inner], [(front(a), z) for a, z in outer]
        return back.panel(mat, *((l, r) if s > 0 else (r, l)), **more)
    wing('suit red', [(.045, .245), (.060, .33), (.062, .42), (.050, .505)], [(.16, .300), (.225, .36), (.235, .42), (.20, .490)], steps=(18, 22))    # over the shoulder blade
    wing('suit white', [(.040, .150), (.050, .19), (.055, .225), (.058, .240)], [(.085, .190), (.145, .235), (.18, .262), (.195, .300)], steps=(14, 14))  # a stripe under it
    wing('perforated', [(.050, -.005), (.045, .04), (.045, .09), (.042, .135)], [(.135, .025), (.14, .08), (.15, .15), (.19, .235)], steps=(16, 18))
    wing('suit red', [(.150, .030), (.158, .09), (.170, .16), (.200, .245)], [(.215, .035), (.222, .09), (.230, .16), (.240, .285)], steps=(10, 20))     # down his side
    wing('suit white', [(.050, -.100), (.055, -.075), (.060, -.045), (.060, -.025)], [(.145, -.105), (.165, -.080), (.175, -.040), (.170, -.005)], steps=(14, 12))   # the seat
    wing('stretch', [(.205, -.09), (.215, -.05), (.222, -.01), (.222, .020)], [(.295, -.09), (.285, -.05), (.275, -.01), (.270, .020)], steps=(12, 12), sewn=False)
    chest_piece('perforated', [(.030, .19), (.028, .26), (.028, .34), (.034, .43)], [(.155, .20), (.165, .28), (.160, .36), (.125, .45)], steps=(16, 20))
    chest_piece('suit red', [(.040, .445), (.055, .462), (.075, .475), (.10, .485)], [(.135, .385), (.185, .400), (.225, .430), (.235, .470)], steps=(14, 14))
    chest_piece('suit white', [(.170, .20), (.180, .25), (.186, .30), (.182, .36)], [(.205, .20), (.222, .25), (.232, .30), (.222, .375)], steps=(8, 18))
    chest_piece('suit white', [(.032, .035), (.032, .07), (.032, .11), (.032, .165)], [(.085, .03), (.11, .065), (.12, .11), (.105, .165)], steps=(12, 16))
# The stretch part over the small of his back, and the zip.
back.panel('stretch', [(.460, -.030), (.462, .03), (.462, .09), (.465, .150)], [(.540, -.030), (.538, .03), (.538, .09), (.535, .150)], out=.004, steps=(14, 20))
back.line('titanium', [(.004, .0), (.004, .15), (.004, .30), (.004, .47)], .0030, .0012)
back.line('seam', [(.016, -.02), (.016, .15), (.016, .30), (.016, .48)], .0016, .001)
back.line('seam', [(-.008, -.02), (-.008, .15), (-.008, .30), (-.008, .48)], .0016, .001)
back.belt('seam', .008, .010, .002, 64)
# The hump keeps the air calm behind his helmet.
rows = []
for z, wide, high in ((.150, .012, -.004), (.185, .046, .014), (.245, .066, .040), (.33, .076, .064), (.42, .076, .080), (.50, .066, .082), (.565, .050, .070), (.610, .030, .046), (.630, .008, .020)):
    base = -.118 if z < .46 else -.118 + (z - .46) * .46
    row = []
    for k in range(25):
        a = math.pi * (k / 24 - .5)
        keel = .006 * bump(a, 0, .5)
        row.append(Vector((wide * 1.06 * math.copysign(abs(math.sin(a)) ** .85, math.sin(a)), base + .012 - high * max(0, math.cos(a)) ** .62 - keel, z)))
    rows.append(row)
fine = [[bent([row[k] for row in rows], j / 44) for k in range(25)] for j in range(45)]
grid('suit red', fine, smooth=80)
out = lambda p, d: p + Vector((p.x * .6, -.07, 0)).normalized() * d
grid('suit white', [[out(p, .0018 if 0 < k < 6 else -.001) for k, p in enumerate(row[9:16])] for row in fine[6:38]], smooth=80)
for k in (9, 15):
    cord('seam', [out(row[k], .0006) for row in fine[6:38]], .0012, False)
for s in (-1, 1):  # two holes where the air gets in
    vent = [[out(fine[j][12 + s * k], .0022 if 5 < k < 9 and 27 < j < 34 else .0004) for k in (5, 6, 7, 8, 9)] for j in range(27, 35)]
    grid('vent', vent, smooth=80)
for k, j in ((3, 6), (21, 6)):
    cord('thread', [out(row[k], .0006) for row in fine[j:40]], .0006, False)


# --- Arms and legs, for the right side. ---
def upper_arm():
    arm = Limb([(-.072, .020, .020, .022, 0, .95), (-.058, .052, .048, .050, 0, .92), (-.02, .075, .068, .072, .002, .90), (.03, .076, .068, .070, .003, .90), (.10, .064, .062, .060, .004, .92), (.18, .056, .058, .054, .003, .93),
                (.26, .050, .050, .050, 0, .93), (.31, .050, .046, .050, 0, .93), (.345, .040, .036, .040, 0, .95), (.365, .012, .012, .012)],
               creases((0, .265, .24, .085, .0065, .026, .8), (.75, .05, .17, .07, .004, .026, 1.5), (.25, .19, .22, .07, .0022, .040, 2.5), seed=11))
    arm.skin('suit', 44, 60)
    arm.panel('suit red', [(.03, .045), (.045, .09), (.06, .14), (.10, .200)], [(.455, .050), (.45, .10), (.43, .15), (.38, .215)], steps=(20, 18))
    arm.panel('suit white', [(.105, .215), (.12, .228), (.135, .240), (.15, .250)], [(.375, .230), (.37, .243), (.36, .255), (.345, .265)], steps=(16, 8), edge=.12)
    arm.panel('stretch', [(.60, .05), (.60, .12), (.60, .19), (.61, .27)], [(.90, .05), (.90, .12), (.90, .19), (.89, .27)], out=.002, steps=(14, 24))
    arm.panel('carbon', [(.12, -.035), (.09, -.01), (.10, .02), (.15, .055)], [(.38, -.035), (.42, -.01), (.41, .02), (.35, .060)], out=.0095, steps=(18, 16), edge=.16, sewn=False)
    arm.panel('titanium', [(.18, -.020), (.165, 0), (.175, .02), (.205, .038)], [(.32, -.020), (.335, 0), (.33, .02), (.295, .040)], out=.0125, steps=(12, 12), edge=.14, sewn=False)


def forearm():
    arm = Limb([(-.058, .014, .014, .016), (-.040, .038, .034, .040, 0, .95), (-.005, .050, .047, .051, 0, .92), (.05, .053, .050, .050, .002, .92), (.11, .050, .047, .046, .002, .93), (.18, .042, .040, .040, 0, .94), (.25, .037, .036, .036), (.30, .035, .034, .034), (.315, .026, .026, .026)],
               creases((0, .045, .24, .06, .0060, .024, -.8), (.0, .235, .45, .05, .0024, .020, .6), (.25, .13, .2, .07, .0018, .034, -2.5), seed=17))
    arm.skin('suit', 40, 52)
    arm.panel('carbon', [(.36, -.030), (.335, 0), (.345, .035), (.40, .075)], [(.64, -.030), (.665, 0), (.655, .035), (.60, .075)], out=.0100, steps=(18, 16), edge=.16, sewn=False)   # on the elbow
    arm.panel('titanium', [(.42, -.018), (.405, .005), (.415, .03), (.445, .052)], [(.58, -.018), (.595, .005), (.585, .03), (.555, .052)], out=.0130, steps=(10, 12), edge=.14, sewn=False)
    arm.panel('suit red', [(.06, .070), (.05, .12), (.06, .17), (.09, .225)], [(.36, .060), (.385, .12), (.385, .17), (.35, .235)], steps=(16, 20))
    arm.panel('suit white', [(.15, .095), (.145, .13), (.155, .17), (.18, .205)], [(.215, .090), (.225, .13), (.24, .17), (.255, .215)], out=.0045, steps=(8, 16))
    arm.panel('stretch', [(.66, .06), (.66, .11), (.66, .16), (.68, .22)], [(.90, .06), (.90, .11), (.90, .16), (.88, .22)], out=.002, steps=(12, 18))


def thigh():
    leg = Limb([(-.105, .025, .025, .030), (-.085, .075, .070, .078, 0, .95), (-.03, .106, .096, .106, 0, .92), (.04, .107, .099, .104, .002, .90), (.13, .094, .095, .092, .005, .90), (.23, .080, .085, .078, .005, .91), (.33, .068, .070, .066, .002, .92), (.40, .064, .064, .062, 0, .92),
                (.45, .054, .056, .052, 0, .94), (.475, .036, .040, .036), (.49, .010, .012, .010)],
               creases((0, .015, .26, .10, .0085, .040, .9), (.5, .365, .26, .09, .0070, .030, .8), (.25, .30, .18, .09, .0030, .036, 2.2), (.78, .16, .16, .14, .0030, .050, -2), loose=.0042, seed=23, big=12))
    leg.skin('suit', 52, 68)
    leg.panel('suit red', [(.04, .075), (.045, .14), (.06, .21), (.10, .290)], [(.33, .050), (.35, .13), (.345, .21), (.29, .310)], steps=(20, 24))
    leg.panel('suit white', [(.115, .100), (.125, .15), (.14, .20), (.165, .255)], [(.175, .085), (.20, .15), (.222, .20), (.235, .270)], out=.0050, steps=(10, 20))
    leg.panel('perforated', [(.88, .09), (.885, .16), (.90, .23), (.93, .30)], [(1.025, .075), (1.03, .14), (1.045, .22), (1.07, .31)], steps=(14, 20))
    leg.panel('stretch', [(.58, .03), (.58, .12), (.59, .21), (.61, .30)], [(.84, .03), (.84, .12), (.84, .21), (.86, .30)], out=.0022, steps=(16, 26))
    leg.panel('suit', [(.09, -.040), (.07, -.015), (.08, .015), (.12, .045)], [(.39, -.045), (.415, -.015), (.405, .015), (.36, .040)], out=.0095, steps=(16, 14), edge=.2)   # the hip
    # Ribs that stretch over the bent knee.
    leg.panel('stretch', [(-.20, .325), (-.20, .35), (-.20, .38), (-.19, .405)], [(.20, .325), (.20, .35), (.20, .38), (.19, .405)], out=.0060, steps=(24, 14))


def shin():
    leg = Limb([(-.068, .016, .020, .016), (-.050, .046, .052, .044, .002, .95), (-.005, .064, .070, .060, .004, .90), (.05, .063, .065, .066, .002, .90), (.11, .062, .058, .074, -.002, .92), (.17, .058, .053, .072, -.003, .93), (.25, .049, .047, .058, 0, .95), (.34, .043, .043, .047), (.42, .041, .043, .045), (.44, .034, .036, .038)],
               creases((.5, .045, .26, .08, .0070, .028, -.8), (.5, .20, .3, .08, .0026, .034, 1.5), seed=29))
    leg.skin('suit', 44, 60)
    leg.panel('carbon', [(-.15, -.030), (-.165, 0), (-.155, .04), (-.10, .095)], [(.13, -.030), (.145, 0), (.135, .04), (.09, .095)], out=.0110, steps=(20, 20), edge=.16, sewn=False)    # the knee
    leg.panel('titanium', [(-.085, .010), (-.09, .025), (-.08, .04), (-.055, .065)], [(.065, .010), (.07, .025), (.06, .04), (.045, .065)], out=.0140, steps=(12, 10), edge=.16, sewn=False)
    leg.panel('suit red', [(-.14, .115), (-.145, .15), (-.14, .19), (-.12, .240)], [(.14, .115), (.145, .15), (.14, .19), (.12, .240)], steps=(18, 16))
    leg.panel('suit white', [(-.055, .125), (-.05, .15), (-.045, .19), (-.035, .230)], [(.055, .125), (.05, .15), (.045, .19), (.035, .230)], out=.0045, steps=(8, 14))
    # The slider, on the outside of the knee, scratched by many corners.
    leg.panel('seam', [(.145, -.020), (.14, .01), (.14, .06), (.16, .105)], [(.375, -.020), (.385, .01), (.38, .06), (.35, .110)], out=.0070, steps=(16, 18), edge=.14, sewn=False)
    leg.panel('shell red', [(.175, -.005), (.165, .02), (.168, .06), (.19, .088)], [(.345, -.005), (.355, .02), (.352, .06), (.325, .092)], out=.0270, steps=(18, 18), edge=.30, sewn=False)


def finger(mat, points, sizes):
    """Thicker at its joints, and folded on the inside."""
    line = curve([Vector(p) for p in points], 7)
    size = [v.x for v in curve([Vector((s, 0, 0)) for s in sizes], 7)]
    rows, side = [], Vector((1, 0, 0))
    for i, p in enumerate(line):
        way = (line[min(i + 1, len(line) - 1)] - line[max(i - 1, 0)]).normalized()
        across = (side - way * side.dot(way)).normalized()
        up = way.cross(across)
        t = i / (len(line) - 1)
        joint = max(bump(t, .40, .09), bump(t, .68, .08))
        row = []
        for k in range(14):
            a = 2 * math.pi * k / 14
            r = size[i] * (1 + .10 * joint - .07 * bump(t, .54, .08)) + .0007 * math.sin(t * 90) * joint
            row.append(p + (across * math.cos(a) * 1.02 + up * math.sin(a) * .96) * r)
        rows.append(row)
    return grid(mat, rows, closed=True, caps=True, smooth=80)


def hand():
    """The wrist is at 0, the bar goes along x at y = 0.01, z = 0.075, and the fingers go round it."""
    cuff = Limb([(-.104, .035, .033, .034, 0, .92), (-.100, .046, .043, .046, 0, .92), (-.075, .050, .046, .049, 0, .92), (-.04, .047, .043, .046, 0, .92), (-.012, .038, .033, .036, 0, .92), (.006, .037, .028, .032, 0, .92)],
                creases((0, -.02, .5, .03, .0022, .012, .3), seed=37))
    cuff.skin('glove', 36, 26)
    cuff.belt('suit red', -.088, .014, .0024)
    cuff.belt('seam', -.080, .004, .0016)
    cuff.belt('stretch', -.018, .018, .0022)
    cuff.panel('carbon', [(.40, -.078), (.39, -.065), (.395, -.05), (.42, -.034)], [(.60, -.078), (.61, -.065), (.605, -.05), (.58, -.034)], out=.0060, steps=(14, 12), edge=.18, sewn=False)
    cuff.panel('suit white', [(.16, -.072), (.155, -.06), (.16, -.05), (.18, -.038)], [(.36, -.072), (.365, -.06), (.36, -.05), (.34, -.038)], out=.0026, steps=(10, 8))
    cuff.panel('seam', [(.64, -.066), (.64, -.06), (.64, -.054), (.64, -.046)], [(.98, -.066), (.98, -.06), (.98, -.054), (.98, -.046)], out=.0040, steps=(14, 6), edge=.16, sewn=False)  # the strap
    rows = []  # the back of the hand and the palm
    for z, w, top, low, knob in ((-.010, .035, -.026, .024, 0), (.012, .040, -.029, .021, 0), (.034, .045, -.032, .004, 0), (.056, .048, -.034, -.009, .3), (.074, .048, -.0345, -.013, 1), (.088, .046, -.030, -.014, .6), (.096, .043, -.025, -.016, 0)):
        row = []
        for k in range(36):
            a = 2 * math.pi * k / 36
            s, c = math.sin(a), math.cos(a)
            x = w * math.copysign(abs(s) ** .6, s)
            y = (top + low) / 2 - (low - top) / 2 * math.copysign(abs(c) ** .7, c)
            if c > 0:  # the knuckles
                y -= knob * .0045 * max(0, math.cos((x + .034) / .0225 * 2 * math.pi))
            row.append(Vector((x, y, z)))
        rows.append(row)
    grid('glove', [[bent([r[k] for r in rows], j / 18) for k in range(36)] for j in range(19)], closed=True, caps=True, smooth=75)
    for i, x in enumerate((-.0345, -.0115, .0115, .0340)):
        size, long = (.0120, .0126, .0122, .0106)[i], (0, .0015, .0008, -.003)[i]
        finger('glove', [(x, -.022, .068), (x, -.022, .092 + long), (x, -.006, .1095 + long), (x, .016, .1095 + long), (x, .036, .094), (x, .041, .072), (x, .034, .057)],
               [size, size, size * .98, size * .96, size * .92, size * .88, size * .55])
        rows = []  # a hard shell on every finger
        for j in range(7):
            t = .17 + .13 * j / 6
            p = bent([Vector(q) for q in ((x, -.022, .068), (x, -.022, .092 + long), (x, -.006, .1095 + long), (x, .016, .1095 + long), (x, .036, .094))], t * 1.35)
            q = bent([Vector(q) for q in ((x, -.022, .068), (x, -.022, .092 + long), (x, -.006, .1095 + long), (x, .016, .1095 + long), (x, .036, .094))], t * 1.35 + .02)
            way = (q - p).normalized()
            up = way.cross(Vector((1, 0, 0))) * -1
            if up.y > 0 and up.z < 0:
                up = -up
            lift = .0040 * math.sin(math.pi * j / 6) ** .5
            rows.append([p + Vector((1, 0, 0)) * math.sin(b) * (size + .0002) + up * math.cos(b) * (size * .95 + lift * max(0, math.cos(b * 1.1))) for b in [1.15 * (k / 4 - 1) for k in range(9)]])
        grid('armor', rows, smooth=75)
    guard = []  # one shell over all knuckles
    for j in range(13):
        v = j / 12
        row = []
        for i in range(33):
            u = i / 32
            x = -.0465 + .0925 * u
            high = math.sin(math.pi / 2 * min(1, min(u, 1 - u) / .10, min(v, 1 - v) / .22))
            wave = .0030 * max(0, math.cos((x + .034) / .0225 * 2 * math.pi))
            row.append(Vector((x, -.0325 - .0085 * high - wave * high * bump(v, .62, .6) - .002 * bump(u, .5, .6), .046 + .040 * v - .006 * (2 * u - 1) ** 2)))
        guard.append(row)
    shell = grid('carbon', guard, smooth=75)
    if shell.data.polygons[200].normal.y > 0:
        shell.data.flip_normals()
    patch = []
    for j in range(9):
        z, row = .014 + .028 * j / 8, []
        for i in range(13):
            x = (-.026 + .052 * i / 12) * (1 + .25 * j / 8)
            high = math.sin(math.pi / 2 * min(1, min(i, 12 - i) / 1.5, min(j, 8 - j) / 1.5))
            flat = bent([Vector((v, 0)) for v in (-.0285, -.030, -.0315, -.0325)], j / 8).x
            row.append(Vector((x, flat + .010 * (abs(x) / .043) ** 3.2 - .0032 * high + .0012, z)))
        patch.append(row)
    thing = grid('suit red', patch, smooth=75)
    if thing.data.polygons[40].normal.y > 0:
        thing.data.flip_normals()
    finger('glove', [(-.030, .002, .018), (-.047, .012, .034), (-.055, .028, .054), (-.046, .040, .072), (-.026, .0435, .083)], [.0175, .0165, .0140, .0125, .0080])


def boot_leg():
    """The upper part of the boot, from the ankle up along the shin."""
    shaft = Limb([(-.055, .038, .048, .050, .005), (-.01, .044, .053, .052, .004, .92), (.05, .046, .051, .052, 0, .90), (.12, .052, .053, .060, -.003, .90), (.20, .060, .058, .070, -.005, .90), (.222, .061, .058, .070, -.005, .90), (.226, .052, .050, .060, -.005, .92)],
                 creases((0, .03, .5, .05, .0035, .017, .3), seed=41))
    shaft.skin('glove', 40, 34)
    shaft.panel('carbon', [(-.13, .075), (-.14, .11), (-.15, .15), (-.15, .205)], [(.13, .075), (.14, .11), (.15, .15), (.15, .205)], out=.0070, steps=(18, 18), edge=.14, sewn=False)
    shaft.panel('suit red', [(.18, .065), (.19, .11), (.19, .15), (.19, .205)], [(.33, .055), (.35, .11), (.35, .15), (.35, .205)], out=.0040, steps=(12, 16))
    shaft.panel('suit white', [(.23, .09), (.235, .12), (.235, .15), (.235, .19)], [(.285, .085), (.30, .12), (.30, .15), (.30, .19)], out=.0055, steps=(8, 12))
    shaft.panel('armor', [(.40, .0), (.39, .06), (.39, .12), (.40, .185)], [(.60, .0), (.61, .06), (.61, .12), (.60, .185)], out=.0090, steps=(14, 18), edge=.18, sewn=False)
    shaft.panel('stretch', [(-.22, .0), (-.22, .02), (-.22, .04), (-.20, .065)], [(.22, .0), (.22, .02), (.22, .04), (.20, .065)], out=.0045, steps=(20, 12))
    shaft.belt('seam', .214, .012, .0020)


def boot():
    """The ankle is at 0, the toes point to y."""
    lie = Matrix(((1, 0, 0, 0), (0, 0, 1, 0), (0, 1, 0, 0), (0, 0, 0, 1)))  # its rings stand along y: its "front" is up
    shape = [(-.088, .010, -.038, -.066, .8), (-.080, .028, -.010, -.084, .8), (-.060, .037, .016, -.090, .78), (-.02, .041, .030, -.091, .78), (.025, .041, .018, -.088, .78), (.07, .044, -.008, -.086, .74), (.115, .048, -.028, -.086, .70),
             (.155, .045, -.040, -.085, .70), (.183, .032, -.049, -.082, .74), (.198, .010, -.060, -.074, .8)]
    foot = Limb([(y, w, (top - low) / 2, (top - low) / 2, (top + low) / 2, k) for y, w, top, low, k in shape],
                creases((0, .060, .26, .050, .0055, .016, .3), seed=43), lie)
    foot.skin('glove', 40, 44)
    foot.panel('carbon', [(.14, .118), (.13, .14), (.13, .16), (.15, .184)], [(.34, .112), (.345, .14), (.34, .16), (.32, .184)], out=.0060, steps=(12, 12), edge=.18, sewn=False)
    foot.panel('titanium', [(.20, .100), (.19, .125), (.19, .15), (.20, .172)], [(.30, .096), (.315, .125), (.31, .15), (.29, .172)], out=.0125, steps=(10, 14), edge=.2, sewn=False)   # the toe slider
    foot.panel('suit red', [(.11, .0), (.10, .03), (.10, .06), (.11, .092)], [(.30, -.015), (.31, .02), (.31, .05), (.30, .082)], out=.0032, steps=(14, 14))
    foot.panel('suit white', [(.17, .005), (.165, .03), (.165, .05), (.17, .078)], [(.225, .0), (.23, .025), (.23, .045), (.225, .072)], out=.0048, steps=(8, 12))
    foot.panel('armor', [(.12, -.074), (.12, -.06), (.12, -.045), (.13, -.022)], [(.34, -.074), (.34, -.06), (.34, -.045), (.33, -.022)], out=.0065, steps=(12, 12), edge=.18, sewn=False)
    sole = [(-.036, -.076), (-.041, .0), (-.046, .08), (-.047, .13), (-.036, .178), (0, .200), (.036, .178), (.050, .13), (.050, .08), (.043, .0), (.038, -.076)]
    line = [p.xy for p in curve([Vector((*p, 0)) for p in sole], 5)]
    prism('sole', line, -.099, -.083, axis='z', bevel=.003, smooth=50)
    prism('sole', [(-.035, -.078), (-.039, -.018), (.041, -.018), (.037, -.078)], -.113, -.098, axis='z', bevel=.004, smooth=50)
    for k in range(9):
        box('sole', (.070 - .0028 * max(0, k - 5) ** 1.6, .008, .004), (.001, .045 + .016 * k, -.1005), bevel=.001, steps=1)


for name, make in (('upper arm', upper_arm), ('forearm', forearm), ('thigh', thigh), ('shin', shin), ('hand', hand), ('boot leg', boot_leg), ('boot', boot)):
    two(name, make)

# --- The helmet. Its middle is at 0, the eyes look to y. ---
into('helmet')
kit.group['shade'] = .05


def form(a, z):
    out, side = 0, around(a, 0)
    # A sharp line from the temple to the back, where the air leaves the shell, and a dent below it.
    edge = .018 + .030 * bump(side, .40, .20)
    out += .0045 * bump(side, .36, .16) * (bump(z, edge, .030) - .9 * bump(z, edge - .036, .034))
    out += .0050 * bump(side, .0, .05) * bump(z, -.085, .045)                     # the chin is pointed
    out -= .0040 * bump(side, .125, .07) * bump(z, -.085, .030)                   # and hollow on both sides of it
    out += .0035 * bump(side, 0, .035) * bump(z, .115, .07)                       # a low keel on top
    out -= .0026 * bump(side, .070, .035) * bump(z, .105, .05)
    return out


helmet = Limb([(-.150, .078, .112, .076, .012, .92), (-.143, .092, .130, .092, .010, .90), (-.118, .105, .144, .108, .006, .88), (-.085, .114, .150, .121, .003, .87), (-.045, .1215, .1475, .134, 0, .88), (.000, .1255, .139, .144, 0, .90), (.045, .1235, .1265, .148, 0, .92),
               (.080, .1130, .108, .141, 0, .94), (.108, .0930, .084, .120, 0, .96), (.128, .0660, .057, .088, 0, .98), (.140, .0380, .032, .052, 0, 1), (.1445, .0150, .012, .020, 0, 1), (.1452, .0008, .0008, .0008)], form)
helmet.skin('shell', 96, 100)
ring = lambda z, out_: [helmet.at(k / 64, z, out_) for k in range(64)]
grid('vent', [ring(-.140, .0006), ring(-.148, .0030), ring(-.152, -.004), [p * 1 + Vector((-p.x * .25, -p.y * .22, .03)) for p in ring(-.150, -.012)]], closed=True, smooth=80)


def sheet(mat, left, right, both_=True, **more):
    more.setdefault('sewn', False)
    more.setdefault('steps', (24, 12))
    helmet.panel(mat, left, right, **more)
    if both_:
        helmet.panel(mat, [(-a, z) for a, z in right], [(-a, z) for a, z in left], **more)


def eye(grow, a_most):
    """The opening: two lines from the left to the right."""
    low = [(a_most * k, -.040 - grow + .020 * abs(k) ** 2.2) for k in (-1, -.5, 0, .5, 1)]
    high = [(a_most * k, .062 + grow - .012 * abs(k) ** 2) for k in (-1, -.5, 0, .5, 1)]
    return low, high


for mat, grow, most, out_, edge in (('vent', .0055, .226, .0016, .05), ('visor', 0, .219, .0036, .045)):
    low, high = eye(grow, most)
    rows, n, m = [], 60, 20
    for j in range(m + 1):
        v = j / m
        row = []
        for i in range(n + 1):
            u = i / n
            p = bent([Vector(q) for q in low], u).lerp(bent([Vector(q) for q in high], u), v)
            # round corners
            e = max(0, (abs(2 * u - 1) - .90) / .10)
            middle = bent([Vector(q) for q in low], u).lerp(bent([Vector(q) for q in high], u), .5)
            p = middle.lerp(p, math.sqrt(max(0, 1 - e * e * .55)))
            k = math.sin(math.pi / 2 * min(1, min(u, 1 - u) / (edge * .5), min(v, 1 - v) / edge))
            # The visor is smooth: it does not follow the lines of the shell.
            row.append(helmet.at(p.x, p.y, -form(p.x % 1, p.y) - .002 + (out_ + .002) * k))
        rows.append(row)
    thing = grid(mat, rows, smooth=80)
    if thing.data.polygons[n * m // 2 + n // 2].normal.y < 0:
        thing.data.flip_normals()
cord('seam', [helmet.at(.214 * (k / 30 - 1), .0555 - .010 * abs(k / 30 - 1) ** 2, .0032 - form((.214 * (k / 30 - 1)) % 1, .055)) for k in range(61)], .0007, False)
for s in (-1, 1):  # what the visor turns on
    c, n = helmet.at(s * .242, .012, .001), (helmet.at(s * .242, .012, .01) - helmet.at(s * .242, .012)).normalized()
    turn_ = Matrix.Translation(c) @ n.to_track_quat('X', 'Z').to_matrix().to_4x4()
    thing = spin('shell black', [(.0005, -.004), (.021, -.004), (.021, .0016), (.0185, .0038), (.010, .0046), (.0005, .0048)], sides=40, closed=False, smooth=50)
    thing.data.transform(turn_)
    thing = box('titanium', (.0016, .020, .0036), (.0052, 0, 0), bevel=.0006)
    thing.data.transform(turn_)
# The colours: swept back from the chin, like the wind.
sheet('shell red', [(.085, -.128), (.14, -.118), (.20, -.102), (.262, -.060)], [(.055, -.060), (.14, -.066), (.215, -.040), (.300, .020)], out=.0010, steps=(14, 34), edge=.03)
sheet('shell red', [(.262, -.060), (.32, -.040), (.38, -.020), (.445, .020)], [(.300, .020), (.33, .040), (.38, .056), (.455, .062)], out=.0010, steps=(14, 26), edge=.03)
sheet('shell black', [(.275, -.082), (.33, -.062), (.39, -.042), (.450, -.008)], [(.268, -.068), (.32, -.048), (.38, -.028), (.448, .010)], out=.0012, steps=(6, 26), edge=.06)
sheet('shell red', [(-.045, .075), (-.055, .095), (-.085, .115), (-.16, .132)], [(.045, .075), (.055, .095), (.085, .115), (.16, .132)], False, out=.0010, steps=(16, 20), edge=.03)
sheet('shell black', [(.064, .075), (.076, .095), (.112, .115), (.20, .131)], [(.076, .075), (.090, .095), (.130, .114), (.222, .129)], out=.0011, steps=(5, 20), edge=.08)
# Air gets in at the chin and over the eyes, and out at the back.
sheet('vent', [(-.045, -.104), (-.046, -.098), (-.046, -.092), (-.042, -.084)], [(.045, -.104), (.046, -.098), (.046, -.092), (.042, -.084)], False, out=.0026, steps=(20, 10), edge=.1, hollow=.003)
sheet('shell black', [(-.034, -.099), (-.034, -.097), (-.034, -.094), (-.034, -.091)], [(.034, -.099), (.034, -.097), (.034, -.094), (.034, -.091)], False, out=.0042, steps=(16, 6), edge=.14)
sheet('vent', [(.098, -.100), (.102, -.094), (.106, -.088), (.112, -.080)], [(.165, -.092), (.160, -.084), (.155, -.078), (.145, -.072)], out=.0034, steps=(14, 8), edge=.12, hollow=.0015)
for k in (.045,):
    sheet('shell black', [(k, .082), (k + .004, .089), (k + .012, .096), (k + .026, .104)], [(k + .052, .078), (k + .060, .085), (k + .074, .092), (k + .096, .100)], out=.0062, steps=(14, 14), edge=.20)
    sheet('vent', [(k + .012, .0815), (k + .013, .083), (k + .014, .085), (k + .015, .087)], [(k + .043, .0790), (k + .045, .0805), (k + .047, .0825), (k + .049, .0845)], out=.0068, steps=(10, 5), edge=.14)
# The spoiler: a wing over the back of the shell, with a gap under it.
rows = []
for i in range(41):
    u = i / 40 * 2 - 1
    a = .5 + .135 * u
    end = (1 - abs(u) ** 3.2)
    row = []
    for z, out_ in ((.104, .0005), (.094, .0035), (.080, .0090), (.066, .0155), (.056, .0205), (.0525, .0205), (.056, .0172), (.066, .0110), (.076, .0048), (.083, .0005)):
        row.append(helmet.at(a, z - .012 * abs(u) ** 2, out_ * end + .0003))
    rows.append(row)
thing = grid('shell black', rows, smooth=60)
if min(thing.data.polygons, key=lambda f: (f.center - Vector((0, -.15, .085))).length).normal.z < 0:
    thing.data.flip_normals()
sheet('vent', [(.40, .018), (.41, .016), (.42, .014), (.43, .012)], [(.40, .030), (.415, .029), (.43, .028), (.445, .026)], out=.0020, steps=(5, 16), edge=.14, hollow=.002)
helmet.write('shell', 'RIDE', .5, -.050, .020, .0030, wide=.72)
helmet.write('shell', 'RIDE', .345, .012, .019, .0042, turn=-.20, wide=.80)
helmet.write('shell', 'RIDE', -.345, .012, .019, .0042, turn=.20, wide=.80)

if '--photo' in sys.argv:
    out = sys.argv[sys.argv.index('--photo') + 1]
    part = sys.argv[-1]
    # As he sits on the bike, seen from both sides.
    def along(a, b, back_):
        y = (b - a).normalized()
        z = (back_ - y * back_.dot(y)).normalized()
        return Matrix.Translation(a) @ Matrix((y.cross(z), -z, y)).transposed().to_4x4()
    def pose(name, m):
        for o in bpy.data.collections[name].objects:
            o.matrix_world = m @ o.matrix_world
    def joint(a, b, p, q, pole):
        line = (b - a).normalized()
        d = min((b - a).length, p + q - .001)
        x = (p * p - q * q + d * d) / (2 * d)
        return a + line * x + (pole - line * pole.dot(line)).normalized() * math.sqrt(max(0, p * p - x * x))
    hips, lean = Vector((0, -.38, .87)), .93
    spine = Vector((0, math.sin(lean), math.cos(lean)))
    chest, behind = hips + spine * .46, Vector((0, -math.cos(lean), math.sin(lean)))
    pose('torso', along(hips, chest, behind))
    pose('helmet', Matrix.Translation(chest + spine * .12 + Vector((0, 0, .15))))
    for s, name in ((1, 'right'), (-1, 'left')):
        shoulder, grip, hip, ankle = chest + Vector((s * .17, 0, 0)), Vector((s * .33, .46, .87)), hips + Vector((s * .1, .02, -.03)), Vector((s * .20, -.44, .42))
        elbow = joint(shoulder, grip + Vector((0, -.07, 0)), .31, .30, Vector((s * .9, -.35, -.7)))
        wrist = grip + (elbow - grip).normalized() * .07
        knee = joint(hip, ankle, .42, .42, Vector((s * .2, 1, .15)))
        outside = Vector((1, 0, 0)) + spine * (.6 * s)
        arm, leg = elbow - (shoulder + wrist) / 2 + behind * .03, (hip + ankle) / 2 - knee + behind * .03
        pose('upper arm ' + name, along(shoulder, elbow, Vector((outside.x, outside.y, outside.z)).cross(elbow - shoulder)))
        other = 'left' if s > 0 else 'right'
        pose('forearm ' + other, along(elbow, wrist, arm))
        pose('thigh ' + other, along(hip, knee, leg))
        pose('shin ' + other, along(knee, ankle, leg))
        pose('hand ' + name, along(wrist, grip, Vector((0, -.2, 1))))
        pose('boot leg ' + name, along(ankle, knee, Vector((0, -1, 0))))
        pose('boot ' + name, Matrix.Translation(ankle))
    show = [c.name for c in bpy.context.scene.collection.children]
    views = {'a': ((1.3, -2.9, 1.5), (0, -.05, .85), 62), 'b': ((2.3, 2.0, 1.25), (0, 0, .85), 58), 'c': ((.50, .98, 1.50), (0, .19, 1.30), 62), 'd': ((.62, .55, 1.35), (.30, .42, .86), 75), 'e': ((.42, -.75, 1.55), (0, .0, 1.20), 55), 'f': ((1.2, -.95, .62), (.2, -.30, .48), 62)}
    for k in (part if part in views else 'abcdef'):
        photo(f'{out}/r_{k}.png', show, *views[k][:2], lens=views[k][2], size=(800, 640))
else:
    save('rider')
