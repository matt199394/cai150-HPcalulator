#!/usr/bin/env python3
"""Generate printable HP-55 keypad overlay/reference images for the CAI-150."""
from PIL import Image, ImageDraw, ImageFont

FONT_DIR = "/usr/share/fonts/truetype/dejavu/"
FONT_REG = FONT_DIR + "DejaVuSans.ttf"
FONT_BOLD = FONT_DIR + "DejaVuSans-Bold.ttf"
FONT_COND = FONT_DIR + "DejaVuSansCondensed.ttf"
FONT_COND_BOLD = FONT_DIR + "DejaVuSansCondensed-Bold.ttf"
FONT_BLACK = "/usr/share/fonts/truetype/lato/Lato-Black.ttf"

_font_cache = {}


def font(size, bold=False, condensed=False):
    key = (size, bold, condensed)
    if key not in _font_cache:
        path = (FONT_COND_BOLD if bold else FONT_COND) if condensed else (FONT_BOLD if bold else FONT_REG)
        _font_cache[key] = ImageFont.truetype(path, size)
    return _font_cache[key]


def black_font(size):
    key = ("black", size)
    if key not in _font_cache:
        _font_cache[key] = ImageFont.truetype(FONT_BLACK, size)
    return _font_cache[key]


def fit_black_font(draw, text, max_width, max_size, min_size=14):
    for sz in range(max_size, min_size - 1, -1):
        f = black_font(sz)
        if draw.textlength(text, font=f) <= max_width:
            return f
    return black_font(min_size)


def fit_font(draw, text, max_width, max_size, min_size=14, bold=True, condensed=False):
    for sz in range(max_size, min_size - 1, -1):
        f = font(sz, bold=bold, condensed=condensed)
        if draw.textlength(text, font=f) <= max_width:
            return f
    return font(min_size, bold=bold, condensed=condensed)


# Physical scan indices in 5x4 keypad order (left-to-right, top-to-bottom)
GRID = [
    [3, 2, 1, 0],
    [7, 6, 5, 4],
    [11, 10, 9, 8],
    [15, 14, 13, 12],
    [19, 18, 17, 16],
]

PHYS = {
    0: "CLx", 1: "+-", 2: "x<>y", 3: "MODE",
    4: "/", 5: "9", 6: "8", 7: "7",
    8: "*", 9: "6", 10: "5", 11: "4",
    12: "-", 13: "3", 14: "2", 15: "1",
    16: "+", 17: "ENTER", 18: ".", 19: "0",
}

FUNCS = {
    0: {
        0: "CLX", 1: "CHS", 2: "EEX", 3: "MODE",
        4: "÷", 5: "9", 6: "8", 7: "7",
        8: "×", 9: "6", 10: "5", 11: "4",
        12: "−", 13: "3", 14: "2", 15: "1",
        16: "+", 17: "ENTER", 18: ".", 19: "0",
    },
    1: {
        0: "y^x", 1: "1/x", 2: "x<>y", 3: "MODE",
        4: "10^x", 5: "e^x", 6: "log", 7: "ln",
        8: "π", 9: "n!", 10: "x²", 11: "√x",
        12: "sin⁻¹", 13: "tan", 14: "cos", 15: "sin",
        16: "%", 17: "R↓", 18: "tan⁻¹", 19: "cos⁻¹",
    },
    2: {
        0: "GTO", 1: "RCL", 2: "STO", 3: "MODE",
        4: "SCI", 5: "FIX", 6: "Σ+", 7: "ŷ",
        8: "Σ−", 9: "s", 10: "x̄", 11: "LASTx",
        12: "H.MS+", 13: "R/S", 14: "SST", 15: "BST",
        16: "CLR", 17: "x=y", 18: "x≤y", 19: "H.MS−",
    },
    3: {
        0: "RAD", 1: "DEG", 2: "R→P", 3: "MODE",
        4: "GRD", 5: "gal→l", 6: "ft→m", 7: "in→mm",
        8: "CL.R", 9: "°F→°C", 10: "lbf→N", 11: "lbm→kg",
        12: None, 13: "Btu→J", 14: "D→R", 15: "H→H.MS",
        16: None, 17: None, 18: None, 19: None,
    },
    4: {
        0: "MODE cycle", 1: "L.R.", 2: "P→R", 3: "MODE",
        4: None, 5: "l→gal", 6: "m→ft", 7: "mm→in",
        8: None, 9: "°C→°F", 10: "N→lbf", 11: "kg→lbm",
        12: None, 13: "J→Btu", 14: "R→D", 15: "H.MS→H",
        16: None, 17: None, 18: None, 19: "OFF",
    },
}

LAYER_COLORS = {
    1: (21, 101, 192),
    2: (46, 125, 50),
    3: (106, 27, 154),
    4: (180, 83, 9),
}
LAYER_NAMES = {
    1: "Scientific",
    2: "Memory / display / program / statistics",
    3: "Blue (g) conversions + angle modes",
    4: "Gold (f) conversions + extras",
}
BG = (255, 255, 255)
KEY_BG = (249, 249, 245)
INK = (20, 20, 20)
GRID_INK = (25, 25, 25)
MUTED = (100, 100, 100)


def draw_overlay():
    """1800x2240 printable keypad overlay in the same 4x5 / 450:560 aspect as CAI-150.jpg."""
    W, H = 1800, 2240
    im = Image.new("RGB", (W, H), BG)
    d = ImageDraw.Draw(im)

    # Header
    d.text((60, 38), "HP-55 on CAI-150 — keypad overlay", font=font(54, bold=True), fill=INK)
    d.text((60, 104),
           "Black = base layer (no MODE)   ·   MODE ×1..4 then key = colored function",
           font=font(27), fill=MUTED)

    # Grid
    gx, gy = 50, 160
    gw, gh = 1700, 1870
    cw, ch = gw // 4, gh // 5

    for r, row in enumerate(GRID):
        for c, idx in enumerate(row):
            x0 = gx + c * cw
            y0 = gy + r * ch
            x1 = x0 + cw
            y1 = y0 + ch
            d.rectangle([x0 + 2, y0 + 2, x1 - 2, y1 - 2], fill=KEY_BG)
            d.rectangle([x0, y0, x1, y1], outline=GRID_INK, width=4)

            if idx == 3:
                base = "MODE"
                f = font(76, bold=True)
                d.text(((x0 + x1) / 2, y0 + 60), base, font=f, fill=INK, anchor="mm")
                lines = ["cycles layer", "0 → 1 → 2 → 3 → 4 → 0", "(one-shot)"]
                yy = y0 + 158
                for line in lines:
                    ff = fit_font(d, line, cw - 20, 44, 24, bold=True)
                    d.text(((x0 + x1) / 2, yy), line, font=ff, fill=INK, anchor="mm")
                    yy += 58
                ff = fit_font(d, "Layer 4 CLx = mode cycle", cw - 18, 31, 20)
                d.text(((x0 + x1) / 2, y1 - 38), "Layer 4 CLx = mode cycle",
                       font=ff, fill=LAYER_COLORS[4], anchor="mm")
                continue

            base = FUNCS[0][idx]
            if base.isdigit():
                ff = fit_black_font(d, base, cw - 28, 104, 44)
            else:
                ff = fit_font(d, base, cw - 28, 96, 40, bold=True)
            d.text(((x0 + x1) / 2, y0 + 60), base, font=ff, fill=INK, anchor="mm")

            yy = y0 + 136
            row_h = 58
            for layer in (1, 2, 3, 4):
                text = FUNCS[layer].get(idx)
                if not text:
                    continue
                color = LAYER_COLORS[layer]
                # colored number icon (larger)
                bx0 = x0 + 10
                bx1 = bx0 + 54
                by0 = yy - 25
                by1 = yy + 25
                d.rounded_rectangle([bx0, by0, bx1, by1], radius=11, fill=color)
                d.text(((bx0 + bx1) / 2, yy - 1), str(layer),
                       font=black_font(38), fill=(255, 255, 255), anchor="mm",
                       stroke_width=1, stroke_fill=(255, 255, 255))
                ff = fit_font(d, text, cw - 82, 46, 28, bold=False)
                d.text((x0 + 74, yy), text, font=ff, fill=color, anchor="lm")
                yy += row_h

    # Footer / legend
    ly = 2044
    d.line([50, ly - 16, W - 50, ly - 16], fill=(160, 160, 160), width=2)
    for layer in (1, 2, 3, 4):
        color = LAYER_COLORS[layer]
        text = f"MODE ×{layer}: {LAYER_NAMES[layer]}"
        if layer <= 2:
            lx = 108
            row = layer - 1
        else:
            lx = 900
            row = layer - 3
        yy = ly + row * 36 + 13
        bx0 = lx - 48
        d.rounded_rectangle([bx0, yy - 15, bx0 + 35, yy + 15], radius=7, fill=color)
        d.text((bx0 + 17, yy), str(layer), font=font(22, bold=True),
               fill=(255, 255, 255), anchor="mm")
        ff = fit_font(d, text, 740, 27, 18, bold=False)
        d.text((lx, yy), text, font=ff, fill=color, anchor="lm")

    notes = [
        "Layer is one-shot: after the function key it returns to layer 0.",
        "OFF = MODE ×4, then 0.   RUN/PRGM/TIMER = MODE ×4, then CLx.",
        "Layer 2 FIX/SCI need a digit; STO/RCL need a register address.",
    ]
    ny = ly + 83
    for note in notes:
        ff = fit_font(d, note, W - 130, 25, 16, bold=False)
        d.text((60, ny), note, font=ff, fill=MUTED)
        ny += 29

    im.save("CAI-150_HP55_keypad.png", dpi=(300, 300))
    im.save("CAI-150_HP55_keypad.pdf", "PDF", resolution=300.0)
    return im


def draw_layers_sheet():
    """A4 portrait 300 dpi sheet with 5 full layer grids + notes."""
    W, H = 2480, 3508
    im = Image.new("RGB", (W, H), BG)
    d = ImageDraw.Draw(im)

    d.text((80, 50), "HP-55 on CAI-150 — all 5 layers", font=font(76, bold=True), fill=INK)
    d.text((80, 145), "Top row physical keys: MODE · x<>y · +- · CLx    (MODE advances the layer; layers are one-shot)",
           font=font(30), fill=MUTED)

    margin = 70
    gap = 34
    pw = (W - 2 * margin - gap) // 2
    ph = 1010
    top = 225

    for layer in range(5):
        col = layer % 2
        row = layer // 2
        px = margin + col * (pw + gap)
        py = top + row * (ph + gap)
        accent = (25, 25, 25) if layer == 0 else LAYER_COLORS[layer]

        # panel border and title
        d.rounded_rectangle([px, py, px + pw, py + ph], radius=16, outline=accent, width=6)
        title = "Layer 0 — base (no MODE)" if layer == 0 else f"Layer {layer} — {LAYER_NAMES[layer]} (MODE ×{layer})"
        d.rectangle([px + 8, py + 8, px + pw - 8, py + 88], fill=accent if layer else (235, 235, 235))
        tf = fit_font(d, title, pw - 40, 42, 24, bold=True)
        d.text((px + pw / 2, py + 48), title, font=tf,
               fill=(255, 255, 255) if layer else INK, anchor="mm")

        gx = px + 8
        gy = py + 96
        gw = pw - 16
        gh = ph - 104
        cw = gw / 4
        ch = gh / 5

        for r, gridrow in enumerate(GRID):
            for c, idx in enumerate(gridrow):
                x0 = gx + c * cw
                y0 = gy + r * ch
                x1 = x0 + cw
                y1 = y0 + ch
                d.rectangle([x0 + 1, y0 + 1, x1 - 1, y1 - 1], fill=KEY_BG)
                d.rectangle([x0, y0, x1, y1], outline=GRID_INK, width=3)

                # small physical key caption
                phys = PHYS[idx]
                pfont = fit_black_font(d, phys, cw - 18, 25, 16) if phys.isdigit() else font(24, bold=False)
                d.text((x0 + 9, y0 + 7), phys, font=pfont,
                       fill=(130, 130, 130))

                if idx == 3:
                    fn = "next layer" if layer != 0 else "MODE"
                    ff = fit_font(d, fn, cw - 20, 48, 22, bold=True, condensed=True)
                    d.text(((x0 + x1) / 2, (y0 + y1) / 2 + 12), fn, font=ff,
                           fill=INK, anchor="mm")
                    continue

                fn = FUNCS[layer].get(idx)
                if fn is None:
                    d.text(((x0 + x1) / 2, (y0 + y1) / 2 + 12), "·", font=font(46, bold=True),
                           fill=(190, 190, 190), anchor="mm")
                    continue
                if layer == 0 and fn.isdigit():
                    ff = fit_black_font(d, fn, cw - 18, 72, 30)
                else:
                    ff = fit_font(d, fn, cw - 18, 66 if layer == 0 else 52, 20,
                                  bold=(layer == 0), condensed=True)
                d.text(((x0 + x1) / 2, (y0 + y1) / 2 + 12), fn, font=ff,
                       fill=INK if layer == 0 else accent, anchor="mm")

    # Footer notes panel in third row right
    col = 1
    row = 2
    px = margin + col * (pw + gap)
    py = top + row * (ph + gap)
    d.rounded_rectangle([px, py, px + pw, py + ph], radius=16, outline=(120, 120, 120), width=5)
    d.text((px + 36, py + 34), "Notes & special keys", font=font(40, bold=True), fill=INK)
    notes = [
        "MODE cycles layer 0 → 1 → 2 → 3 → 4 → 0 and clears the message.",
        "Every layer is one-shot: after the key, the calculator returns to layer 0.",
        "LCD row 2 shows SHIFT1..SHIFT4, PRGM/TIMER, ERR, or the function name.",
        "f (gold) and g (blue) prefixes are sent automatically by the firmware.",
        "OFF: MODE ×4, then 0.",
        "RUN / PRGM / TIMER: MODE ×4, then CLx (repeated CLx cycles modes).",
        "Layer 2: FIX/SCI need a digit 0..9.",
        "Layer 2: STO/RCL need digit 0..9 or .0..0.9 for registers 10..19.",
        "Layer 1 / 2 / 3 / 4 functions show briefly on LCD row 2 for ~1 s.",
    ]
    yy = py + 104
    for note in notes:
        ff = fit_font(d, "•  " + note, pw - 80, 29, 17, bold=False, condensed=True)
        d.text((px + 38, yy), "•  " + note, font=ff, fill=INK)
        yy += 57
    yy += 14
    d.text((px + 38, yy), "Boot:  HP55 calculator  (~1.5 s)  →  0.00", font=font(30, bold=True), fill=INK)
    yy += 48
    d.text((px + 38, yy), "Examples:", font=font(30, bold=True), fill=INK)
    examples = [
        "2 ENTER 3 +   →  5.00",
        "9 MODE 5   →  81.00   (x²)",
        "9 MODE 4   →  3.00    (√9)",
        "30 MODE 3   →  .58    (tan30°)",
        "1 MODE -   →  90.00   (sin⁻¹1)",
    ]
    yy += 42
    for ex in examples:
        ff = fit_font(d, ex, pw - 80, 28, 17, bold=False, condensed=True)
        d.text((px + 60, yy), ex, font=ff, fill=MUTED)
        yy += 40

    im.save("CAI-150_HP55_layers.png", dpi=(300, 300))
    im.save("CAI-150_HP55_layers.pdf", "PDF", resolution=300.0)
    return im


if __name__ == "__main__":
    draw_overlay()
    draw_layers_sheet()
    print("Generated CAI-150_HP55_keypad.png/.pdf and CAI-150_HP55_layers.png/.pdf")
