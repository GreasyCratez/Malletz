"""Malletz's panel, rendered in Blender 5.x (Cycles).

    python tools/panel_paint.py
    blender -b -P tools/render_plates.py -- --all [--draft]
    blender -b -P tools/render_plates.py -- --page PLAY [--page BAR ...] [--draft]
    blender -b -P tools/render_plates.py -- --bars [--look wood] [--draft]
    python tools/render_plates.py            cuts the renders of the bars into film strips (tools/chassis/bars_<look>.png)

Writes tools/chassis/plate_<page>.png (draft_<page>.png with --draft) and chassis/pointer.json: where a knob's cap
sits relative to its place on the panel. --bars renders PLAY four times more, with bars of wood, metal, glass and stone,
each at rest and struck, into build/bars/. The normal MPC build never runs Blender; the plates are checked in.

A bone painted panel with dark brown print between walnut cheeks; black knobs with brass collars; a small dark glass
beside every knob; on PLAY a dark well with the instrument itself: twenty bars on red cords over a rank of brass tubes.
Positions come from panel_geom.py in screen pixels; the camera is orthographic, tilted G.TILT degrees, so the skin needs
no anchors. All geometry is original. Same route as Contourz and Strataz (handbook references/synth-panel.md).
"""
import json
import math
import sys
from pathlib import Path

try:
    import bmesh
    import bpy
    from mathutils import Vector
except ImportError:                              # plain Python: only the cutting at the end
    bpy = None

TOOLS = Path(__file__).resolve().parent
sys.path.insert(0, str(TOOLS))
import panel  # noqa: E402
import panel_geom as G  # noqa: E402

ARGS = sys.argv[sys.argv.index("--") + 1:] if "--" in sys.argv else []
DRAFT = "--draft" in ARGS
RUN_ALL = "--all" in ARGS
PAGES_TO_RENDER = G.PAGES if RUN_ALL else [b for a, b in zip(ARGS, ARGS[1:]) if a == "--page"]
LOOKS = [n for n, _, _ in panel.LOOKS]
BAR_DIR = TOOLS.parent / "build/bars"
OUT = TOOLS / "chassis"
T = math.radians(G.TILT)
ST, CT = math.sin(T), math.cos(T)
Z = G.PANEL_Z
KNOB_BODY, KNOB_TOP = (26, 27, 27), (40, 42, 41)         # what the materials are given; the light lifts them
EXPOSURE = 0.86                   # a pale panel needs this much light or it turns grey


def wx(px):
    return (px - G.W / 2.0) / G.PPU


def wy(py, z):
    return ((G.H / 2.0 - py) / G.PPU - z * ST) / CT


def srgb(c):
    return tuple(((v / 255.0) / 12.92) if v / 255.0 <= 0.04045 else (((v / 255.0) + 0.055) / 1.055) ** 2.4 for v in c)


def setup_scene():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.render.engine = "CYCLES"
    scene.cycles.samples = 48 if DRAFT else 192
    scene.cycles.use_denoising = True
    prefs = bpy.context.preferences.addons["cycles"].preferences
    for backend in ("OPTIX", "CUDA", "HIP", "METAL"):
        try:
            prefs.compute_device_type = backend
            prefs.refresh_devices()
            if any(dev.type == backend for dev in prefs.devices):
                for dev in prefs.devices:
                    dev.use = dev.type == backend
                scene.cycles.device = "GPU"
                break
        except (TypeError, RuntimeError):
            continue
    scene.render.resolution_x, scene.render.resolution_y = G.W, G.H
    scene.render.resolution_percentage = 100
    scene.render.image_settings.color_mode = "RGB"
    scene.world = bpy.data.worlds.new("Warm studio")
    scene.world.use_nodes = True
    scene.world.node_tree.nodes["Background"].inputs[0].default_value = (0.18, 0.17, 0.19, 1)
    scene.world.node_tree.nodes["Background"].inputs[1].default_value = 0.55
    scene.view_settings.view_transform = "Standard"
    scene.view_settings.look = "None"
    scene.view_settings.exposure = EXPOSURE
    return scene


def material(name, color, metal=0.0, rough=0.4, coat=0.0, spec=None):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    p = m.node_tree.nodes["Principled BSDF"]
    p.inputs["Base Color"].default_value = (*color, 1)
    p.inputs["Metallic"].default_value = metal
    p.inputs["Roughness"].default_value = rough
    if coat:
        p.inputs["Coat Weight"].default_value = coat
        p.inputs["Coat Roughness"].default_value = 0.10
    if spec is not None:
        p.inputs["Specular IOR Level"].default_value = spec
    return m


def grain(m, scale, strength):
    nt = m.node_tree
    noise = nt.nodes.new("ShaderNodeTexNoise")
    noise.inputs["Scale"].default_value = scale
    bump = nt.nodes.new("ShaderNodeBump")
    bump.inputs["Strength"].default_value = strength
    bump.inputs["Distance"].default_value = 0.01
    nt.links.new(noise.outputs["Fac"], bump.inputs["Height"])
    nt.links.new(bump.outputs["Normal"], nt.nodes["Principled BSDF"].inputs["Normal"])
    return m


def projected(m, picture, x0, y0, w, h, z, top_only=None, emit=0.0):
    nt = m.node_tree
    bsdf = nt.nodes["Principled BSDF"]
    geo = nt.nodes.new("ShaderNodeNewGeometry")
    mp = nt.nodes.new("ShaderNodeMapping")
    mp.inputs["Scale"].default_value = (G.PPU / w, G.PPU * CT / h, 1)
    mp.inputs["Location"].default_value = ((G.W / 2.0 - x0) / w, 1.0 - (G.H / 2.0 - y0) / h + z * ST * G.PPU / h, 0)
    tex = nt.nodes.new("ShaderNodeTexImage")
    tex.image = bpy.data.images.load(str(OUT / picture))
    tex.extension = "EXTEND"
    tex.interpolation = "Cubic"
    nt.links.new(geo.outputs["Position"], mp.inputs["Vector"])
    nt.links.new(mp.outputs["Vector"], tex.inputs["Vector"])
    out = tex.outputs["Color"]
    if top_only is not None:
        sep = nt.nodes.new("ShaderNodeSeparateXYZ")
        top = nt.nodes.new("ShaderNodeMapRange")
        top.inputs["From Min"].default_value, top.inputs["From Max"].default_value = 0.55, 0.90
        mix = nt.nodes.new("ShaderNodeMix")
        mix.data_type = "RGBA"
        mix.inputs["A"].default_value = (*top_only, 1)
        nt.links.new(geo.outputs["Normal"], sep.inputs["Vector"])
        nt.links.new(sep.outputs["Z"], top.inputs["Value"])
        nt.links.new(top.outputs["Result"], mix.inputs["Factor"])
        nt.links.new(out, mix.inputs["B"])
        out = mix.outputs["Result"]
    nt.links.new(out, bsdf.inputs["Base Color"])
    if emit:
        nt.links.new(out, bsdf.inputs["Emission Color"])
        bsdf.inputs["Emission Strength"].default_value = emit
    return m


# Reuse Mothz's walnut grain and finish on both sides of the panel.
def walnut(name="Walnut", tones=((38, 24, 17), (76, 50, 32), (118, 78, 50)), rough=0.72, coat=0.0, spec=0.07, scale=(5.2, 0.30, 5.0), shift=0.0, bands=1.7, wild=5.5):
    """Matte oiled dark walnut cheeks; with other tones, the rosewood of the bars."""
    m = material(name, (0.10, 0.06, 0.035), 0.0, rough, coat, spec)
    nt = m.node_tree
    bsdf = nt.nodes["Principled BSDF"]
    geo = nt.nodes.new("ShaderNodeNewGeometry")
    mp = nt.nodes.new("ShaderNodeMapping")
    mp.inputs["Scale"].default_value = scale
    mp.inputs["Location"].default_value = (shift, shift * 0.37, 0)
    wave = nt.nodes.new("ShaderNodeTexWave")
    wave.wave_type = "BANDS"
    wave.bands_direction = "X"
    wave.inputs["Scale"].default_value = bands
    wave.inputs["Distortion"].default_value = wild
    wave.inputs["Detail"].default_value = 4.5
    wave.inputs["Detail Scale"].default_value = 1.4
    fine = nt.nodes.new("ShaderNodeTexNoise")
    fine.inputs["Scale"].default_value = 28.0
    fine.inputs["Detail"].default_value = 6.0
    add = nt.nodes.new("ShaderNodeMath")
    add.operation = "MULTIPLY_ADD"
    add.inputs[1].default_value = 0.35
    ramp = nt.nodes.new("ShaderNodeValToRGB")
    e = ramp.color_ramp.elements
    e[0].position, e[0].color = 0.16, (*srgb(tones[0]), 1)
    e[1].position, e[1].color = 0.94, (*srgb(tones[2]), 1)
    mid = ramp.color_ramp.elements.new(0.54)
    mid.color = (*srgb(tones[1]), 1)
    bump = nt.nodes.new("ShaderNodeBump")
    bump.inputs["Strength"].default_value = 0.06
    bump.inputs["Distance"].default_value = 0.01
    nt.links.new(geo.outputs["Position"], mp.inputs["Vector"])
    nt.links.new(mp.outputs["Vector"], wave.inputs["Vector"])
    nt.links.new(mp.outputs["Vector"], fine.inputs["Vector"])
    nt.links.new(fine.outputs["Fac"], add.inputs[0])
    nt.links.new(wave.outputs["Fac"], add.inputs[2])
    nt.links.new(add.outputs["Value"], ramp.inputs["Fac"])
    nt.links.new(ramp.outputs["Color"], bsdf.inputs["Base Color"])
    nt.links.new(fine.outputs["Fac"], bump.inputs["Height"])
    nt.links.new(bump.outputs["Normal"], bsdf.inputs["Normal"])
    return m


def stone(name, shift):
    """honed green-grey stone with flecks"""
    m = grain(material(name, (0.2, 0.2, 0.2), 0.0, 0.62, 0.0, 0.22), 24.0, 0.10)
    nt = m.node_tree
    geo, mp = nt.nodes.new("ShaderNodeNewGeometry"), nt.nodes.new("ShaderNodeMapping")
    mp.inputs["Location"].default_value = (shift, shift * 0.6, 0)
    big, fine = nt.nodes.new("ShaderNodeTexNoise"), nt.nodes.new("ShaderNodeTexNoise")
    big.inputs["Scale"].default_value, big.inputs["Detail"].default_value = 2.6, 8.0
    fine.inputs["Scale"].default_value, fine.inputs["Detail"].default_value = 26.0, 3.0
    add, ramp = nt.nodes.new("ShaderNodeMath"), nt.nodes.new("ShaderNodeValToRGB")
    add.operation = "MULTIPLY_ADD"
    add.inputs[1].default_value = 0.55
    e = ramp.color_ramp.elements
    e[0].position, e[0].color = 0.52, (*srgb((66, 76, 72)), 1)
    e[1].position, e[1].color = 1.02, (*srgb((160, 168, 156)), 1)
    nt.links.new(geo.outputs["Position"], mp.inputs["Vector"])
    for t in (big, fine):
        nt.links.new(mp.outputs["Vector"], t.inputs["Vector"])
    nt.links.new(fine.outputs["Fac"], add.inputs[0])
    nt.links.new(big.outputs["Fac"], add.inputs[2])
    nt.links.new(add.outputs["Value"], ramp.inputs["Fac"])
    nt.links.new(ramp.outputs["Color"], nt.nodes["Principled BSDF"].inputs["Base Color"])
    return m


def finish(o, name, mat, bevel=0.0, segments=4):
    o.name = name
    o.data.materials.append(mat)
    if bevel:
        mod = o.modifiers.new("Rolled edge", "BEVEL")
        mod.width, mod.segments = bevel, segments
        normal = o.modifiers.new("Machined normals", "WEIGHTED_NORMAL")
        normal.keep_sharp = True
    return o


def box(name, loc, dims, mat, bevel=0.03, segments=4):
    bpy.ops.mesh.primitive_cube_add(size=1, location=loc)
    o = bpy.context.object
    o.dimensions = dims
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    return finish(o, name, mat, bevel, segments)


def slab(name, x0, y0, x1, y1, z1, h, mat, bevel=0.03, segments=4):
    ya, yb = wy(y0, z1), wy(y1, z1)
    return box(name, (wx((x0 + x1) / 2.0), (ya + yb) / 2.0, z1 - h / 2.0),
               ((x1 - x0) / G.PPU, ya - yb, h), mat, bevel, segments)


def lathe(scene, name, x, y, z0, profile, mat, flutes=0, depth=0.0, seg=200):
    bm = bmesh.new()
    loops = []
    for zf, rf, kw in profile:
        loop = []
        for i in range(seg):
            a = i * math.tau / seg
            g = (0.5 - 0.5 * math.cos(flutes * a)) ** 1.6 if flutes else 0.0
            r = rf * (1.0 - depth * kw * g)
            loop.append(bm.verts.new((r * math.cos(a), r * math.sin(a), zf)))
        loops.append(loop)
    for la, lb in zip(loops, loops[1:]):
        for i in range(seg):
            j = (i + 1) % seg
            bm.faces.new((la[i], la[j], lb[j], lb[i]))
    bm.faces.new(loops[-1])
    bm.faces.new(list(reversed(loops[0])))
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me)
    bm.free()
    for f in me.polygons:
        f.use_smooth = len(f.vertices) == 4
    o = bpy.data.objects.new(name, me)
    o.location = (x, y, z0)
    scene.collection.objects.link(o)
    me.materials.append(mat)
    return o


def render_page(page_name, look="wood", lit=False, target=None):
    scene = setup_scene()
    PANEL = srgb(G.CREAM)
    black = material("Knob black", srgb(KNOB_BODY), 0.0, 0.44, 0.0, 0.30)          # satin, no clear coat: not plastic
    captop = material("Knob cap", srgb(KNOB_TOP), 0.0, 0.50, 0.0, 0.25)
    brass = material("Brass", (0.80, 0.50, 0.17), 1.0, 0.27)
    collar = brass
    bezel = material("Bezel", (0.016, 0.015, 0.016), 0.0, 0.42, 0.15)
    rim = material("Window rim", (0.007, 0.006, 0.008), 0.0, 0.28, 0.4)
    slot = material("Slot", (0.002, 0.002, 0.003), 0.0, 0.8)
    glass = material("Readout glass", (0.007, 0.006, 0.005), 0.0, 0.45, 0.0, 0.10)
    steel = material("Screw", (0.60, 0.58, 0.54), 1.0, 0.34)
    base = material("Chassis", (0.010, 0.009, 0.012), 0.0, 0.6)

    R, KH = G.KNOB

    def knob(px, py):
        x, y = wx(px), wy(py, Z)
        h = KH
        lathe(scene, "Knob skirt", x, y, Z, [
            (0, 0.965 * R, 0), (0.03 * h, R, 0), (0.09 * h, R, 0),
            (0.13 * h, 0.95 * R, 0), (0.22 * h, 0.76 * R, 0), (0.24 * h, 0.70 * R, 0),
        ], black)
        lathe(scene, "Knob grip", x, y, Z, [
            (0.20 * h, 0.735 * R, 0), (0.25 * h, 0.735 * R, 1),
            (0.86 * h, 0.70 * R, 1), (0.90 * h, 0.695 * R, 0),
        ], black, flutes=40, depth=0.045, seg=360)
        lathe(scene, "Knob collar", x, y, Z, [
            (0.89 * h, 0.70 * R, 0), (0.95 * h, 0.70 * R, 0),
            (0.995 * h, 0.655 * R, 0), (1.0 * h, 0.60 * R, 0),
        ], collar)
        lathe(scene, "Knob cap", x, y, Z, [
            (0.99 * h, 0.61 * R, 0), (1.012 * h, 0.585 * R, 0),
            (1.008 * h, 0.40 * R, 0), (1.004 * h, 0.02 * R, 0),
        ], captop)

    def window(q):
        x0, y0, x1, y1 = q
        slab("Well", x0 - 2, y0 - 2, x1 + 2, y1 + 2, Z + 0.004, 0.02, slot, 0)
        slab("Glass", x0, y0, x1, y1, Z + 0.012, 0.02, glass, 0)
        w = 4
        for a in ((x0 - w, y0 - w, x1 + w, y0), (x0 - w, y1, x1 + w, y1 + w),
                  (x0 - w, y0 - w, x0, y1 + w), (x1, y0 - w, x1 + w, y1 + w)):
            slab("Rim", *a, Z + 0.045, 0.06, rim, 0.014, 3)

    def rod(name, a, b, r, mat, seg=20):
        """a round rod between two points of the scene"""
        a, b = Vector(a), Vector(b)
        bpy.ops.mesh.primitive_cylinder_add(radius=r, depth=(b - a).length, location=(a + b) / 2, vertices=seg)
        o = bpy.context.object
        o.rotation_euler = (b - a).to_track_quat("Z", "Y").to_euler()
        for f in o.data.polygons:
            f.use_smooth = len(f.vertices) == 4
        o.name = name
        o.data.materials.append(mat)
        return o

    def the_bars():
        x0, y0, x1, y1 = G.WELL
        dark = grain(material("Well", srgb((30, 21, 17)), 0.0, 0.80, 0.0, 0.10), 60.0, 0.05)
        slab("Well floor", x0, y0, x1, y1, Z + 0.006, 0.02, dark, 0)
        frame_m = walnut("Well frame", ((46, 28, 20), (84, 52, 34), (122, 80, 50)), 0.55, 0.12, 0.20)
        b = 7
        for a in ((x0 - b, y0 - b, x1 + b, y0), (x0 - b, y1, x1 + b, y1 + b), (x0 - b, y0 - b, x0, y1 + b), (x1, y0 - b, x1 + b, y1 + b)):
            slab("Well frame", *a, Z + 0.15, 0.18, frame_m, 0.022, 4)
        # the tubes lie behind the bars, each with a rolled lip at its end
        for cx, top, bot, r in G.tubes():
            zc = Z + 0.05
            ru = r / G.PPU
            a, e = (wx(cx), wy(top, zc), zc), (wx(cx), wy(bot, zc), zc)
            rod("Tube", a, e, ru, brass, 48)
            rod("Tube lip", (e[0], e[1] + 0.05, zc), (e[0], e[1] - 0.012, zc), ru * 1.13, brass, 48)
            rod("Tube mouth", (e[0], e[1] - 0.008, zc), (e[0], e[1] - 0.016, zc), ru * 0.90, slot, 48)
        bars = G.bars()
        zt = Z + 0.46                                             # the top of a bar
        glow = srgb((255, 166, 72))
        for k, (bx0, by0, bx1, by1) in enumerate(bars):
            if look == "wood":
                m = walnut("Rosewood %d" % k, ((62, 20, 12), (106, 36, 19), (150, 64, 32)), 0.36, 0.45, 0.35, (3.0, 0.34, 5.0), k * 1.7, 0.75, 9.0)
            elif look == "metal":
                m = grain(material("Bar metal %d" % k, (0.40, 0.39, 0.365), 1.0, 0.46), 90.0, 0.03)
            elif look == "glass":
                m = material("Bar glass %d" % k, srgb((206, 240, 232)), 0.0, 0.07, 0.5)
                n = m.node_tree.nodes["Principled BSDF"]
                n.inputs["Transmission Weight"].default_value = 0.88
                n.inputs["IOR"].default_value = 1.30
            else:
                m = stone("Bar stone %d" % k, k * 3.1)
            if lit:
                n = m.node_tree.nodes["Principled BSDF"]
                n.inputs["Emission Color"].default_value = (*glow, 1)
                n.inputs["Emission Strength"].default_value = {"wood": 0.085, "metal": 0.17, "glass": 0.16, "stone": 0.075}[look]
            slab("Bar", bx0, by0, bx1, by1, zt, 0.15, m, 0.055 if look != "stone" else 0.025, 8)
            for u in (0.224, 0.776):                              # the holes, with their cord
                hx, hy = wx((bx0 + bx1) / 2.0), wy(by0 + (by1 - by0) * u, zt)
                rod("Hole", (hx, hy, zt - 0.02), (hx, hy, zt + 0.002), 0.046, slot, 24)
                rod("Peg", (hx, hy, zt - 0.02), (hx, hy, zt + 0.016), 0.028, brass, 24)
        cord = material("Cord", srgb((150, 40, 30)), 0.0, 0.75)
        n = panel.NATURALS
        for row in (bars[:n], bars[n:]):
            for u in (0.224, 0.776):
                pts = [(x0 + 1, row[0])] + [((q[0] + q[2]) / 2.0, q) for q in row] + [(x1 - 1, row[-1])]
                zc = zt - 0.09
                spots = [(wx(px), wy(q[1] + (q[3] - q[1]) * u, zc), zc) for px, q in pts]
                for a, e in zip(spots, spots[1:]):
                    rod("Cord", a, e, 0.017, cord, 12)

    def screw(px, py, r=0.075):
        x, y = wx(px), wy(py, Z)
        lathe(scene, "Screw", x, y, Z, [
            (0, r, 0), (0.02, r, 0), (0.035, 0.8 * r, 0), (0.04, 0.5 * r, 0), (0.04, 0.01, 0),
        ], steel, seg=48)
        box("Screw slot", (x, y, Z + 0.04), (1.5 * r, 0.22 * r, 0.02), slot, 0)

    def area(name, loc, power, color, size, height, aim=(0, 0, 0.3)):
        bpy.ops.object.light_add(type="AREA", location=loc)
        o = bpy.context.object
        o.name = name
        o.rotation_euler = (Vector(aim) - o.location).to_track_quat("-Z", "Y").to_euler()
        o.data.energy, o.data.color = power, color
        o.data.shape = "RECTANGLE"
        o.data.size, o.data.size_y = size, height

    slab("Chassis", -120, -120, G.W + 120, G.H + 160, 0.10, 0.4, base, 0)
    panel_m = grain(
        projected(material("Enamel panel", PANEL, 0.0, 0.70, 0.0, 0.12),
                  G.plate(page_name, "print"), 0, 0, G.W, G.H, Z, top_only=PANEL),
        420.0, 0.025,
    )
    slab("Panel", G.CHEEK - 2, -60, G.W - G.CHEEK + 2, G.H + 90, Z, 0.30, panel_m, 0.02, 3)
    wood = walnut()
    slab("Cheek L", -80, -90, G.CHEEK, G.H + 140, Z + 0.34, 0.9, wood, 0.06, 8)
    slab("Cheek R", G.W - G.CHEEK, -90, G.W + 80, G.H + 140, Z + 0.34, 0.9, wood, 0.06, 8)
    for _, cell, _ in G.cells(page_name):
        p = G.parts(cell)
        knob(*p["knob"])
        window(p["window"])
    if page_name == "PLAY":
        the_bars()

    # Studio 4-point lighting (warm key + soft front + cool cyan-tinted rim right + subtle back strip)
    area("Key softbox", (-8, 6, 15), 760, (1.0, 0.97, 0.92), 9, 6)
    area("Front fill", (2, -12, 9), 300, (1.0, 0.98, 0.96), 14, 4)
    area("Right edge", (12, 2, 7), 230, (0.90, 0.95, 1.0), 4, 8)
    area("Back strip", (0, 10, 7), 220, (1.0, 0.95, 0.88), 13, 1.2)

    bpy.ops.object.camera_add(location=(0, -ST * 40, CT * 40), rotation=(T, 0, 0))
    cam = bpy.context.object
    cam.data.type = "ORTHO"
    cam.data.ortho_scale = G.W / G.PPU
    cam.data.clip_end = 500
    scene.camera = cam

    (OUT / "pointer.json").write_text(json.dumps(dict(
        dy=round(-KH * 1.008 * ST * G.PPU, 2),
        rx=round(R * G.CAP * G.PPU, 2),
        ry=round(R * G.CAP * CT * G.PPU, 2),
    ), indent=1) + "\n")
    scene.render.filepath = str(target or OUT / G.plate(page_name, "draft" if DRAFT else "plate"))
    bpy.ops.render.render(write_still=True)


def cut():
    """build/bars/ -> one film strip a look: every bar at rest and at three strengths. A struck bar glows and, because it
    swings faster than the eye, its ends blur along the bar and across it."""
    import numpy as np
    from PIL import Image
    lin = lambda v: np.where(v <= .04045, v / 12.92, ((v + .055) / 1.055) ** 2.4)
    enc = lambda v: np.where(v <= .0031308, v * 12.92, 1.055 * np.maximum(v, 0) ** (1 / 2.4) - .055)
    load = lambda look, s: lin(np.asarray(Image.open(BAR_DIR / ("%s_%s.png" % (look, s))).convert("RGB"), np.float32) / 255)
    c = G.CUT
    assert panel.LEVELS == 4
    for look in LOOKS:
        rest, lit = load(look, "rest"), load(look, "lit")
        cuts = G.bars()
        wide, high = max(b[2] - b[0] for b in cuts) + 2 * c, max(b[3] - b[1] for b in cuts) + 2 * c
        sheet = Image.new("RGB", (wide * len(cuts), high * panel.LEVELS))
        for k, (x0, y0, x1, y1) in enumerate(cuts):
            for lv, (glow, move) in enumerate(((0, 0), (.28, 1), (.62, 2), (1.0, 3))):
                pic = rest + (lit - rest) * glow
                shifts = [round(move * math.sin(2 * math.pi * (q + .5) / 24)) for q in range(24)] if move else [0]
                acc = sum(pic[y0 - c + d:y1 + c + d, x0 - c:x1 + c] for d in shifts) / len(shifts)
                edge = rest[y0 - c:y1 + c, x0 - c:x1 + c]          # the picture's own edge stays still, so no seam shows
                m = np.ones(acc.shape[:2], np.float32)
                m[0], m[-1], m[:, 0], m[:, -1] = 0, 0, 0, 0
                acc = edge + (acc - edge) * m[..., None]
                sheet.paste(Image.fromarray((np.clip(enc(acc), 0, 1) * 255 + .5).astype("u1")), (k * wide, lv * high))
        sheet.save(OUT / ("bars_%s.png" % look), optimize=True)
    print("bars: %d looks, %d bars, %d strengths" % (len(LOOKS), len(cuts), panel.LEVELS))


if __name__ == "__main__":
    if bpy is None:
        cut()
    for pname in PAGES_TO_RENDER if bpy else []:
        print("Rendering 3D plate:", pname, flush=True)
        render_page(pname)
    if bpy and "--bars" in ARGS:
        BAR_DIR.mkdir(parents=True, exist_ok=True)
        only = [b for a, b in zip(ARGS, ARGS[1:]) if a == "--look"]
        for look in only or LOOKS:
            for state in ("rest", "lit"):
                print("Rendering bars:", look, state, flush=True)
                render_page("PLAY", look, state == "lit", BAR_DIR / ("%s_%s.png" % (look, state)))
