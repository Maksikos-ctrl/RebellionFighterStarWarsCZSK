#!/usr/bin/env python3
"""Draws the original ship sprites, planets and nebula backgrounds.

All art is generated from code (Pillow + numpy), so it is original and free
to ship. Ships are drawn at 4x size and scaled down for smooth edges.

    python3 tools/gen_art.py            # writes into assets/sprites and assets/locations
    python3 tools/gen_art.py ground     # only the ground-run art
"""
import math
import os
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFilter

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "assets")
SPRITES = os.path.join(ROOT, "sprites")
LOCS = os.path.join(ROOT, "locations")
SS = 4  # supersampling factor
rng = np.random.default_rng(3)


# ----------------------------------------------------------------- helpers

class Canvas:
    """Drawing surface in 'design units' (the final pixel size), drawn at SS x."""

    def __init__(self, w, h):
        self.w, self.h = w, h
        self.img = Image.new("RGBA", (w * SS, h * SS), (0, 0, 0, 0))
        self.d = ImageDraw.Draw(self.img)

    def _p(self, pts):
        return [(x * SS, y * SS) for x, y in pts]

    def poly(self, pts, fill, outline=None, width=1):
        self.d.polygon(self._p(pts), fill=fill, outline=outline, width=width * SS)

    def mirror_poly(self, pts, fill, outline=None, width=1):
        """Draws a shape and its mirror image across the vertical centre line."""
        self.poly(pts, fill, outline, width)
        self.poly([(self.w - x, y) for x, y in pts], fill, outline, width)

    def ellipse(self, cx, cy, rx, ry, fill, outline=None, width=1):
        self.d.ellipse([(cx - rx) * SS, (cy - ry) * SS, (cx + rx) * SS, (cy + ry) * SS],
                       fill=fill, outline=outline, width=width * SS)

    def line(self, pts, fill, width=1):
        self.d.line(self._p(pts), fill=fill, width=max(1, int(width * SS)))

    def mirror_line(self, pts, fill, width=1):
        self.line(pts, fill, width)
        self.line([(self.w - x, y) for x, y in pts], fill, width)

    def glow(self, cx, cy, r, color):
        layer = Image.new("RGBA", self.img.size, (0, 0, 0, 0))
        ImageDraw.Draw(layer).ellipse([(cx - r) * SS, (cy - r) * SS, (cx + r) * SS, (cy + r) * SS],
                                      fill=color)
        layer = layer.filter(ImageFilter.GaussianBlur(r * SS * 0.5))
        self.img.alpha_composite(layer)

    def save(self, name, flip=False):
        out = self.img.resize((self.w, self.h), Image.LANCZOS)
        if flip:
            out = out.transpose(Image.FLIP_TOP_BOTTOM)
        out.save(os.path.join(SPRITES, name), optimize=True)
        print("wrote", name)


def shade(c, k):
    return tuple(int(max(0, min(255, v * k))) for v in c[:3]) + ((c[3],) if len(c) == 4 else (255,))


# ----------------------------------------------------------------- ships
# All ships are drawn nose-up; enemies are flipped to face down.

def republic_fighter():
    """Player ship, clone era: white arrowhead interceptor with red markings."""
    c = Canvas(160, 170)
    W, R, G = (232, 232, 226), (190, 40, 35), (120, 124, 130)
    # Wings: swept back.
    c.mirror_poly([(80, 60), (14, 132), (10, 150), (36, 146), (80, 118)], shade(W, 0.85), (60, 60, 65))
    c.mirror_poly([(14, 132), (10, 150), (24, 148), (28, 128)], R)
    c.mirror_line([(78, 80), (30, 136)], G, 1)
    # Wing cannons.
    c.mirror_poly([(9, 108), (13, 108), (13, 152), (9, 152)], (90, 92, 98))
    # Fuselage.
    c.poly([(80, 2), (92, 40), (98, 120), (92, 158), (68, 158), (62, 120), (68, 40)], W, (60, 60, 65))
    c.poly([(80, 2), (86, 30), (74, 30)], R)
    c.mirror_poly([(68, 40), (74, 40), (72, 150), (66, 150)], shade(W, 0.9))
    c.mirror_line([(80, 34), (80, 150)], G, 0.6)
    # Red stripes.
    c.poly([(66, 96), (94, 96), (95, 104), (65, 104)], R)
    # Cockpit.
    c.poly([(80, 44), (88, 62), (86, 84), (74, 84), (72, 62)], (40, 70, 110), (25, 30, 40))
    c.poly([(80, 48), (84, 60), (78, 66), (76, 58)], (140, 190, 240))
    # Engines.
    c.mirror_poly([(64, 140), (72, 140), (72, 164), (64, 164)], (80, 82, 90))
    c.glow(68, 164, 7, (90, 170, 255, 255))
    c.glow(92, 164, 7, (90, 170, 255, 255))
    c.save("republic_fighter.png")


def droid_fighter():
    """Separatist-style droid fighter: sensor core between two claw wings."""
    c = Canvas(130, 110)
    TAN, DARK = (176, 150, 110), (90, 74, 56)
    for side in (1, -1):
        cx = 65
        pts = []
        for i in range(17):
            a = math.radians(-70 + i * 140 / 16)
            pts.append((cx + side * (22 + 40 * math.cos(a)), 55 + 52 * math.sin(a)))
        inner = []
        for i in range(17):
            a = math.radians(70 - i * 140 / 16)
            inner.append((cx + side * (20 + 26 * math.cos(a)), 55 + 34 * math.sin(a)))
        c.poly(pts + inner, TAN, DARK)
        # Claw tips with guns.
        c.line([pts[0], (pts[0][0], pts[0][1] - 10)], DARK, 3)
        c.line([pts[-1], (pts[-1][0], pts[-1][1] + 6)], DARK, 3)
        # Panel stripes.
        for k in (4, 8, 12):
            c.line([pts[k], inner[16 - k]], DARK, 1.2)
    c.mirror_poly([(16, 50), (54, 46), (54, 64), (16, 60)], shade(TAN, 0.75), DARK)
    c.ellipse(65, 55, 14, 14, (120, 100, 75), DARK, 1)
    c.ellipse(65, 55, 8, 8, (40, 30, 25))
    c.glow(65, 55, 7, (255, 70, 40, 255))
    c.ellipse(65, 55, 3, 3, (255, 210, 160))
    c.save("droid_fighter.png", flip=True)


def droid_gunship():
    """Heavy droid gunship: armoured hexagon with twin turrets."""
    c = Canvas(150, 140)
    BODY, DARK, PLATE = (150, 140, 120), (70, 62, 52), (120, 110, 92)
    c.poly([(75, 4), (128, 34), (140, 92), (100, 136), (50, 136), (10, 92), (22, 34)], BODY, DARK)
    c.poly([(75, 20), (112, 42), (118, 88), (92, 118), (58, 118), (32, 88), (38, 42)], PLATE, DARK)
    c.mirror_poly([(10, 92), (0, 110), (14, 126), (30, 112)], shade(BODY, 0.8), DARK)
    for y in (50, 70, 90):
        c.line([(40, y), (110, y)], DARK, 1)
    # Turrets with barrels.
    for x in (52, 98):
        c.line([(x, 40), (x, 8)], (60, 55, 50), 4)
        c.ellipse(x, 46, 12, 12, (100, 92, 80), DARK, 1)
        c.ellipse(x, 46, 5, 5, (60, 50, 45))
    c.glow(75, 80, 10, (255, 90, 40, 230))
    c.ellipse(75, 80, 6, 6, (255, 200, 150))
    c.mirror_poly([(40, 130), (56, 130), (56, 140), (40, 140)], (80, 80, 80))
    c.save("droid_gunship.png", flip=True)


def droid_bomber():
    """Wide droid bomber: flat delta hull with bomb bays and engine bank."""
    c = Canvas(220, 150)
    HULL, DARK, BAY = (160, 138, 104), (80, 64, 48), (110, 92, 70)
    c.poly([(110, 4), (214, 120), (180, 146), (40, 146), (6, 120)], HULL, DARK)
    c.poly([(110, 26), (176, 112), (44, 112)], BAY, DARK)
    for k in range(4):
        x = 70 + k * 27
        c.poly([(x, 80), (x + 14, 80), (x + 14, 104), (x, 104)], (60, 50, 42), DARK)
    c.mirror_line([(110, 10), (18, 122)], DARK, 1.2)
    c.ellipse(110, 52, 10, 10, (90, 76, 60), DARK)
    c.glow(110, 52, 6, (255, 80, 40, 255))
    for k in range(6):
        x = 52 + k * 23
        c.glow(x, 146, 6, (255, 140, 60, 230))
    c.save("droid_bomber.png", flip=True)


def imperial_bomber():
    """Empire-era heavy bomber: twin dark hulls joined by a wing bar."""
    c = Canvas(200, 150)
    G, DARK, PANEL = (112, 116, 126), (40, 42, 48), (70, 74, 84)
    for x in (46, 154):
        c.ellipse(x, 75, 26, 66, G, DARK, 1)
        c.ellipse(x, 75, 16, 50, PANEL)
        for y in (40, 60, 80, 100):
            c.line([(x - 16, y), (x + 16, y)], DARK, 1)
    c.poly([(46, 66), (154, 66), (154, 84), (46, 84)], G, DARK)
    c.ellipse(100, 75, 22, 22, G, DARK, 1)
    c.ellipse(100, 75, 13, 13, (30, 34, 40))
    for k in range(6):
        a = k * math.pi / 3
        c.line([(100, 75), (100 + 13 * math.cos(a), 75 + 13 * math.sin(a))], PANEL, 1)
    c.glow(46, 142, 8, (120, 200, 255, 220))
    c.glow(154, 142, 8, (120, 200, 255, 220))
    c.save("imperial_bomber.png", flip=True)


def droid_control_ship():
    """Clone-era boss: a huge droid carrier, a crescent hull around a core sphere."""
    c = Canvas(520, 300)
    HULL, DARK, PLATE = (168, 146, 112), (80, 64, 48), (138, 118, 90)
    # Crescent hull built from two arcs.
    outer, inner = [], []
    for i in range(41):
        a = math.radians(200 + i * 140 / 40)
        outer.append((260 + 255 * math.cos(a), 300 + 270 * math.sin(a)))
    for i in range(41):
        a = math.radians(340 - i * 140 / 40)
        inner.append((260 + 190 * math.cos(a), 300 + 205 * math.sin(a)))
    c.poly(outer + inner, HULL, DARK, 2)
    # Hull plates and hangar bays.
    for k in range(4, 40, 4):
        c.line([outer[k], inner[40 - k]], DARK, 1.5)
    for k in (8, 14, 26, 32):
        o, n = outer[k], inner[40 - k]
        mx, my = (o[0] + n[0]) / 2, (o[1] + n[1]) / 2
        c.ellipse(mx, my, 14, 9, (50, 40, 32), DARK)
        c.glow(mx, my, 9, (255, 120, 50, 200))
    # Central sphere with antenna.
    c.ellipse(260, 190, 70, 70, PLATE, DARK, 2)
    c.ellipse(260, 190, 48, 48, shade(PLATE, 0.8), DARK, 1)
    for k in range(8):
        a = k * math.pi / 4
        c.line([(260 + 48 * math.cos(a), 190 + 48 * math.sin(a)),
                (260 + 70 * math.cos(a), 190 + 70 * math.sin(a))], DARK, 1.5)
    c.line([(260, 120), (260, 80)], DARK, 4)
    c.ellipse(260, 78, 8, 8, (120, 100, 80), DARK)
    c.glow(260, 190, 26, (255, 70, 30, 255))
    c.ellipse(260, 190, 12, 12, (255, 210, 170))
    # Turrets on the hull tips.
    for x, y in ((52, 196), (468, 196), (120, 100), (400, 100)):
        c.ellipse(x, y, 16, 16, (110, 94, 72), DARK, 1)
        c.ellipse(x, y, 6, 6, (50, 40, 32))
    c.save("boss_droid_carrier.png", flip=True)


def imperial_dreadnought():
    """Empire-era boss: a long armoured dreadnought with turret rows and a bridge."""
    c = Canvas(380, 520)
    G, DARK, LIGHT = (150, 154, 164), (50, 52, 60), (185, 188, 196)
    c.poly([(190, 4), (300, 300), (330, 470), (250, 516), (130, 516), (50, 470), (80, 300)], G, DARK, 2)
    c.poly([(190, 30), (260, 300), (272, 460), (108, 460), (120, 300)], LIGHT, DARK, 1)
    c.line([(190, 20), (190, 470)], DARK, 1.5)
    for y in range(80, 460, 32):
        half = 18 + (y - 30) * 0.2
        c.line([(190 - half, y), (190 + half, y)], DARK, 1)
    # Side armour sponsons.
    c.mirror_poly([(50, 470), (14, 420), (40, 330), (80, 300)], shade(G, 0.85), DARK, 1)
    # Turret rows.
    for k in range(6):
        y = 160 + k * 50
        off = 28 + k * 9
        for x in (190 - off, 190 + off):
            c.ellipse(x, y, 9, 9, (90, 94, 104), DARK, 1)
            c.line([(x, y), (x, y - 16)], DARK, 2.5)
    # Bridge tower near the stern.
    c.poly([(150, 400), (230, 400), (240, 450), (140, 450)], (120, 124, 134), DARK, 1)
    c.poly([(160, 380), (220, 380), (224, 404), (156, 404)], (100, 104, 114), DARK, 1)
    c.line([(162, 390), (218, 390)], (170, 210, 255), 2)
    # Engines.
    for x in (150, 190, 230):
        c.glow(x, 512, 14, (120, 200, 255, 255))
        c.ellipse(x, 510, 8, 6, (220, 240, 255))
    c.save("boss_dreadnought.png", flip=True)



# ------------------------------------------------- Old Republic era (third war)

def jedi_fighter():
    """Player ship, Old Republic: cream-and-gold starfighter with curved wings."""
    c = Canvas(170, 170)
    CREAM, GOLD, DARK = (236, 226, 200), (214, 170, 60), (70, 60, 40)
    # Curved forward-swept wings.
    for side in (1, -1):
        pts = []
        for i in range(13):
            t = i / 12
            pts.append((85 + side * (14 + 70 * t), 110 - 60 * t * t + 10 * t))
        pts += [(85 + side * 84, 70), (85 + side * 80, 120), (85 + side * 16, 140)]
        c.poly(pts, CREAM, DARK)
        c.line([(85 + side * 20, 120), (85 + side * 78, 76)], GOLD, 3)
        c.line([(85 + side * 84, 60), (85 + side * 84, 96)], (110, 100, 80), 3)
    c.poly([(85, 6), (100, 50), (104, 140), (92, 164), (78, 164), (66, 140), (70, 50)], CREAM, DARK)
    c.poly([(85, 6), (92, 30), (78, 30)], GOLD)
    c.poly([(72, 100), (98, 100), (100, 110), (70, 110)], GOLD)
    c.poly([(85, 48), (94, 66), (91, 86), (79, 86), (76, 66)], (40, 60, 80), DARK)
    c.poly([(85, 52), (89, 64), (83, 70), (81, 60)], (170, 210, 240))
    c.glow(78, 164, 7, (255, 200, 90, 255))
    c.glow(92, 164, 7, (255, 200, 90, 255))
    c.save("jedi_fighter.png")


def sith_fighter():
    """Sith interceptor: black arrowhead with blade wings and red trim."""
    c = Canvas(120, 110)
    BLACK, RED, GREY = (40, 38, 46), (190, 30, 40), (95, 92, 104)
    c.mirror_poly([(60, 40), (6, 6), (16, 60), (6, 104), (60, 76)], BLACK, GREY)
    c.mirror_line([(60, 46), (12, 10)], RED, 2)
    c.mirror_line([(60, 70), (12, 100)], RED, 2)
    c.poly([(60, 2), (72, 40), (68, 96), (52, 96), (48, 40)], (60, 58, 68), GREY)
    c.ellipse(60, 54, 9, 12, (20, 20, 24), RED, 1)
    c.glow(60, 54, 6, (255, 40, 40, 220))
    c.save("sith_fighter.png", flip=True)


def sith_gunship():
    """Heavy Sith gunship: angular dark hull with twin cannons."""
    c = Canvas(150, 150)
    BLACK, RED, GREY = (48, 44, 54), (180, 30, 40), (100, 96, 110)
    c.poly([(75, 2), (130, 50), (146, 120), (100, 148), (50, 148), (4, 120), (20, 50)], BLACK, GREY, 1)
    c.poly([(75, 24), (110, 60), (116, 112), (34, 112), (40, 60)], (64, 60, 72), GREY)
    c.mirror_line([(75, 24), (20, 120)], RED, 2)
    for x in (48, 102):
        c.line([(x, 60), (x, 10)], GREY, 5)
        c.ellipse(x, 66, 11, 11, (70, 66, 78), RED, 1)
    c.glow(75, 90, 12, (255, 40, 60, 240))
    c.ellipse(75, 90, 6, 6, (255, 180, 180))
    c.save("sith_gunship.png", flip=True)


def sith_bomber():
    """Sith bomber: wide crescent of black plating with a red reactor."""
    c = Canvas(220, 140)
    BLACK, RED, GREY = (44, 40, 50), (170, 30, 40), (96, 92, 106)
    outer, inner = [], []
    for i in range(25):
        a = math.radians(200 + i * 140 / 24)
        outer.append((110 + 108 * math.cos(a), 150 + 140 * math.sin(a)))
    for i in range(25):
        a = math.radians(340 - i * 140 / 24)
        inner.append((110 + 70 * math.cos(a), 150 + 96 * math.sin(a)))
    c.poly(outer + inner, BLACK, GREY, 1)
    for k in range(3, 24, 4):
        c.line([outer[k], inner[24 - k]], RED, 1.5)
    c.ellipse(110, 40, 22, 22, (70, 64, 76), GREY, 1)
    c.glow(110, 40, 14, (255, 40, 50, 255))
    c.ellipse(110, 40, 7, 7, (255, 200, 200))
    c.save("sith_bomber.png", flip=True)


def sith_warship():
    """Old Republic boss: a jagged Sith warship with a burning reactor."""
    c = Canvas(460, 360)
    BLACK, RED, GREY = (46, 42, 52), (190, 30, 40), (104, 100, 114)
    c.poly([(230, 4), (300, 90), (440, 140), (380, 220), (450, 330), (300, 290), (230, 356),
            (160, 290), (10, 330), (80, 220), (20, 140), (160, 90)], BLACK, GREY, 2)
    c.poly([(230, 40), (280, 110), (360, 160), (300, 220), (330, 280), (230, 250), (130, 280),
            (160, 220), (100, 160), (180, 110)], (66, 60, 74), GREY, 1)
    for pts in ([(230, 40), (230, 250)], [(100, 160), (360, 160)], [(130, 280), (300, 220)],
                [(330, 280), (160, 220)]):
        c.line(pts, RED, 2)
    for x, y in ((60, 150), (400, 150), (80, 300), (380, 300), (170, 110), (290, 110)):
        c.ellipse(x, y, 13, 13, (80, 74, 90), RED, 1)
        c.line([(x, y), (x, y - 20)], GREY, 3)
    c.glow(230, 180, 40, (255, 30, 40, 255))
    c.ellipse(230, 180, 18, 18, (255, 190, 170))
    for x in (180, 230, 280):
        c.glow(x, 350, 12, (255, 80, 60, 230))
    c.save("boss_sith_warship.png", flip=True)



# ------------------------------------------------------------- pilot portraits

def portrait(name, bg, style, skin=(224, 186, 150), hair=(60, 40, 25), main=(230, 230, 230),
             accent=(60, 110, 200), beard=None):
    """Stylised pilot bust, 160x200. style: helmet, hair or hood."""
    c = Canvas(160, 200)
    # Background: vertical gradient in the era colour.
    for y in range(200):
        k = 0.35 + 0.65 * (1 - y / 200)
        c.poly([(0, y), (160, y), (160, y + 1.2), (0, y + 1.2)], tuple(int(v * k) for v in bg))
    c.glow(80, 90, 70, tuple(min(255, int(v * 1.4)) for v in bg) + (120,))

    if style == "hood":
        # Robe and hood.
        c.poly([(8, 200), (24, 140), (80, 124), (136, 140), (152, 200)], main, shade(main, 0.6))
        c.poly([(80, 124), (66, 200), (94, 200)], shade(main, 0.75))
        c.ellipse(80, 82, 50, 58, shade(main, 0.85), shade(main, 0.6), 1)
        c.ellipse(80, 90, 34, 42, (30, 24, 20))
    else:
        # Flight suit with collar and chest straps.
        c.poly([(6, 200), (22, 146), (80, 132), (138, 146), (154, 200)], main, shade(main, 0.6))
        c.poly([(60, 138), (80, 160), (100, 138), (96, 132), (64, 132)], shade(main, 0.8))
        c.line([(40, 160), (60, 200)], accent, 4)
        c.line([(120, 160), (100, 200)], accent, 4)
        c.ellipse(116, 172, 8, 8, accent)

    # Neck and face.
    c.poly([(68, 120), (92, 120), (90, 140), (70, 140)], shade(skin, 0.85))
    c.ellipse(80, 92, 27, 34, skin, shade(skin, 0.7), 1)
    if beard:
        c.poly([(56, 96), (104, 96), (98, 120), (80, 130), (62, 120)], beard)
    # Eyes, brows, nose, mouth.
    for ex in (70, 90):
        c.ellipse(ex, 88, 4, 3, (250, 250, 250))
        c.ellipse(ex, 88, 2, 2.5, (40, 50, 70))
        c.line([(ex - 6, 80), (ex + 5, 79)], shade(hair, 0.9), 2)
    c.line([(80, 90), (78, 102), (82, 103)], shade(skin, 0.7), 1.2)
    c.line([(72, 112), (80, 114), (88, 112)], (150, 80, 70), 1.6)

    if style == "helmet":
        # Rounded flight helmet with a raised visor and stripes.
        c.poly([(48, 86), (50, 60), (64, 46), (96, 46), (110, 60), (112, 86), (106, 86), (104, 66),
                (96, 58), (64, 58), (56, 66), (54, 86)], main, shade(main, 0.6), 1)
        c.ellipse(80, 50, 34, 20, main, shade(main, 0.6), 1)
        c.poly([(76, 30), (84, 30), (84, 58), (76, 58)], accent)
        c.poly([(52, 64), (108, 64), (106, 72), (54, 72)], (40, 50, 70))
        c.poly([(46, 84), (56, 84), (58, 108), (48, 108)], shade(main, 0.85), shade(main, 0.6))
        c.poly([(104, 84), (114, 84), (112, 108), (102, 108)], shade(main, 0.85), shade(main, 0.6))
    elif style == "hair":
        c.poly([(52, 84), (54, 62), (66, 52), (94, 52), (106, 62), (108, 84), (102, 70), (90, 64),
                (70, 66), (58, 74)], hair)
        c.ellipse(80, 60, 28, 14, hair)
    elif style == "hood":
        # Hood edge over the forehead.
        c.poly([(46, 92), (52, 56), (80, 40), (108, 56), (114, 92), (106, 70), (80, 60), (54, 70)],
               shade(main, 0.85))
        c.ellipse(80, 64, 24, 8, hair)

    out = c.img.resize((160, 200), Image.LANCZOS)
    os.makedirs(os.path.join(SPRITES, "pilots"), exist_ok=True)
    out.save(os.path.join(SPRITES, "pilots", name), optimize=True)
    print("wrote pilots/" + name)


def pilots():
    blue, gold, red = (40, 70, 140), (120, 90, 40), (110, 30, 50)
    # Clone Wars
    portrait("varro.png", blue, "helmet", main=(235, 235, 230), accent=(60, 110, 210), skin=(196, 150, 110))
    portrait("aela.png", blue, "hood", main=(150, 110, 75), hair=(120, 60, 30), skin=(230, 190, 160))
    portrait("dax.png", blue, "hair", main=(70, 80, 100), accent=(200, 60, 50), hair=(30, 25, 20),
             skin=(150, 105, 75))
    # Empire era
    portrait("kael.png", red, "hair", main=(220, 130, 50), accent=(240, 240, 240), hair=(214, 180, 100))
    portrait("jessa.png", red, "hair", main=(60, 50, 50), accent=(160, 120, 60), hair=(80, 40, 30),
             skin=(214, 170, 140))
    portrait("lira.png", red, "helmet", main=(220, 120, 50), accent=(240, 240, 240), skin=(170, 120, 90))
    # Old Republic
    portrait("oren.png", gold, "hood", main=(200, 185, 150), hair=(170, 170, 170), skin=(210, 170, 140),
             beard=(180, 180, 180))
    portrait("nyla.png", gold, "hood", main=(50, 50, 70), hair=(20, 20, 30), skin=(140, 190, 200))
    portrait("tomas.png", gold, "helmet", main=(200, 60, 50), accent=(240, 230, 200), skin=(220, 180, 150))


# ---------------------------------------------------------- planets & space

def fbm(h, w, octaves=6, seed=0):
    r = np.random.default_rng(seed)
    out = np.zeros((h, w))
    amp, total = 1.0, 0.0
    for o in range(octaves):
        cells = 2 ** (o + 2)
        grid = r.random((cells + 1, cells + 1))
        img = Image.fromarray((grid * 255).astype(np.uint8)).resize((w, h), Image.BICUBIC)
        out += np.asarray(img, dtype=np.float64) / 255 * amp
        total += amp
        amp *= 0.5
    return out / total


def palette(values, stops):
    """Map 0..1 values through colour stops [(pos, (r,g,b)), ...]."""
    pos = np.array([s[0] for s in stops])
    cols = np.array([s[1] for s in stops], dtype=np.float64)
    out = np.zeros(values.shape + (3,))
    for ch in range(3):
        out[..., ch] = np.interp(values, pos, cols[:, ch])
    return out


def planet(name, size, stops, seed, atmo=(120, 170, 255), bands=0.0, clouds=0.0,
           rings=None, light=(-0.6, -0.5)):
    S = size
    M = 1.12  # margin around the disc for the atmosphere halo
    y, x = np.mgrid[-M:M:S * 1j, -M:M:S * 1j]
    r2 = x ** 2 + y ** 2
    inside = r2 <= 1
    z = np.sqrt(np.clip(1 - r2, 0, 1))
    # Spherical texture coordinates so the surface wraps around the ball.
    lon = np.arctan2(x, z)
    lat = np.arcsin(np.clip(y, -1, 1))
    tex = fbm(S, S, 6, seed)
    u = ((lon / np.pi + 1) * 0.5 * (S - 1)).astype(int) % S
    v = ((lat / np.pi + 0.5) * (S - 1)).astype(int).clip(0, S - 1)
    h = tex[v, u]
    if bands:
        h = h * (1 - bands) + bands * (0.5 + 0.5 * np.sin(lat * 14 + h * 6))
    col = palette(h, stops)
    if clouds:
        cl = fbm(S, S, 5, seed + 9)[v, u]
        cl = np.clip((cl - 0.5) * 3, 0, 1) * clouds
        col = col * (1 - cl[..., None]) + 245 * cl[..., None]
    lx, ly = light
    lz = math.sqrt(max(0.0, 1 - lx * lx - ly * ly))
    diff = np.clip(x * lx + y * ly + z * lz, 0, 1)
    col = col * (0.08 + 0.92 * diff[..., None])
    # Atmosphere: bright rim on the lit side.
    rim = np.clip(1 - z, 0, 1) ** 2.5
    col += np.array(atmo) * (rim * (0.3 + 0.9 * diff))[..., None]
    alpha = np.where(inside, 255, 0).astype(np.float64)
    # Soft halo outside the disc.
    d = np.sqrt(r2)
    halo = np.clip(1 - (d - 1) / 0.1, 0, 1) ** 2 * (d > 1)
    img = np.zeros((S, S, 4))
    img[..., :3] = np.clip(col, 0, 255)
    img[..., 3] = alpha
    out = Image.fromarray(img.astype(np.uint8), "RGBA")
    halo_img = np.zeros((S, S, 4))
    halo_img[..., :3] = atmo
    halo_img[..., 3] = halo * 110 * np.clip(0.3 + diff_outside(x, y, lx, ly), 0, 1)
    out = Image.alpha_composite(Image.fromarray(halo_img.astype(np.uint8), "RGBA"), out)
    if rings:
        out = add_rings(out, rings)
    out.save(os.path.join(LOCS, name), optimize=True)
    print("wrote", name)


def diff_outside(x, y, lx, ly):
    n = np.sqrt(x ** 2 + y ** 2) + 1e-9
    return (x / n * lx + y / n * ly) * 0.7 + 0.3


def add_rings(img, color):
    S = img.size[0]
    W = int(S * 1.9)
    canvas = Image.new("RGBA", (W, W), (0, 0, 0, 0))
    ring = Image.new("RGBA", (W, W), (0, 0, 0, 0))
    d = ImageDraw.Draw(ring)
    cx = cy = W // 2
    for k in range(40):
        rad = S * (0.62 + k * 0.009)
        a = int(90 + 70 * math.sin(k * 1.7))
        d.ellipse([cx - rad, cy - rad * 0.28, cx + rad, cy + rad * 0.28], outline=color + (a,), width=3)
    back = ring.crop((0, 0, W, cy))
    front = ring.crop((0, cy, W, W))
    canvas.alpha_composite(back, (0, 0))
    canvas.alpha_composite(img, ((W - S) // 2, (W - S) // 2))
    canvas.alpha_composite(front, (0, cy))
    return canvas.rotate(-18, resample=Image.BICUBIC)


def nebula(name, colors, seed, density=0.55):
    W, H = 1280, 720
    base = np.zeros((H, W, 3))
    for k, col in enumerate(colors):
        n = fbm(H, W, 6, seed + k * 13)
        n = np.clip((n - (1 - density) * 0.9) * 2.2, 0, 1) ** 1.6
        base += n[..., None] * np.array(col)
    base *= 0.55
    # Stars baked into the far background.
    stars = rng.random((H, W))
    base[stars > 0.9993] = 200
    base[stars > 0.99985] = 255
    img = Image.fromarray(np.clip(base, 0, 255).astype(np.uint8), "RGB")
    img = img.filter(ImageFilter.GaussianBlur(0.6))
    img.save(os.path.join(LOCS, name), quality=86)
    print("wrote", name)


# ---------------------------------------------------------- ground runs

def tileable_fbm(h, w, octaves, seed):
    """fbm noise that wraps vertically, so the ground can scroll forever."""
    n = fbm(h * 2, w, octaves, seed)
    a = np.linspace(0, 1, h)[:, None]
    return n[h:] * (1 - a) + n[:h] * a


def ridged(n):
    return 1 - np.abs(n * 2 - 1)


def shade_height(h, strength):
    """Fake lighting from the slope of a height field (light from the top left)."""
    dy = np.roll(h, 1, axis=0) - h
    dx = np.roll(h, 1, axis=1) - h
    return np.clip(1 + (dx + dy) * strength, 0.4, 1.6)


def ground(name, kind, seed):
    """A 1280x720 surface seen from above, seamless top to bottom."""
    W, H = 1280, 720
    n = tileable_fbm(H, W, 7, seed)
    n2 = tileable_fbm(H, W, 5, seed + 5)
    y, x = np.mgrid[0:H, 0:W]
    if kind == "desert":
        dunes = 0.5 + 0.5 * np.sin(x / 70.0 + n * 9 + np.sin(y / 120.0 * np.pi * 2 / 6) * 2)
        h = dunes * 0.6 + n * 0.4
        col = palette(h, [(0, (150, 95, 50)), (0.5, (210, 160, 100)), (1, (240, 205, 150))])
        col *= shade_height(h, 18)[..., None]
        rocks = np.clip((n2 - 0.68) * 8, 0, 1)
        col = col * (1 - rocks[..., None]) + np.array((95, 70, 50)) * rocks[..., None]
    elif kind == "ocean":
        waves = 0.5 + 0.5 * np.sin(y / 9.0 * (2 * np.pi / (2 * np.pi)) * 0 + x / 23.0 + n * 14)
        h = n * 0.7 + waves * 0.3
        col = palette(h, [(0, (10, 40, 90)), (0.5, (20, 80, 140)), (1, (60, 140, 190))])
        foam = np.clip((ridged(n2) - 0.9) * 10, 0, 1)
        col = col * (1 - foam[..., None]) + 235 * foam[..., None]
    elif kind == "lava":
        cracks = np.clip((ridged(n) - 0.88) * 9, 0, 1)
        h = n2
        col = palette(h, [(0, (25, 15, 15)), (0.6, (60, 35, 28)), (1, (95, 60, 45))])
        col *= shade_height(h, 14)[..., None]
        col = col * (1 - cracks[..., None]) + np.array((255, 140, 30)) * cracks[..., None]
    elif kind == "ice":
        h = n
        col = palette(h, [(0, (150, 180, 215)), (0.55, (220, 235, 250)), (1, (250, 252, 255))])
        col *= shade_height(h, 16)[..., None]
        crev = np.clip((ridged(n2) - 0.93) * 12, 0, 1)
        col = col * (1 - crev[..., None]) + np.array((60, 90, 140)) * crev[..., None]
    elif kind == "clouds":
        h = n * 0.6 + n2 * 0.4
        col = palette(h, [(0, (120, 80, 50)), (0.45, (200, 150, 100)), (0.7, (240, 215, 170)),
                          (1, (255, 245, 225))])
        col *= shade_height(h, 10)[..., None]
    elif kind == "metal":
        h = n * 0.3
        col = palette(n, [(0, (70, 72, 78)), (1, (130, 132, 140))])
        panel = ((x % 160) < 3) | ((y % 120) < 3)
        col[panel] *= 0.45
        trench = (np.abs((x % 640) - 320) < 50)
        col[trench] *= 0.55
        lights = ((x % 160) == 80) & ((y % 120) < 6)
        col[lights] = (255, 200, 120)
        col *= shade_height(n2, 6)[..., None]
    elif kind == "jungle":
        h = n
        blobs = np.clip((n2 - 0.35) * 3, 0, 1)
        col = palette(h, [(0, (15, 45, 20)), (0.5, (35, 95, 40)), (1, (80, 150, 60))])
        col *= (0.6 + 0.5 * blobs)[..., None]
        col *= shade_height(n2, 20)[..., None]
        river = np.clip(1 - np.abs(x - 640 - 220 * np.sin(y / H * 2 * np.pi) - n * 120) / 26, 0, 1)
        col = col * (1 - river[..., None]) + np.array((40, 90, 120)) * river[..., None]
    elif kind == "crystal":
        h = n
        col = palette(h, [(0, (40, 25, 70)), (0.6, (80, 55, 130)), (1, (130, 100, 190))])
        col *= shade_height(h, 14)[..., None]
        shards = np.clip((ridged(n2) - 0.9) * 10, 0, 1)
        col = col * (1 - shards[..., None]) + np.array((140, 240, 255)) * shards[..., None]
    else:  # tomb
        h = n
        col = palette(h, [(0, (30, 10, 12)), (0.6, (75, 30, 28)), (1, (120, 55, 45))])
        col *= shade_height(h, 16)[..., None]
        ruins = (((x // 40) % 9 == 0) | ((y // 40) % 7 == 0)) & (n2 > 0.55)
        col[ruins] = col[ruins] * 0.5 + np.array((150, 130, 110)) * 0.5
    img = Image.fromarray(np.clip(col, 0, 255).astype(np.uint8), "RGB")
    img.save(os.path.join(LOCS, name), quality=85)
    print("wrote", name)


def speeder(name, body, accent, flip=False):
    """Speeder bike seen from above: long body, front steering vanes, rider."""
    c = Canvas(64, 128)
    # Steering vanes in front.
    c.mirror_poly([(14, 8), (24, 8), (26, 40), (16, 40)], shade(body, 0.8), (30, 30, 35))
    c.mirror_line([(22, 38), (30, 56)], (60, 60, 66), 2)
    # Body.
    c.poly([(32, 30), (40, 50), (42, 104), (36, 124), (28, 124), (22, 104), (24, 50)], body, (30, 30, 35))
    c.poly([(26, 70), (38, 70), (38, 78), (26, 78)], accent)
    # Rider.
    c.ellipse(32, 86, 9, 11, shade(accent, 0.7), (25, 25, 30))
    c.ellipse(32, 80, 5, 5, (235, 235, 230) if not flip else (40, 40, 45))
    c.glow(32, 124, 7, (255, 150, 60, 255))
    c.save(name, flip=flip)


def turret():
    c = Canvas(96, 96)
    c.ellipse(48, 48, 44, 44, (80, 80, 88), (30, 30, 35), 2)
    c.ellipse(48, 48, 30, 30, (110, 110, 118), (40, 40, 45), 2)
    for k in range(8):
        a = k * math.pi / 4
        c.ellipse(48 + math.cos(a) * 38, 48 + math.sin(a) * 38, 3, 3, (50, 50, 56))
    # Barrels point down (toward the player).
    c.poly([(40, 50), (46, 50), (46, 94), (40, 94)], (60, 60, 66), (25, 25, 30))
    c.poly([(50, 50), (56, 50), (56, 94), (50, 94)], (60, 60, 66), (25, 25, 30))
    c.ellipse(48, 48, 12, 12, (200, 60, 50), (60, 20, 20), 2)
    c.save("turret.png")


def rock():
    c = Canvas(112, 96)
    pts = []
    for k in range(11):
        a = k * 2 * math.pi / 11
        r = 1 + 0.18 * math.sin(k * 2.7) + 0.1 * math.cos(k * 5.1)
        pts.append((56 + math.cos(a) * 50 * r, 48 + math.sin(a) * 40 * r))
    c.poly(pts, (150, 150, 150), (60, 60, 60), 2)
    inner = [(56 + (x - 56) * 0.6 - 8, 48 + (y - 48) * 0.6 - 7) for x, y in pts]
    c.poly(inner, (200, 200, 200))
    c.save("rock.png")


def tree():
    c = Canvas(128, 128)
    for k, (dx, dy, r) in enumerate([(0, 0, 40), (-28, 14, 28), (26, 16, 30), (-12, -26, 26), (22, -20, 24)]):
        c.ellipse(64 + dx + 4, 64 + dy + 6, r, r, (10, 30, 12, 160))
    for k, (dx, dy, r) in enumerate([(0, 0, 40), (-28, 14, 28), (26, 16, 30), (-12, -26, 26), (22, -20, 24)]):
        c.ellipse(64 + dx, 64 + dy, r, r, (40 + k * 8, 110 + k * 10, 45), (20, 60, 25), 2)
        c.ellipse(64 + dx - r * 0.3, 64 + dy - r * 0.3, r * 0.45, r * 0.45, (90, 170, 80))
    c.save("tree.png")


def ground_art():
    speeder("speeder.png", (225, 225, 215), (200, 80, 40))
    speeder("speeder_enemy.png", (70, 72, 80), (40, 40, 45), flip=True)
    turret()
    rock()
    tree()
    for name, kind, seed in [("ground_desert.jpg", "desert", 41), ("ground_ocean.jpg", "ocean", 42),
                             ("ground_lava.jpg", "lava", 43), ("ground_ice.jpg", "ice", 44),
                             ("ground_clouds.jpg", "clouds", 45), ("ground_metal.jpg", "metal", 46),
                             ("ground_jungle.jpg", "jungle", 47), ("ground_crystal.jpg", "crystal", 48),
                             ("ground_tomb.jpg", "tomb", 49)]:
        ground(name, kind, seed)


def main():
    os.makedirs(SPRITES, exist_ok=True)
    os.makedirs(LOCS, exist_ok=True)
    if sys.argv[1:] == ["ground"]:
        ground_art()
        return

    republic_fighter()
    droid_fighter()
    droid_gunship()
    droid_bomber()
    imperial_bomber()
    droid_control_ship()
    imperial_dreadnought()

    # Clone-war era locations.
    nebula("neb_desert.jpg", [(120, 70, 30), (60, 30, 70)], 1)
    planet("planet_desert.png", 640, [(0, (120, 70, 35)), (0.45, (200, 140, 80)), (0.6, (225, 180, 120)),
                                      (1, (150, 95, 50))], 5, atmo=(255, 170, 110), bands=0.25)
    nebula("neb_ocean.jpg", [(20, 70, 130), (30, 110, 120)], 2)
    planet("planet_ocean.png", 620, [(0, (10, 40, 110)), (0.55, (20, 80, 160)), (0.58, (200, 190, 140)),
                                     (0.65, (60, 120, 60)), (1, (40, 80, 40))], 8, atmo=(110, 180, 255),
           clouds=0.9)
    nebula("neb_foundry.jpg", [(140, 30, 20), (90, 40, 10)], 3)
    planet("planet_lava.png", 600, [(0, (20, 10, 10)), (0.5, (60, 25, 15)), (0.62, (200, 60, 10)),
                                    (0.7, (255, 170, 40)), (1, (40, 15, 10))], 11, atmo=(255, 90, 40))

    # Empire era locations.
    nebula("neb_ice.jpg", [(60, 90, 140), (120, 140, 170)], 4, 0.5)
    planet("planet_ice.png", 640, [(0, (150, 175, 205)), (0.5, (220, 235, 250)), (0.7, (255, 255, 255)),
                                   (1, (170, 195, 225))], 14, atmo=(190, 220, 255), clouds=0.4)
    nebula("neb_forest.jpg", [(30, 90, 50), (40, 50, 110)], 5)
    planet("planet_gasgiant.png", 600, [(0, (150, 110, 70)), (0.4, (210, 170, 120)), (0.6, (180, 120, 80)),
                                        (1, (230, 200, 160))], 17, atmo=(230, 200, 160), bands=0.75,
           rings=(210, 190, 160))
    nebula("neb_imperial.jpg", [(90, 30, 120), (30, 40, 120)], 6, 0.6)
    planet("planet_moon.png", 560, [(0, (60, 60, 64)), (0.5, (120, 120, 125)), (0.8, (170, 170, 175)),
                                    (1, (90, 90, 95))], 21, atmo=(150, 150, 170))

    pilots()

    # Old Republic era.
    jedi_fighter()
    sith_fighter()
    sith_gunship()
    sith_bomber()
    sith_warship()
    nebula("neb_jungle.jpg", [(30, 100, 60), (20, 80, 100)], 7)
    planet("planet_jungle.png", 620, [(0, (20, 60, 30)), (0.45, (40, 110, 50)), (0.55, (70, 140, 60)),
                                      (0.7, (30, 80, 120)), (1, (20, 50, 90))], 24, atmo=(140, 220, 160),
           clouds=0.6)
    nebula("neb_crystal.jpg", [(90, 40, 140), (30, 120, 150)], 8, 0.6)
    planet("planet_crystal.png", 600, [(0, (60, 30, 110)), (0.45, (120, 80, 200)), (0.6, (120, 220, 240)),
                                       (0.75, (230, 240, 255)), (1, (80, 50, 150))], 27, atmo=(170, 140, 255))
    nebula("neb_tomb.jpg", [(130, 20, 30), (60, 20, 50)], 9)
    planet("planet_tomb.png", 620, [(0, (40, 10, 12)), (0.5, (110, 30, 25)), (0.62, (160, 60, 40)),
                                    (0.75, (70, 20, 20)), (1, (30, 8, 10))], 30, atmo=(255, 60, 60), bands=0.2)

    ground_art()


if __name__ == "__main__":
    main()
