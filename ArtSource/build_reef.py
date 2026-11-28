"""Generate the editable Nursery reef kit and export its Unity meshes."""
import math
import random
from pathlib import Path

import bpy
from mathutils import Vector, noise

ROOT = Path(__file__).resolve().parents[1]
EXPORT = ROOT / "Assets" / "Resources" / "ReefKit"
RNG = random.Random(7328)


def mesh(name, vertices, faces):
    data = bpy.data.meshes.new(name)
    data.from_pydata(vertices, [], faces)
    data.update()
    obj = bpy.data.objects.new(name, data)
    bpy.context.collection.objects.link(obj)
    for face in data.polygons:
        face.use_smooth = True
    return obj


def colorize(obj, base, accent, scale=4.0):
    colors = obj.data.color_attributes.new(name="ReefColor", type="FLOAT_COLOR", domain="POINT")
    for vertex in obj.data.vertices:
        point = vertex.co
        mottling = noise.fractal(point * scale + Vector((6.3, 2.1, 7.9)), 1.0, 2.0, 3)
        light = min(1, max(0, 0.43 + 0.62 * mottling + 0.28 * point.z))
        colors.data[vertex.index].color = tuple(
            a + (b - a) * light for a, b in zip(base, accent)
        ) + (1.0,)


def tube(vertices, faces, points, widths, sides=9):
    start = len(vertices)
    for index, (point, width) in enumerate(zip(points, widths)):
        direction = (points[min(index + 1, len(points) - 1)] - points[max(0, index - 1)]).normalized()
        reference = Vector((0, 0, 1)) if abs(direction.z) < .84 else Vector((0, 1, 0))
        right = direction.cross(reference).normalized()
        forward = direction.cross(right)
        for side in range(sides):
            angle = math.tau * side / sides
            vertices.append(point + width * (right * math.cos(angle) + forward * math.sin(angle)))
    for ring in range(len(points) - 1):
        for side in range(sides):
            a = start + ring * sides + side
            b = start + ring * sides + (side + 1) % sides
            faces.append((a, b, b + sides, a + sides))
    faces.append(tuple(range(start + sides - 1, start - 1, -1)))
    end = start + (len(points) - 1) * sides
    faces.append(tuple(range(end, end + sides)))


def limestone(name, seed):
    bpy.ops.mesh.primitive_ico_sphere_add(subdivisions=4)
    obj = bpy.context.object
    obj.name = name
    offset = Vector((seed, seed * 0.64, seed * 2.17))
    for vert in obj.data.vertices:
        p = vert.co.copy()
        rough = noise.fractal(p * 2.8 + offset, 0.9, 2.1, 4)
        shelf = .11 * math.sin(p.z * 19 + noise.noise(p * 2.3 + offset) * 3.1)
        p *= 1 + rough * .33 + shelf
        p.x *= 1.1
        p.y *= .82
        p.z = p.z * .64 + .24 + p.x * .17
        vert.co = p
    for face in obj.data.polygons:
        face.use_smooth = True
    colorize(obj, (.10, .16, .14), (.43, .45, .32), 3.2)
    return obj


def staghorn():
    vertices, faces = [], []

    def branch(base, direction, length, radius, depth):
        bend = Vector((RNG.uniform(-.28, .28), RNG.uniform(-.28, .28), .18))
        points = [base + length * (direction * t + bend * t * t) for t in (0, .25, .5, .75, 1)]
        tube(vertices, faces, points, [radius * x for x in (1, .87, .71, .53, .22)])
        if depth == 0:
            return
        for index in (2, 3, 4):
            angle = RNG.uniform(0, math.tau)
            spread = RNG.uniform(.48, .94)
            child = Vector((math.cos(angle) * spread, math.sin(angle) * spread, .8))
            branch(points[index], (direction * .4 + child).normalized(), length * RNG.uniform(.42, .71),
                   radius * RNG.uniform(.40, .63), depth - 1)

    for index in range(7):
        angle = index * math.tau / 7
        direction = Vector((.53 * math.cos(angle), .53 * math.sin(angle), 1)).normalized()
        branch(Vector((.07 * math.cos(angle), .07 * math.sin(angle), -.05)), direction,
               RNG.uniform(.52, .83), RNG.uniform(.069, .105), 3)
    obj = mesh("Staghorn", vertices, faces)
    colorize(obj, (.20, .072, .047), (.72, .39, .23), 8)
    return obj


def plates():
    vertices, faces = [], []
    tube(vertices, faces, [Vector((0, 0, -.06)), Vector((.04, 0, .66))], [.16, .09])
    sectors, rings = 72, 8
    for index in range(4):
        start = len(vertices)
        radius = .47 + index * .085
        height = .19 + index * .20
        phase = index * 2.22
        for layer in (0, 1):
            for ring in range(rings + 1):
                t = max(.018, ring / rings)
                for side in range(sectors):
                    a = side * math.tau / sectors
                    r = radius * t * (1 + .17 * math.cos(a * 5 + phase) + .085 * math.cos(a * 9 - phase))
                    z = height + t * (.083 * math.cos(a + phase) + .043 * math.sin(a * 7))
                    z += .032 * math.sin(t * 33 + math.cos(a * 5)) * t + layer * .038
                    vertices.append((math.cos(a) * r + .13 * math.cos(phase), math.sin(a) * r, z))
        stride = (rings + 1) * sectors
        for ring in range(rings):
            for side in range(sectors):
                a = start + ring * sectors + side
                b = start + ring * sectors + (side + 1) % sectors
                faces.append((a, b, b + sectors, a + sectors))
                faces.append((a + stride, a + stride + sectors, b + stride + sectors, b + stride))
        edge = start + rings * sectors
        for side in range(sectors):
            a, b = edge + side, edge + (side + 1) % sectors
            faces.append((a, a + stride, b + stride, b))
    obj = mesh("PlateCoral", vertices, faces)
    colorize(obj, (.16, .088, .058), (.52, .34, .17), 13)
    return obj


def sponges():
    vertices, faces = [], []
    sides = 32
    for index in range(9):
        angle = index * 2.39996
        x, y = .32 * math.cos(angle), .33 * math.sin(angle)
        height, width = RNG.uniform(.34, .93), RNG.uniform(.078, .18)
        start = len(vertices)
        rings = ((0, .65), (.24, .85), (.57, .96), (.84, 1.13), (1, 1.02), (1, .68), (.81, .56), (.44, .40))
        for t, factor in rings:
            for side in range(sides):
                a = side * math.tau / sides
                r = width * factor * (1 + .065 * math.cos(a * 5 + index))
                z = height * t + .036 * t * math.sin(a * 3 + index)
                vertices.append((x + r * math.cos(a) + x * t * .43, y + r * math.sin(a) + y * t * .43, z - .06))
        for ring in range(len(rings) - 1):
            for side in range(sides):
                a = start + ring * sides + side
                b = start + ring * sides + (side + 1) % sides
                faces.append((a, b, b + sides, a + sides))
        end = start + sides * (len(rings) - 1)
        faces.append(tuple(range(end, end + sides)))
    obj = mesh("TubeSponges", vertices, faces)
    colorize(obj, (.16, .068, .036), (.57, .26, .087), 10)
    colors = obj.data.color_attributes["ReefColor"]
    for vertex in obj.data.vertices:
        if vertex.index % (8 * sides) >= 6 * sides:
            rgba = colors.data[vertex.index].color
            colors.data[vertex.index].color = (*[c * .29 for c in rgba[:3]], 1)
    return obj


def seagrass():
    vertices, faces = [], []
    steps = 12
    for index in range(31):
        angle = RNG.uniform(0, math.tau)
        direction = Vector((math.cos(angle), math.sin(angle), 0))
        right = Vector((-direction.y, direction.x, 0))
        base = direction * RNG.uniform(.01, .43)
        height, bend, width = RNG.uniform(.29, .83), RNG.uniform(.13, .43), RNG.uniform(.018, .045)
        start = len(vertices)
        for step in range(steps + 1):
            t = step / steps
            p = base + direction * bend * t ** 1.65 + Vector((0, 0, height * (t - .20 * t * t)))
            w = width * max(.02, math.sin(math.pi * (.15 + .85 * t)))
            vertices.extend((p - right * w, p + Vector((0, 0, .012 * (1 - t))), p + right * w))
        for step in range(steps):
            a = start + step * 3
            faces.extend(((a, a + 1, a + 4, a + 3), (a + 1, a + 2, a + 5, a + 4)))
    obj = mesh("Seagrass", vertices, faces)
    colorize(obj, (.047, .12, .028), (.22, .35, .084), 8)
    return obj


def kelp():
    vertices, faces = [], []
    for stem_index in range(4):
        phase = stem_index * math.tau / 4
        height = RNG.uniform(3.2, 4.8)
        direction = Vector((math.cos(phase), math.sin(phase), 0))
        side = Vector((-direction.y, direction.x, 0))
        stem = [direction * (.12 + .52 * (j / 18) ** 1.5) + side * (.25 * math.sin(j * .26))
                + Vector((0, 0, height * j / 18)) for j in range(19)]
        tube(vertices, faces, stem, [.054 * (1 - .87 * j / 18) for j in range(19)], 8)
        for j in range(3, 19):
            angle = phase + j * 2.39996
            out = Vector((math.cos(angle), math.sin(angle), .55)).normalized()
            across = Vector((-out.y, out.x, 0)).normalized()
            length = RNG.uniform(.45, .89) * (1 - .38 * (j / 18) ** 3)
            start = len(vertices)
            for step in range(10):
                t = step / 9
                center = stem[j] + out * length * t + Vector((0, 0, .40 * length * t * t))
                width = length * (.16 * math.sin(math.pi * t) + .006)
                ridge = Vector((0, 0, math.sin(t * math.pi) * .052))
                vertices.extend((center - across * width, center + ridge, center + across * width))
            for step in range(9):
                v = start + step * 3
                faces.extend(((v, v + 1, v + 4, v + 3), (v + 1, v + 2, v + 5, v + 4)))
    obj = mesh("Kelp", vertices, faces)
    colorize(obj, (.023, .125, .050), (.16, .47, .15), 3.5)
    return obj


bpy.ops.wm.read_factory_settings(use_empty=True)
EXPORT.mkdir(parents=True, exist_ok=True)
kit = [limestone("LimestoneShelf", 1.31), limestone("LimestoneBoulder", 8.79),
       staghorn(), plates(), sponges(), seagrass(), kelp()]

material = bpy.data.materials.new("Reef vertex color")
material.use_nodes = True
nodes = material.node_tree.nodes
colors = nodes.new("ShaderNodeVertexColor")
colors.layer_name = "ReefColor"
material.node_tree.links.new(colors.outputs["Color"], nodes["Principled BSDF"].inputs["Base Color"])
nodes["Principled BSDF"].inputs["Roughness"].default_value = .81

for index, obj in enumerate(kit):
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    obj.data.materials.append(material)
    bpy.ops.export_scene.fbx(filepath=str(EXPORT / f"{obj.name}.fbx"), use_selection=True,
                             object_types={"MESH"}, axis_forward="-Z", axis_up="Y",
                             apply_unit_scale=True, apply_scale_options="FBX_SCALE_UNITS",
                             bake_space_transform=True, add_leaf_bones=False, colors_type="SRGB")
    obj.location = ((index % 3) * 3.2 - 3.2, (index // 3) * 3.0, 0)

bpy.ops.object.select_all(action="DESELECT")
for screen in bpy.data.screens:
    for area in screen.areas:
        if area.type == "VIEW_3D":
            area.spaces.active.shading.type = "MATERIAL"
bpy.context.preferences.filepaths.save_version = 0
bpy.ops.wm.save_as_mainfile(filepath=str(ROOT / "ArtSource" / "NurseryReef.blend"))
