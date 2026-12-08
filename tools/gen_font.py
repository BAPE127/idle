#!/usr/bin/env python3
"""Bakes assets/font.bmp (8-bit gray glyph atlas) + assets/font.txt (advance widths). DejaVu Sans Bold (Bitstream Vera licence, free)."""
from PIL import Image, ImageDraw, ImageFont
import os
SZ = 40; CW = 48; CH = 56; COLS = 16
fp = [p for p in ["/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"] if os.path.exists(p)][0]
f = ImageFont.truetype(fp, SZ)
img = Image.new("L", (COLS * CW, 6 * CH), 0); d = ImageDraw.Draw(img); adv = []
for i in range(95):
    ch = chr(32 + i); x = (i % COLS) * CW; y = (i // COLS) * CH
    d.text((x + 4, y + 2), ch, font=f, fill=255); adv.append(round(f.getlength(ch)))
out = os.path.join(os.path.dirname(__file__), "..", "assets"); os.makedirs(out, exist_ok=True)
img.save(os.path.join(out, "font.bmp")); open(os.path.join(out, "font.txt"), "w").write(" ".join(map(str, adv)) + f"\n{CW} {CH} {COLS} {SZ}\n")
print("font ok", img.size)
