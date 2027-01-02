#!/usr/bin/env python3
"""Disegna da zero le sprite del taccuino in assets/taccuino/.

Tutto e' originale: forme a mano libera, grana generata qui e un alfabeto
disegnato tratto per tratto (nessun font o immagine di terzi).
I PNG sono al doppio della misura sullo schermo 1280x720.

Uso: python3 tools/make_taccuino.py   (servono pycairo e numpy)
"""
import math
import random
from pathlib import Path

import cairo
import numpy as np

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "assets" / "taccuino"
S = 2  # pixel del PNG per ogni pixel logico

# Misure uguali a quelle di Coccode/Notebook/Notebook.h
PAGE_W, PAGE_H, ROWS, ROW_H, TEXT_X, TEXT_Y = 700, 640, 19, 30, 66, 60


def rgb(h, a=1.0):
    return (int(h[0:2], 16) / 255, int(h[2:4], 16) / 255, int(h[4:6], 16) / 255, a)


INK = "3a2418"
LEATHER, LEATHER_D, LEATHER_L = "8c5230", "5e3320", "ab6a3e"
CREAM, PAPER, PAPER_D = "fbedc8", "f8e9c2", "dcc28c"
GOLD, GOLD_L, GOLD_D = "edb945", "ffe08a", "b07c28"
TEAL, TEAL_L, TEAL_D = "17807a", "3fa89b", "0d5552"
RED, RED_D, ORANGE = "c9432f", "8f2a20", "ee8a2c"
GREEN, GREEN_D, SKY = "79b356", "4f8a43", "a5d8ee"
INKS = ["3a2822", "2454a0", "be342c", "347c3c"]  # stesso ordine del modello


# --------------------------------------------------------------- pennello
def canvas(w, h):
    surf = cairo.ImageSurface(cairo.FORMAT_ARGB32, int(w * S), int(h * S))
    c = cairo.Context(surf)
    c.scale(S, S)
    c.set_line_cap(cairo.LINE_CAP_ROUND)
    c.set_line_join(cairo.LINE_JOIN_ROUND)
    return surf, c


def save(surf, name):
    surf.write_to_png(str(OUT / name))


def smooth(c, pts, closed=True):
    """Curva morbida (Catmull-Rom) per i punti dati."""
    n = len(pts)
    c.new_sub_path()
    c.move_to(*pts[0])
    for i in range(n if closed else n - 1):
        p0 = pts[(i - 1) % n] if closed or i > 0 else pts[0]
        p1, p2 = pts[i], pts[(i + 1) % n]
        p3 = pts[(i + 2) % n] if closed or i + 2 < n else pts[-1]
        c.curve_to(p1[0] + (p2[0] - p0[0]) / 6, p1[1] + (p2[1] - p0[1]) / 6,
                   p2[0] - (p3[0] - p1[0]) / 6, p2[1] - (p3[1] - p1[1]) / 6,
                   p2[0], p2[1])
    if closed:
        c.close_path()


def rrect_pts(x, y, w, h, r, wob, seed, step=26):
    """Perimetro di un rettangolo stondato, un po' tremolante."""
    rnd = random.Random(seed)
    r = min(r, w / 2, h / 2)
    pts = []
    corners = [(x + w - r, y + r, -90), (x + w - r, y + h - r, 0),
               (x + r, y + h - r, 90), (x + r, y + r, 180)]
    for k, (cx, cy, a0) in enumerate(corners):
        for i in range(5):
            a = math.radians(a0 + i * 22.5)
            pts.append((cx + r * math.cos(a), cy + r * math.sin(a)))
        nx, ny, a1 = corners[(k + 1) % 4]
        sx, sy = pts[-1]
        ex = nx + r * math.cos(math.radians(a1))
        ey = ny + r * math.sin(math.radians(a1))
        m = int(math.hypot(ex - sx, ey - sy) / step)
        for i in range(1, m):
            pts.append((sx + (ex - sx) * i / m, sy + (ey - sy) * i / m))
    return [(px + rnd.uniform(-wob, wob), py + rnd.uniform(-wob, wob)) for px, py in pts]


def ell_pts(cx, cy, rx, ry, wob=0.6, seed=1, n=18, rot=0.0):
    rnd = random.Random(seed)
    ca, sa = math.cos(rot), math.sin(rot)
    out = []
    for i in range(n):
        a = i * math.tau / n
        x = (rx + rnd.uniform(-wob, wob)) * math.cos(a)
        y = (ry + rnd.uniform(-wob, wob)) * math.sin(a)
        out.append((cx + x * ca - y * sa, cy + x * sa + y * ca))
    return out


def paint(c, fill=None, line=INK, lw=2.2, keep=False):
    """Riempie e ripassa il contorno del percorso corrente."""
    if fill is not None:
        if isinstance(fill, cairo.Pattern):
            c.set_source(fill)
        else:
            c.set_source_rgba(*(rgb(fill) if isinstance(fill, str) else fill))
        c.fill_preserve()
    if line and lw:
        c.set_source_rgba(*(rgb(line) if isinstance(line, str) else line))
        c.set_line_width(lw)
        c.stroke_preserve()
    if not keep:
        c.new_path()


def shape(c, pts, fill=None, line=INK, lw=2.2, closed=True):
    smooth(c, pts, closed)
    paint(c, fill, line, lw)


def poly(c, pts, fill=None, line=INK, lw=2.0, closed=True):
    c.new_sub_path()
    c.move_to(*pts[0])
    for p in pts[1:]:
        c.line_to(*p)
    if closed:
        c.close_path()
    paint(c, fill, line, lw)


def box(c, x, y, w, h, r, fill=None, line=INK, lw=2.2, wob=0.7, seed=3):
    shape(c, rrect_pts(x, y, w, h, r, wob, seed), fill, line, lw)


def ell(c, cx, cy, rx, ry, fill=None, line=INK, lw=2.0, wob=0.4, seed=5, rot=0.0):
    shape(c, ell_pts(cx, cy, rx, ry, wob, seed, rot=rot), fill, line, lw)


def lin(c, pts, color=INK, lw=2.0):
    smooth(c, pts, closed=False)
    paint(c, None, color, lw)


def vgrad(y0, y1, top, bottom):
    g = cairo.LinearGradient(0, y0, 0, y1)
    g.add_color_stop_rgba(0, *rgb(top))
    g.add_color_stop_rgba(1, *rgb(bottom))
    return g


def grain(c, x, y, w, h, seed, strength=0.10, scale=3, dark=INK):
    """Macchioline di grana, ritagliate sul percorso corrente."""
    rng = np.random.default_rng(seed)
    gw, gh = int(w * S / scale) + 2, int(h * S / scale) + 2
    coarse = rng.random((gh // 8 + 2, gw // 8 + 2))
    yy = np.linspace(0, coarse.shape[0] - 1.001, gh)
    xx = np.linspace(0, coarse.shape[1] - 1.001, gw)
    y0, x0 = yy.astype(int), xx.astype(int)
    fy, fx = (yy - y0)[:, None], (xx - x0)[None, :]
    big = (coarse[y0][:, x0] * (1 - fx) * (1 - fy) + coarse[y0][:, x0 + 1] * fx * (1 - fy)
           + coarse[y0 + 1][:, x0] * (1 - fx) * fy + coarse[y0 + 1][:, x0 + 1] * fx * fy)
    val = rng.random((gh, gw)) * 0.6 + big * 0.9
    alpha = (np.clip(val - 0.65, 0, 1) * 255 * strength).astype(np.uint32)
    r, g, b, _ = rgb(dark)
    data = ((alpha << 24) | ((alpha * r).astype(np.uint32) << 16)
            | ((alpha * g).astype(np.uint32) << 8) | (alpha * b).astype(np.uint32))
    img = cairo.ImageSurface.create_for_data(
        memoryview(bytearray(data.astype(np.uint32).tobytes())),
        cairo.FORMAT_ARGB32, gw, gh, gw * 4)
    c.save()
    c.clip_preserve()
    c.translate(x, y)
    c.scale(scale / S, scale / S)
    c.set_source_surface(img, 0, 0)
    c.paint()
    c.restore()


def textured(c, pts, fill, seed, strength=0.22, line=INK, lw=2.6, scale=3):
    smooth(c, pts)
    paint(c, fill, None, 0, keep=True)
    xs, ys = [p[0] for p in pts], [p[1] for p in pts]
    grain(c, min(xs) - 4, min(ys) - 4, max(xs) - min(xs) + 8, max(ys) - min(ys) + 8,
          seed, strength, scale)
    paint(c, None, line, lw)


def shadow(c, x, y, w, h, r, spread=10, alpha=0.30):
    for i in range(spread, 0, -2):
        c.new_path()
        smooth(c, rrect_pts(x - i / 2, y - i / 2, w + i, h + i, r + i / 2, 0, 0))
        c.set_source_rgba(0.08, 0.04, 0.02, alpha / (spread / 2))
        c.fill()


def stitches(c, x, y, w, h, r, color=CREAM, dash=(9, 7), lw=2.2):
    c.save()
    c.set_dash(dash)
    smooth(c, rrect_pts(x, y, w, h, r, 0.5, 11))
    paint(c, None, color, lw)
    c.restore()


def brass_corner(c, x, y, dx, dy, size=40):
    pts = [(x, y), (x + dx * size, y), (x + dx * size * .72, y + dy * size * .26),
           (x + dx * size * .26, y + dy * size * .72), (x, y + dy * size)]
    poly(c, pts, vgrad(y - size, y + size, GOLD_L, GOLD_D), INK, 2.4)
    lin(c, [(x + dx * 5, y + dy * (size - 12)), (x + dx * 5, y + dy * 5),
            (x + dx * (size - 12), y + dy * 5)], GOLD_L, 2)
    ell(c, x + dx * 11, y + dy * 11, 3.4, 3.4, GOLD_D, INK, 1.4)


# -------------------------------------------------------------- alfabeto
# Griglia di un carattere: larghezza 0..8, linea di base y=0, y verso l'alto
# negativa. Minuscole alte 9, maiuscole 14, discendenti fino a +5.
def _arc(cx, cy, rx, ry, a0, a1, n=9):
    return [(cx + rx * math.cos(math.radians(a0 + (a1 - a0) * i / n)),
             cy - ry * math.sin(math.radians(a0 + (a1 - a0) * i / n))) for i in range(n + 1)]


def _o(cx, cy, rx, ry):
    return _arc(cx, cy, rx, ry, 90, 450, 16)


def L(*p):
    return list(p)


def build_glyphs():
    X, C = -9, -14  # altezza delle minuscole e delle maiuscole
    g = {" ": []}
    bowl = _o(3.8, -4.5, 3.8, 4.5)
    g["a"] = [bowl, L((7.6, X), (7.6, -1), (8.4, 0))]
    g["b"] = [L((.4, C), (.4, 0)), _o(4.2, -4.5, 3.8, 4.5)]
    g["c"] = [_arc(4.2, -4.5, 4, 4.5, 50, 310)]
    g["d"] = [bowl, L((7.6, C), (7.6, 0))]
    g["e"] = [L((.4, -4.8), (7.8, -4.8)), _arc(4.1, -4.5, 3.9, 4.5, 4, 320)]
    g["f"] = [_arc(5, -11, 2.6, 3, 40, 180), L((2.4, -11), (2.4, 0)), L((.2, X), (6, X))]
    g["g"] = [bowl, L((7.6, X), (7.6, 1.5)), _arc(4.4, 1.5, 3.2, 3.5, 0, -150)]
    g["h"] = [L((.6, C), (.6, 0)), L((.6, -5.5), (2.5, -8.6), (5, -9), (7, -7.6), (7.4, -5), (7.4, 0))]
    g["i"] = [L((4, X), (4, -1), (5.4, 0)), L((4, -12.6), (4, -12.2))]
    g["j"] = [L((5, X), (5, 1.5)), _arc(2.4, 1.5, 2.6, 3.5, 0, -140), L((5, -12.6), (5, -12.2))]
    g["k"] = [L((1, C), (1, 0)), L((6.8, X), (1, -3.6)), L((3, -5.2), (7.4, 0))]
    g["l"] = [L((3.4, C), (3.4, -2), (4.4, -.2), (6, 0))]
    g["m"] = [L((.2, X), (.2, 0)), L((.2, -6), (1.8, -8.8), (3.4, -8.4), (4, -6), (4, 0)),
              L((4, -6), (5.6, -8.8), (7.2, -8.4), (7.9, -6), (7.9, 0))]
    g["n"] = [L((.8, X), (.8, 0)), L((.8, -5.5), (2.7, -8.6), (5.1, -9), (6.9, -7.6), (7.3, -5), (7.3, 0))]
    g["o"] = [_o(4, -4.5, 3.9, 4.5)]
    g["p"] = [L((.4, X), (.4, 5)), _o(4.2, -4.5, 3.8, 4.5)]
    g["q"] = [bowl, L((7.6, X), (7.6, 5))]
    g["r"] = [L((1.4, X), (1.4, 0)), L((1.4, -5), (3.2, -8.4), (5.6, -9.1), (7, -8))]
    g["s"] = [L((7, -7.8), (4.2, -9), (1.4, -7.8), (1.6, -5.6), (4, -4.6),
                (6.4, -3.6), (6.8, -1.4), (4.2, 0), (1, -1.2))]
    g["t"] = [L((3, -12.5), (3, -2), (4.4, -.2), (6.6, -.6)), L((.6, X), (6.4, X))]
    g["u"] = [L((.8, X), (.8, -3), (2.2, -.4), (4.2, 0), (6, -1), (7.2, -3.4)), L((7.4, X), (7.4, 0))]
    g["v"] = [L((.4, X), (4, 0), (7.6, X))]
    g["w"] = [L((0, X), (2, 0), (4, -6.5), (6, 0), (8, X))]
    g["x"] = [L((.8, X), (7.2, 0)), L((7.2, X), (.8, 0))]
    g["y"] = [L((.6, X), (4.2, -.4)), L((7.6, X), (3.2, 3.6), (1.2, 5))]
    g["z"] = [L((1, X), (7, X), (1, 0), (7.2, 0))]

    g["A"] = [L((0, 0), (4, C), (8, 0)), L((1.7, -5), (6.3, -5))]
    g["B"] = [L((.6, C), (.6, 0)), L((.6, C), (5.2, -13.6), (6.8, -11), (5.4, -7.8), (.6, -7.4)),
              L((.6, -7.4), (5.8, -7.1), (7.8, -3.8), (5.8, -.4), (.6, 0))]
    g["C"] = [_arc(4.6, -7, 4.4, 7, 45, 315)]
    g["D"] = [L((.8, C), (.8, 0)), L((.8, C), (4.8, -13.2), (7.6, -9.5), (7.6, -4.5), (4.8, -.8), (.8, 0))]
    g["E"] = [L((7, C), (.8, C), (.8, 0), (7.2, 0)), L((.8, -7.2), (5.6, -7.2))]
    g["F"] = [L((7.2, C), (1, C), (1, 0)), L((1, -7.2), (5.8, -7.2))]
    g["G"] = [_arc(4.4, -7, 4.3, 7, 45, 340), L((8.4, -5.6), (5, -5.6))]
    g["H"] = [L((.6, C), (.6, 0)), L((7.4, C), (7.4, 0)), L((.6, -7.2), (7.4, -7.2))]
    g["I"] = [L((4, C), (4, 0)), L((1.6, C), (6.4, C)), L((1.6, 0), (6.4, 0))]
    g["J"] = [L((6, C), (6, -3.6)), _arc(3.4, -3.6, 2.6, 3.6, 0, -165), L((3, C), (7.6, C))]
    g["K"] = [L((1, C), (1, 0)), L((7.4, C), (1, -5.6)), L((3.2, -7.4), (7.8, 0))]
    g["L"] = [L((1.2, C), (1.2, 0), (7.2, 0))]
    g["M"] = [L((0, 0), (.6, C), (4, -6), (7.4, C), (8, 0))]
    g["N"] = [L((.8, 0), (.8, C), (7.2, 0), (7.2, C))]
    g["O"] = [_o(4, -7, 4.1, 7)]
    g["P"] = [L((.8, 0), (.8, C), (5.2, -13.6), (7.6, -10.6), (5.4, -6.8), (.8, -6.4))]
    g["Q"] = [_o(4, -7, 4.1, 7), L((4.6, -3.6), (8.4, 1.2))]
    g["R"] = g["P"] + [L((3.4, -6.5), (7.6, 0))]
    g["S"] = [L((7, -12), (4.2, -14), (1.2, -12), (1.4, -8.8), (4, -7.2), (6.8, -5.4),
                (7.2, -2), (4.2, 0), (.8, -1.8))]
    g["T"] = [L((0, C), (8, C)), L((4, C), (4, 0))]
    g["U"] = [L((.6, C), (.6, -4.6), (2, -1), (4, 0), (6, -1), (7.4, -4.6), (7.4, C))]
    g["V"] = [L((0, C), (4, 0), (8, C))]
    g["W"] = [L((0, C), (1.8, 0), (4, -8), (6.2, 0), (8, C))]
    g["X"] = [L((.6, C), (7.4, 0)), L((7.4, C), (.6, 0))]
    g["Y"] = [L((.2, C), (4, -6.6), (7.8, C)), L((4, -6.6), (4, 0))]
    g["Z"] = [L((.8, C), (7.4, C), (.6, 0), (7.4, 0))]

    g["0"] = [_o(4, -7, 3.7, 7), L((6, -10.5), (2, -3.5))]
    g["1"] = [L((1.4, -10.6), (4.4, C), (4.4, 0)), L((1.4, 0), (7, 0))]
    g["2"] = [L((1, -11), (3, -13.8), (6, -13.4), (7.2, -10.6), (6, -7.6), (.8, 0), (7.6, 0))]
    g["3"] = [L((1, -13), (4, -14), (6.8, -12), (6, -9), (3, -7.4)),
              L((3, -7.4), (6.6, -6.2), (7.4, -3), (5, -.2), (1, -.8))]
    g["4"] = [L((5.6, 0), (5.6, C), (.4, -4.4), (8, -4.4))]
    g["5"] = [L((6.8, C), (1.6, C), (1.2, -7.6), (4, -9), (6.8, -7.6), (7.4, -4), (5.4, -.6), (1, -.8))]
    g["6"] = [L((6, -13.6), (2.6, -11), (.8, -6), (1.2, -2)), _o(4.2, -4.2, 3.4, 4.2)]
    g["7"] = [L((.8, C), (7.4, C), (3, 0))]
    g["8"] = [_o(4, -10.6, 2.9, 3.4), _o(4, -3.6, 3.6, 3.6)]
    g["9"] = [_o(3.8, -9.8, 3.4, 4.2), L((7.2, -10), (6.6, -4), (3, -.2))]

    dot = lambda x, y: L((x, y), (x, y - .4))
    g["."] = [dot(4, -.4)]
    g[","] = [L((4.4, -1), (4.2, 1.2), (2.8, 3))]
    g[";"] = [dot(4.2, -7.6), g[","][0]]
    g[":"] = [dot(4, -7.6), dot(4, -.4)]
    g["!"] = [L((4, C), (4, -4.6)), dot(4, -.4)]
    g["?"] = [L((1.2, -11.6), (3, -14), (6, -13.4), (7, -10.8), (5.4, -8.2), (4, -6.6), (4, -4.4)), dot(4, -.4)]
    g["'"] = [L((4.4, C), (3.8, -10.4))]
    g['"'] = [L((2.6, C), (2.4, -10.4)), L((5.8, C), (5.6, -10.4))]
    g["`"] = [L((3, C), (5, -11))]
    g["-"] = [L((1.6, -5.4), (6.4, -5.4))]
    g["_"] = [L((.4, 2), (7.6, 2))]
    g["+"] = [L((4, -9), (4, -1.6)), L((.6, -5.3), (7.4, -5.3))]
    g["="] = [L((1, -7), (7, -7)), L((1, -3), (7, -3))]
    g["*"] = [L((4, -12), (4, -5)), L((1, -10.4), (7, -6.6)), L((7, -10.4), (1, -6.6))]
    g["/"] = [L((1, 1), (7, C))]
    g["\\"] = [L((1, C), (7, 1))]
    g["|"] = [L((4, C), (4, 3))]
    g["("] = [_arc(7, -6, 3.8, 9, 115, 245)]
    g[")"] = [_arc(1, -6, 3.8, 9, 65, -65)]
    g["["] = [L((5.6, C), (2.6, C), (2.6, 2), (5.6, 2))]
    g["]"] = [L((2.4, C), (5.4, C), (5.4, 2), (2.4, 2))]
    g["{"] = [L((5.8, C), (4, -12.6), (3.8, -8), (2, -6), (3.8, -4), (4, .6), (5.8, 2))]
    g["}"] = [L((2.2, C), (4, -12.6), (4.2, -8), (6, -6), (4.2, -4), (4, .6), (2.2, 2))]
    g["<"] = [L((6.8, -10), (1.2, -5.4), (6.8, -.8))]
    g[">"] = [L((1.2, -10), (6.8, -5.4), (1.2, -.8))]
    g["^"] = [L((1.6, -10), (4, C), (6.4, -10))]
    g["~"] = [L((.8, -4.6), (2.6, -6.8), (5.4, -4.2), (7.2, -6.4))]
    g["#"] = [L((3, -12), (1.8, 0)), L((6.6, -12), (5.4, 0)), L((.8, -8), (8, -8)), L((.2, -4), (7.4, -4))]
    g["%"] = [_o(1.9, -11.2, 1.8, 2.4), _o(6.1, -2.6, 1.8, 2.4), L((7.4, C), (.6, 0))]
    g["&"] = [L((7.8, 0), (2.2, -9), (2.4, -12.6), (4.4, -14), (6, -12.2), (5, -9.6), (1, -6),
                (.8, -2.4), (3.4, 0), (5.8, -1.2), (7.6, -5))]
    g["$"] = [g["S"][0], L((4, -15.6), (4, 1.6))]
    ring = _o(4, -6.5, 4.2, 6.8)
    g["@"] = [ring[2:], _o(4.2, -6.3, 1.7, 2.6), L((5.9, -8.6), (5.9, -4.6), (7.4, -4.4))]
    g["°"] = [_o(4, -11.6, 2.4, 2.4)]
    g["€"] = [_arc(5, -7, 4.2, 7, 45, 315), L((0, -8.6), (5.4, -8.6)), L((0, -5.2), (5, -5.2))]
    g["£"] = [L((7, -11.6), (5, -14), (3, -12), (3.2, -6), (2.6, -2), (.8, 0), (7.6, 0)), L((1, -7), (6, -7))]
    g["§"] = [L((6.2, -12.6), (4, -14), (2, -12), (3.4, -9.6), (6, -7), (5.6, -4.4), (3.6, -3.4)),
              L((4.4, -10.6), (2.4, -9.4), (2, -7), (4.6, -4.4), (6, -2), (4, 0), (1.8, -1.4))]
    g["ç"] = g["c"] + [L((4.4, 0), (3.6, 1.8), (5.4, 2.8), (4.6, 4.6), (2.6, 4.8))]

    # accentate: lettera base + accento (la i perde il puntino)
    for ch, base, way in [("à", "a", -1), ("è", "e", -1), ("é", "e", 1), ("ì", "i", -1),
                          ("ò", "o", -1), ("ù", "u", -1), ("À", "A", -1), ("È", "E", -1),
                          ("É", "E", 1), ("Ì", "I", -1), ("Ò", "O", -1), ("Ù", "U", -1)]:
        strokes = g[base][:1] if base == "i" else list(g[base])
        if base.isupper():  # maiuscola un po' schiacciata, per far posto
            strokes = [[(x, y * 0.86) for x, y in s] for s in strokes]
            top = -15.6
        else:
            top = -13
        acc = L((2.8, top - 1.2), (5.2, top + 1.2)) if way < 0 else L((5.2, top - 1.2), (2.8, top + 1.2))
        g[ch] = strokes + [acc]
    return g


GLYPHS = build_glyphs()
# Ordine dell'atlante: deve coincidere con NotebookFont.cpp
CHARSET = "".join(chr(i) for i in range(32, 127)) + "àèéìòùÀÈÉÌÒÙç°€£§"
CELL_W, CELL_H, COLS_ATLAS = 19, 30, 16  # cella logica con 2 px di margine


def glyph(c, ch, x, base, scale, color, lw, seed=0):
    rnd = random.Random(ord(ch) * 31 + seed)
    c.set_source_rgba(*color)
    c.set_line_width(lw)
    for stroke in GLYPHS.get(ch, []):
        pts = [(x + (px + rnd.uniform(-.22, .22)) * scale,
                base + (py + rnd.uniform(-.22, .22)) * scale) for px, py in stroke]
        c.new_path()
        # pochi punti = tratti dritti, molti = curve
        if len(pts) > 5:
            smooth(c, pts, closed=False)
        else:
            c.move_to(*pts[0])
            for p in pts[1:]:
                c.line_to(*p)
        c.stroke()


def lettering(c, text, cx, base, scale, fill, outline=INK, lw=2.4, gap=3.0, arch=0.0, border=5.0):
    """Titoli cicciotti disegnati col nostro alfabeto, con contorno."""
    adv = (8 + gap) * scale
    total = adv * len(text) - gap * scale
    for color, width in ((outline, lw * scale + border), (fill, lw * scale)):
        if color is None:
            continue
        x = cx - total / 2
        for i, ch in enumerate(text):
            t = (i + .5) / len(text) * 2 - 1
            glyph(c, ch, x, base + arch * t * t, scale, rgb(color), width)
            x += adv


def font_atlas():
    rows = (len(CHARSET) + COLS_ATLAS - 1) // COLS_ATLAS
    surf, c = canvas(CELL_W * COLS_ATLAS, CELL_H * rows)
    for i, ch in enumerate(CHARSET):
        x, y = (i % COLS_ATLAS) * CELL_W, (i // COLS_ATLAS) * CELL_H
        # bianco: il colore lo sceglie il gioco con il color mod
        glyph(c, ch, x + 2 + 1.7, y + 21.5, 1.2, (1, 1, 1, 1), 2.2)
    save(surf, "font.png")


# ------------------------------------------------------- oggetti e icone
def pencil(c, x, y, k=1.0):
    """Matita con la punta in (x, y), inclinata verso destra."""
    c.save()
    c.translate(x, y)
    c.rotate(-math.pi / 4)
    c.scale(k, k)
    poly(c, [(0, 0), (11, -6), (11, 6)], "e8c59a")
    poly(c, [(0, 0), (4, -2.2), (4, 2.2)], INK, None, 0)
    box(c, 10, -6.5, 26, 13, 2, vgrad(-7, 7, "ffd45c", "e0982a"), lw=1.8, wob=.3)
    lin(c, [(12, -1.5), (34, -1.5)], "fff0a8", 2)
    box(c, 35, -7, 6, 14, 1, "c9c4b8", lw=1.6, wob=.2)
    box(c, 40, -6, 8, 12, 4, "e8848e", lw=1.6, wob=.2)
    c.restore()


def fountain_pen(c, x, y, k=1.0, tip=None):
    """Penna stilografica col pennino in (x, y)."""
    c.save()
    c.translate(x, y)
    c.rotate(-math.pi / 4)
    c.scale(k, k)
    poly(c, [(0, 0), (7, -4.6), (13, -4), (13, 4), (7, 4.6)], vgrad(-5, 5, GOLD_L, GOLD_D), lw=1.6)
    lin(c, [(1, 0), (8, 0)], INK, 1)
    box(c, 12, -5, 9, 10, 2, INK, lw=1.4, wob=.2)
    box(c, 20, -6.5, 28, 13, 6, vgrad(-7, 7, TEAL_L, TEAL_D), lw=1.8, wob=.3)
    box(c, 23, -6.8, 4, 13.6, 1, GOLD, lw=1.2, wob=.1)
    lin(c, [(29, -3), (43, -3)], "bfeae0", 1.8)
    if tip:
        ell(c, 1.5, 0, 3, 3, tip, lw=1)
    c.restore()


def eraser(c, cx, cy, k=1.0):
    c.save()
    c.translate(cx, cy)
    c.rotate(-math.pi / 5)
    c.scale(k, k)
    box(c, -17, -9, 34, 18, 5, vgrad(-9, 9, "f6a3ac", "d9606e"), lw=1.8, wob=.4)
    box(c, -3, -10, 20, 20, 3, vgrad(-10, 10, "6f9fd0", "3a649c"), lw=1.8, wob=.3)
    lin(c, [(0, -5), (14, -5)], "bcd8f2", 2)
    lin(c, [(-13, -4), (-7, -4)], "ffd9dd", 2)
    c.restore()


def feather(c, x0, y0, x1, y1, width, color=TEAL, light=TEAL_L):
    """Piuma dalla base (x0, y0) alla punta (x1, y1)."""
    dx, dy = x1 - x0, y1 - y0
    ln = math.hypot(dx, dy)
    nx, ny = -dy / ln, dx / ln

    def at(t, w):
        return (x0 + dx * t + nx * w, y0 + dy * t + ny * w)

    left = [at(t, width * math.sin(min(1, t * 1.05) * math.pi) ** .6) for t in (.18, .35, .55, .75, .9)]
    right = [at(t, -width * .8 * math.sin(t * math.pi) ** .7) for t in (.9, .75, .55, .35, .18)]
    shape(c, [at(.14, 0)] + left + [at(1, 0)] + right, color, lw=1.8)
    lin(c, [at(0, 0), at(.4, width * .1), at(.95, 0)], CREAM, 1.6)
    for t in (.3, .45, .6, .74):
        lin(c, [at(t, 0), at(t + .1, width * .62)], light, 1.4)
        lin(c, [at(t, 0), at(t + .1, -width * .5)], light, 1.4)


def golden_egg(c, cx, cy, r):
    ell(c, cx, cy, r * .78, r, vgrad(cy - r, cy + r, GOLD_L, GOLD_D), lw=2.0)
    ell(c, cx - r * .28, cy - r * .38, r * .16, r * .3, (1, 1, 1, .85), None, 0, rot=.5)


def sparkle(c, x, y, r, color=GOLD_L):
    poly(c, [(x, y - r), (x + r * .25, y - r * .25), (x + r, y), (x + r * .25, y + r * .25),
             (x, y + r), (x - r * .25, y + r * .25), (x - r, y), (x - r * .25, y - r * .25)],
         color, INK, 1.2)


# --------------------------------------------------------------- copertina
def cover():
    # tela logica 500x650: il bordo sinistro del libro (COVER) e' a (30, 20)
    surf, c = canvas(500, 650)
    X, Y, W, H = 30, 20, 440, 600
    shadow(c, X + 12, Y + 18, W, H, 30, 18, .55)
    box(c, X + 12, Y + 12, W, H, 26, PAPER_D, lw=2.6)
    for i in range(1, 4):  # taglio delle pagine
        lin(c, [(X + W + i * 3 - 2, Y + 36), (X + W + i * 3 - 2, Y + H - 16)], "b79a62", 1.2)
        lin(c, [(X + 40, Y + H + i * 3 - 2), (X + W - 14, Y + H + i * 3 - 2)], "b79a62", 1.2)
    textured(c, rrect_pts(X, Y, W, H, 28, 1.1, 2), vgrad(Y, Y + H, LEATHER_L, "74402a"), 7, .55, lw=3.4)
    # dorso
    textured(c, rrect_pts(X + 2, Y + 2, 52, H - 4, 24, .6, 9), LEATHER_D, 8, .45, lw=2.6)
    for yy in (74, 180, 420, 526):
        box(c, X - 3, Y + yy, 62, 16, 7, vgrad(Y + yy, Y + yy + 16, LEATHER, LEATHER_D), lw=2.2)
        stitches(c, X + 3, Y + yy + 4, 50, 8, 3, PAPER_D, (4, 5), 1.4)
    stitches(c, X + 68, Y + 14, W - 82, H - 28, 20)
    box(c, X + 78, Y + 24, W - 102, H - 48, 16, None, GOLD_D, 3.2, .6)
    brass_corner(c, X + W, Y, -1, 1, 46)
    brass_corner(c, X + W, Y + H, -1, -1, 46)

    mid = X + 250
    lettering(c, "TACCUINO", mid, Y + 91, 3.25, GOLD_L, lw=1.9, gap=2.2, arch=7)
    # nastro del sottotitolo
    for side in (-1, 1):
        poly(c, [(mid + side * 138, Y + 112), (mid + side * 178, Y + 112), (mid + side * 163, Y + 127),
                 (mid + side * 178, Y + 142), (mid + side * 138, Y + 142)], RED_D, lw=2.4)
    box(c, mid - 148, Y + 104, 296, 36, 8, vgrad(Y + 104, Y + 140, "dc5a3e", RED), lw=2.6)
    lettering(c, "D'AVVENTURA", mid, Y + 130, 1.5, CREAM, lw=1.8, gap=3)

    # medaglione: l'uovo d'oro, il mulino e il sentiero
    cx, cy, r = mid, Y + 300, 136
    ell(c, cx, cy, r + 14, r + 14, vgrad(cy - r, cy + r, GOLD_L, GOLD_D), lw=3.2, wob=.8)
    for i in range(20):
        a = i * math.tau / 20
        ell(c, cx + math.cos(a) * (r + 7), cy + math.sin(a) * (r + 7), 2.4, 2.4, GOLD_D, INK, 1)
    c.save()
    c.arc(cx, cy, r, 0, math.tau)
    c.clip()
    c.set_source(vgrad(cy - r, cy + 40, "7cc4e8", "ffe9bd"))
    c.paint()
    ell(c, cx + 74, cy - 78, 24, 24, "ffe277", "f2b640", 3)
    for bx, by, k in [(-66, -82, 1.0), (24, -106, .7)]:
        for dx, dy, rr in [(-18, 4, 13), (0, -3, 19), (20, 5, 12)]:
            ell(c, cx + bx + dx * k, cy + by + dy * k, rr * k, rr * .75 * k, "fff8e8", None, 0)
    shape(c, [(cx - 150, cy + 16), (cx - 74, cy - 26), (cx - 6, cy + 20), (cx + 70, cy - 8),
              (cx + 150, cy + 24), (cx + 150, cy + 150), (cx - 150, cy + 150)], "9cc973", "5e8f4a", 2.6)
    # mulino
    poly(c, [(cx - 100, cy + 30), (cx - 92, cy - 36), (cx - 62, cy - 36), (cx - 54, cy + 30)], "efd6a8")
    poly(c, [(cx - 97, cy - 34), (cx - 77, cy - 58), (cx - 57, cy - 34)], RED)
    box(c, cx - 84, cy + 6, 14, 22, 6, LEATHER_D, lw=1.6)
    for a in (25, 115, 205, 295):
        c.save()
        c.translate(cx - 77, cy - 32)
        c.rotate(math.radians(a))
        box(c, 6, -2, 40, 12, 2, CREAM, lw=1.6, wob=.3)
        lin(c, [(0, 0), (46, 0)], INK, 2.4)
        c.restore()
    ell(c, cx - 77, cy - 32, 4, 4, GOLD)
    shape(c, [(cx - 160, cy + 56), (cx - 60, cy + 28), (cx + 30, cy + 52), (cx + 160, cy + 34),
              (cx + 160, cy + 160), (cx - 160, cy + 160)], vgrad(cy + 30, cy + r, GREEN, GREEN_D), INK, 2.6)
    shape(c, [(cx - 8, cy + 48), (cx + 10, cy + 50), (cx - 10, cy + 76), (cx + 34, cy + 140),
              (cx - 66, cy + 140), (cx - 46, cy + 80)], "e2bd7a", "9a7440", 2)
    for gx, gy in [(-108, 70), (-84, 100), (104, 66), (66, 112), (112, 96)]:
        for a in (-6, 0, 6):
            lin(c, [(cx + gx, cy + gy), (cx + gx + a, cy + gy - 11)], "3d7235", 2.4)
    for gx, gy, col in [(-96, 78, "ffffff"), (92, 92, "f28fa2"), (-66, 112, GOLD_L)]:
        for a in range(5):
            ell(c, cx + gx + 5 * math.cos(a * 1.257), cy + gy + 5 * math.sin(a * 1.257), 3.6, 3.6, col, INK, 1)
        ell(c, cx + gx, cy + gy, 2.6, 2.6, ORANGE, None, 0)
    ell(c, cx - 2, cy + 100, 60, 10, (0, 0, 0, .22), None, 0)
    # qui sopra il gioco disegna il suo Coccode (vedi NotebookScene)
    # nido con l'uovo d'oro
    golden_egg(c, cx + 86, cy + 68, 24)
    rnd = random.Random(4)
    ell(c, cx + 86, cy + 90, 34, 12, "b98a3a", lw=2.2)
    for _ in range(26):
        sx, sy = cx + 86 + rnd.uniform(-30, 30), cy + 90 + rnd.uniform(-7, 8)
        lin(c, [(sx - 7, sy + rnd.uniform(-3, 3)), (sx + 7, sy + rnd.uniform(-3, 3))],
            rnd.choice(["e8c468", "8a6226", "d2a74c"]), 1.6)
    sparkle(c, cx + 110, cy + 44, 10)
    sparkle(c, cx + 64, cy + 36, 6)
    c.restore()
    ell(c, cx, cy, r, r, None, INK, 3.4, .6)

    # etichetta cucita in basso
    box(c, mid - 166, Y + 460, 332, 34, 9, vgrad(Y + 460, Y + 494, CREAM, PAPER_D), lw=2.4)
    stitches(c, mid - 160, Y + 465, 320, 24, 6, GOLD_D, (5, 5), 1.4)
    lettering(c, "APPUNTI, MAPPE E SEGRETI", mid, Y + 482.5, .82, INK, None, lw=2.3, gap=2.6)

    # cinturino con bottone
    box(c, X + W - 60, Y + 296, 82, 42, 12, vgrad(Y + 296, Y + 338, LEATHER, LEATHER_D), lw=3)
    stitches(c, X + W - 54, Y + 302, 70, 30, 8, PAPER_D, (5, 5), 1.6)
    ell(c, X + W - 30, Y + 317, 13, 13, vgrad(Y + 304, Y + 330, GOLD_L, GOLD_D), lw=2.4)
    golden_egg(c, X + W - 30, Y + 317, 8)
    # segnalibro e piuma che spuntano
    poly(c, [(X + 374, Y + H), (X + 398, Y + H), (X + 402, Y + H + 28), (X + 389, Y + H + 18),
             (X + 374, Y + H + 28)], RED, lw=2.4)
    feather(c, X + 64, Y + H - 6, X + 2, Y + H - 132, 17)
    save(surf, "cover.png")


# ------------------------------------------------------- quaderno aperto
def book():
    # tela logica 800x720 posta a (132, 0): la pagina e' in (196, 40)
    surf, c = canvas(800, 720)
    px, py = 196 - 132, 40
    x, y, w, h = px - 40, py - 20, PAGE_W + 66, PAGE_H + 42
    shadow(c, x + 6, y + 12, w, h, 28, 18, .5)
    textured(c, rrect_pts(x, y, w, h, 24, .9, 21), vgrad(y, y + h, LEATHER_L, "6e3c26"), 22, .55, lw=3.4)
    stitches(c, x + 8, y + 8, w - 16, h - 16, 18)
    for i in (3, 2, 1):  # fogli sotto quello aperto
        box(c, px + i * 3.2, py + i * 3.2, PAGE_W, PAGE_H, 8, PAPER_D if i % 2 else "ecd8a8", INK, 1.6, .5, i)
    brass_corner(c, x, y, 1, 1, 34)
    brass_corner(c, x + w, y, -1, 1, 34)
    brass_corner(c, x, y + h, 1, -1, 34)
    brass_corner(c, x + w, y + h, -1, -1, 34)
    save(surf, "book.png")


def pages():
    surf, c = canvas(PAGE_W, PAGE_H)
    pts = rrect_pts(1, 1, PAGE_W - 2, PAGE_H - 2, 7, .6, 31)
    textured(c, pts, PAPER, 32, .13, line="8a6a3c", lw=1.8, scale=2)
    for gx, dx, a in ((0, 70, .22), (PAGE_W, -46, .16)):  # ombra ai bordi
        g = cairo.LinearGradient(gx, 0, gx + dx, 0)
        g.add_color_stop_rgba(0, .45, .28, .1, a)
        g.add_color_stop_rgba(1, .45, .28, .1, 0)
        c.rectangle(min(gx, gx + dx), 2, abs(dx), PAGE_H - 4)
        c.set_source(g)
        c.fill()
    rnd = random.Random(33)
    for _ in range(9):  # macchioline del tempo, molto tenui
        ell(c, rnd.uniform(30, PAGE_W - 30), rnd.uniform(30, PAGE_H - 30), rnd.uniform(4, 22),
            rnd.uniform(3, 16), (.55, .36, .14, .045), None, 0, 2)
    save(surf, "page_blank.png")

    def rule(c, x0, y0, x1, y1, color, lw, seed):
        rnd = random.Random(seed)
        n = 10
        lin(c, [(x0 + (x1 - x0) * i / n + (0 if x0 != x1 else rnd.uniform(-.3, .3)),
                 y0 + (y1 - y0) * i / n + (0 if y0 != y1 else rnd.uniform(-.3, .3)))
                for i in range(n + 1)], color, lw)

    surf, c = canvas(PAGE_W, PAGE_H)
    for row in range(1, ROWS + 1):
        yy = TEXT_Y + row * ROW_H - 2.5
        rule(c, 5, yy, PAGE_W - 6, yy, rgb("6f95a8", .55), 1.2, row)
    rule(c, TEXT_X - 10, 4, TEXT_X - 10, PAGE_H - 4, rgb(RED, .6), 1.6, 99)
    save(surf, "rules_lines.png")

    surf, c = canvas(PAGE_W, PAGE_H)
    for i, gy in enumerate(range(TEXT_Y % ROW_H, PAGE_H, ROW_H)):
        yy = max(1, gy - 2.5)
        rule(c, 4, yy, PAGE_W - 5, yy, rgb("5f9a78", .42), 1.1, 200 + i)
    for i, gx in enumerate(range(TEXT_X % ROW_H, PAGE_W, ROW_H)):
        rule(c, gx + .5, 4, gx + .5, PAGE_H - 4, rgb("5f9a78", .42), 1.1, 300 + i)
    save(surf, "rules_grid.png")


def binding():
    # tela 64x640 a (PAGE_X - 30, PAGE_Y)
    surf, c = canvas(64, PAGE_H)
    for ry in range(36, PAGE_H - 20, 60):
        ell(c, 44, ry, 7, 7.5, "4a2c1c", INK, 1.4)
        pts = [(44, ry - 1), (32, ry - 10), (14, ry - 11), (6, ry - 3), (10, ry + 5)]
        lin(c, pts, INK, 8)
        lin(c, pts, "c9a24c", 5)
        lin(c, [(34, ry - 10), (18, ry - 11)], "fff0b0", 1.6)
    save(surf, "binding.png")


def header():
    surf, c = canvas(330, 40)
    for side in (-1, 1):
        poly(c, [(165 + side * 128, 10), (165 + side * 160, 10), (165 + side * 150, 22),
                 (165 + side * 160, 34), (165 + side * 128, 34)], TEAL_D, lw=1.8)
    box(c, 30, 4, 270, 28, 8, vgrad(4, 32, TEAL_L, TEAL), lw=2)
    stitches(c, 35, 8, 260, 20, 6, rgb(CREAM, .7), (5, 5), 1.2)
    lettering(c, "APPUNTI DI COCCODE", 165, 24.5, .88, CREAM, TEAL_D, lw=1.9, gap=3.2, border=2.2)
    save(surf, "header.png")


def bookmark():
    surf, c = canvas(40, 84)
    poly(c, [(7, 3), (33, 3), (34, 80), (20, 68), (6, 80)], vgrad(0, 80, "e0614a", RED_D), lw=2.4)
    lin(c, [(11, 6), (11, 68)], rgb(CREAM, .6), 1.4)
    golden_egg(c, 20, 38, 9)
    save(surf, "bookmark.png")


def decorations():
    surf, c = canvas(70, 150)
    feather(c, 44, 146, 18, 6, 15, "a4572c", "d58c50")
    ell(c, 44, 126, 17, 17, vgrad(110, 143, "d9553c", RED_D), lw=2.2, wob=1.4)  # ceralacca
    ell(c, 44, 126, 10, 10, None, rgb("ff9a80", .8), 1.6)
    for dx, dy in [(0, -6), (-5, 3), (5, 3)]:
        lin(c, [(44, 126), (44 + dx, 126 + dy)], "ffd2c0", 2.2)
    save(surf, "decor_seal.png")


# ---------------------------------------------------------------- astuccio
def tag(c, cx, cy, text, w):
    box(c, cx - w / 2, cy - 12, w, 24, 8, vgrad(cy - 12, cy + 12, CREAM, PAPER_D), lw=1.8)
    lettering(c, text, cx, cy + 6, .82, INK, None, lw=2.4, gap=2.8)
    for side in (-1, 1):
        ell(c, cx + side * (w / 2 - 8), cy, 2.2, 2.2, GOLD_D, INK, 1)


def case():
    # tela 330x700 a (918, 10): il pannello e' il rettangolo (930, 22, 306, 676)
    surf, c = canvas(330, 700)
    x, y, w, h = 12, 12, 306, 676
    shadow(c, x + 4, y + 10, w, h, 30, 16, .5)
    textured(c, rrect_pts(x, y, w, h, 28, .9, 41), vgrad(y, y + h, "9a5c36", "693924"), 42, .55, lw=3.4)
    stitches(c, x + 9, y + 9, w - 18, h - 18, 22)
    for yy in (238, 338):  # divisori cuciti
        stitches(c, x + 18, yy - 30 + 10, w - 36, 1.5, 1, rgb(PAPER_D, .45), (4, 6), 1.2)
    # fascetta che tiene i colori
    box(c, 956 - 918, 166 - 10, 262, 48, 14, "6b3a24", lw=1.8)
    tag(c, 165, 40 - 10 + 7, "ASTUCCIO", 150)
    tag(c, 165, 228 - 10 + 8, "CARTA", 104)
    tag(c, 165, 328 - 10 + 8, "PAGINE", 116)
    # cartellino col numero di pagina
    box(c, 1030 - 918, 352 - 10, 106, 48, 12, vgrad(342, 390, "4d2a1a", "5e3320"), lw=2.2)
    save(surf, "case.png")


PAD = 8  # margine attorno ai pulsanti (ombra)


def button(name, w, h, top, bottom, ring=INK, deco=None):
    surf, c = canvas(w + PAD * 2, h + PAD * 2)
    box(c, PAD, PAD + 5, w, h, 13, INK if ring == INK else GOLD_D, lw=2.2)
    box(c, PAD, PAD, w, h, 13, vgrad(PAD, PAD + h, top, bottom), lw=2.4)
    box(c, PAD + 4, PAD + 4, w - 8, h - 8, 10, None, rgb("ffffff", .35), 1.6, .4, 8)
    if ring != INK:
        box(c, PAD - 3, PAD - 3, w + 6, h + 6, 15, None, ring, 3.4, .5, 9)
    if deco:
        deco(c, PAD, PAD, w, h)
    save(surf, name)


def buttons():
    off, on = ("fff3d2", "e9cf97"), (TEAL_L, TEAL_D)
    button("btn_tool.png", 82, 66, *off)
    button("btn_tool_on.png", 82, 66, *on, ring=GOLD_L)

    def lines(c, x, y, w, h):
        for i in range(3):
            lin(c, [(x + 12, y + h - 17 + i * 5), (x + w - 12, y + h - 17 + i * 5)], rgb("6f95a8", .8), 1.2)

    def grid(c, x, y, w, h):
        for i in range(3):
            lin(c, [(x + 12, y + h - 17 + i * 5), (x + w - 12, y + h - 17 + i * 5)], rgb("5f9a78", .8), 1.1)
        for gx in range(16, int(w) - 10, 8):
            lin(c, [(x + gx, y + h - 20), (x + gx, y + h - 5)], rgb("5f9a78", .8), 1.1)

    for name, deco in (("lines", lines), ("grid", grid)):
        button(f"btn_{name}.png", 128, 52, *off, deco=deco)
        button(f"btn_{name}_on.png", 128, 52, "fffbe8", "ffe29a", ring=TEAL, deco=deco)
    button("btn_arrow.png", 70, 52, *off)
    button("btn_wide.png", 266, 52, *off)
    button("btn_wide_alert.png", 266, 52, "ee7a5c", RED_D, ring=GOLD_L)
    button("btn_close.png", 266, 56, *off)

    def sparkles(c, x, y, w, h):
        sparkle(c, x + 18, y + h / 2, 8)
        sparkle(c, x + w - 18, y + h / 2, 8)

    surf, c = canvas(220 + PAD * 2, 56 + PAD * 2)
    box(c, PAD, PAD + 5, 220, 56, 16, GOLD_D, lw=2.4)
    box(c, PAD, PAD, 220, 56, 16, vgrad(PAD, PAD + 56, "fff3d2", "efc66a"), lw=2.8)
    stitches(c, PAD + 6, PAD + 6, 208, 44, 11, GOLD_D, (6, 5), 1.6)
    sparkles(c, PAD, PAD, 220, 56)
    lettering(c, "APRI (INVIO)", PAD + 110, PAD + 36, 1.2, INK, None, lw=2.4, gap=2.6)
    save(surf, "btn_open.png")


def icons():
    for name, draw_it in (("icon_pencil", lambda c: pencil(c, 7, 37, .86)),
                          ("icon_pen", lambda c: fountain_pen(c, 7, 37, .86)),
                          ("icon_eraser", lambda c: eraser(c, 22, 22, 1.0))):
        surf, c = canvas(44, 44)
        draw_it(c)
        save(surf, name + ".png")

    for name, d in (("icon_prev", -1), ("icon_next", 1)):
        surf, c = canvas(32, 32)
        pts = [(16 + d * p[0], p[1]) for p in
               [(-11, 12), (0, 12), (0, 5), (13, 16), (0, 27), (0, 20), (-11, 20)]]
        poly(c, pts, vgrad(5, 27, TEAL_L, TEAL_D), lw=2.4)
        save(surf, name + ".png")

    def sheet(c):
        poly(c, [(6, 3), (21, 3), (27, 9), (27, 29), (6, 29)], "fffaea", lw=2)
        poly(c, [(21, 3), (21, 9), (27, 9)], PAPER_D, lw=1.6)
        for yy in (12, 17, 22):
            lin(c, [(10, yy), (22, yy)], "8aa6b4", 1.4)

    surf, c = canvas(32, 32)
    sheet(c)
    ell(c, 23, 23, 8, 8, GREEN, lw=1.8)
    lin(c, [(23, 19), (23, 27)], "ffffff", 2.4)
    lin(c, [(19, 23), (27, 23)], "ffffff", 2.4)
    save(surf, "icon_add.png")

    surf, c = canvas(32, 32)
    sheet(c)
    eraser(c, 21, 22, .55)
    save(surf, "icon_clear.png")

    surf, c = canvas(32, 32)  # libro che si chiude
    box(c, 5, 5, 22, 24, 4, PAPER_D, lw=1.8)
    box(c, 4, 3, 21, 23, 4, vgrad(3, 26, LEATHER_L, LEATHER_D), lw=2)
    golden_egg(c, 15, 14, 7)
    save(surf, "icon_close.png")


def inks():
    for i, col in enumerate(INKS):
        surf, c = canvas(52, 52)
        ell(c, 26, 45, 17, 4, (0, 0, 0, .3), None, 0)
        box(c, 11, 18, 30, 27, 10, rgb("dff0f2", .92), lw=2.2)        # vetro
        box(c, 13.5, 27, 25, 15.5, 7, col, None, 0)                   # inchiostro
        lin(c, [(14, 27), (20, 25.5), (28, 28), (38, 26.5)], col, 3)
        box(c, 19, 11, 14, 9, 2, rgb("dff0f2", .95), lw=2)
        box(c, 17, 5, 18, 9, 4, vgrad(5, 14, "d9a86a", "9a6a38"), lw=2)  # tappo
        lin(c, [(16, 24), (15, 36)], "ffffff", 2.6)
        save(surf, f"ink_{i}.png")
    surf, c = canvas(60, 60)
    ell(c, 30, 30, 27, 27, rgb(GOLD_L, .55), GOLD, 3.4, .8)
    for a in (-50, 40, 140):
        sparkle(c, 30 + 26 * math.cos(math.radians(a)), 30 + 26 * math.sin(math.radians(a)), 6)
    save(surf, "ink_selected.png")


def small_parts():
    surf, c = canvas(300, 34)
    box(c, 4, 4, 292, 26, 10, vgrad(4, 30, "fff3d2", GOLD_L), lw=2.2)
    save(surf, "message.png")

    surf, c = canvas(62, 30)
    box(c, 6, 3, 50, 24, 8, vgrad(3, 27, CREAM, PAPER_D), lw=2)
    ell(c, 11, 15, 2.2, 2.2, GOLD_D, INK, 1)
    ell(c, 51, 15, 2.2, 2.2, GOLD_D, INK, 1)
    save(surf, "page_tag.png")

    surf, c = canvas(8, 8)  # punta dell'inchiostro, tinta dal gioco
    ell(c, 4, 4, 3.4, 3.4, (1, 1, 1, 1), None, 0, .25)
    save(surf, "brush.png")

    surf, c = canvas(8, 28)
    lin(c, [(4, 3), (3.6, 14), (4.2, 25)], TEAL, 3)
    save(surf, "caret.png")

    # puntatori: la punta della penna e' in (6, 50)
    surf, c = canvas(56, 56)
    fountain_pen(c, 6, 50, 1.15)
    save(surf, "cursor_pen.png")
    surf, c = canvas(12, 12)
    ell(c, 6, 6, 4, 4, (1, 1, 1, 1), None, 0)
    save(surf, "cursor_tip.png")
    # gomma: il cerchio di raggio 14 (ERASER_RADIUS) e' al centro della tela
    surf, c = canvas(72, 72)
    ell(c, 36, 36, 14, 14, (1, 1, 1, .25), None, 0, 0)
    c.set_dash([5, 3.8])
    ell(c, 36, 36, 14, 14, None, INK, 1.8, 0)
    c.set_dash([])
    eraser(c, 53, 19, .72)
    save(surf, "cursor_eraser.png")


def backdrop():
    surf, c = canvas(320, 180)  # stirata a tutto schermo
    g = cairo.RadialGradient(160, 90, 40, 160, 90, 200)
    g.add_color_stop_rgba(0, .22, .13, .07, .68)
    g.add_color_stop_rgba(1, .06, .03, .02, .90)
    c.set_source(g)
    c.paint()
    save(surf, "backdrop.png")


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    for make in (backdrop, cover, book, pages, binding, header, bookmark, decorations,
                 case, buttons, icons, inks, small_parts, font_atlas):
        make()
    print(f"{len(list(OUT.glob('*.png')))} PNG in {OUT.relative_to(ROOT)}")


if __name__ == "__main__":
    main()
