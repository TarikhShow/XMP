#!/usr/bin/env python3
"""
XMP asset generator (v1 - UI only).

Generates every branded image asset that scripts/apply-branding.py copies
over the upstream mtasa-blue tree at build time:

  assets/background.png          1280x649  main-menu background
  assets/background_logo.png     1058x540  main-menu logo (transparent)
  assets/version.png               32x32   small version badge
  assets/xmp.ico                            multi-size Windows icon
  assets/xmp-logo-1024.png         1024x1024 master logo / icon tile
  assets/installer-header.bmp       150x57  NSIS header image
  assets/installer-welcome.bmp     164x314  NSIS welcome/finish image
  assets/menu/en_US/*.png                     main-menu items (original sizes)

Design system ("premium, not cyberpunk"):
  charcoal  #0C0E11   deep matte black
  gold      #C9A96A   champagne gold accent
  ivory     #F4EFE6   warm off-white text

Font: BankGothic (sabankgothic.ttf, the same family the upstream GUI
ships in MTA/cgui). Point XMP_FONT at it, or place the upstream tree at
../mtasa-blue, otherwise DejaVu Sans Bold is used as a fallback.
Requires Pillow:  pip install pillow
"""

import os
import sys

from PIL import Image, ImageDraw, ImageFilter, ImageFont

SS = 3  # supersampling factor for crisp edges

GOLD_LIGHT = (232, 207, 154)
GOLD = (201, 169, 106)
GOLD_DEEP = (154, 123, 69)
IVORY = (244, 239, 230)
IVORY_DIM = (196, 188, 172)
CHARCOAL = (12, 14, 17)
CHARCOAL_LIGHT = (24, 27, 32)

HERE = os.path.dirname(os.path.abspath(__file__))
ASSETS = os.path.join(HERE, "assets")


def find_font(size, bold=True):
    candidates = [
        os.environ.get("XMP_FONT", ""),
        "/tmp/bankgothic.ttf",
        os.path.join(HERE, "..", "mtasa-blue",
                     "Shared/data/MTA San Andreas/MTA/cgui/sabankgothic.ttf"),
        "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
    ]
    for path in candidates:
        if path and os.path.exists(path):
            return ImageFont.truetype(path, size)
    return ImageFont.load_default()


def vgradient(size, top, bottom):
    """Vertical two-stop gradient RGBA image."""
    w, h = size
    base = Image.new("RGB", (1, h))
    for y in range(h):
        t = y / max(h - 1, 1)
        base.putpixel((0, y), tuple(int(top[i] + (bottom[i] - top[i]) * t) for i in range(3)))
    return base.resize((w, h)).convert("RGBA")


def text_width(draw, text, font, tracking):
    w = 0
    for ch in text:
        w += draw.textlength(ch, font=font) + tracking
    return w - tracking if text else 0


def draw_tracked(draw, xy, text, font, tracking, fill):
    x, y = xy
    for ch in text:
        draw.text((x, y), ch, font=font, fill=fill)
        x += draw.textlength(ch, font=font) + tracking
    return x - tracking


def gradient_text_mask(size, draw_fn):
    """Render text to a mask, return (gradient-filled image cropped to mask bbox)."""
    mask = Image.new("L", size, 0)
    md = ImageDraw.Draw(mask)
    draw_fn(md)
    return mask


def fill_with_gradient(mask, top, bottom):
    grad = vgradient(mask.size, top, bottom)
    out = Image.new("RGBA", mask.size, (0, 0, 0, 0))
    out.paste(grad, (0, 0), mask)
    return out


def _bar_polygon(ax, ay, bx, by, thickness):
    """Parallelogram bar from A to B with caps perpendicular to the bar axis."""
    import math
    dx, dy = bx - ax, by - ay
    length = math.hypot(dx, dy) or 1.0
    nx, ny = -dy / length * thickness / 2, dx / length * thickness / 2
    return [(ax + nx, ay + ny), (ax - nx, ay - ny), (bx - nx, by - ny), (bx + nx, by + ny)]


def faceted_x_image(s, with_diamond_ring=False):
    """Standalone faceted-X emblem on transparent bg, gradient filled. s = size px.

    Two clean parallelogram bars: the up-right bar in deep gold, the
    down-right bar in light gradient gold on top, small diamond at centre.
    """
    img = Image.new("RGBA", (s, s), (0, 0, 0, 0))
    pad = s * 0.07
    x0, x1 = pad, s - pad
    y0, y1 = pad, s - pad
    t = s * 0.21
    # up-right bar (deep gold, underneath)
    mask_deep = Image.new("L", (s, s), 0)
    ImageDraw.Draw(mask_deep).polygon(_bar_polygon(x0, y1, x1, y0, t), fill=255)
    img.paste(vgradient((s, s), GOLD, GOLD_DEEP), (0, 0), mask_deep)
    # down-right bar (light gradient, on top)
    mask_light = Image.new("L", (s, s), 0)
    ImageDraw.Draw(mask_light).polygon(_bar_polygon(x0, y0, x1, y1, t), fill=255)
    img.paste(vgradient((s, s), GOLD_LIGHT, GOLD), (0, 0), mask_light)
    # centre diamond
    cx = cy = s / 2
    r = s * 0.10
    md_mask = Image.new("L", (s, s), 0)
    ImageDraw.Draw(md_mask).polygon(
        [(cx, cy - r), (cx + r * 0.72, cy), (cx, cy + r), (cx - r * 0.72, cy)], fill=255)
    img.paste(vgradient((s, s), (246, 224, 178), GOLD_LIGHT), (0, 0), md_mask)
    d = ImageDraw.Draw(img)
    if with_diamond_ring:
        r = s * 0.49
        d.polygon([(s / 2, s / 2 - r), (s / 2 + r, s / 2), (s / 2, s / 2 + r), (s / 2 - r, s / 2)],
                  outline=GOLD + (255,), width=max(2, s // 90))
    return img


# ---------------------------------------------------------------- background
def make_background():
    src = Image.open(os.path.join(ASSETS, "background_ai.png")).convert("RGB")
    target_w, target_h = 1280, 649
    target_ratio = target_w / target_h
    w, h = src.size
    ratio = w / h
    if ratio > target_ratio:  # too wide -> crop sides
        nw = int(h * target_ratio)
        x = (w - nw) // 2
        src = src.crop((x, 0, x + nw, h))
    else:                     # too tall -> crop top/bottom (keep lower 2/3)
        nh = int(w / target_ratio)
        y = int((h - nh) * 0.55)
        src = src.crop((0, y, w, y + nh))
    src = src.resize((target_w, target_h), Image.LANCZOS)

    # gentle premium grade: slightly darker + warmer shadows
    from PIL import ImageEnhance
    src = ImageEnhance.Brightness(src).enhance(0.94)
    src = ImageEnhance.Color(src).enhance(0.96)

    # darken bottom-left quadrant so menu items stay readable (smooth, no hard edges)
    overlay = Image.new("L", (target_w, target_h), 0)
    od = ImageDraw.Draw(overlay)
    od.rectangle([0, int(target_h * 0.52), int(target_w * 0.52), target_h], fill=110)
    overlay = overlay.filter(ImageFilter.GaussianBlur(90))
    black = Image.new("RGB", (target_w, target_h), (5, 6, 8))
    src = Image.composite(black, src, overlay.point(lambda a: a))
    src.save(os.path.join(ASSETS, "background.png"), optimize=True)
    print("background.png")


# ---------------------------------------------------------------- logo
def make_logo():
    W, H = 1058, 540
    canvas = Image.new("RGBA", (W * SS, H * SS), (0, 0, 0, 0))
    d = ImageDraw.Draw(canvas)

    # emblem (faceted X in thin diamond ring), centred upper area
    emblem_s = 205 * SS
    emblem = faceted_x_image(emblem_s, with_diamond_ring=True)
    ex = (W * SS - emblem_s) // 2
    ey = int(28 * SS)
    canvas.alpha_composite(emblem, (ex, ey))

    # wordmark XMP: X gold gradient, MP ivory gradient
    font_size = 150 * SS
    tracking = 14 * SS
    font = find_font(font_size)
    word = "XMP"
    total_w = text_width(d, word, font, tracking)
    start_x = (W * SS - total_w) / 2
    base_y = int(255 * SS)

    # soft shadow
    shadow = Image.new("RGBA", canvas.size, (0, 0, 0, 0))
    sd = ImageDraw.Draw(shadow)
    draw_tracked(sd, (start_x + 3 * SS, base_y + 4 * SS), word, font, tracking, (0, 0, 0, 170))
    shadow = shadow.filter(ImageFilter.GaussianBlur(3 * SS))
    canvas.alpha_composite(shadow)

    # X in gold
    mask_x = gradient_text_mask(canvas.size, lambda md: md.text((start_x, base_y), "X", font=font, fill=255))
    canvas.alpha_composite(fill_with_gradient(mask_x, GOLD_LIGHT, GOLD_DEEP))
    # MP in ivory
    x_after_x = start_x + d.textlength("X", font=font) + tracking
    mask_mp = gradient_text_mask(
        canvas.size,
        lambda md: draw_tracked(md, (x_after_x, base_y), "MP", font, tracking, 255))
    canvas.alpha_composite(fill_with_gradient(mask_mp, (255, 255, 255), (205, 198, 184)))

    # gold rule with centre diamond
    rule_y = int(448 * SS)
    rule_w = int(total_w * 0.92)
    rx0 = (W * SS - rule_w) / 2
    rx1 = rx0 + rule_w
    mid = W * SS // 2
    d.line([(rx0, rule_y), (mid - 16 * SS, rule_y)], fill=GOLD + (255,), width=2 * SS)
    d.line([(mid + 16 * SS, rule_y), (rx1, rule_y)], fill=GOLD + (255,), width=2 * SS)
    r = 8 * SS
    d.polygon([(mid, rule_y - r), (mid + r, rule_y), (mid, rule_y + r), (mid - r, rule_y)],
              fill=GOLD + (255,))

    # subtitle SAN ANDREAS, tracked to roughly wordmark width
    sub = "SAN ANDREAS"
    sub_font = find_font(int(27 * SS))
    # solve tracking so subtitle spans ~rule width
    base_w = text_width(d, sub, sub_font, 0)
    sub_tracking = max(2 * SS, (rule_w - base_w) / max(len(sub) - 1, 1))
    sub_w = text_width(d, sub, sub_font, sub_tracking)
    draw_tracked(d, ((W * SS - sub_w) / 2, int(468 * SS)), sub, sub_font, sub_tracking,
                 (178, 170, 156, 255))

    canvas = canvas.resize((W, H), Image.LANCZOS)
    canvas.save(os.path.join(ASSETS, "background_logo.png"), optimize=True)
    print("background_logo.png")

    # master tile logo (1024) for README / release page / icon source
    tile = make_icon_tile(1024)
    tile.save(os.path.join(ASSETS, "xmp-logo-1024.png"), optimize=True)
    print("xmp-logo-1024.png")


def make_icon_tile(size):
    """Rounded-square charcoal tile with gold border + faceted X. RGBA."""
    S = SS
    tile = Image.new("RGBA", (size * S, size * S), (0, 0, 0, 0))
    d = ImageDraw.Draw(tile)
    r = int(size * S * 0.20)
    grad = vgradient((size * S, size * S), CHARCOAL_LIGHT, (8, 9, 11))
    mask = Image.new("L", tile.size, 0)
    ImageDraw.Draw(mask).rounded_rectangle([0, 0, size * S - 1, size * S - 1], radius=r, fill=255)
    tile.paste(grad, (0, 0), mask)
    # gold inner border
    inset = int(size * S * 0.045)
    d.rounded_rectangle([inset, inset, size * S - inset, size * S - inset],
                        radius=int(r * 0.82), outline=GOLD + (235,), width=max(2, size * S // 160))
    # soft top highlight
    hi = Image.new("RGBA", tile.size, (0, 0, 0, 0))
    hd = ImageDraw.Draw(hi)
    hd.ellipse([-size * S * 0.25, -size * S * 0.55, size * S * 1.25, size * S * 0.35],
               fill=(255, 240, 210, 26))
    hi = hi.filter(ImageFilter.GaussianBlur(size * S // 24))
    tile.alpha_composite(hi)
    # emblem
    emblem_s = int(size * S * 0.60)
    emblem = faceted_x_image(emblem_s, with_diamond_ring=False)
    tile.alpha_composite(emblem, ((size * S - emblem_s) // 2, (size * S - emblem_s) // 2))
    return tile.resize((size, size), Image.LANCZOS)


def make_icon():
    master = make_icon_tile(1024)
    sizes = [(16, 16), (20, 20), (24, 24), (32, 32), (40, 40),
             (48, 48), (64, 64), (128, 128), (256, 256)]
    master.save(os.path.join(ASSETS, "xmp.ico"), format="ICO", sizes=sizes)
    print("xmp.ico")


def make_version():
    img = faceted_x_image(32 * SS)
    img = img.resize((32, 32), Image.LANCZOS)
    img.save(os.path.join(ASSETS, "version.png"), optimize=True)
    print("version.png")


# ---------------------------------------------------------------- menu items
MENU_ITEMS = [
    # filename, label, original width (px, height is always 34)
    ("menu_quick_connect.png", "QUICK CONNECT", 347),
    ("menu_browse_servers.png", "BROWSE SERVERS", 373),
    ("menu_disconnect.png", "DISCONNECT", 272),
    ("menu_host_game.png", "HOST GAME", 246),
    ("menu_map_editor.png", "MAP EDITOR", 253),
    ("menu_settings.png", "SETTINGS", 204),
    ("menu_about.png", "ABOUT", 147),
    ("menu_quit.png", "QUIT", 99),
]


def fit_font(draw, text, tracking, max_w, start=30):
    size = start
    while size > 10:
        f = find_font(size)
        if text_width(draw, text, f, tracking) <= max_w:
            return f, size
        size -= 1
    return find_font(10), 10


def make_menu_item(filename, label, width, out_dir):
    H = 34
    s = 4
    img = Image.new("RGBA", (width * s, H * s), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    tracking = 3 * s
    font, _ = fit_font(d, label, tracking, width * s - 34 * s, start=27 * s // 1)
    # gold diamond accent at left
    cx, cy = 11 * s, H * s // 2
    r = 5 * s
    # shadow
    shadow = Image.new("RGBA", img.size, (0, 0, 0, 0))
    sd = ImageDraw.Draw(shadow)
    sd.polygon([(cx, cy - r), (cx + r, cy), (cx, cy + r), (cx - r, cy)], fill=(0, 0, 0, 160))
    tw = text_width(sd, label, font, tracking)
    # vertical centre text using bbox
    bbox = sd.textbbox((0, 0), label, font=font)
    ty = (H * s - (bbox[3] - bbox[1])) // 2 - bbox[1]
    draw_tracked(sd, (24 * s + 1 * s, ty + 1 * s), label, font, tracking, (0, 0, 0, 170))
    shadow = shadow.filter(ImageFilter.GaussianBlur(1 * s))
    img.alpha_composite(shadow)
    # main text: ivory gradient via mask
    mask = Image.new("L", img.size, 0)
    md = ImageDraw.Draw(mask)
    draw_tracked(md, (24 * s, ty), label, font, tracking, 255)
    img.alpha_composite(fill_with_gradient(mask, (255, 255, 255), (208, 200, 186)))
    # gold diamond (gradient)
    dmask = Image.new("L", img.size, 0)
    ImageDraw.Draw(dmask).polygon([(cx, cy - r), (cx + r, cy), (cx, cy + r), (cx - r, cy)], fill=255)
    img.alpha_composite(fill_with_gradient(dmask, GOLD_LIGHT, GOLD_DEEP))
    img = img.resize((width, H), Image.LANCZOS)
    img.save(os.path.join(out_dir, filename), optimize=True)


def make_menu():
    out_dir = os.path.join(ASSETS, "menu", "en_US")
    os.makedirs(out_dir, exist_ok=True)
    for fn, label, w in MENU_ITEMS:
        make_menu_item(fn, label, w, out_dir)
    # latest news header 313x32
    make_menu_item("latest_news.png", "LATEST NEWS", 313, out_dir)
    print("menu/en_US/*")


# ---------------------------------------------------------------- installer art
def make_installer_art():
    # header 150x57: charcoal gradient, emblem left, XMP right
    W, H = 150, 57
    img = vgradient((W, H), (26, 28, 33), (10, 11, 14)).convert("RGB")
    d = ImageDraw.Draw(img)
    emblem = faceted_x_image(40 * SS).resize((40, 40), Image.LANCZOS)
    img.paste(emblem, (10, 8), emblem)
    font = find_font(30)
    d.text((58, 10), "XMP", font=font, fill=IVORY)
    d.rectangle([58, 45, 138, 47], fill=GOLD)
    img.save(os.path.join(ASSETS, "installer-header.bmp"))
    # welcome 164x314: vertical premium panel
    W, H = 164, 314
    img = vgradient((W, H), (30, 32, 38), (9, 10, 13)).convert("RGB")
    d = ImageDraw.Draw(img)
    emblem = faceted_x_image(84 * SS, with_diamond_ring=True).resize((84, 84), Image.LANCZOS)
    img.paste(emblem, ((W - 84) // 2, 36), emblem)
    font = find_font(34)
    tw = d.textlength("XMP", font=font)
    d.text(((W - tw) / 2, 150), "XMP", font=font, fill=IVORY)
    d.rectangle([52, 196, 112, 198], fill=GOLD)
    sub_font = find_font(11)
    sub = "SAN ANDREAS"
    tw = d.textlength(sub, font=sub_font)
    d.text(((W - tw) / 2, 210), sub, font=sub_font, fill=IVORY_DIM)
    img.save(os.path.join(ASSETS, "installer-welcome.bmp"))
    print("installer art")


def main():
    os.makedirs(ASSETS, exist_ok=True)
    make_background()
    make_logo()
    make_icon()
    make_version()
    make_menu()
    make_installer_art()
    print("done:", ASSETS)


if __name__ == "__main__":
    main()
