"""Helpers for the scripts that made the first version of the models. x = right, y = forwards, z = up."""
import bpy, bmesh, math, os, sys
from mathutils import Matrix, Vector

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, HERE)
bpy.ops.wm.read_factory_settings(use_empty=True)
group = None


def into(name, origin=(0, 0, 0)):
    """Everything made from now on belongs to this thing. origin: the point the game turns or moves it around."""
    global group
    group = bpy.data.collections.get(name) or bpy.data.collections.new(name)
    if name not in bpy.context.scene.collection.children:
        bpy.context.scene.collection.children.link(group)
        group.instance_offset = origin


def material(name, color, rough=0.6, metal=0.0, coat=0.0, glow=0.0, surface='', size=1.0, bump=0.0, both=False):
    """surface: a picture in models/surfaces that covers size x size metres and is bump metres deep. both: seen from both sides."""
    m = bpy.data.materials.new(name)
    if surface:
        m['surface'], m['size'], m['bump'] = surface, size, bump
    if both:
        m['both'] = True
    m.use_nodes = True
    node = next(n for n in m.node_tree.nodes if n.type == 'BSDF_PRINCIPLED')
    for key, value in (('Base Color', (*color, 1)), ('Roughness', rough), ('Metallic', metal), ('Coat Weight', coat)):
        node.inputs[key].default_value = value
    node.inputs['Emission Strength'].default_value = glow
    node.inputs['Emission Color'].default_value = (*color, 1)
    m.diffuse_color = (*color, 1)
    return m


def put(bm, mat, name='part', smooth=None, bevel=0, steps=2, mirror=False, subdivide=0, thick=0, at=None):
    """Makes an object of a bmesh. smooth: degrees, sharper edges stay sharp."""
    if at:
        bm.transform(at)
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    mesh = bpy.data.meshes.new(name)
    bm.to_mesh(mesh)
    bm.free()
    mesh.materials.append(bpy.data.materials[mat])
    thing = bpy.data.objects.new(name, mesh)
    group.objects.link(thing)
    if mirror:
        m = thing.modifiers.new('mirror', 'MIRROR')
        m.use_clip = True
        m.merge_threshold = 0.0005
    if subdivide:
        m = thing.modifiers.new('round', 'SUBSURF')
        m.levels = m.render_levels = subdivide
    if thick:
        m = thing.modifiers.new('thick', 'SOLIDIFY')
        m.thickness = thick
        m.offset = -1
    if bevel:
        m = thing.modifiers.new('bevel', 'BEVEL')
        m.width, m.segments, m.limit_method, m.angle_limit = bevel, steps, 'ANGLE', math.radians(35)
        m.harden_normals = smooth is not None
    if smooth is not None:
        for p in mesh.polygons:
            p.use_smooth = True
        bpy.context.view_layer.update()
        if hasattr(mesh, 'set_sharp_from_angle'):
            mesh.set_sharp_from_angle(angle=math.radians(smooth))
    return thing


def box(mat, size, at=(0, 0, 0), turn=None, **more):
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=1)
    bm.transform(Matrix.Translation(at) @ (turn or Matrix()) @ Matrix.Diagonal((*size, 1)))
    return put(bm, mat, 'box', **more)


def rod(mat, a, b, r, r2=None, sides=16, **more):
    """A round bar from a to b."""
    a, b = Vector(a), Vector(b)
    bm = bmesh.new()
    bmesh.ops.create_cone(bm, cap_ends=True, segments=sides, radius1=r, radius2=r if r2 is None else r2, depth=(b - a).length)
    bm.transform(Matrix.Translation((a + b) / 2) @ (b - a).to_track_quat('Z', 'Y').to_matrix().to_4x4())
    more.setdefault('smooth', 40)
    return put(bm, mat, 'rod', **more)


def prism(mat, outline, low, high, axis='x', **more):
    """A flat outline made thick along an axis. x: points are (forward, up). y: (right, up). z: (right, forward)."""
    place = {'x': lambda p, d: (d, p[0], p[1]), 'y': lambda p, d: (p[0], d, p[1]), 'z': lambda p, d: (p[0], p[1], d)}[axis]
    bm = bmesh.new()
    a, b = [[bm.verts.new(place(p, d)) for p in outline] for d in (low, high)]
    bm.faces.new(a)
    bm.faces.new(b)
    for i in range(len(outline)):
        j = (i + 1) % len(outline)
        bm.faces.new((a[i], a[j], b[j], b[i]))
    return put(bm, mat, 'prism', **more)


def grid(mat, rows, closed=False, caps=False, **more):
    """A skin over rows of points, all with the same number."""
    bm = bmesh.new()
    lines = [[bm.verts.new(p) for p in row] for row in rows]
    n = len(rows[0])
    for a, b in zip(lines, lines[1:]):
        for i in range(n if closed else n - 1):
            bm.faces.new((a[i], a[(i + 1) % n], b[(i + 1) % n], b[i]))
    if caps:
        bm.faces.new(lines[0])
        bm.faces.new(lines[-1])
    if more.pop('weld', False):
        bmesh.ops.remove_doubles(bm, verts=bm.verts, dist=0.0004)
    return put(bm, mat, 'skin', **more)


def spin(mat, outline, middle=(0, 0, 0), axis='x', sides=48, closed=True, **more):
    """Turns {radius, along the axis} points into something round."""
    rows = []
    for i in range(sides):
        a = 2 * math.pi * i / sides
        c, s = math.cos(a), math.sin(a)
        rows.append([{'x': (d, r * c, r * s), 'y': (r * c, d, r * s), 'z': (r * c, r * s, d)}[axis] for r, d in outline])
    bm = bmesh.new()
    lines = [[bm.verts.new(Vector(p) + Vector(middle)) for p in row] for row in rows]
    n = len(outline)
    for i in range(sides):
        a, b = lines[i], lines[(i + 1) % sides]
        for k in range(n if closed else n - 1):
            bm.faces.new((a[k], a[(k + 1) % n], b[(k + 1) % n], b[k]))
    more.setdefault('smooth', 35)
    return put(bm, mat, 'round', **more)


def curve(points, steps=6):
    """More points along a smooth line through these (Catmull-Rom)."""
    p = [Vector(v) for v in points]
    p = [2 * p[0] - p[1], *p, 2 * p[-1] - p[-2]]
    out = []
    for i in range(1, len(p) - 2):
        for k in range(steps):
            t = k / steps
            out.append(0.5 * (2 * p[i] + (p[i + 1] - p[i - 1]) * t + (2 * p[i - 1] - 5 * p[i] + 4 * p[i + 1] - p[i + 2]) * t * t
                              + (3 * p[i] - p[i - 1] - 3 * p[i + 1] + p[i + 2]) * t ** 3))
    return out + [p[-2]]


def pipe(mat, points, r, sides=12, steps=5, **more):
    """A bent tube. r: one radius, or one for each point."""
    sizes = [r] * len(points) if isinstance(r, (int, float)) else list(r)
    line = curve([(*Vector(p), ) for p in points], steps)
    thick = [v.x for v in curve([(s, 0, 0) for s in sizes], steps)]
    rows, normal = [], None
    for i, at in enumerate(line):
        way = (line[min(i + 1, len(line) - 1)] - line[max(i - 1, 0)]).normalized()
        if normal is None:
            normal = way.orthogonal().normalized()
        normal = (normal - way * normal.dot(way)).normalized()
        other = way.cross(normal)
        rows.append([at + (normal * math.cos(2 * math.pi * k / sides) + other * math.sin(2 * math.pi * k / sides)) * thick[i]
                     for k in range(sides)])
    more.setdefault('smooth', 50)
    return grid(mat, rows, closed=True, caps=True, **more)


def bent(p, t):
    """A point on the smooth line through p. t: 0 = the first point, 1 = the last."""
    n = len(p) - 1
    i = min(int(t * n), n - 1)
    t = t * n - i
    a, b = p[i], p[i + 1]
    before = p[i - 1] if i else 2 * a - b
    after = p[i + 2] if i + 2 <= n else 2 * b - a
    return 0.5 * (2 * a + (b - before) * t + (2 * before - 5 * a + 4 * b - after) * t * t + (3 * a - before - 3 * b + after) * t ** 3)


class Surface:
    """A smooth skin through a net of points. u runs along the rows, v from the first row to the last."""
    def __init__(self, rows):
        self.rows = [[Vector(p) for p in row] for row in rows]
        self.way = 1
        if self.normal(.5, .5).x < 0:  # outwards on the right side
            self.way = -1

    def at(self, u, v, out=0):
        p = bent([bent(row, u) for row in self.rows], v)
        return p + self.normal(u, v) * out if out else p

    def normal(self, u, v):
        d = 0.004
        a = self.at(min(u + d, 1), v) - self.at(max(u - d, 0), v)
        b = self.at(u, min(v + d, 1)) - self.at(u, max(v - d, 0))
        return a.cross(b).normalized() * self.way

    def panel(self, mat, corners=((0, 0), (1, 0), (1, 1), (0, 1)), steps=(28, 14), out=0, thick=.004, both=True, **more):
        """A piece of it between four corners {u, v}."""
        (a, b, c, d), (n, m) = [Vector(p) for p in corners], steps
        rows = []
        for k in range(m + 1):
            y = k / m
            left, right = a.lerp(d, y), b.lerp(c, y)
            rows.append([self.at(*left.lerp(right, i / n), out) for i in range(n + 1)])
        more.setdefault('smooth', 50)
        whole = both and all(abs(p.x) < 1e-3 for p in rows[0])  # it starts in the middle: one piece over both sides
        if whole:
            for p in rows[0]:
                p.x = 0
            rows = [[Vector((-p.x, p.y, p.z)) for p in row] for row in reversed(rows[1:])] + rows
        bm = bmesh.new()
        lines = [[bm.verts.new(p) for p in row] for row in rows]
        for r, s in zip(lines, lines[1:]):
            for i in range(n):
                bm.faces.new((r[i], r[i + 1], s[i + 1], s[i]))
        bm.normal_update()
        bm.faces.ensure_lookup_table()
        face = bm.faces[n * (m // 2 + (m if whole else 0)) + n // 2]
        if face.normal.dot(self.normal(*((a + b + c + d) / 4))) < 0:
            for f in bm.faces:
                f.normal_flip()
        mesh = bpy.data.meshes.new('panel')
        bm.to_mesh(mesh)
        bm.free()
        mesh.materials.append(bpy.data.materials[mat])
        mesh.polygons.foreach_set('use_smooth', [True] * len(mesh.polygons))
        thing = bpy.data.objects.new('panel', mesh)
        group.objects.link(thing)
        if thick:
            s = thing.modifiers.new('thick', 'SOLIDIFY')
            s.thickness, s.offset = thick, -1
            e = thing.modifiers.new('bevel', 'BEVEL')
            e.width, e.segments, e.limit_method, e.angle_limit = min(.0015, thick * .3), 1, 'ANGLE', math.radians(60)
        if both and not whole:
            other_side([thing])
        return thing


def cage(mat, rows, folds=(), ribs=(), levels=3, thick=.004, left=True, mats=None):
    """Bodywork: a smooth skin over a net of points {row by row, from the top or the middle outwards}. folds: {row: how sharp
    0..1}, ribs: the same for columns. mats: {name: [(row, column) of its faces]}. It starts at x = 0: one piece over both sides."""
    folds, ribs = dict(folds), dict(ribs)
    whole = all(abs(p[0]) < 1e-6 for p in rows[0])
    bm = bmesh.new()
    lines = [[bm.verts.new(p) for p in row] for row in rows]
    names = [mat, *(mats or {})]
    of = {cell: i + 1 for i, cells in enumerate((mats or {}).values()) for cell in cells}
    for r in range(len(rows) - 1):
        for c in range(len(rows[0]) - 1):
            f = bm.faces.new((lines[r][c], lines[r][c + 1], lines[r + 1][c + 1], lines[r + 1][c]))
            f.material_index, f.smooth = of.get((r, c), 0), True
    crease = bm.edges.layers.float.new('crease_edge')
    for r, sharp in folds.items():
        for c in range(len(rows[0]) - 1):
            bm.edges.get((lines[r][c], lines[r][c + 1]))[crease] = sharp
    for c, sharp in ribs.items():
        for r in range(len(rows) - 1):
            bm.edges.get((lines[r][c], lines[r + 1][c]))[crease] = sharp
    bm.normal_update()
    turned = sum((f.normal.x * 1.0 + f.normal.z * .6) * f.calc_area() for f in bm.faces) < 0
    if turned:
        bmesh.ops.reverse_faces(bm, faces=bm.faces)
    mesh = bpy.data.meshes.new('cage')
    bm.to_mesh(mesh)
    bm.free()
    for n in names:
        mesh.materials.append(bpy.data.materials[n])
    thing = bpy.data.objects.new('cage', mesh)
    group.objects.link(thing)
    if whole:
        m = thing.modifiers.new('mirror', 'MIRROR')
        m.use_clip, m.merge_threshold = True, .0005
    m = thing.modifiers.new('round', 'SUBSURF')
    m.levels = m.render_levels = levels
    m.boundary_smooth = 'PRESERVE_CORNERS'
    if thick:
        m = thing.modifiers.new('thick', 'SOLIDIFY')
        m.thickness, m.offset = thick, -1
        m = thing.modifiers.new('bevel', 'BEVEL')
        m.width, m.segments, m.limit_method, m.angle_limit = thick * .25, 1, 'ANGLE', math.radians(60)
    if left and not whole:
        other_side([thing])
    return thing


def cut(thing, cutter):
    """Takes the shape of cutter out of thing, before its edges are rounded."""
    m = thing.modifiers.new('cut', 'BOOLEAN')
    m.object, m.operation, m.solver = cutter, 'DIFFERENCE', 'EXACT'
    thing.modifiers.move(len(thing.modifiers) - 1, 0)
    cutter.hide_render = True


def corners(points, r, steps=4):
    """An outline with straight sides and round corners."""
    out = []
    for i, b in enumerate(points):
        a, b, c = Vector(points[i - 1]), Vector(b), Vector(points[(i + 1) % len(points)])
        p, q = b + (a - b).normalized() * r, b + (c - b).normalized() * r
        for k in range(steps + 1):
            t = k / steps
            out.append(tuple(p * (1 - t) ** 2 + b * 2 * t * (1 - t) + q * t * t))
    return out


def sticker(mat, outline, on, way=(-1, 0, 0), out=.0007, fine=.012, left=True):
    """A flat shape seen from one side, laid over the bodywork. outline: (forward, up) points, or a flat mesh in those
    coordinates, or (right, up) if it is seen from the front, or (right, forward) from above. way: where it is thrown to. on: the things it may land on."""
    from mathutils.bvhtree import BVHTree
    bpy.context.view_layer.update()
    graph = bpy.context.evaluated_depsgraph_get()
    verts, faces = [], []
    for t in on:
        seen = t.evaluated_get(graph)
        m = seen.to_mesh()
        base = len(verts)
        verts += [v.co.copy() for v in m.vertices]
        faces += [[base + i for i in p.vertices] for p in m.polygons]
        seen.to_mesh_clear()
    tree = BVHTree.FromPolygons(verts, faces)
    bm = bmesh.new()
    if isinstance(outline, bpy.types.Mesh):
        bm.from_mesh(outline)
    else:
        bm.faces.new([bm.verts.new((a, b, 0)) for a, b in outline])
    low = [min(v.co[i] for v in bm.verts) for i in (0, 1)]
    high = [max(v.co[i] for v in bm.verts) for i in (0, 1)]
    for i in (0, 1):  # cut it into a fine net, so it can bend
        for k in range(1, int((high[i] - low[i]) / fine) + 1):
            no = Vector((1, 0, 0)) if i == 0 else Vector((0, 1, 0))
            bmesh.ops.bisect_plane(bm, geom=bm.verts[:] + bm.edges[:] + bm.faces[:], plane_co=no * (low[i] + fine * k), plane_no=no)
    way = Vector(way).normalized()
    lost = []
    for v in bm.verts:
        flat = Vector((v.co.x, v.co.y, 0)) if abs(way.z) > .9 else Vector((v.co.x, 0, v.co.y)) if abs(way.y) > .9 else Vector((0, v.co.x, v.co.y))
        start = flat - way * 1.5
        hit, n, _, _ = tree.ray_cast(start, way)
        if hit is None:
            lost.append(v)
            continue
        if n.dot(way) > 0:
            n = -n
        v.co = hit + n * out
    bmesh.ops.delete(bm, geom=lost, context='VERTS')
    bm.normal_update()
    for f in bm.faces:
        f.smooth = True
        if f.normal.dot(way) > 0:
            f.normal_flip()
    mesh = bpy.data.meshes.new('sticker')
    bm.to_mesh(mesh)
    bm.free()
    mesh.materials.append(bpy.data.materials[mat])
    thing = bpy.data.objects.new('sticker', mesh)
    group.objects.link(thing)
    if left:
        other_side([thing])
    return thing


def words(text, high, slant=0.0, wide=1.0):
    """Letters as a flat mesh around (0, 0), to use as a sticker or to put somewhere."""
    c = bpy.data.curves.new('words', 'FONT')
    c.body, c.size, c.align_x, c.align_y, c.shear = text, high * 1.4, 'CENTER', 'CENTER', slant
    thing = bpy.data.objects.new('words', c)
    bpy.context.scene.collection.objects.link(thing)
    bpy.context.view_layer.update()
    mesh = bpy.data.meshes.new_from_object(thing.evaluated_get(bpy.context.evaluated_depsgraph_get()))
    bpy.data.objects.remove(thing)
    mesh.transform(Matrix.Diagonal((wide, 1, 1, 1)))
    return mesh


def loft(mat, slices, sides=40, steps=6, **more):
    """A body seen from the side: {forward, bottom, top, half, square} slice by slice. square: 0 = round, 1 = a box."""
    full = curve([Vector(s[:3]) for s in slices], steps)
    half = curve([Vector((s[3], s[4] if len(s) > 4 else .3, 0)) for s in slices], steps)
    rows = []
    for (f, low, high), (w, square, _) in zip(full, half):
        row, power = [], 1 - .72 * min(max(square, 0), 1)
        for k in range(sides):
            a = 2 * math.pi * k / sides
            c, s = math.cos(a), math.sin(a)
            row.append((max(w, .0005) * math.copysign(abs(c) ** power, c), f, (low + high) / 2 + (high - low) / 2 * math.copysign(abs(s) ** power, s)))
        rows.append(row)
    more.setdefault('smooth', 55)
    return grid(mat, rows, closed=True, caps=True, **more)


def both(make, *args, **more):
    thing = make(*args, **more)
    other_side([thing])
    return thing


def picture(mat, corners):
    """A flat picture: corners from the bottom left, against the clock."""
    bm = bmesh.new()
    layer = bm.loops.layers.uv.new()
    face = bm.faces.new([bm.verts.new(c) for c in corners])
    for loop, uv in zip(face.loops, ((0, 0), (1, 0), (1, 1), (0, 1))):
        loop[layer].uv = uv
    mesh = bpy.data.meshes.new('picture')
    bm.to_mesh(mesh)
    bm.free()
    mesh.materials.append(bpy.data.materials[mat])
    thing = bpy.data.objects.new('picture', mesh)
    group.objects.link(thing)
    return thing


def other_side(things):
    """The same on the left."""
    for t in things:
        copy = t.copy()
        copy.data = t.data.copy()
        copy.data.transform(Matrix.Scale(-1, 4, (1, 0, 0)))
        copy.data.flip_normals()
        copy.name = t.name + ' left'
        for c in t.users_collection:
            c.objects.link(copy)


def save(name):
    import export
    for m in list(bpy.data.materials):
        if not m.users:
            bpy.data.materials.remove(m)
    path = os.path.join(HERE, name)
    bpy.context.preferences.filepaths.save_version = 0
    bpy.ops.wm.save_as_mainfile(filepath=path + '.blend', compress=True)
    export.export(path + '.mesh')


def photo(path, things, eye, aim, lens=50, size=(960, 600), sun=3.0):
    """A test picture of some collections, without saving anything."""
    scene = bpy.context.scene
    for c in scene.collection.children:
        c.hide_render = c.name not in things
    world = bpy.data.worlds.new('w')
    world.use_nodes = True
    world.node_tree.nodes['Background'].inputs[0].default_value = (0.55, 0.6, 0.68, 1)
    scene.world = world
    light = bpy.data.objects.new('sun', bpy.data.lights.new('sun', 'SUN'))
    light.data.energy, light.data.angle = sun, 0.3
    light.rotation_euler = (0.7, 0.25, 0.9)
    camera = bpy.data.objects.new('camera', bpy.data.cameras.new('camera'))
    camera.data.lens = lens
    camera.location = eye
    camera.rotation_euler = (Vector(aim) - Vector(eye)).to_track_quat('-Z', 'Y').to_euler()
    for t in (light, camera):
        scene.collection.objects.link(t)
    scene.camera = camera
    scene.render.engine = 'CYCLES'
    scene.cycles.samples, scene.cycles.use_denoising = 24, True
    scene.render.resolution_x, scene.render.resolution_y = size
    scene.render.filepath = path
    bpy.ops.render.render(write_still=True)
    for t in (light, camera):
        bpy.data.objects.remove(t)
