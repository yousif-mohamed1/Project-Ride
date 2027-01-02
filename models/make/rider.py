"""The rider, in pieces that the game moves. Every piece starts at its joint (0, 0, 0) and reaches up along z to the
next joint. y is the side a knee or the chest points to. Lengths: upper arm 0.31, forearm 0.30, thigh and shin 0.42,
back 0.46 m. They belong to game/world/motorcycle.cpp."""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import kit
from kit import *

for name, color, rough, metal, coat in (
        ('suit', (.014, .015, .018), .48, 0, .15), ('suit red', (.40, .012, .014), .42, 0, .2), ('suit white', (.62, .63, .64), .45, 0, .2),
        ('stretch', (.022, .023, .026), .85, 0, 0), ('armor', (.03, .031, .034), .35, 0, .5), ('titanium', (.42, .43, .45), .3, .9, 0),
        ('glove', (.012, .012, .014), .6, 0, 0), ('shell', (.72, .74, .77), .22, 0, 1), ('shell red', (.50, .012, .015), .22, 0, 1),
        ('visor', (.006, .008, .012), .05, .2, 1), ('vent', (.01, .01, .011), .5, 0, 0), ('sole', (.02, .02, .021), .9, 0, 0)):
    material(name, color, rough, metal, coat)


class Limb:
    """Rings along z: {z, half width, reach to the front, reach to the back, how far its middle moves to the front}."""
    def __init__(self, rings):
        self.line = curve([Vector(r[:3]) for r in rings], 8), curve([Vector((*r[3:], 0)) if len(r) > 4 else Vector((r[3], 0, 0)) for r in rings], 8)

    def at(self, a, t, out=0):
        """a: round it, 0 = front, 0.25 = right, 0.5 = back. t: from its start to its end."""
        n = len(self.line[0]) - 1
        i = min(int(t * n), n - 1)
        k = t * n - i
        z, w, front = self.line[0][i].lerp(self.line[0][i + 1], k)
        back, shift, _ = self.line[1][i].lerp(self.line[1][i + 1], k)
        s, c = math.sin(2 * math.pi * a), math.cos(2 * math.pi * a)
        return Vector(((w + out) * s, shift + ((front if c > 0 else back) + out) * c, z))

    def skin(self, mat, sides=36, steps=40):
        return grid(mat, [[self.at(k / sides, i / steps) for k in range(sides)] for i in range(steps + 1)], closed=True, caps=True, smooth=70)

    def pad(self, mat, a0, a1, t0, t1, out=.004, thick=.006, steps=(16, 14), round_=.35, smooth=60):
        """A piece of armour or leather on it, with round corners."""
        n, m = steps
        rows = []
        for j in range(m + 1):
            v = j / m
            edge = 1 - round_ * (1 - min(1, math.sqrt(max(0, 1 - (abs(2 * v - 1)) ** 4))) )
            row = []
            for i in range(n + 1):
                u = (i / n - .5) * edge + .5
                dome = (1 - (2 * u - 1) ** 4) * (1 - (2 * v - 1) ** 4)
                row.append(self.at(a0 + (a1 - a0) * u, t0 + (t1 - t0) * v, out * (.35 + .65 * dome)))
            rows.append(row)
        thing = grid(mat, rows, smooth=smooth)
        middle = thing.data.polygons[len(thing.data.polygons) // 2]
        if middle.normal.dot(self.at((a0 + a1) / 2, (t0 + t1) / 2, .01) - self.at((a0 + a1) / 2, (t0 + t1) / 2)) < 0:
            thing.data.flip_normals()
        if thick:
            s = thing.modifiers.new('thick', 'SOLIDIFY')
            s.thickness, s.offset = thick, -1
        return thing

    def seam(self, mat, a, t0, t1, r=.0022, out=.001):
        pipe(mat, [self.at(a + (k / 8 - .5) * 0, t0 + (t1 - t0) * k / 8, out) for k in range(9)], r, sides=6, steps=2)

    def band(self, mat, t, wide=.02, out=.0015):
        sides = 36
        grid(mat, [[self.at(k / sides, t + d, out * e) for k in range(sides)] for d, e in ((-wide / 2, 0), (-wide * .4, 1), (wide * .4, 1), (wide / 2, 0))], closed=True, smooth=60)


def two(name, make):
    """The same piece for the right and, mirrored, for the left."""
    into(name + ' right')
    make()
    things = list(kit.group.objects)
    into(name + ' left')
    for t in things:
        copy = t.copy()
        copy.data = t.data.copy()
        copy.data.transform(Matrix.Scale(-1, 4, (1, 0, 0)))
        copy.data.flip_normals()
        kit.group.objects.link(copy)


into('torso')  # from the hips to between the shoulders. His back is round and carries the hump
back = Limb([(-.15, .060, .045, .060, .01), (-.12, .125, .085, .105, .005), (-.05, .168, .108, .132, 0), (.04, .160, .112, .122, 0), (.14, .146, .104, .110, -.004), (.25, .160, .110, .120, -.010),
             (.35, .182, .118, .132, -.016), (.43, .188, .108, .132, -.020), (.49, .160, .080, .112, -.020), (.535, .090, .058, .070, -.034), (.57, .062, .054, .058, -.058), (.60, .056, .050, .054, -.080)])
back.skin('suit', 48, 64)
back.pad('suit red', .30, .44, .40, .84, .003, .004, (16, 20), .2)
back.pad('suit red', .56, .70, .40, .84, .003, .004, (16, 20), .2)
back.pad('suit white', .31, .39, .52, .80, .0055, .003, (10, 16), .4)
back.pad('suit white', .61, .69, .52, .80, .0055, .003, (10, 16), .4)
for side in (-1, 1):
    back.pad('stretch', side * .25 - .07, side * .25 + .07, .14, .56, .002, .003, (12, 20), .3)
    back.pad('suit white', side * .11 - .035, side * .11 + .035, .58, .80, .003, .003, (8, 12), .3)
    back.seam('armor', side * .17, .2, .82)
back.pad('armor', .455, .545, .16, .50, .006, .006, (12, 24), .2)  # the lower back
for k in range(6):
    back.pad('suit', .46, .54, .17 + .052 * k, .205 + .052 * k, .011, .004, (8, 4), .1)
back.seam('titanium', 0, .25, .86, .0035, .002)  # the zip
back.band('armor', .245, .018, .004)
rows = []  # the hump: starts on his shoulder blades and goes up behind the helmet
for z, wide, high in ((.16, .010, .002), (.20, .050, .020), (.27, .078, .050), (.36, .088, .078), (.45, .082, .092), (.53, .064, .086), (.585, .036, .066), (.605, .006, .046)):
    t = (z + .15) / .75
    base = -.118 if z < .48 else -.118 + (z - .48) * .42
    rows.append([Vector((wide * math.sin(a), base - high * max(0, math.cos(a)) ** .8 + .02 * (1 - math.cos(a)) * 0, z)) for a in [math.pi * (k / 16 - .5) for k in range(17)]])
hump = Surface([list(r) for r in rows])
fine = [[bent([bent([Vector(p) for p in row], k / 20) for row in rows], j / 28) for k in range(21)] for j in range(29)]
grid('suit red', fine, smooth=70)
grid('suit white', [[p + Vector((0, -.002, 0)) for p in row[8:13]] for row in fine[5:25]], smooth=70, thick=.002)


def upper_arm():
    arm = Limb([(-.065, .030, .030, .034), (-.045, .058, .055, .060), (0, .074, .068, .072), (.06, .066, .060, .064), (.15, .056, .054, .054), (.24, .050, .048, .048), (.31, .047, .046, .046), (.35, .036, .035, .036), (.37, .012, .012, .012)])
    arm.skin('suit')
    arm.pad('armor', .08, .44, .10, .42, .010, .010, (20, 16), .5)
    arm.pad('titanium', .18, .34, .17, .34, .014, .005, (12, 10), .6)
    arm.pad('suit red', .05, .47, .46, .60, .003, .003, (20, 8), .1)
    arm.pad('suit white', .07, .45, .63, .68, .003, .003, (20, 4), .1)
    arm.pad('stretch', .58, .92, .30, .90, .002, .002, (14, 20), .2)


def forearm():
    arm = Limb([(-.055, .016, .016, .016), (-.035, .040, .038, .040), (0, .049, .047, .049), (.06, .050, .048, .048), (.14, .045, .043, .043), (.22, .037, .036, .036), (.30, .032, .031, .031), (.315, .028, .027, .027)])
    arm.skin('suit')
    arm.pad('armor', .32, .68, .03, .34, .009, .009, (18, 16), .5)  # on the elbow
    arm.pad('titanium', .41, .59, .08, .26, .0125, .005, (12, 10), .6)
    arm.pad('suit red', .10, .42, .42, .80, .003, .003, (14, 14), .3)
    arm.pad('suit white', .16, .32, .50, .74, .005, .003, (10, 10), .4)


def thigh():
    leg = Limb([(-.10, .030, .030, .035), (-.07, .082, .078, .085), (0, .104, .096, .102), (.10, .094, .090, .092), (.22, .080, .080, .078), (.34, .067, .068, .066), (.42, .061, .064, .060), (.465, .045, .050, .045), (.49, .014, .016, .014)])
    leg.skin('suit', 40, 44)
    leg.pad('suit red', .05, .33, .24, .62, .003, .004, (18, 18), .3)
    leg.pad('suit white', .10, .22, .34, .60, .0055, .003, (10, 12), .4)
    leg.pad('stretch', .58, .86, .20, .92, .002, .002, (14, 24), .2)
    leg.pad('armor', .14, .36, .08, .26, .008, .008, (14, 12), .5)  # the hip
    for k in range(5):  # stretch folds above the knee
        leg.band('stretch', .74 + .028 * k, .020, .004)


def shin():
    leg = Limb([(-.065, .018, .022, .018), (-.045, .050, .056, .048), (0, .063, .068, .060), (.07, .061, .062, .066), (.15, .059, .056, .070), (.25, .050, .048, .058), (.34, .043, .043, .047), (.42, .041, .043, .045), (.44, .034, .036, .038)])
    leg.skin('suit', 36, 44)
    leg.pad('armor', -.14, .14, .03, .33, .011, .010, (18, 18), .5)  # the knee
    leg.pad('titanium', -.07, .07, .10, .25, .0145, .005, (10, 10), .6)
    leg.pad('suit red', -.13, .13, .36, .78, .003, .003, (16, 18), .3)
    leg.pad('suit white', -.05, .05, .42, .74, .005, .003, (8, 14), .4)
    # the slider, on the outside of the knee
    leg.pad('armor', .15, .36, .06, .34, .008, .008, (14, 14), .5)
    leg.pad('shell red', .18, .33, .09, .31, .030, .022, (12, 12), .7)


def hand():
    """The wrist is at 0, the bar goes along x at y = 0.01, z = 0.075, and the fingers go round it."""
    cuff = Limb([(-.085, .050, .047, .049), (-.05, .047, .043, .046), (-.01, .040, .034, .036), (.005, .038, .028, .032)])
    cuff.skin('glove', 30, 14)
    cuff.band('suit red', .12, .16, .002)
    cuff.pad('armor', .40, .60, .15, .9, .005, .004, (12, 12), .3)
    rows = []
    for z, w, top, low in ((-.005, .037, -.026, .024), (.02, .043, -.030, .018), (.045, .047, -.033, -.004), (.068, .047, -.034, -.012), (.085, .045, -.030, -.012)):
        rows.append([Vector((w * math.copysign(abs(math.sin(a)) ** .6, math.sin(a)), (top + low) / 2 - (low - top) / 2 * math.copysign(abs(math.cos(a)) ** .7, math.cos(a)), z)) for a in [2 * math.pi * k / 24 for k in range(24)]])
    grid('glove', rows, closed=True, caps=True, smooth=60)
    for i, x in enumerate((-.034, -.0115, .011, .0335)):
        size = (.0118, .0122, .0118, .0105)[i]
        pipe('glove', [(x, -.021, .070), (x, -.020, .094), (x, -.004, .1095), (x, .018, .1085), (x, .037, .092), (x, .040, .070), (x, .033, .057)], [size, size, size, size * .97, size * .93, size * .88, size * .6], sides=12, steps=4)
        rod('armor', (x, -.034, .082), (x, -.0385, .083), .010, .0075, sides=14)
        box('armor', (.015, .006, .018), (x, -.018, .113), turn=Matrix.Rotation(.75, 4, 'X'), bevel=.002, steps=2)
    box('armor', (.082, .009, .024), (0, -.036, .060), bevel=.004, steps=3, smooth=50)
    box('titanium', (.060, .004, .012), (0, -.0405, .060), bevel=.0015)
    box('suit red', (.050, .004, .022), (0, -.0335, .030), bevel=.0015)
    pipe('glove', [(-.032, .002, .020), (-.050, .016, .040), (-.054, .034, .062), (-.040, .041, .078), (-.024, .041, .084)], [.016, .0145, .0125, .0115, .008], sides=12)


def boot_leg():
    """The upper part of the boot, from the ankle up along the shin."""
    shaft = Limb([(-.055, .040, .050, .052, .005), (-.01, .043, .052, .050, .004), (.05, .045, .050, .050, 0), (.12, .050, .052, .056, -.002), (.20, .057, .056, .065, -.004), (.215, .054, .053, .062, -.004)])
    shaft.skin('glove', 32, 24)
    shaft.pad('armor', -.12, .12, .30, .95, .006, .005, (14, 16), .3)
    shaft.pad('suit red', .16, .34, .35, .90, .004, .004, (12, 14), .4)
    shaft.pad('armor', .40, .60, .06, .62, .008, .006, (12, 16), .4)
    for t in (.28, .30, .32):
        shaft.band('stretch', t, .012, .003)


def boot():
    """The ankle is at 0, the toes point to y."""
    rows = []
    for y, w, top, low in ((-.075, .020, -.030, -.082), (-.060, .035, .0, -.090), (-.02, .040, .022, -.092), (.03, .041, .012, -.088), (.08, .046, -.016, -.086), (.13, .048, -.034, -.086), (.170, .040, -.046, -.084), (.190, .020, -.056, -.078)):
        rows.append([Vector((w * math.copysign(abs(math.sin(a)) ** .65, math.sin(a)), y, (top + low) / 2 + (top - low) / 2 * math.copysign(abs(math.cos(a)) ** .75, math.cos(a)))) for a in [2 * math.pi * k / 28 for k in range(28)]])
    fine = [[bent([Vector(row[k]) for row in rows], j / 24) for k in range(28)] for j in range(25)]
    grid('glove', fine, closed=True, caps=True, smooth=60)
    sole = [(-.036, -.072), (-.040, .0), (-.046, .08), (-.046, .13), (-.034, .178), (0, .196), (.036, .178), (.050, .13), (.050, .08), (.042, .0), (.038, -.072)]
    prism('sole', sole, -.098, -.082, axis='z', bevel=.003, smooth=40)
    box('sole', (.074, .062, .014), (0, -.042, -.103), bevel=.003)
    box('titanium', (.010, .060, .018), (.050, .125, -.066), bevel=.004, steps=3, smooth=50)
    box('suit red', (.006, .075, .026), (.0425, .035, -.045), bevel=.002)
    box('suit white', (.004, .050, .010), (.0455, .035, -.045), bevel=.001)


for name, make in (('upper arm', upper_arm), ('forearm', forearm), ('thigh', thigh), ('shin', shin), ('hand', hand), ('boot leg', boot_leg), ('boot', boot)):
    two(name, make)

into('helmet')  # its middle is at 0, the eyes look to y
def head(a, e, out=0):
    """a: to the right of the nose, e: up. Both in radians."""
    c = Vector((math.cos(e) * math.sin(a), math.cos(e) * math.cos(a), math.sin(e)))
    low, front = max(0, -math.sin(e)), max(0, math.cos(a))
    p = Vector((c.x * (.126 - .018 * low * (1 - front)), c.y * (.150 if c.y > 0 else .148), c.z * .140))
    p.y += .030 * min(1, low * 1.9) * front ** 2 - .012 * low * (1 - front)
    p.x *= 1 - .10 * low * front ** 3
    if a == a and e > .5:
        p.z -= .004
    return p + c * out
def cap(mat, a0, a1, e0, e1, out=0, thick=.004, steps=(40, 24), bow=0, tilt=0):
    n, m = steps
    rows = []
    for j in range(m + 1):
        v = j / m
        row = []
        for i in range(n + 1):
            u = i / n
            a = a0 + (a1 - a0) * u
            row.append(head(a, e0 + (e1 - e0) * v + bow * (2 * u - 1) ** 2 * (1 - 2 * v) + tilt * (2 * u - 1) ** 2, out))
        rows.append(row)
    thing = grid(mat, rows, smooth=60)
    f = thing.data.polygons[len(thing.data.polygons) // 2]
    if f.normal.dot(f.center) < 0:
        thing.data.flip_normals()
    if thick:
        s = thing.modifiers.new('thick', 'SOLIDIFY')
        s.thickness, s.offset = thick, -1
    return thing
rows = [[head(2 * math.pi * k / 64, -.95 + (math.pi / 2 + .95 - .02) * j / 44) for k in range(64)] for j in range(45)]
grid('shell', rows, closed=True, caps=True, smooth=70)
rows = [[head(2 * math.pi * k / 48, -.95) * 1.005 + Vector((0, 0, d)) * 1 for k in range(48)] for d in (.006, -.008, -.016)]
rows[2] = [Vector((p.x * .86, p.y * .88, p.z)) for p in rows[2]]
grid('vent', rows, closed=True, caps=True, smooth=60)
cap('vent', -1.36, 1.36, -.30, .50, .0012, .003, (56, 20), .10)   # the rubber around the opening
cap('visor', -1.32, 1.32, -.26, .46, .0042, .003, (56, 22), .10)
for s in (-1, 1):
    c = head(s * 1.34, .10, .004)
    rod('vent', c - Vector((s * .004, 0, 0)), c + Vector((s * .007, 0, 0)), .017, .014, sides=28)
    cap('shell red', *sorted((s * 1.50, s * 2.55)), -.35, .55, .0015, .002, (26, 18), .06)
    cap('vent', *sorted((s * 1.62, s * 2.35)), .02, .12, .003, .002, (18, 4), .02)
    cap('shell red', *sorted((s * .10, s * .75)), -.72, -.46, .0015, .002, (16, 8), .03)
    cap('vent', *sorted((s * .25, s * .62)), .86, .96, .005, .004, (10, 4))
    cap('vent', *sorted((s * .16, s * .50)), -.64, -.55, .003, .002, (10, 4))
cap('shell red', -.13, .13, .58, 1.45, .0015, .002, (8, 22))
cap('vent', -.085, .085, -.60, -.44, .003, .003, (8, 6))
cap('shell', -.45, .45, .66, .80, .007, .006, (20, 6))
rows = []  # the spoiler at the back
for x in [(-.085 + .17 * k / 16) for k in range(17)]:
    w = 1 - (x / .09) ** 4
    rows.append([Vector((x, -.100, .088 + .016 * w)), Vector((x, -.145, .080 + .020 * w)), Vector((x, -.190 * (.86 + .14 * w), .060 + .020 * w)), Vector((x, -.150, .060 + .010 * w)), Vector((x, -.118, .055))])
grid('shell', rows, closed=True, caps=True, smooth=50)

if '--photo' in sys.argv:
    out = sys.argv[sys.argv.index('--photo') + 1]
    shift = {'upper arm right': (.32, 0, .30), 'forearm right': (.32, 0, -.05), 'hand right': (.52, 0, .25), 'thigh right': (-.35, 0, -.05), 'shin right': (-.58, 0, -.05), 'boot right': (-.85, 0, .05), 'boot leg right': (-.85, 0, .05), 'helmet': (0, 0, .82)}
    for name, by in shift.items():
        for o in bpy.data.collections[name].objects:
            o.location = by
    show = ['torso', *shift]
    photo(out + '/r1.png', show, (.9, 2.9, .9), (-.1, 0, .40), lens=62)
    photo(out + '/r2.png', show, (1.6, -2.6, .9), (-.1, 0, .40), lens=62)
    photo(out + '/r3.png', ['helmet'], (.55, .75, .95), (0, .01, .82), lens=70)
    photo(out + '/r4.png', ['hand right', 'boot right'], (.75, -.45, .75), (.52, 0, .30), lens=70)
else:
    save('rider')
