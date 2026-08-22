#!/usr/bin/env python3
# games/spaceshipment/tools/gen_vircon_assets.py
# --------------------------------------------------------------------------
# NOT part of the original Spaceshipment source, and NOT a reusable/general
# tool like this project's other tools/*.py scripts - a one-shot code
# generator run once during porting to mechanically produce
# src/vircon_assets.c (60+ registerBitmap/registerBitmapTable/registerSound/
# registerFont calls) plus the matching Make.bat png2vircon/wav2vircon lines
# and spaceshipment.xml <texture>/<sound> lists, all in the SAME order (a
# real, easy-to-get-wrong invariant this whole project's asset-bridge
# pattern depends on - texture/sound IDs are the declaration's OWN ordinal
# position, matching every other game in this catalog). Kept in tools/ for
# provenance, not meant to be re-run unless the asset list changes.
import glob
import os
import re
from PIL import Image

BASE = os.path.join(os.path.dirname(__file__), "..")


def cell_from_name(basename, default_cols, default_rows):
    return default_cols, default_rows


# (registration path key, asset relative path under assets/, kind, extra)
# kind: 'bitmap' (single) or 'table' (grid)
singles = [
    ("images/locked.png", "images/locked.png"),
    ("images/locked_selected.png", "images/locked_selected.png"),
    ("images/mothership.png", "images/mothership.png"),
    ("images/player.png", "images/player.png"),
    ("images/speedometer.png", "images/speedometer.png"),
    ("images/title", "images/title.png"),
    ("images/hints/2x_speed_hint.png", "images/hints/2x_speed_hint.png"),
    ("images/hints/aim_indicator.png", "images/hints/aim_indicator.png"),
    ("images/hints/alert_died.png", "images/hints/alert_died.png"),
    ("images/hints/alert_won.png", "images/hints/alert_won.png"),
    ("images/hints/hint_restart.png", "images/hints/hint_restart.png"),
]

# (path key, asset rel path, frame_w, frame_h, columns, rows)
tables = [
    ("images/background/star0", "images/background/star0.png", 5, 5, 3, 1),
    ("images/background/star1", "images/background/star1.png", 5, 5, 6, 1),
    ("images/background/star2", "images/background/star2.png", 9, 9, 7, 1),
    ("images/background/star3", "images/background/star3.png", 17, 17, 8, 1),
    ("images/background/flyby_ufo", "images/background/flyby_ufo.png", 31, 19, 4, 1),
    ("images/background/flyby_ufo2", "images/background/flyby_ufo2.png", 32, 32, 1, 1),
    ("images/background/flyby_rocket", "images/background/flyby_rocket.png", 32, 32, 1, 1),
    ("images/background/flyby_rock", "images/background/flyby_rock.png", 32, 32, 1, 1),
    ("images/background/flyby_satellite", "images/background/flyby_satellite.png", 32, 32, 1, 1),
    ("images/background/flyby_package", "images/background/flyby_package.png", 32, 32, 1, 1),
    ("images/hints/aim_mode", "images/hints/aim_mode.png", 116, 18, 1, 3),
]


def measure(path):
    im = Image.open(os.path.join(BASE, "assets", path))
    return im.size


def main():
    lines = []
    tex_lines = []  # Make.bat png2vircon + xml <texture>
    tex_id = 0

    lines.append("void registerSpaceshipmentAssets(void)")
    lines.append("{")

    for key, relpath in singles:
        w, h = measure(relpath)
        base = os.path.splitext(os.path.basename(relpath))[0]
        vtex = f"obj/images/{base}.vtex"
        lines.append(f'    pd_impl_gfx_registerBitmap( "{key}", {tex_id}, 0, 0, 0, {w}, {h} );')
        tex_lines.append((relpath, vtex, tex_id))
        tex_id += 1

    for key, relpath, fw, fh, cols, rows in tables:
        w, h = measure(relpath)
        assert w == fw * cols and h == fh * rows, (relpath, w, h, fw, fh, cols, rows)
        base = os.path.splitext(os.path.basename(relpath))[0]
        vtex = f"obj/images/{base}.vtex"
        lines.append(f'    pd_impl_gfx_registerBitmapTable( "{key}", {tex_id}, 0, {cols}, {rows}, 0, 0, {fw}, {fh} );')
        tex_lines.append((relpath, vtex, tex_id))
        tex_id += 1

    # planets (8 tables, cell size from repack_planets.py output)
    planet_files = sorted(glob.glob(os.path.join(BASE, "assets", "images", "planets", "planet_*.png")),
                           key=lambda p: int(re.match(r"planet_(\d+)", os.path.basename(p)).group(1)))
    for f in planet_files:
        mass = int(re.match(r"planet_(\d+)", os.path.basename(f)).group(1))
        im = Image.open(f)
        cell = im.width // 8
        assert im.height == cell * 7
        relpath = f"images/planets/planet_{mass}.png"
        vtex = f"obj/images/planet_{mass}.vtex"
        key = f"images/planets/{mass}"
        lines.append(f'    pd_impl_gfx_registerBitmapTable( "{key}", {tex_id}, 0, 8, 7, 0, 0, {cell}, {cell} );')
        tex_lines.append((relpath, vtex, tex_id))
        tex_id += 1

    # level backgrounds
    bg_files = sorted(glob.glob(os.path.join(BASE, "assets", "images", "levelbg", "*.png")))
    for f in bg_files:
        base = os.path.splitext(os.path.basename(f))[0]  # e.g. rok_10, png_24
        idx = int(base.split("_")[1])
        relpath = f"images/levelbg/{base}.png"
        vtex = f"obj/images/levelbg_{base}.vtex"
        key = f"levels/bg/{idx}"
        lines.append(f'    pd_impl_gfx_registerBitmap( "{key}", {tex_id}, 0, 0, 0, 400, 240 );')
        tex_lines.append((relpath, vtex, tex_id))
        tex_id += 1

    # fonts
    lines.append('    pd_impl_gfx_registerFont( "fonts/full-circle", %d, 0, 32, 96, 16, 6, 0, 0, 14, 17, kFullCircleWidths );' % tex_id)
    tex_lines.append(("fonts/full-circle.png", "obj/fonts/full-circle.vtex", tex_id))
    tex_id += 1
    lines.append('    pd_impl_gfx_registerFont( "fonts/full-circle-2x", %d, 0, 32, 96, 16, 6, 0, 0, 24, 30, kFullCircle2xWidths );' % tex_id)
    tex_lines.append(("fonts/full-circle-2x.png", "obj/fonts/full-circle-2x.vtex", tex_id))
    tex_id += 1

    lines.append("")
    sounds = ["ui_click", "launch", "level_complete", "explode", "rocket", "blip"]
    for i, s in enumerate(sounds):
        lines.append(f'    pd_impl_snd_registerSound( "sounds/{s}.wav", {i} );')

    lines.append("}")

    with open(os.path.join(BASE, "src", "vircon_assets.c"), "w", encoding="utf-8") as f:
        f.write("// GENERATED by tools/gen_vircon_assets.py - do not edit by hand.\n")
        f.write("#include \"font_data.h\"\n\n")
        f.write("\n".join(lines) + "\n")

    with open(os.path.join(BASE, "tools", "_gen_maketexlines.txt"), "w", encoding="utf-8") as f:
        for relpath, vtex, i in tex_lines:
            f.write(f'png2vircon assets\\{relpath.replace("/", chr(92))} -o {vtex.replace("/", chr(92))} || goto :failed\n')
        f.write("\n")
        for relpath, vtex, i in tex_lines:
            f.write(f'        <texture path="{vtex.replace(chr(92), "/")}" />\n')

    print("Wrote src/vircon_assets.c and tools/_gen_maketexlines.txt (%d textures)" % tex_id)


if __name__ == "__main__":
    main()
