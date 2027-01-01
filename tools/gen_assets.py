#!/usr/bin/env python3
"""SwampU — generator ikony i bootscreenow (tylko biblioteka standardowa).

Uruchomienie:  python3 tools/gen_assets.py
Wyniki:        assets/icon.png (128x128), assets/tv-splash.png (1280x720),
               assets/drc-splash.png (854x480)

Wszystko jest rysowane proceduralnie (zachod slonca, mgla, bagna, sylwetka
terenowki, napis SwampU), bez zewnetrznych plikow graficznych.
"""
from __future__ import annotations

import math
import os
import random
import struct
import zlib

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ASSETS = os.path.join(ROOT, "assets")

# Prosty font 5x7 (wystarczajacy do napisow na bootscreenach).
FONT = {
    "A": ("01110", "10001", "10001", "11111", "10001", "10001", "10001"),
    "B": ("11110", "10001", "10001", "11110", "10001", "10001", "11110"),
    "D": ("11110", "10001", "10001", "10001", "10001", "10001", "11110"),
    "E": ("11111", "10000", "10000", "11110", "10000", "10000", "11111"),
    "G": ("01110", "10001", "10000", "10111", "10001", "10001", "01111"),
    "I": ("01110", "00100", "00100", "00100", "00100", "00100", "01110"),
    "J": ("00111", "00010", "00010", "00010", "00010", "10010", "01100"),
    "M": ("10001", "11011", "10101", "10101", "10001", "10001", "10001"),
    "N": ("10001", "11001", "10101", "10011", "10001", "10001", "10001"),
    "P": ("11110", "10001", "10001", "11110", "10000", "10000", "10000"),
    "S": ("01111", "10000", "10000", "01110", "00001", "00001", "11110"),
    "U": ("10001", "10001", "10001", "10001", "10001", "10001", "01110"),
    "W": ("10001", "10001", "10001", "10101", "10101", "11011", "10001"),
    "Y": ("10001", "10001", "01010", "00100", "00100", "00100", "00100"),
    "Z": ("11111", "00001", "00010", "00100", "01000", "10000", "11111"),
    " ": ("00000",) * 7,
}


class Canvas:
    def __init__(self, w: int, h: int):
        self.w = w
        self.h = h
        self.p = bytearray(w * h * 3)

    def _put_index(self, i: int, r: float, g: float, b: float, a: float) -> None:
        if a >= 0.999:
            self.p[i] = max(0, min(255, int(r)))
            self.p[i + 1] = max(0, min(255, int(g)))
            self.p[i + 2] = max(0, min(255, int(b)))
        elif a > 0.0:
            ia = 1.0 - a
            self.p[i] = max(0, min(255, int(self.p[i] * ia + r * a)))
            self.p[i + 1] = max(0, min(255, int(self.p[i + 1] * ia + g * a)))
            self.p[i + 2] = max(0, min(255, int(self.p[i + 2] * ia + b * a)))

    def put(self, x: int, y: int, color, a: float = 1.0) -> None:
        if 0 <= x < self.w and 0 <= y < self.h:
            self._put_index((y * self.w + x) * 3, color[0], color[1], color[2], a)

    def rect(self, x0: int, y0: int, x1: int, y1: int, color, a: float = 1.0) -> None:
        x0 = max(0, int(x0)); y0 = max(0, int(y0))
        x1 = min(self.w, int(x1)); y1 = min(self.h, int(y1))
        for y in range(y0, y1):
            base = y * self.w * 3
            for x in range(x0, x1):
                self._put_index(base + x * 3, color[0], color[1], color[2], a)

    def disc(self, cx: float, cy: float, rad: float, color, a: float = 1.0) -> None:
        r2 = rad * rad
        for y in range(max(0, int(cy - rad)), min(self.h, int(cy + rad) + 1)):
            dy = y + 0.5 - cy
            span = math.sqrt(max(0.0, r2 - dy * dy))
            xa = max(0, int(cx - span)); xb = min(self.w, int(cx + span) + 1)
            base = y * self.w * 3
            for x in range(xa, xb):
                self._put_index(base + x * 3, color[0], color[1], color[2], a)

    def line(self, x0: float, y0: float, x1: float, y1: float, thick: float, color, a: float = 1.0) -> None:
        dx = x1 - x0; dy = y1 - y0
        steps = max(1, int(max(abs(dx), abs(dy)) * 1.5))
        r = max(0.5, thick * 0.5)
        for i in range(steps + 1):
            t = i / steps
            self.disc(x0 + dx * t, y0 + dy * t, r, color, a)

    def text(self, text: str, x: float, y: float, scale: int, color, shadow=None, center: bool = False) -> int:
        glyph_w = 5 * scale + scale
        width = len(text) * glyph_w - scale
        if center:
            x -= width / 2
        for layer, (ox, oy, col) in enumerate(((scale // 2 + 2, scale // 2 + 2, shadow), (0, 0, color))):
            if col is None:
                continue
            cx = x + ox
            for ch in text:
                g = FONT.get(ch, FONT[" "])
                for row, bits in enumerate(g):
                    for col_i, bit in enumerate(bits):
                        if bit == "1":
                            self.rect(int(cx + col_i * scale), int(y + oy + row * scale),
                                      int(cx + (col_i + 1) * scale), int(y + oy + (row + 1) * scale), col)
                cx += glyph_w
        return width

    def save_png(self, path: str) -> None:
        w, h, p = self.w, self.h, self.p
        raw = bytearray()
        for y in range(h):
            raw.append(0)
            raw.extend(p[y * w * 3:(y + 1) * w * 3])

        def chunk(tag: bytes, data: bytes) -> bytes:
            return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF)

        png = b"\x89PNG\r\n\x1a\n"
        png += chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0))
        png += chunk(b"IDAT", zlib.compress(bytes(raw), 9))
        png += chunk(b"IEND", b"")
        with open(path, "wb") as f:
            f.write(png)


def mix(a, b, t):
    return (a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, a[2] + (b[2] - a[2]) * t)


def lerp_colors(stops, t):
    for i in range(len(stops) - 1):
        t0, c0 = stops[i]
        t1, c1 = stops[i + 1]
        if t <= t1:
            k = 0.0 if t1 == t0 else (t - t0) / (t1 - t0)
            return mix(c0, c1, max(0.0, min(1.0, k)))
    return stops[-1][1]


def draw_background(c: Canvas, horizon: float, sun_x: float, sun_y: float, sun_r: float) -> None:
    w, h = c.w, c.h
    top = (7, 20, 27)
    mid = (26, 54, 60)
    warm = (214, 128, 66)
    glow = (255, 178, 96)
    sky_stops = [(0.0, top), (0.42, mid), (0.86, (84, 88, 76)), (1.0, warm)]
    p = c.p
    for y in range(h):
        ty = y / max(1, h - 1)
        if y <= horizon:
            t = y / max(1.0, horizon)
            base = lerp_colors(sky_stops, t)
        else:
            t = (y - horizon) / max(1.0, h - 1 - horizon)
            base = mix((22, 42, 38), (7, 16, 15), t)
        row = y * w * 3
        dy = (y - sun_y)
        for x in range(w):
            r, g, b = base
            if y <= horizon + 2:
                dx = (x - sun_x)
                d = math.sqrt(dx * dx + dy * dy)
                if d < sun_r * 5.5:
                    k = max(0.0, 1.0 - d / (sun_r * 5.5))
                    k = k * k
                    r += glow[0] * k * 0.62
                    g += glow[1] * k * 0.50
                    b += glow[2] * k * 0.28
                if d < sun_r:
                    edge = max(0.0, min(1.0, (sun_r - d) / (sun_r * 0.18 + 0.001)))
                    r = r + (255 - r) * edge
                    g = g + (221 - g) * edge
                    b = b + (150 - b) * edge
            elif y > horizon:
                # Slup wody / odbicie slonca.
                dx = (x - sun_x) / max(1.0, sun_r * 2.3)
                column = math.exp(-dx * dx * 2.2)
                ripple = 0.5 + 0.5 * math.sin(y * 0.55 + math.sin(x * 0.09) * 2.0)
                k = column * ripple * max(0.0, 1.0 - (y - horizon) / (h - horizon) * 1.25) * 0.55
                r += 232 * k; g += 135 * k; b += 66 * k
            i = row + x * 3
            p[i] = max(0, min(255, int(r)))
            p[i + 1] = max(0, min(255, int(g)))
            p[i + 2] = max(0, min(255, int(b)))


def draw_trees(c: Canvas, horizon: float, sun_x: float, seed: int, scale: float) -> None:
    rnd = random.Random(seed)
    w, h = c.w, c.h
    layers = [
        (0.22, (16, 34, 34), 0.55, 1.0),
        (0.42, (12, 27, 27), 0.75, 0.9),
        (0.68, (7, 18, 17), 1.05, 0.8),
    ]
    for layer_idx, (density, color, tall, width_scale) in enumerate(layers):
        count = max(5, int(w / 86 * density * 2.0))
        for _ in range(count):
            x = rnd.uniform(-30, w + 30)
            depth = w * 0.04 + rnd.random() * w * 0.07 * tall
            base_y = horizon + rnd.uniform(-4, 6) + (1.0 - tall) * 16
            trunk_w = max(2.0, depth * 0.035 * width_scale * scale)
            c.rect(int(x - trunk_w), int(base_y - depth * 0.7), int(x + trunk_w), int(base_y + 8), color)
            # Korona z kilku kol.
            for _k in range(rnd.randint(4, 7)):
                ox = rnd.uniform(-0.42, 0.42) * depth
                oy = rnd.uniform(-0.95, -0.45) * depth
                rad = rnd.uniform(0.16, 0.34) * depth
                c.disc(x + ox, base_y + oy, rad, color)
            # Kilka konarow.
            for _k in range(3):
                ang = rnd.uniform(-2.5, -0.65)
                ln = rnd.uniform(0.25, 0.5) * depth
                y0 = base_y - depth * rnd.uniform(0.35, 0.65)
                c.line(x, y0, x + math.cos(ang) * ln, y0 + math.sin(ang) * ln, max(1.5, trunk_w), color)


def draw_ground(c: Canvas, horizon: float, seed: int) -> None:
    rnd = random.Random(seed)
    w, h = c.w, c.h
    # Niski brzeg blotny na pierwszym planie (dolna czesc ekranu).
    for band in range(4):
        t = band / 3.0
        color = mix((15, 28, 23), (5, 12, 11), t)
        amp = 8 + band * 6
        base = h * (0.82 + band * 0.032)
        phase = rnd.uniform(0, 6.28)
        for x in range(w):
            y = base + math.sin(x * 0.006 + phase) * amp + math.sin(x * 0.019 + phase * 2) * amp * 0.25
            c.rect(x, int(y), x + 1, h, color, 0.88)
    # Refleksy/rosliny: krotkie poziome smugi na wodzie.
    for _ in range(int(w / 9)):
        x = rnd.uniform(0, w)
        y = rnd.uniform(horizon + (h - horizon) * 0.08, h * 0.78)
        ln = rnd.uniform(6, 26) * (w / 900.0 + 0.3)
        col = (44, 86, 76) if rnd.random() < 0.7 else (96, 92, 60)
        c.line(x, y, x + ln, y, 1.2, col, 0.35)


def draw_truck(c: Canvas, x: float, y: float, s: float, primary=(36, 62, 48), accent=(190, 142, 72), lights=True) -> None:
    """Sylwetka terenowki (x,y = lewy gorny rog bryly, s = skala)."""
    body = primary
    dark = (9, 16, 15)
    window = (16, 32, 38)
    wheel = (6, 10, 10)
    rim = (84, 74, 56)
    # Cien pod autem.
    c.disc(x + 1.70 * s, y + 2.45 * s, 1.75 * s, (0, 0, 0), 0.35)
    # Podwozie / dol.
    c.rect(int(x + 0.20 * s), int(y + 1.70 * s), int(x + 3.15 * s), int(y + 2.22 * s), dark)
    # Paka (tyl, z lewej) i kabina (z prawej).
    c.rect(int(x + 0.10 * s), int(y + 1.02 * s), int(x + 1.72 * s), int(y + 1.80 * s), body)
    c.rect(int(x + 1.52 * s), int(y + 0.42 * s), int(x + 2.72 * s), int(y + 1.80 * s), body)
    c.rect(int(x + 2.62 * s), int(y + 1.12 * s), int(x + 3.28 * s), int(y + 1.80 * s), body)
    # Szyby.
    c.rect(int(x + 1.70 * s), int(y + 0.58 * s), int(x + 2.52 * s), int(y + 1.12 * s), window)
    c.rect(int(x + 1.58 * s), int(y + 0.50 * s), int(x + 1.70 * s), int(y + 1.16 * s), body)
    # Polka dachowa / reling.
    c.rect(int(x + 1.46 * s), int(y + 0.32 * s), int(x + 2.78 * s), int(y + 0.44 * s), dark)
    # Zderzaki i listwy.
    c.rect(int(x - 0.02 * s), int(y + 1.82 * s), int(x + 0.18 * s), int(y + 2.12 * s), dark)
    c.rect(int(x + 3.22 * s), int(y + 1.80 * s), int(x + 3.40 * s), int(y + 2.12 * s), dark)
    c.rect(int(x + 0.10 * s), int(y + 1.36 * s), int(x + 3.16 * s), int(y + 1.44 * s), accent, 0.55)
    # Swiatla.
    if lights:
        c.rect(int(x + 3.22 * s), int(y + 1.28 * s), int(x + 3.36 * s), int(y + 1.50 * s), (255, 222, 152))
        c.rect(int(x + 3.02 * s), int(y + 1.30 * s), int(x + 3.10 * s), int(y + 1.48 * s), (255, 238, 190))
    # Kola.
    for wx in (0.72, 2.70):
        cx, cy = x + wx * s, y + 2.28 * s
        c.disc(cx, cy, 0.52 * s, wheel)
        c.disc(cx, cy, 0.28 * s, rim)
        c.disc(cx, cy, 0.11 * s, dark)
    # Bloto na karoserii.
    c.disc(x + 0.55 * s, y + 1.72 * s, 0.22 * s, (64, 45, 30), 0.75)
    c.disc(x + 2.98 * s, y + 1.80 * s, 0.16 * s, (64, 45, 30), 0.7)


def draw_mist(c: Canvas, horizon: float, seed: int) -> None:
    rnd = random.Random(seed)
    w, h = c.w, c.h
    # Poziome pasma mgly nad woda.
    for _ in range(7):
        y = horizon + rnd.uniform(-h * 0.04, (h - horizon) * 0.32)
        x0 = rnd.uniform(-w * 0.1, w * 0.5)
        x1 = x0 + rnd.uniform(w * 0.35, w * 0.8)
        th = rnd.uniform(h * 0.008, h * 0.028)
        col = (156, 172, 160)
        a = rnd.uniform(0.05, 0.12)
        for yy in range(int(y - th), int(y + th)):
            if 0 <= yy < h:
                k = 1.0 - abs(yy - y) / max(1.0, th)
                c.rect(int(x0), yy, int(x1), yy + 1, col, a * k)


def make_bootsplash(path: str, w: int, h: int, layout: str) -> None:
    c = Canvas(w, h)
    horizon = int(h * (0.58 if layout == "tv" else 0.55))
    sun_x = int(w * (0.70 if layout == "tv" else 0.69))
    sun_y = int(h * (0.50 if layout == "tv" else 0.46))
    sun_r = h * (0.068 if layout == "tv" else 0.062)
    draw_background(c, horizon, sun_x, sun_y, sun_r)
    draw_trees(c, horizon, sun_x, seed=1701, scale=w / 1280.0 if layout == "tv" else w / 900.0)
    draw_ground(c, horizon, seed=42)
    draw_mist(c, horizon, seed=9)

    if layout == "tv":
        # Ciepły akcent na krawedziach i winieta.
        title_scale = 12
        title_y = 118
        sub_scale = 3
        sub_y = 118 + 7 * title_scale + 34
        c.text("SWAMPU", w / 2, title_y, title_scale, (243, 228, 196), shadow=(20, 24, 22), center=True)
        c.line(w / 2 - 300, sub_y - 14, w / 2 + 300, sub_y - 14, 2, (224, 168, 82), 0.8)
        c.text("WYJEDZ Z BAGIEN", w / 2, sub_y, sub_scale, (224, 168, 82), shadow=(18, 20, 18), center=True)
        draw_truck(c, w * 0.50, h * 0.705, h * 0.072, lights=True)
    else:
        title_scale = 7
        title_y = 74
        sub_scale = 2
        sub_y = title_y + 7 * title_scale + 24
        c.text("SWAMPU", w / 2, title_y, title_scale, (243, 228, 196), shadow=(20, 24, 22), center=True)
        c.line(w / 2 - 190, sub_y - 10, w / 2 + 190, sub_y - 10, 2, (224, 168, 82), 0.8)
        c.text("WYJEDZ Z BAGIEN", w / 2, sub_y, sub_scale, (224, 168, 82), shadow=(18, 20, 18), center=True)
        draw_truck(c, w * 0.52, h * 0.70, h * 0.063, lights=True)

    # Delikatna winieta: przyciemnienie gornej i dolnej krawedzi.
    top_band = max(1, int(h * 0.10))
    bottom_band = max(1, int(h * 0.16))
    for y in range(0, top_band):
        k = 1.0 - y / top_band
        c.rect(0, y, w, y + 1, (3, 8, 8), k * 0.30)
    for y in range(h - bottom_band, h):
        k = (y - (h - bottom_band)) / bottom_band
        c.rect(0, y, w, y + 1, (3, 8, 8), k * 0.30)

    c.save_png(path)


def make_icon(path: str) -> None:
    w = h = 128
    c = Canvas(w, h)
    horizon = int(h * 0.60)
    draw_background(c, horizon, int(w * 0.72), int(h * 0.47), 13)
    draw_trees(c, horizon, int(w * 0.72), seed=77, scale=0.35)
    draw_ground(c, horizon, seed=11)
    draw_mist(c, horizon, seed=5)
    # Rama.
    c.rect(0, 0, w, 4, (224, 168, 82))
    c.rect(0, h - 4, w, h, (224, 168, 82))
    c.rect(0, 0, 4, h, (224, 168, 82))
    c.rect(w - 4, 0, w, h, (224, 168, 82))
    # Duza litera S + terenowka.
    c.text("S", 14, 18, 8, (243, 228, 196), shadow=(12, 18, 17))
    draw_truck(c, 22, 67, 13.2, lights=True)
    c.save_png(path)


def main() -> None:
    os.makedirs(ASSETS, exist_ok=True)
    make_icon(os.path.join(ASSETS, "icon.png"))
    make_bootsplash(os.path.join(ASSETS, "tv-splash.png"), 1280, 720, "tv")
    make_bootsplash(os.path.join(ASSETS, "drc-splash.png"), 854, 480, "drc")
    print("Wygenerowano: assets/icon.png, assets/tv-splash.png, assets/drc-splash.png")


if __name__ == "__main__":
    main()
