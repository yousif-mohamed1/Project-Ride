"""Turns a .blend file into the .mesh file the game loads. Run it after every change in Blender:

    blender --background models/bike.blend --python models/export.py

Every collection is one thing the game knows by name, and every material in it becomes one piece. The offset of a
collection (Collection properties > Instancing) is the point the game turns it around. The colour,
roughness, metal, coat and glow of a material come along too. Blender: x = right, y = forwards, z = up, in metres.
"""
import bpy, os, struct
from array import array
from mathutils import Matrix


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
    return struct.pack('<7f', *color, rough, metal, coat, glow)


def export(path):
    scene = bpy.context.evaluated_depsgraph_get()
    pieces = {}
    for group in bpy.data.collections:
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
                known, points, corners = pieces.setdefault((group.name, material.name), ({}, array('f'), array('I')))
                for loop in triangle.loops:
                    p, n = spots[mesh.loops[loop].vertex_index].co, normals[loop].vector
                    uv = picture[loop].uv if picture else (0, 0)
                    point = (p.x, p.z, -p.y, n.x, n.z, -n.y, uv[0], 1 - uv[1] if picture else 0)
                    key = tuple(round(v, 4) for v in point)
                    if key not in known:
                        known[key] = len(known)
                        points.extend(point)
                    corners.append(known[key])
            solid.to_mesh_clear()
    names = sorted({material for _, material in pieces})
    with open(path, 'wb') as out:
        out.write(b'RIDE' + struct.pack('<2I', 1, len(names)))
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
