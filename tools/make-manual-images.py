#!/usr/bin/env python3
"""Numbered overview + one picture per control for the manual, from a 2x editor snapshot.
Usage: make-manual-images.py snapshot.png   (snapshot of the editor, any size; layout is in 1120x740 base units)"""
import sys, pathlib
from PIL import Image, ImageDraw, ImageFont
root = pathlib.Path(__file__).resolve().parent.parent
src = Image.open(sys.argv[1]).convert('RGB')
k = src.width / 1120.0
out = root / 'docs/images/manual'; (out / 'controls').mkdir(parents=True, exist_ok=True)

# number: (crop box x, y, w, h in base units)
C = {
 1: (30, 460, 680, 78),   2: (30, 78, 680, 366),  3: (746, 76, 344, 76),  4: (746, 466, 180, 36),
 5: (746, 298, 180, 36),  6: (752, 336, 166, 136), 7: (918, 166, 166, 138), 8: (752, 166, 166, 138),
 9: (392, 552, 90, 150), 10: (478, 552, 90, 150), 11: (564, 552, 90, 150), 12: (650, 552, 90, 150),
 13: (384, 14, 424, 46), 14: (918, 336, 166, 136), 15: (938, 470, 126, 56),
 16: (32, 552, 90, 150), 17: (118, 552, 90, 150), 18: (204, 552, 90, 150), 19: (290, 552, 90, 150),
 20: (752, 552, 90, 150), 21: (838, 552, 90, 150), 22: (924, 552, 90, 150), 23: (1010, 552, 90, 150),
 24: (292, 78, 420, 40), 25: (14, 708, 1092, 32),
}
# where each badge sits (base units, centre)
B = {1: (34, 466), 2: (44, 128), 3: (750, 98), 4: (772, 484), 5: (772, 316), 6: (764, 350), 7: (930, 182),
     8: (764, 182), 9: (406, 586), 10: (492, 586), 11: (578, 586), 12: (664, 586), 13: (382, 37), 14: (930, 350),
     15: (944, 478), 16: (46, 586), 17: (132, 586), 18: (218, 586), 19: (304, 586), 20: (766, 586), 21: (852, 586),
     22: (938, 586), 23: (1024, 586), 24: (296, 98), 25: (16, 726)}

for n, (x, y, w, h) in C.items():
    cr = src.crop(tuple(int(round(v * k)) for v in (x, y, x + w, y + h)))
    if cr.width > 720: cr = cr.resize((720, int(cr.height * 720 / cr.width)), Image.LANCZOS)
    cr.save(out / f'controls/c{n:02d}.png', optimize=True)

ann = src.copy(); d = ImageDraw.Draw(ann)
try: f = ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf', int(13 * k))
except OSError: f = ImageFont.load_default()
R = 11.5 * k
for n, (cx, cy) in B.items():
    cx, cy = cx * k, cy * k
    d.ellipse((cx - R - 2, cy - R - 2, cx + R + 2, cy + R + 2), fill=(7, 16, 28))
    d.ellipse((cx - R, cy - R, cx + R, cy + R), fill=(143, 216, 255))
    d.text((cx, cy), str(n), font=f, fill=(7, 16, 28), anchor='mm')
ann.save(out / 'halo_overview_annotated.png', optimize=True)
src.save(root / 'docs/images/plugin.png', optimize=True)
print('ok', len(C), 'controls')
