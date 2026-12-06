#!/usr/bin/env python3
"""Police 8x8 du sélecteur : Press Start 2P (OFL) rendue à 8 px, caractères
ASCII 32..126, une ligne de 8 pixels par octet (bit 7 = pixel de gauche).

    python3 tools/make_font.py font.ttf src/font8.h
"""
import sys
from PIL import Image, ImageDraw, ImageFont

font = ImageFont.truetype(sys.argv[1], 8)
out = ["/* généré par tools/make_font.py : Press Start 2P (OFL), 8x8, ASCII 32..126 */",
       "#ifndef _font8_h", "#define _font8_h", "",
       "static const unsigned char font8[95][8] = {"]
for c in range(32, 127):
    im = Image.new("L", (8, 8), 0)
    ImageDraw.Draw(im).text((0, 0), chr(c), font=font, fill=255)
    rows = []
    for y in range(8):
        b = 0
        for x in range(8):
            if im.getpixel((x, y)) > 127:
                b |= 0x80 >> x
        rows.append("0x%02X" % b)
    out.append("\t{ %s },\t/* %s */" % (", ".join(rows), repr(chr(c))))
out += ["};", "", "#endif", ""]
open(sys.argv[2], "w").write("\n".join(out))
