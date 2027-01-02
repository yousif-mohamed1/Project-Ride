"""Turns a .blend file into the .mesh file the game loads. Run it after every change in Blender:

    blender --background models/bike.blend --python models/export.py

Every collection is one thing the game knows by name, and every material in it becomes one piece. The offset of a
collection (Collection properties > Instancing) is the point the game turns it around. The colour,
roughness, metal, coat and glow of a material come along too. Blender: x = right, y = forwards, z = up, in metres.

A material may have these properties of its own (Material > Custom Properties):
    surface  a picture in models/surfaces, for example "leather"
    size     how many metres one picture covers
    bump     how many metres it is deep
    both     the faces are seen from both sides, like leaves
A collection with the property "shade" (in metres) gets the shadows that its own folds and corners throw on it, out to
that distance. They are worked out here, and come along as the length of the normals.
"""
import bpy, os, struct
from array import array
from mathutils import Matrix, Vector
from mathutils.bvhtree import BVHTree
import math


def text(name):
    return name.encode()[:31].ljust(32, b'\0')


def surface(material):
    color, rough, metal, coat, glow = (0.5, 0.5, 0.5), 0.5, 0.0, 0.0, 0.0
    node = next((n for n in material.node_tree.nodes if n.type == 'BSDF_PRINCIPLED'), None) if material.node_tree else None
    if node:
        get = lambda name: node.inputs[name].default_value
        color, rough, metal, coat = tuple(get('Base Color'))[:3], get('Roughness'), get('Metallic'), get('Coat Weight')
        glow = get('Emission Strength')
        if glow > 0:
            color = tuple(get('Emission Color'))[:3]
    picture = material.get('surface', '')
    return struct.pack('<8f', *color, rough, metal, coat, glow, material.get('bump', 0.0)) + text(picture)


def spread(p, normal, flat):
    """Where a point lies on the picture, in metres. Flat things: along the slope, so that tiles and bricks lie level."""
    if flat:
        side = Vector((-normal.y, normal.x, 0))
        side = side.normalized() if side.length > .05 else Vector((1, 0, 0))
        return p.dot(side), p.dot(normal.cross(side))
    a = [abs(v) for v in normal]
    if a[0] > a[1] and a[0] > a[2]:
        return p.y, p.z
    return (p.x, p.z) if a[1] > a[2] else (p.x, p.y)


RAYS = []
for i in range(28):  # even over the half ball, more of them straight up
    r, a = math.sqrt((i + .5) / 28), i * 2.39996323
    RAYS.append((r * math.cos(a), r * math.sin(a), math.sqrt(1 - r * r)))


def shades(tree, at, normal, far):
    """How open this place is: 0..1."""
    a = normal.orthogonal().normalized()
    b = normal.cross(a)
    start, free = at + normal * far * .01, 0
    for x, y, z in RAYS:
        hit = tree.ray_cast(start, a * x + b * y + normal * z, far)[3]
        free += 1 if hit is None else .35 * hit / far
    return max(.08, free / len(RAYS))


def export(path):
    scene = bpy.context.evaluated_depsgraph_get()
    pieces = {}
    for group in bpy.data.collections:
        far, tree, known_shades = group.get('shade', 0), None, {}
        if far:
            spots, faces = [], []
            for thing in group.objects:
                if thing.type not in ('MESH', 'CURVE') or thing.hide_render:
                    continue
                solid = thing.evaluated_get(scene)
                mesh = solid.to_mesh()
                start = len(spots)
                spots.extend(thing.matrix_world @ v.co for v in mesh.vertices)
                faces.extend([start + i for i in p.vertices] for p in mesh.polygons)
                solid.to_mesh_clear()
            tree = BVHTree.FromPolygons(spots, faces)
            move = group.instance_offset.copy()
        for thing in group.objects:
            if thing.type not in ('MESH', 'CURVE') or thing.hide_render:
                continue
            solid = thing.evaluated_get(scene)
            mesh = solid.to_mesh()
            mesh.transform(Matrix.Translation(-group.instance_offset) @ thing.matrix_world)
            if thing.matrix_world.determinant() < 0:
                mesh.flip_normals()
            mesh.calc_loop_triangles()
            normals, spots = mesh.corner_normals, mesh.vertices
            picture = mesh.uv_layers.active.data if mesh.uv_layers.active else None
            for triangle in mesh.loop_triangles:
                slot = triangle.material_index
                material = thing.material_slots[slot].material if slot < len(thing.material_slots) else None
                if not material:
                    raise SystemExit(f'{group.name}/{thing.name} has a face without a material')
                size, two = material.get('size', 1), material.get('both', False)
                picked = 'surface' in material and not picture
                known, points, corners = pieces.setdefault((group.name, material.name), ({}, array('f'), array('I')))
                for loop in triangle.loops:
                    p, n = spots[mesh.loops[loop].vertex_index].co, normals[loop].vector
                    uv = picture[loop].uv if picture else (0, 0)
                    if picked:
                        u, v = spread(p, triangle.normal, not mesh.polygons[triangle.polygon_index].use_smooth)
                        uv = (u / size, v / size)
                    if tree:
                        spot = (*(round(v, 3) for v in p), *(round(v, 1) for v in n))
                        if spot not in known_shades:
                            known_shades[spot] = shades(tree, p + move, n, far)
                        n = n * known_shades[spot]
                    point = (p.x, p.z, -p.y, n.x, n.z, -n.y, uv[0], 1 - uv[1] if picture or picked else 0)
                    key = tuple(round(v, 4) for v in point)
                    if key not in known:
                        known[key] = len(known)
                        points.extend(point)
                    corners.append(known[key])
                if two:
                    corners.extend((corners[-3], corners[-1], corners[-2]))
            solid.to_mesh_clear()
    names = sorted({material for _, material in pieces})
    with open(path, 'wb') as out:
        out.write(b'RIDE' + struct.pack('<2I', 2, len(names)))
        for name in names:
            out.write(text(name) + surface(bpy.data.materials[name]))
        out.write(struct.pack('<I', len(pieces)))
        for (group, material), (known, points, corners) in sorted(pieces.items()):
            out.write(text(group) + struct.pack('<3I', names.index(material), len(known), len(corners)))
            out.write(points.tobytes() + corners.tobytes())
    triangles = sum(len(c) // 3 for _, _, c in pieces.values())
    print(f'EXPORT {os.path.basename(path)}: {len(pieces)} pieces, {triangles} triangles, {os.path.getsize(path) // 1024} KB')


if __name__ == '__main__':
    export(os.path.splitext(bpy.data.filepath)[0] + '.mesh')
