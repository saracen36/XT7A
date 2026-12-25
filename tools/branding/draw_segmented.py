#!/usr/bin/env python3
"""Draw the segmented control's Tools palette pictures.

  python3 tools/branding/draw_segmented.py

Unlike the other tool pictures (procedural SVG in draw_tools.py), this one
is drawn from artwork: tools/branding/tool-segmented.png for the light
looks and tool-segmented-dark.png for the dark ones. Each look's picture
is the artwork with its green cell (the artwork's green, or anything
nearer it than the stroke colour) in the look's accent, on a 38 x 40
canvas; the hover picture is the whole artwork in the accent on a soft
accent tile, as draw_tools.py draws hovers.

Writes ide/Tools/Toolset/resources/tools<look>/tool-segmented[-hover]
[<density>].png at 1x, 2x and 4x for every look in draw_toolbar (LOOKS +
dark_looks). Needs Pillow and NumPy (python3 -m pip install pillow numpy)
-- no SVG renderer, so it works where draw_tools.py cannot.

Run AFTER draw_tools.py: it clears each resources/tools* folder before
drawing, which would delete these files.
"""

import os

import numpy as np
from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.normpath(os.path.join(HERE, '..', '..'))
RES = os.path.join(REPO, 'ide', 'Tools', 'Toolset', 'resources')
ART = os.path.join(HERE, 'tool-segmented.png')
ART_DARK = os.path.join(HERE, 'tool-segmented-dark.png')

# the artwork's flat colours: the selected cell's green and the strokes
GREEN = np.array([48, 119, 50])
STROKE = np.array([103, 103, 103])
STROKE_DARK = np.array([255, 255, 255])

CANVAS = (38, 40)           # the button picture's size at 1x
DENSITIES = (('', 1), ('@extra-high', 2), ('@ultra-high', 4))

TILE_ALPHA = (41, 140)      # the hover tile's fill and stroke, as
                          # draw_tools.py's hover_tile (0.16 and 0.55)


def hex_rgb(colour):
    return np.array([int(colour[i:i + 2], 16) for i in (1, 3, 5)])


def recoloured(art, accent, dark, everything=False):
    """The artwork array with the green cell in accent (or every stroke in
    accent too, for the hover). Alpha is kept."""
    rgb = art[..., :3].astype(np.int32)
    if everything:
        out = np.empty_like(rgb)
        out[...] = accent
    else:
        stroke = STROKE_DARK if dark else STROKE
        near_green = ((rgb - GREEN) ** 2).sum(-1) < ((rgb - stroke) ** 2).sum(-1)
        out = rgb.copy()
        out[near_green] = accent
    return np.dstack([out, art[..., 3]]).astype(np.uint8)


def placed(art, canvas):
    """The artwork centred on a transparent canvas the size given."""
    w, h = canvas
    aw = int(round(w * 36 / 38.0))
    ah = int(round(aw * art.shape[0] / art.shape[1]))
    im = Image.fromarray(art).resize((aw, ah), Image.LANCZOS)
    out = Image.new('RGBA', canvas, (0, 0, 0, 0))
    out.paste(im, ((w - aw) // 2, (h - ah) // 2), im)
    return out


def hover(art, canvas, accent):
    """The artwork all in accent on a soft accent tile (draw_tools.py's
    hover look)."""
    w, h = canvas
    out = Image.new('RGBA', canvas, (0, 0, 0, 0))
    d = ImageDraw.Draw(out)
    r = max(2, int(round(3.5 * w / 38.0)))
    d.rounded_rectangle([0, 0, w - 1, h - 1], radius=r,
                        fill=tuple(accent) + (TILE_ALPHA[0],),
                        outline=tuple(accent) + (TILE_ALPHA[1],))
    out.alpha_composite(placed(art, canvas))
    return out


def write_all():
    import draw_toolbar
    n = 0
    for name, colour in draw_toolbar.LOOKS + draw_toolbar.dark_looks():
        dark = name.endswith('-dark')
        src = Image.open(ART_DARK if dark else ART).convert('RGBA')
        art = np.array(src)
        accent = hex_rgb(colour)
        normal = recoloured(art, accent, dark)
        tint = recoloured(art, accent, dark, everything=True)
        out = os.path.join(RES, draw_toolbar.folder('tools', name))
        os.makedirs(out, exist_ok=True)
        for suffix, scale in DENSITIES:
            canvas = (CANVAS[0] * scale, CANVAS[1] * scale)
            placed(normal, canvas).save(os.path.join(out, 'tool-segmented%s.png' % suffix))
            hover(tint, canvas, accent).save(
                os.path.join(out, 'tool-segmented-hover%s.png' % suffix))
            n += 2
        print('wrote %s' % os.path.relpath(out, REPO))
    return n


if __name__ == '__main__':
    print('wrote %d pictures' % write_all())
