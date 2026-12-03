#!/usr/bin/env python3
"""Makes the package's launcher icon, "Quake III Arena.info".

  python3 make_icon.py [OUT.info [PREVIEW.png]]

(default: "Quake III Arena.info" beside this script). Needs numpy, Pillow and
the DejaVu Serif Bold font (FONT=/path/to/a/bold/serif.ttf to use another).

The picture is original (not id Software's logo): a bevelled gunmetal ring
with riveted notches and four fins around a glowing plasma core, and a steel
Roman numeral III. It is drawn at 512 x 512 and scaled to 64 x 64.

The icon: a project icon whose default tool is C:IconX, so a double-click
runs the script "Quake III Arena" beside it, in its drawer. Tool type
WINDOW=NIL: (no console window). Not DELAY=0 as well: with both, IconX
(45.1 at least) can finish before the shell has read the script, and the
script never runs; from Directory Opus that crashed the machine.
It holds, normal and selected (brighter):
- GlowIcon images (FORM ICON: FACE, IMAG): 256 colours, RLE, colour 0
  transparent, as Workbench 3.2's icon.library draws them; the edges cut at
  about 30% alpha, their colour over black, so they read as the dark rim;
- ARGB images (zlib, soft alpha), as PeterK's icon.library and OS4 draw them;
- a classic 2-plane image for icon.libraries without colour icons.
"""
import os
import struct
import sys
import zlib

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

S = 512          # drawing size
N = 64           # icon size
FONT = os.environ.get('FONT', '/usr/share/fonts/truetype/dejavu/DejaVuSerif-Bold.ttf')
DEFAULT_TOOL = 'C:IconX'
TOOL_TYPES = ['WINDOW=NIL:']
STACK = 65536


def smooth(e0, e1, x):
    t = np.clip((x - e0) / (e1 - e0), 0, 1)
    return t * t * (3 - 2 * t)


def render(selected):
    """The picture, 64 x 64 RGBA."""
    y, x = np.mgrid[0:S, 0:S].astype(np.float64)
    cx = cy = (S - 1) / 2
    dx, dy = (x - cx) / S, (y - cy) / S
    r = np.hypot(dx, dy)
    a = np.arctan2(dy, dx)
    light = np.cos(a - np.radians(-135))          # lit from the top left

    rgb = np.zeros((S, S, 3))
    alpha = np.zeros((S, S))

    # Four fins on the diagonals, behind the ring.
    fin = np.zeros((S, S))
    for k in range(4):
        ang = np.radians(45 + 90 * k)
        along = dx * np.cos(ang) + dy * np.sin(ang)
        across = np.abs(-dx * np.sin(ang) + dy * np.cos(ang))
        width = 0.11 * np.clip((0.497 - along) / 0.15, 0, 1)
        fin = np.maximum(fin, ((along > 0.30) & (across < width)).astype(float))
    fin_col = np.array([0.46, 0.40, 0.34])[None, None, :] * (0.70 + 0.45 * light)[..., None]
    rgb = np.where(fin[..., None] > 0, fin_col, rgb)
    alpha = np.maximum(alpha, fin)

    # The ring: outer bevel lit, inner bevel shaded, gunmetal between.
    ring = (r >= 0.300) & (r <= 0.440)
    base = np.array([0.42, 0.42, 0.44])
    shade = 0.80 + 0.10 * np.sin(a * 24) * 0.3
    bevel_out = smooth(0.440, 0.405, r)
    bevel_in = smooth(0.300, 0.335, r)
    lit = np.where(r > 0.40, 1.0 + 0.55 * light * (1 - bevel_out),
                   np.where(r < 0.335, 1.0 - 0.55 * light * (1 - bevel_in), shade))
    ring_col = base[None, None, :] * lit[..., None]
    # Eight dark notches, a rivet beside each.
    groove = (np.abs(((a + np.pi / 8) % (np.pi / 4)) - np.pi / 8) < 0.045) & (r > 0.345) & (r < 0.395)
    ring_col = np.where(groove[..., None], ring_col * 0.35, ring_col)
    for k in range(8):
        ang = np.radians(22.5 + 45 * k) + np.pi / 8
        rx, ry = 0.37 * np.cos(ang), 0.37 * np.sin(ang)
        riv = np.hypot(dx - rx, dy - ry) < 0.016
        hl = np.clip(1.0 - (np.hypot(dx - rx + 0.006, dy - ry + 0.006) / 0.016), 0, 1)
        ring_col = np.where(riv[..., None], np.array([0.55, 0.52, 0.48])[None, None, :] * (0.6 + 0.9 * hl)[..., None], ring_col)
    edge = smooth(0.440, 0.436, r)
    rgb = np.where(ring[..., None], ring_col, rgb)
    alpha = np.where(ring, np.maximum(alpha, edge), alpha)
    for rr in (0.440, 0.300):                     # dark lines at the ring's edges
        line = np.abs(r - rr) < 0.006
        rgb = np.where(line[..., None], rgb * 0.25, rgb)

    # The core: plasma, hot in the middle, with rings.
    core = r < 0.300
    t = r / 0.300
    hot = 1.25 if selected else 1.0
    w1 = smooth(0.0, 0.35, t)[..., None]
    w2 = smooth(0.30, 0.75, t)[..., None]
    w3 = smooth(0.70, 1.00, t)[..., None]
    col = np.array([1.00, 0.97, 0.80]) * (1 - w1) + np.array([1.00, 0.55, 0.10]) * w1
    col = col * (1 - w2) + np.array([0.70, 0.08, 0.02]) * w2
    col = col * (1 - w3) + np.array([0.18, 0.02, 0.01]) * w3
    rings = 0.82 + 0.18 * np.cos(t * np.pi * 7.0) ** 2
    swirl = 0.92 + 0.08 * np.sin(a * 3 + t * 9)
    col = np.clip(col * (rings * swirl * hot)[..., None], 0, 1)
    rgb = np.where(core[..., None], col, rgb)
    alpha = np.where(core, 1.0, alpha)

    # The numeral III: three steel bars with a dark outline and a shadow.
    font = ImageFont.truetype(FONT, int(S * 0.34))
    tmp = Image.new('L', (S, S), 0)
    dr = ImageDraw.Draw(tmp)
    bb = dr.textbbox((0, 0), 'I', font=font)
    tw, th = bb[2] - bb[0], bb[3] - bb[1]
    gap = int(S * 0.045)
    total = 3 * tw + 2 * gap
    oy = (S - th) / 2 - bb[1]
    for k in range(3):
        dr.text(((S - total) / 2 + k * (tw + gap) - bb[0], oy), 'I', font=font, fill=255)
    mask = np.asarray(tmp, dtype=np.float64) / 255
    outline = np.asarray(tmp.filter(ImageFilter.MaxFilter(13)), dtype=np.float64) / 255
    shadow = np.asarray(tmp.filter(ImageFilter.MaxFilter(13)).filter(ImageFilter.GaussianBlur(10)), dtype=np.float64) / 255
    shadow = np.roll(np.roll(shadow, 10, 0), 10, 1)
    rgb = rgb * (1 - 0.65 * shadow[..., None])
    alpha = np.maximum(alpha, 0.65 * shadow)
    rgb = rgb * (1 - outline[..., None]) + np.array([0.06, 0.05, 0.05]) * outline[..., None]
    alpha = np.maximum(alpha, outline)
    gy = (y - (oy + bb[1])) / th
    steel = 0.55 + 0.45 * np.cos(np.clip(gy, 0, 1) * np.pi * 1.6 - 0.6)
    edge_light = np.clip(-(np.gradient(mask, axis=1) + np.gradient(mask, axis=0)) * 3, -0.4, 0.6)
    metal = np.array([0.80, 0.82, 0.86])[None, None, :] * (steel + edge_light)[..., None]
    if selected:
        metal = metal * 1.08 + np.array([0.10, 0.04, 0.0])
    rgb = rgb * (1 - mask[..., None]) + np.clip(metal, 0, 1) * mask[..., None]
    alpha = np.maximum(alpha, mask)

    big = Image.fromarray(np.dstack([np.clip(rgb, 0, 1) * 255, np.clip(alpha, 0, 1) * 255]).astype(np.uint8), 'RGBA')
    return big.convert('RGBa').resize((N, N), Image.LANCZOS).convert('RGBA')


# --- the .info --------------------------------------------------------------

def rle(data):
    """GlowIcon RLE at 8 bits a pixel (IFF ByteRun1)."""
    out = bytearray()
    i, n = 0, len(data)
    while i < n:
        j = i
        while j + 1 < n and data[j + 1] == data[i] and j - i < 127:
            j += 1
        if j - i + 1 >= 3:
            out += bytes([257 - (j - i + 1), data[i]])
            i = j + 1
            continue
        k, lit = i, bytearray()
        while k < n and len(lit) < 128 and not (k + 2 < n and data[k] == data[k + 1] == data[k + 2]):
            lit.append(data[k])
            k += 1
        out += bytes([len(lit) - 1]) + lit
        i = k
    return bytes(out)


def chunk(cid, body):
    return cid + struct.pack('>I', len(body)) + body + (b'\0' if len(body) & 1 else b'')


def hard_edges(im):
    """One transparent colour: alpha >= 72 opaque, its colour over black."""
    a = np.asarray(im).astype(np.int32)
    al = a[..., 3]
    rgb = a[..., :3] * al[..., None] // 255
    return rgb.astype(np.uint8), al >= 72


def imag(im):
    rgb, opaque = hard_edges(im)
    q = Image.fromarray(rgb, 'RGB').quantize(colors=255, method=Image.MEDIANCUT, dither=Image.Dither.NONE)
    idx = np.asarray(q, dtype=np.uint8).astype(np.int32) + 1
    idx[~opaque] = 0
    palette = bytes(3) + bytes(q.getpalette()[:255 * 3])
    ncol = len(palette) // 3
    data = rle(idx.astype(np.uint8).tobytes())
    # transparent colour 0; flags: transparent colour, palette attached; RLE; 8 bits
    hdr = struct.pack('>BBBBBBHH', 0, ncol - 1, 3, 1, 0, 8, len(data) - 1, len(palette) - 1)
    return chunk(b'IMAG', hdr + data + palette), ncol


def argb(im):
    a = np.asarray(im)
    z = zlib.compress(np.dstack([a[..., 3], a[..., 0], a[..., 1], a[..., 2]]).astype(np.uint8).tobytes(), 9)
    return chunk(b'ARGB', struct.pack('>BBBBBBHH', 0, 0, 0, 1, 0, 0, len(z) - 1, 0) + z)


def planar(im):
    """2 planes in the Workbench's colours: 0 grey (and the background), 1 black, 2 white."""
    a = np.asarray(im).astype(np.int32)
    lum = (a[..., 0] * 3 + a[..., 1] * 6 + a[..., 2]) // 10
    pen = np.where(lum > 175, 2, np.where(lum < 110, 1, 0))
    pen[a[..., 3] < 128] = 0
    row = ((N + 15) // 16) * 2
    planes = bytearray()
    for p in range(2):
        for yy in range(N):
            bits = bytearray(row)
            for xx in range(N):
                if (pen[yy, xx] >> p) & 1:
                    bits[xx >> 3] |= 0x80 >> (xx & 7)
            planes += bits
    return struct.pack('>hhhhhIBBI', 0, 0, N, N, 2, 1, 3, 0, 0) + bytes(planes)


def bstr(s):
    b = s.encode('latin1') + b'\0'
    return struct.pack('>I', len(b)) + b


def info(normal, selected):
    # Gadget: GADGIMAGE|GADGHIMAGE, RELVERIFY, BOOLGADGET; UserData 1 (OS 2+ icon)
    gadget = struct.pack('>IhhhhHHHIIIIIHI', 0, 0, 0, N, N, 6, 1, 1, 1, 1, 0, 0, 0, 0, 1)
    # WBPROJECT, default tool and tool types present, no position (Workbench places it)
    head = struct.pack('>HH', 0xE310, 1) + gadget + struct.pack('>BBIIiiIII', 4, 0, 1, 1, -0x80000000, -0x80000000, 0, 0, STACK)
    body = head + planar(normal) + planar(selected) + bstr(DEFAULT_TOOL)
    body += struct.pack('>I', (len(TOOL_TYPES) + 1) * 4) + b''.join(bstr(t) for t in TOOL_TYPES)
    i1, n1 = imag(normal)
    i2, n2 = imag(selected)
    face = chunk(b'FACE', struct.pack('>BBBBH', N - 1, N - 1, 1, 0x11, max(n1, n2) - 1))  # frameless
    form = b'ICON' + face + i1 + i2 + argb(normal) + argb(selected)
    return body + b'FORM' + struct.pack('>I', len(form)) + form


if __name__ == '__main__':
    here = os.path.dirname(os.path.abspath(__file__))
    out = sys.argv[1] if len(sys.argv) > 1 else os.path.join(here, 'Quake III Arena.info')
    normal, selected = render(False), render(True)
    with open(out, 'wb') as f:
        f.write(info(normal, selected))
    print('wrote', out)
    if len(sys.argv) > 2:
        pv = Image.new('RGBA', (N * 8 + 48, N * 4 + 32), (170, 170, 170, 255))
        for i, im in enumerate((normal, selected)):
            pv.alpha_composite(im.resize((N * 4, N * 4), Image.NEAREST), (16 + i * (N * 4 + 16), 16))
        pv.save(sys.argv[2])
