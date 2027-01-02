"""Trees, bushes and flowers. The branches grow towards the light the way real ones do: every free spot in the crown
pulls at the nearest twig (Runions, Lane and Prusinkiewicz, "Modeling Trees with a Space Colonization Algorithm").
Every plant comes in three sizes: near, middle and far. game/world/land.cpp plants them."""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import kit
from kit import *
from mathutils.kdtree import KDTree
import random

material('bark', (.095, .075, .056), .95, surface='bark', bump=.03)
material('pine bark', (.20, .095, .045), .95, surface='bark', bump=.02)
material('birch bark', (.56, .54, .50), .85, surface='birch', bump=.01)
material('leaves', (1, 1, 1), .8, both=True)          # the game colours these: u = which green, v = how light
material('stalks', (1, 1, 1), .9, both=True)
for name, color in (('poppy', (.62, .03, .015)), ('daisy', (.78, .78, .72)), ('cornflower', (.07, .12, .55)), ('dandelion', (.80, .52, .02)), ('seeds', (.34, .25, .12))):
    material(name, color, .8, both=True)

Z = Vector((0, 0, 1))
any_ = random.random


class Heap:
    """Many small faces in one mesh, with their own normals."""
    def __init__(self, mat):
        self.mat, self.spots, self.faces, self.uvs, self.normals = mat, [], [], [], []

    def add(self, points, uvs, normals, faces):
        n = len(self.spots)
        self.spots.extend(points)
        for f in faces:
            self.faces.append([n + i for i in f])
            self.uvs.extend(uvs[i] for i in f)
            self.normals.extend(normals[i] for i in f)

    def done(self):
        if not self.faces:
            return
        mesh = bpy.data.meshes.new(self.mat)
        mesh.from_pydata(self.spots, [], self.faces)
        mesh.polygons.foreach_set('use_smooth', [True] * len(mesh.polygons))
        layer = mesh.uv_layers.new()
        layer.data.foreach_set('uv', [c for uv in self.uvs for c in uv])
        mesh.normals_split_custom_set([tuple(n) for n in self.normals])
        mesh.materials.append(bpy.data.materials[self.mat])
        kit.group.objects.link(bpy.data.objects.new(self.mat, mesh))


def ball():
    while True:
        p = Vector((2 * any_() - 1, 2 * any_() - 1, 2 * any_() - 1))
        if p.length < 1:
            return p


def tube(heap, line, sizes, sides, across=1, along=.5):
    """A branch. across: how often its bark fits around it."""
    rows, normals, uvs, side, far = [], [], [], None, 0
    for i, p in enumerate(line):
        way = (line[min(i + 1, len(line) - 1)] - line[max(i - 1, 0)]).normalized()
        side = (side - way * side.dot(way)).normalized() if side else way.orthogonal().normalized()
        other = way.cross(side)
        far += (p - line[i - 1]).length if i else 0
        for k in range(sides + 1):
            a = 2 * math.pi * k / sides
            n = side * math.cos(a) + other * math.sin(a)
            rows.append(p + n * sizes[i])
            normals.append(n)
            uvs.append((across * k / sides, far * along))
    w = sides + 1
    heap.add(rows, uvs, normals, [(i * w + k, i * w + k + 1, i * w + w + k + 1, i * w + w + k) for i in range(len(line) - 1) for k in range(sides)])


def grow(start, spots, reach, near, step, bend=.0, most=1400):
    """Lets a tree grow from some points up into the free spots. Gives the points, and from which one each comes."""
    nodes, parents, spots = list(start), [i - 1 for i in range(len(start))], list(spots)
    for _ in range(140):
        tree = KDTree(len(nodes))
        for i, p in enumerate(nodes):
            tree.insert(p, i)
        tree.balance()
        pull, left = {}, []
        for s in spots:
            p, i, d = tree.find(s)
            if d < near:
                continue
            left.append(s)
            if d < reach:
                pull.setdefault(i, []).append((s - p).normalized())
        if not pull or len(nodes) > most:
            break
        spots = left
        for i, ways in pull.items():
            way = sum(ways, Vector()) / len(ways) + ball() * .18 + Z * bend
            if way.length > .05:
                nodes.append(nodes[i] + way.normalized() * step)
                parents.append(i)
    return nodes, parents


def thickness(nodes, parents, tip, power):
    """A branch is as thick as everything that grows out of it together (da Vinci)."""
    load = [0.0] * len(nodes)
    for i in reversed(range(len(nodes))):
        load[i] = max(load[i], tip ** power)
        if parents[i] >= 0:
            load[parents[i]] += load[i]
    return [v ** (1 / power) for v in load]


def branches(heap, nodes, parents, sizes, least, sides, along):
    children = {}
    for i, p in enumerate(parents):
        if p >= 0:
            children.setdefault(p, []).append(i)
    todo = [0]
    while todo:
        i = todo.pop()
        line = [i] if parents[i] < 0 else [parents[i], i]
        while True:
            next_ = sorted(children.get(line[-1], []), key=lambda c: -sizes[c])
            if len(line) > 1 or parents[i] < 0:
                todo.extend(c for c in next_[1:] if sizes[c] >= least)
            if not next_ or sizes[next_[0]] < least:
                break
            line.append(next_[0])
        if len(line) < 2:
            continue
        thick = [sizes[k] for k in line]
        if parents[i] >= 0:
            thick[0] = thick[1]  # not as wide as the branch it comes from
        n = max(3, min(sides, int(3 + thick[0] * 50)))
        tube(heap, [nodes[k] for k in line], thick, n, max(1, round(thick[0] * 5)), along)


def leaf(heap, at, way, flat, long, wide, normal, green, light, fold=.25):
    """Four corners, folded along the middle."""
    side = way.cross(flat)
    side = side.normalized() if side.length > .01 else way.orthogonal().normalized()
    up = side.cross(way).normalized()
    points = [at, at + way * long * .45 + side * wide / 2 + up * fold * wide, at + way * long - up * .15 * long, at + way * long * .45 - side * wide / 2 + up * fold * wide]
    uv = (green, 1 - light)
    heap.add(points, [uv] * 4, [normal] * 4, [(0, 1, 2), (0, 2, 3)])


def foliage(heap, twigs, middle, size, count, long, wide, greens, seed, hang=.0, spread_=.45, lights=(.42, .80)):
    """Leaves around the ends of the twigs."""
    random.seed(seed)
    for k in range(count):
        p, out = twigs[k % len(twigs)] if count > len(twigs) else twigs[int(k * len(twigs) / count)]
        at = p + ball() * spread_
        way = (out * .6 + ball() + Vector((0, 0, -hang))).normalized()
        d = at - middle
        outwards = Vector((d.x / size.x, d.y / size.y, d.z / size.z))
        normal = (outwards.normalized() * .9 + ball() * .45 + Z * .45).normalized()
        high = min(1, max(0, .5 + .5 * outwards.z))
        light = lights[0] + (lights[1] - lights[0]) * (.55 * high + .45 * any_())
        s = .7 + .6 * any_()
        leaf(heap, at, way, normal + ball() * .5, long * s, wide * s, normal, greens[0] + (greens[1] - greens[0]) * any_(), light)


def broadleaf(name, seed, thick, trunk, crown, bark, greens, leaves, long, wide, hang=0, tip=.0075, power=2.25, bend=.05, lean=.15, along=.5, sides=14, step=.34):
    """trunk: how high the first branches are. crown: a list of {middle, size}, lumps that make its outline."""
    random.seed(seed)
    spots = []
    for middle, size in crown:
        for _ in range(int(95 * size[0] * size[1] * size[2] / 3) + 20):
            p = ball()
            p = p * (p.length ** -.35)  # most of the light is outside
            spots.append(Vector(middle) + Vector((p.x * size[0], p.y * size[1], p.z * size[2])))
    top = max(m[2] + s[2] for m, s in crown)
    stem, n = [], int(trunk / .4) + 1
    sway = [Vector((lean * (any_() - .5), lean * (any_() - .5), 0)) for _ in range(3)]
    for i in range(n + 1):
        t = i / n
        stem.append(Vector((0, 0, -.3)) + Z * (trunk + .3) * t + sway[0] * math.sin(3 * t) + sway[1] * .35 * math.sin(6 * t))
    nodes, parents = grow(stem, spots, 2.6, .62, step, bend)
    sizes = thickness(nodes, parents, tip, power)
    grown = sizes[0]
    sizes = [tip + (thick - tip) * ((v - tip) / (grown - tip)) ** 1.15 for v in sizes]
    for i in range(4):  # the roots
        sizes[i] *= 1 + .55 * (1 - i / 4) ** 2
    inner = set(parents)
    twigs = [(nodes[i], (nodes[i] - nodes[parents[i]]).normalized()) for i in range(n + 2, len(nodes)) if sizes[i] < thick * .22]
    random.shuffle(twigs)
    heart = [(p * .8 + Vector((0, 0, .2 * p.z)), w) for p, w in twigs]
    low = min(m[2] - s[2] for m, s in crown)
    wide_ = max(Vector(m[:2]).length + max(s[:2]) for m, s in crown)
    middle, size = Vector((0, 0, (low + top) / 2)), Vector((wide_, wide_, (top - low) / 2))
    for level, (many, big, least, around) in {'near': (1, 1, .010, sides), 'mid': (.24, 2.0, .026, 7), 'far': (.05, 4.2, .055, 5)}.items():
        into(f'{name} {level}')
        kit.group['shade'] = 1.6
        wood = Heap(bark)
        branches(wood, nodes, parents, sizes, least, around, along)
        wood.done()
        green = Heap('leaves')
        foliage(green, twigs, middle, size, int(leaves * many), long * big, wide * big, greens, seed, hang, .36)
        foliage(green, heart, middle, size, int(leaves * many * .3), long * big * 1.5, wide * big * 1.7, greens, seed + 1, hang, .5, (.10, .30))  # dark ones inside
        green.done()
    print('TREE', name, len(nodes), 'nodes', len(twigs), 'twigs', f'{top:.1f} m')


def conifer(name, seed, high, wide, first, bark, greens, rings, droop, along=.5):
    """A spruce: rings of branches that hang, each one a feather of twigs."""
    random.seed(seed)
    arms = []
    for r in range(rings):
        t = (r + .3 * any_()) / rings                        # 0 = the lowest
        z = first + (high - first - .5) * t ** .92
        reach = wide * (1 - t) ** .85 * (.55 + .45 * min(1, t * 6)) + .25
        count = 7 if t < .6 else 6 if t < .85 else 4
        start = 6.28 * any_()
        for k in range(count):
            a = start + 6.28 * (k + .35 * any_()) / count
            arms.append((z + (high / rings) * 1.3 * (any_() - .5), a, reach * (.68 + .5 * any_()), t))
    for level, step, big, around, every in (('near', .17, 1, 12, 1), ('mid', .36, 2.0, 7, 1), ('far', .85, 3.6, 5, 2)):
        random.seed(seed + 1)
        into(f'{name} {level}')
        kit.group['shade'] = 1.3
        wood, green = Heap(bark), Heap('leaves')
        line = [Vector((.08 * math.sin(i), .05 * math.cos(1.7 * i), -.3 + (high + .2) * i / 12)) for i in range(13)]
        tube(wood, line, [(.20 * (1 - i / 12.3) ** .9 + .012) * (1.5 if i == 0 else 1) for i in range(13)], around, 1, along)
        for z, a, reach, t in arms[::every]:
            out = Vector((math.cos(a), math.sin(a), 0))
            def spot(s):  # the branch goes down with its weight, and its end looks up again
                return out * reach * s + Z * (z + reach * (.10 * s - droop * s * s + .55 * droop * s ** 4))
            if level == 'near':
                tube(wood, [spot(i / 4) for i in range(5)], [.022 * (1 - .8 * i / 4) * (.5 + .25 * reach) for i in range(5)], 4, 1, along)
            n = max(2, int(reach / step))
            for i in range(n + 1):
                s = .10 + .9 * i / n
                p, next_ = spot(s), spot(min(1.05, s + .05))
                way = (next_ - p).normalized()
                side = way.cross(Z).normalized()
                length = (.30 + .42 * reach * max(0, 1 - s) ** .7 * .55) * big ** .75
                for d in (-1, 1) if i < n else (0,):
                    w = (way * (.75 + .3 * any_()) + side * d * (.85 + .3 * any_()) - Z * (.28 + .30 * any_())).normalized()
                    normal = (out * .7 + Z * .75 + ball() * .35).normalized()
                    light = .26 + .40 * s + .20 * any_()
                    leaf(green, p, w, Z + ball() * .25, length * (.8 + .4 * any_()), length * .34 if level == 'near' else length * .46, normal, greens[0] + (greens[1] - greens[0]) * any_(), light, -.12)
                    if level == 'near':  # small twigs on the twig
                        for q in (.35, .62):
                            for e in (-1, 1):
                                w2 = (w + side.cross(w) * 0 + w.cross(Z).normalized() * e * .9 - Z * .15).normalized()
                                leaf(green, p + w * length * q, w2, Z + ball() * .25, length * .42, length * .15, normal, greens[0] + (greens[1] - greens[0]) * any_(), light + .06, -.1)
        for k in range(5 if level != 'far' else 2):  # the top
            leaf(green, Vector((0, 0, high - .9 + .12 * k)), (Z + ball() * .22).normalized(), Vector((1, 0, 0)), 1.0, .14 * big, (Z + ball()).normalized(), greens[1], .6)
        wood.done()
        green.done()
    print('TREE', name, len(arms), 'branches')


broadleaf('oak', 3, .27, 2.6, [((0, 0, 6.6), (3.5, 3.5, 2.5)), ((2.3, .7, 5.3), (2.3, 2.2, 1.6)), ((-2.2, 1.0, 5.6), (2.2, 2.3, 1.7)), ((.3, -2.3, 5.4), (2.4, 2.0, 1.6)), ((.5, .6, 9.3), (2.3, 2.3, 1.8))],
          'bark', (.20, .52), 9200, .23, .15, tip=.0085)
broadleaf('beech', 8, .24, 3.2, [((0, 0, 6.2), (2.6, 2.6, 2.3)), ((.4, .2, 9.4), (2.7, 2.6, 2.6)), ((-.5, -.4, 12.2), (1.9, 1.9, 2.0)), ((1.5, -1.0, 7.4), (1.7, 1.6, 1.6)), ((-1.6, .9, 8.0), (1.6, 1.6, 1.7))],
          'bark', (.34, .66), 8600, .22, .145, tip=.0075, lean=.25)
broadleaf('birch', 15, .13, 2.8, [((0, 0, 5.6), (1.6, 1.6, 1.9)), ((.3, .1, 8.3), (1.8, 1.7, 2.1)), ((-.2, -.1, 11.0), (1.2, 1.2, 2.0)), ((-.9, .5, 6.6), (1.2, 1.2, 1.5))],
          'birch bark', (.52, .84), 6000, .18, .11, hang=.9, tip=.0055, lean=.35, along=.8, bend=.10, step=.27)
broadleaf('pine', 22, .20, 7.4, [((0, 0, 11.6), (2.5, 2.5, 1.2)), ((1.5, .4, 10.4), (1.5, 1.4, .8)), ((-1.3, -.8, 10.0), (1.5, 1.4, .8)), ((.2, .3, 13.2), (1.6, 1.6, 1.0))],
          'pine bark', (.05, .26), 7000, .34, .075, hang=-.5, tip=.008, lean=.35, step=.28)
conifer('spruce', 31, 17, 3.0, 1.2, 'bark', (.02, .20), 34, .44)
conifer('young spruce', 33, 8.5, 1.9, .5, 'bark', (.06, .26), 21, .34)
broadleaf('bush', 41, .035, .15, [((0, 0, 1.05), (1.25, 1.1, .95)), ((1.0, .3, .8), (.9, .8, .7)), ((-.95, -.2, .9), (.9, .85, .8))],
          'bark', (.28, .62), 2300, .165, .105, tip=.005, step=.20)
broadleaf('hazel', 47, .06, .2, [((0, 0, 2.3), (1.5, 1.5, 1.7)), ((1.0, .3, 1.7), (1.2, 1.1, 1.3)), ((-1.0, -.4, 2.0), (1.2, 1.2, 1.5))],
          'bark', (.36, .74), 3600, .20, .15, tip=.006, step=.26)


def blades(heap, count, size, highs, greens, lights, seed, bow=.35, thick=.012):
    """Grass: every blade is two pieces long and bends over."""
    random.seed(seed)
    for _ in range(count):
        foot = Vector((size * (any_() - .5), size * 1.3 * (any_() - .5), -.05))
        a, high = 6.28 * any_(), highs[0] + (highs[1] - highs[0]) * any_() ** 1.6
        over, side = Vector((math.cos(a), math.sin(a), 0)), Vector((-math.sin(a), math.cos(a), 0)) * thick * (.7 + .6 * any_())
        middle, tip = foot + Z * high * .62 + over * high * bow * .3, foot + Z * high + over * high * bow * (.7 + .6 * any_())
        green, light = greens[0] + (greens[1] - greens[0]) * any_(), lights[0] + (lights[1] - lights[0]) * any_()
        n = (Z + over * .3).normalized()
        heap.add([foot - side, foot + side, middle + side * .8, middle - side * .8, tip], [(green, 1 - light * .45)] * 2 + [(green, 1 - light * .9)] * 2 + [(green, 1 - light)], [n] * 5, [(0, 1, 2), (0, 2, 3), (3, 2, 4)])


def flowers(stems, heads, color, count, size, highs, petal, seed, petals=6):
    random.seed(seed)
    for _ in range(count):
        foot = Vector((size * (any_() - .5), size * 1.3 * (any_() - .5), -.05))
        high, lean = highs[0] + (highs[1] - highs[0]) * any_(), ball() * .12
        top = foot + Z * high + Vector((lean.x, lean.y, 0))
        side = Vector((.006, .003, 0))
        stems.add([foot - side, foot + side, top], [(.5, .45)] * 3, [Z] * 3, [(0, 1, 2)])
        tilt = (Z + ball() * .5).normalized()
        a, b = tilt.orthogonal().normalized(), None
        b = tilt.cross(a)
        for k in range(petals):
            t, w = 6.28 * k / petals, 6.28 / petals * .48
            p = [top] + [top + (a * math.cos(t + d) + b * math.sin(t + d)) * petal * r + tilt * petal * .35 for d, r in ((-w, .85), (0, 1), (w, .85))]
            heads.add(p, [(0, 0)] * 4, [tilt] * 4, [(0, 1, 2), (0, 2, 3)])


into('grass')
g = Heap('stalks'); blades(g, 170, 1.9, (.16, .48), (.25, .80), (.45, .85), 1); g.done()
into('tall grass')
g = Heap('stalks'); blades(g, 110, 1.9, (.25, .62), (.35, .95), (.45, .85), 2)
s = Heap('seeds'); random.seed(5)
for _ in range(34):  # ears on long stalks
    foot = Vector((1.9 * (any_() - .5), 2.4 * (any_() - .5), -.05))
    top = foot + Vector((.22 * (any_() - .5), .22 * (any_() - .5), .65 + .35 * any_()))
    d = Vector((.005, .002, 0))
    g.add([foot - d, foot + d, top], [(.9, .35)] * 3, [Z] * 3, [(0, 1, 2)])
    way = (top - foot).normalized() + ball() * .15
    leaf(s, top - way * .05, way.normalized(), Vector((1, 0, 0)), .15, .028, Z, 0, 1)
    leaf(s, top - way * .05, way.normalized(), Vector((0, 1, 0)), .15, .028, Z, 0, 1)
g.done(); s.done()
for name, kinds, seed in (('poppies', (('poppy', 13, .042, 5), ('daisy', 9, .026, 9)), 11), ('daisies', (('daisy', 22, .028, 9), ('dandelion', 9, .022, 8)), 12), ('cornflowers', (('cornflower', 15, .026, 7), ('daisy', 7, .026, 9)), 13)):
    into(name)
    g = Heap('stalks'); blades(g, 95, 1.9, (.16, .45), (.25, .80), (.45, .85), seed)
    for k, (color, count, petal, petals) in enumerate(kinds):
        h = Heap(color); flowers(g, h, color, count, 1.9, (.28, .58), petal, seed * 7 + k, petals); h.done()
    g.done()

if '--photo' in sys.argv:
    import numpy as np
    out = sys.argv[sys.argv.index('--photo') + 1]
    # The same greens as in game/world/land.cpp
    m = bpy.data.materials['leaves']
    greens = [[((c >> s & 255) / 255) ** 2.2 for s in (16, 8, 0)] for c in (0x2f4a2c, 0x42602f, 0x58733a, 0x77853f, 0x9a9150)]
    im = bpy.data.images.new('greens', 64, 64, float_buffer=True)
    px = np.ones((64, 64, 4), np.float32)
    for yy in range(64):
        for xx in range(64):
            t = 3.999 * xx / 64; i = int(t); f = t - i; l = .12 + 1.1 * (1 - yy / 64)
            px[yy, xx, :3] = [(greens[i][c] * (1 - f) + greens[i + 1][c] * f) * l for c in range(3)]
    im.pixels.foreach_set(px.ravel())
    for m in ('leaves', 'stalks'):
        nodes = bpy.data.materials[m].node_tree
        t = nodes.nodes.new('ShaderNodeTexImage'); t.image = im
        nodes.links.new(t.outputs[0], next(n for n in nodes.nodes if n.type == 'BSDF_PRINCIPLED').inputs['Base Color'])
    place = {'oak': (0, 0), 'beech': (11, 0), 'birch': (19, 0), 'pine': (26, 0), 'spruce': (34, 0), 'young spruce': (40, 0), 'hazel': (45, 0), 'bush': (49.5, 0)}
    for level in ('near', 'mid', 'far'):
        show = []
        for name, (x, yy) in place.items():
            c = bpy.data.collections[f'{name} {level}']
            show.append(c.name)
            for o in c.objects:
                o.location = (x, yy, 0)
        photo(f'{out}/t_{level}.png', show, (24, -62, 5), (24, 0, 7.6), lens=40, size=(1700, 560))
    photo(f'{out}/t_grass.png', ['poppies'], (1.5, -2.6, 1.1), (0, 0, .2), size=(700, 500))
else:
    save('trees')
