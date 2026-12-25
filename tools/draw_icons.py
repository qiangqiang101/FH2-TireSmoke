#!/usr/bin/env python3
"""Fits the mod's pictures to the game's sizes, in icons/ (then tools/gen_icons.py --prefix tiresmoke packs them into
src/icon_data.h).

  icons/kit_smoke.png    ->  kit.png (200x200), kit_LG.png (916x458): the Tire Smoke Kit in the garage
  icons/paint_smoke.png  ->  paint.png (200x200): the Paint Car tile

Needs pillow and numpy.
"""
import os
import numpy as np
from PIL import Image

ICONS = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'icons')


def load(name, fade=0):
    """The picture cut to what's in it. `fade`: how many pixels at the right edge fade out (its smoke is cut off there)."""
    im = Image.open(os.path.join(ICONS, name)).convert('RGBA')
    a = np.array(im)
    if fade: a[:, -fade:, 3] = (a[:, -fade:, 3] * np.linspace(1, 0, fade)).astype(np.uint8)
    ys, xs = np.nonzero(a[..., 3] > 40)   # not the faint specks around it
    return Image.fromarray(a).crop((int(xs.min()), int(ys.min()), int(xs.max()) + 1, int(ys.max()) + 1))


def fit(im, size, margin, out):
    k = min((size[0] - 2 * margin) / im.width, (size[1] - 2 * margin) / im.height)
    # colours multiplied by their alpha while resizing, so see-through pixels don't bleed into the edges
    small = im.convert('RGBa').resize((round(im.width * k), round(im.height * k)), Image.LANCZOS).convert('RGBA')
    page = Image.new('RGBA', size, (0, 0, 0, 0))
    page.paste(small, ((size[0] - small.width) // 2, (size[1] - small.height) // 2))
    page.save(os.path.join(ICONS, out))


kit = load('kit_smoke.png', fade=90)
fit(kit, (200, 200), 8, 'kit.png')
fit(kit, (916, 458), 8, 'kit_LG.png')
fit(load('paint_smoke.png'), (200, 200), 14, 'paint.png')
