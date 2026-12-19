#!/usr/bin/env python3
# The application icon, from the README banner alone (docs/images/banner.png, the project's own picture): its first
# N with the banner's own glow, cropped square and scaled down, nothing redrawn.
#   tools/make_icon.py
# writes packaging/windows/ngb.ico (PNG entries 256..16; built into the program too: src/app_icon.c),
# packaging/appimage/ngb.png (256), both on a black square, and the Android adaptive icon's foreground,
# packaging/android/res/mipmap-xxxhdpi/ic_launcher_fg.png (432 px, the letter inside the 264 px circle every
# launcher's mask keeps; on black: res/values/colors.xml). Run with python3 -I; needs numpy and Pillow.
import os, numpy as np
from collections import deque
from PIL import Image, ImageFilter
root = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
banner = os.path.join(root, 'docs', 'images', 'banner.png')
im = np.asarray(Image.open(banner).convert('RGBA')).astype(np.float32)
r, g, b, a = [im[..., i] for i in range(4)]
letter = (a > 200) & ~((r > 150) & (g < 90) & (b < 90))   # face and chrome, not the red glow
H, W = letter.shape
ys, xs = np.nonzero(letter[100:160, 200:300]); sy, sx = 100 + ys[0], 200 + xs[0]   # a pixel of the first N
N = np.zeros_like(letter); N[sy, sx] = True; q = deque([(sy, sx)])
while q:
    y, x = q.popleft()
    for Y, X in ((y+1, x), (y-1, x), (y, x+1), (y, x-1)):
        if 0 <= Y < H and 0 <= X < W and letter[Y, X] and not N[Y, X]:
            N[Y, X] = True; q.append((Y, X))
L = lambda m: Image.fromarray((m * 255).astype(np.uint8))
k = np.asarray(L(N).filter(ImageFilter.MaxFilter(51)).filter(ImageFilter.GaussianBlur(10))).astype(np.float32) / 255
other = np.asarray(L(letter & ~N).filter(ImageFilter.MaxFilter(9))) > 0
k[other] = 0                                              # nothing of the next letter
o = im.copy(); o[..., 3] *= k
ys, xs = np.nonzero(o[..., 3] > 3); crop = o[ys.min():ys.max()+1, xs.min():xs.max()+1]
def square(crop, s):
    h, w = crop.shape[:2]; sq = np.zeros((s, s, 4), np.float32)
    sq[(s-h)//2:(s-h)//2+h, (s-w)//2:(s-w)//2+w] = crop; return sq
def scaled(sq, z):
    pm = sq.copy(); pm[..., :3] *= pm[..., 3:4] / 255
    p = np.asarray(Image.fromarray(np.clip(pm + .5, 0, 255).astype(np.uint8), 'RGBA').resize((z, z), Image.LANCZOS)).astype(np.float32)
    al = p[..., 3:4]; p[..., :3] = np.where(al > 0, p[..., :3] * 255 / np.maximum(al, 1), 0)
    return Image.fromarray(np.clip(p + .5, 0, 255).astype(np.uint8), 'RGBA')
def on_black(sq):
    # the desktop's icons: the letter on a black square, so it reads on any background
    a = sq[..., 3:4] / 255; out = np.zeros_like(sq)
    out[..., :3] = sq[..., :3] * a; out[..., 3] = 255
    return out
s = max(crop.shape[:2]) + 6
S = int(round(s / 0.86))                                      # the letter and its glow in the middle 86%
imgs = {z: scaled(on_black(square(crop, S)), z) for z in (256, 128, 64, 48, 32, 16)}
imgs[256].save(os.path.join(root, 'packaging', 'windows', 'ngb.ico'), sizes=[(256, 256), (128, 128), (64, 64), (48, 48), (32, 32), (16, 16)],
               append_images=[imgs[z] for z in (128, 64, 48, 32, 16)])
# Android: the N (letter, not glow) inside the 264 px safe circle of a 432 px foreground, on black
nh, nw = np.nonzero(N[ys.min():ys.max()+1, xs.min():xs.max()+1]); half = np.hypot(nw.max() - nw.min(), nh.max() - nh.min()) / 2
fg_s = int(round(s * 432 / (264 * s / (2 * half) )))      # the letter's diagonal = the safe circle
scaled(square(crop, max(fg_s, s)), 432).save(os.path.join(root, 'packaging', 'android', 'res', 'mipmap-xxxhdpi', 'ic_launcher_fg.png'))
imgs[256].save(os.path.join(root, 'packaging', 'appimage', 'ngb.png'))
