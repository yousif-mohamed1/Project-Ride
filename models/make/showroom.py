"""The dark showroom behind the start menu: black panels, lines of light, a shiny floor, a low stage along two walls for
the other bikes, and helmets. The bike you ride stands in the middle and faces y."""
import os, random, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import kit
from kit import *

for name, color, rough, metal, coat, glow in (
        ('floor', (.060, .060, .064), .45, 0, 1, 0), ('wall', (.016, .017, .019), .5, 0, .35, 0), ('ceiling', (.010, .010, .011), .8, 0, 0, 0),
        ('joint', (.003, .003, .003), .9, 0, 0, 0), ('stage', (.022, .023, .026), .5, 0, .6, 0), ('black', (.012, .012, .013), .5, 0, 0, 0),
        ('steel', (.45, .46, .48), .3, 1, 0, 0), ('warm', (1, .80, .58), .5, 0, 0, 5), ('white', (.92, .96, 1), .5, 0, 0, 6), ('green', (.10, 1, .28), .5, 0, 0, 2.6),
        ('night', (.006, .010, .022), .5, 0, 0, .9), ('tower', (.010, .013, .022), .9, 0, 0, 0), ('lit', (1, .74, .42), .5, 0, 0, 1.1), ('lit blue', (.45, .65, 1), .5, 0, 0, .7),
        ('red', (.55, .015, .015), .4, .2, 1, 0), ('rubber', (.012, .012, .013), .7, 0, 0, 0)):
    more = {'surface': 'concrete', 'size': 2.6, 'bump': .0004} if name == 'floor' and os.path.exists(os.path.join(HERE, 'surfaces', 'concrete.png')) else {}
    material(name, color, rough, metal, coat, glow, **more)
SIDE, END, HIGH = 7.0, 7.0, 3.4  # m from the middle to the walls, and the ceiling
STAGE, UP = 2.15, .34            # how deep and how high the stage is
into('showroom')

# --- The room ---
grid('floor', [[(-SIDE, -END, 0), (SIDE, -END, 0)], [(-SIDE, END, 0), (SIDE, END, 0)]])
box('ceiling', (2 * SIDE, 2 * END, .1), (0, 0, HIGH + .05))
for y in (-5.6, -2.8, 0, 2.8, 5.6):  # beams
    box('black', (2 * SIDE, .16, .14), (0, y, HIGH - .07))
def wall(along, at, sign, first, last, wide=1.4):
    """Black panels with narrow joints. along: 'x' or 'y'."""
    place = lambda a, d, z: (a, at - sign * d, z) if along == 'x' else (at - sign * d, a, z)
    turn = lambda a, b, c: (a, b, c) if along == 'x' else (b, a, c)
    box('joint', turn(last - first, .05, HIGH), place((first + last) / 2, -.025, HIGH / 2))
    n = round((last - first) / wide)
    step = (last - first) / n
    for i in range(n):
        box('wall', turn(step - .012, .03, HIGH - .10), place(first + step * (i + .5), .015, HIGH / 2 + .03), bevel=.004, steps=2, smooth=40)
wall('x', -END, -1, -SIDE, SIDE)
wall('y', -SIDE, -1, -END, END)
wall('x', END, 1, -SIDE, SIDE)
# The right side is glass from the floor to the ceiling, with the city behind it.
for i in range(6):
    box('black', (.09, .07, HIGH), (SIDE, -END + 2 * END * i / 5, HIGH / 2), bevel=.006, steps=1)
for z in (.05, HIGH - .05):
    box('black', (.09, 2 * END, .10), (SIDE, 0, z))
box('night', (.02, 60, 24), (34, 0, 8))
random.seed(7)
for i in range(26):
    wide, high = random.uniform(1.6, 3.4), random.uniform(2.5, 11)
    x, y = random.uniform(16, 31), random.uniform(-24, 24)
    box('tower', (wide, wide, high + 4), (x, y, high / 2 - 2))
    for k in range(int(high * 5)):
        if random.random() < .55:
            box(random.choice(('lit', 'lit', 'lit blue')), (.02, .16, .10), (x - wide / 2 - .02, y + random.uniform(-.42, .42) * wide, random.uniform(0, high - .2)))

# --- Lines of light ---
def line(mat, a, b, wide=.030):
    a, b = Vector(a), Vector(b)
    box(mat, (wide, (b - a).length, wide * .5), (a + b) / 2, turn=(b - a).to_track_quat('Y', 'Z').to_matrix().to_4x4())
for x, mat in ((-2.5, 'warm'), (2.5, 'white')):
    line(mat, (x, -END + .5, HIGH - .16), (x, END - .5, HIGH - .16), .05)
for a, b in (((-4.9, -5.6), (-1.2, -2.4)), ((1.4, 5.2), (4.6, 1.8)), ((-4.8, 4.9), (-1.6, 2.0))):  # slanted ones between them
    line('white', (*a, HIGH - .15), (*b, HIGH - .15), .04)
for x in (-4.2, 1.4, 5.6):  # upright ones in the joints of the walls
    line('warm', (x, -END + .04, .6), (x, -END + .04, HIGH - .25), .032)
for y in (-4.2, 1.4, 4.2):
    line('warm', (-SIDE + .04, y, .6), (-SIDE + .04, y, HIGH - .25), .032)
for x in (-4.2, 0, 4.2):
    line('warm', (x, END - .04, .3), (x, END - .04, HIGH - .25), .032)

# --- The stage along the back and the left side, with light under its edge ---
e = -END + STAGE
box('stage', (2 * SIDE, STAGE, .10), (0, -END + STAGE / 2, UP - .05), bevel=.010, steps=3, smooth=40)
box('black', (2 * SIDE, STAGE - .12, UP - .10), (0, -END + STAGE / 2 - .06, (UP - .10) / 2))
box('stage', (STAGE, 2 * END - STAGE, .10), (-SIDE + STAGE / 2, STAGE / 2, UP - .05), bevel=.010, steps=3, smooth=40)
box('black', (STAGE - .12, 2 * END - STAGE, UP - .10), (-SIDE + STAGE / 2 - .06, STAGE / 2, (UP - .10) / 2))
line('green', (-SIDE + STAGE, e - .035, UP - .125), (.4, e - .035, UP - .125), .020)
line('white', (.4, e - .035, UP - .125), (SIDE, e - .035, UP - .125), .020)
line('white', (-SIDE + STAGE - .035, e, UP - .125), (-SIDE + STAGE - .035, END, UP - .125), .020)

# --- On the wall: slanted strokes of light ---
for k, (mat, long) in enumerate((('warm', 1.5), ('white', 1.15), ('warm', .8))):
    a = Vector((-3.3 + .34 * k, -END + .07, 1.72))
    line(mat, a, a + Vector((.50 * long, 0, .86 * long)), .05)

# --- A shelf for helmets and a rack of tyres on the right of the back wall ---
for z in (1.15, 1.72, 2.29):
    box('stage', (1.9, .36, .035), (3.6, -END + .21, z), bevel=.004, steps=2, smooth=40)
    line('warm', (2.68, -END + .055, z + .045), (4.52, -END + .055, z + .045), .014)
for x in (2.64, 4.56):
    box('black', (.035, .36, 1.75), (x, -END + .21, 1.72), bevel=.004, steps=1)

# --- The stand under the back wheel of the bike in the middle ---
HALF = .7275
for s in (-1, 1):
    x = s * .19
    pipe('red', [(x, -HALF, .30), (x * 1.05, -HALF - .05, .06), (x * 1.05, -HALF - .18, .05)], .015, sides=14)
    pipe('red', [(x * 1.05, -HALF - .14, .05), (x, -HALF - .42, .10), (x * .6, -HALF - .50, .13), (0, -HALF - .52, .135)], .015, sides=14)
    rod('steel', (x - s * .04, -HALF, .305), (x + s * .02, -HALF, .305), .020, sides=16)
    spin('rubber', [(.045, -.015), (.045, .015), (.01, .015), (.01, -.015)], (s * .225, -HALF - .06, .045), 'x', 24)

# --- Helmets: the one of our rider, in other colours ---
with bpy.data.libraries.load(os.path.join(HERE, 'rider.blend')) as (there, here):
    here.collections = ['helmet']
source = here.collections[0]
origin = source.instance_offset.copy()
parts = [o for o in source.objects if o.type == 'MESH']
bpy.context.scene.collection.children.link(source)
bpy.context.view_layer.update()
graph = bpy.context.evaluated_depsgraph_get()
solid = [bpy.data.meshes.new_from_object(o.evaluated_get(graph)) for o in parts]
for mesh, o in zip(solid, parts):
    mesh.transform(o.matrix_world)
low = min(v.co.z for mesh in solid for v in mesh.vertices)
base = Matrix.Translation(-Vector((origin.x, origin.y, low)))
bpy.data.collections.remove(source)  # only the copies below belong to the room
COLORS = {  # shell, its stripes, its dark parts
    'carbon': ((.014, .015, .017), (.02, .16, .62), (.50, .012, .015)), 'racing': ((.42, .010, .012), (.010, .010, .012), (.60, .61, .62)),
    'ocean': ((.012, .045, .42), (.60, .62, .66), (.010, .011, .013)), 'snow': ((.70, .72, .75), (.02, .16, .62), (.012, .013, .015))}
made = {}
def helmet(colors, at, turn, tip=0.0):
    for mesh in solid:
        copy = mesh.copy()
        for i, m in enumerate(copy.materials):
            plain = m.name.split('.')[0]
            which = {'shell': 0, 'shell red': 1, 'shell black': 2}.get(plain)
            key = (colors, plain) if which is not None else plain
            if key not in made:
                made[key] = material(f'{colors} {which}', COLORS[colors][which], .2, .1, 1) if which is not None else m
            copy.materials[i] = made[key]
        thing = bpy.data.objects.new('helmet', copy)
        thing.matrix_world = Matrix.Translation(at) @ Matrix.Rotation(turn, 4, 'Z') @ Matrix.Rotation(tip, 4, 'X') @ base
        kit.group.objects.link(thing)
helmet('carbon', (1.50, -.28, 0), -1.0)
helmet('racing', (.25, 2.15, 0), -.5)
helmet('ocean', (1.35, -1.25, 0), -1.1)
for i, (colors, x, z) in enumerate((('racing', 3.05, 1.1675), ('snow', 3.6, 1.1675), ('carbon', 4.15, 1.1675), ('ocean', 3.3, 1.7375), ('racing', 3.95, 1.7375))):
    helmet(colors, (x, -END + .22, z), .25 - .12 * i)

if '--photo' in sys.argv:
    out = sys.argv[sys.argv.index('--photo') + 1]
    photo(out + '/room.png', ['showroom'], (3.0, 2.18, 1.15), (-1.2, -2, .9), lens=24, sun=0)
else:
    bpy.data.collections['showroom']['shade'] = .25
    save('showroom')
