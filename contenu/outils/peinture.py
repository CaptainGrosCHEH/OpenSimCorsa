#!/usr/bin/env python3
"""Blue paint with a white stripe for the GT2 variant, from the red one. Needs numpy and Pillow."""
import numpy as np
from PIL import Image

M = 'speed-dreams-data/data/cars/models/sc-cavallo-360/sc-cavallo-360'
V = 'contenu/variantes/gt2-cavallo-360/gt2-cavallo-360'


def blue(img, stripe):
    a = np.asarray(img).astype(float)
    r, g, b = a[..., 0], a[..., 1], a[..., 2]
    # How red a pixel is : 0 for greys, 1 for the paint
    k = np.clip((r - np.maximum(g, b)) / np.maximum(r, 1) * 1.6 - 0.25, 0, 1)
    if stripe:
        h, w = k.shape
        k[:h * 17 // 100, w * 70 // 100:] = 0  # lights
    out = a.copy()
    out[..., 0] = r * (1 - k) + k * b * 0.6
    out[..., 1] = g * (1 - k) + k * (0.30 * r + 0.6 * g)
    out[..., 2] = b * (1 - k) + k * np.minimum(255, r * 1.02)
    if stripe:
        h, w = k.shape
        y, x = np.mgrid[0:h, 0:w]
        band = (abs(y / h - 0.6535) < 0.026) & (y / h > 0.5) & (x / w > 0.128) & (x / w < 0.925)
        s = (band * k)[..., None]
        out[..., :3] = out[..., :3] * (1 - s) + s * np.minimum(255, r * 1.05)[..., None]
    return Image.fromarray(np.clip(out, 0, 255).astype('uint8'), img.mode)


blue(Image.open(M + '.png').convert('RGBA'), True).save(V + '.png', optimize=True)
blue(Image.open(M + '-preview.jpg').convert('RGB'), False).save(V + '-preview.jpg', quality=90)
