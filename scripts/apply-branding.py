#!/usr/bin/env python3
"""
Apply XMP branding (UI only, v1) onto an upstream mtasa-blue checkout.

Usage:
    pip install pillow
    python scripts/apply-branding.py <path-to-mtasa-blue-checkout>

What it does (all changes are cosmetic / presentation):
  1. Copies generated XMP artwork over the main-menu images
     (background, background_logo, version badge, en_US menu items).
  2. Recolours every other locale's menu text images to the XMP palette
     (warm ivory on transparent) - glyphs are untouched, so RTL/shaped
     scripts (e.g. fa_IR) stay correct.
  3. Creates the "XMP Premium" GUI skin from upstream "Default 2023"
     (warm-charcoal recolour of the texture atlas + gold selection colour).
  4. Copies xmp.ico over every launcher icon slot.
  5. Small, exact string replacements in the C++ sources:
       - default skin name            -> "XMP Premium"
       - main-menu news headline colours -> champagne gold palette
       - tray tooltip, credits window title, Discord presence text -> XMP
       - taskbar AppUserModelID       -> "XMP <version>"
       - launcher exe version info    -> XMP

Deliberately NOT changed in v1 (keeps the official updater/install paths
working; revisited in later steps):
  - the internal executable file name "Multi Theft Auto.exe"
  - registry keys under "Multi Theft Auto: San Andreas All"
  - the "mtasa://" protocol name
  - any gameplay / networking code

Every replacement is asserted: if upstream drifts and a pattern is not
found, the script fails loudly instead of silently shipping half-branded.
"""

import os
import re
import shutil
import sys

try:
    from PIL import Image
except ImportError:
    sys.exit("Pillow is required:  pip install pillow")

REPO_ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ASSETS = os.path.join(REPO_ROOT, "branding", "assets")

GOLD = (201, 169, 106)
IVORY = (244, 239, 230)


def rel(root, *parts):
    return os.path.join(root, *parts)


def copy_over(src, dst):
    os.makedirs(os.path.dirname(dst), exist_ok=True)
    shutil.copyfile(src, dst)
    print(f"  {os.path.relpath(dst)}")


def replace_in_file(path, replacements, required=True):
    """replacements: list of (old, new) or (regex, new, is_regex)."""
    with open(path, "r", encoding="utf-8", errors="surrogateescape", newline="") as f:
        content = f.read()
    original = content
    for item in replacements:
        if len(item) == 3 and item[2]:
            pattern, new = item[0], item[1]
            content, n = re.subn(pattern, new, content)
        else:
            old, new = item[0], item[1]
            n = content.count(old)
            content = content.replace(old, new)
        if n == 0:
            msg = f"pattern not found in {path}: {item[0][:80]!r}"
            if required:
                raise SystemExit(f"ERROR: {msg}\nUpstream may have drifted - update apply-branding.py")
            print(f"  WARN: {msg}")
        else:
            print(f"  {os.path.basename(path)}: replaced x{n}  {str(item[0])[:60]!r}")
    if content != original:
        with open(path, "w", encoding="utf-8", errors="surrogateescape", newline="") as f:
            f.write(content)


def warm_recolor_menu_image(path):
    """White text -> warm ivory, grey shadow -> warm dark. Alpha preserved."""
    img = Image.open(path).convert("RGBA")
    px = img.load()
    w, h = img.size
    shadow = (34, 30, 26)
    for y in range(h):
        for x in range(w):
            r, g, b, a = px[x, y]
            if a == 0:
                continue
            lum = (r * 299 + g * 587 + b * 114) // 1000
            t = lum / 255.0
            px[x, y] = (
                int(shadow[0] + (IVORY[0] - shadow[0]) * t),
                int(shadow[1] + (IVORY[1] - shadow[1]) * t),
                int(shadow[2] + (IVORY[2] - shadow[2]) * t),
                a,
            )
    img.save(path, optimize=True)


def warm_charcoal_atlas(src_png, dst_png):
    """Default-2023 atlas (navy/silver) -> warm charcoal/gold-tinted atlas.

    Luminance is preserved so every panel/button keeps its shading;
    hue is shifted from blue-navy to warm charcoal.
    """
    img = Image.open(src_png).convert("RGBA")
    px = img.load()
    w, h = img.size
    for y in range(h):
        for x in range(w):
            r, g, b, a = px[x, y]
            if a < 8:
                continue
            lum = (r * 299 + g * 587 + b * 114) // 1000
            # warm tint: highlights stay near-white, shadows go warm brown-black
            nr = min(255, int(lum * 1.07))
            ng = min(255, int(lum * 1.00))
            nb = min(255, int(lum * 0.86))
            px[x, y] = (nr, ng, nb, a)
    img.save(dst_png, optimize=True)


def main():
    if len(sys.argv) < 2:
        sys.exit("usage: apply-branding.py <mtasa-blue checkout path>")
    upstream = os.path.abspath(sys.argv[1])
    if not os.path.isdir(rel(upstream, "Client", "core")):
        sys.exit(f"not an mtasa-blue checkout: {upstream}")

    data = rel(upstream, "Shared", "data", "MTA San Andreas")
    cgui_images = rel(data, "MTA", "cgui", "images")
    locale_dir = rel(data, "MTA", "locale")

    print("== 1. main-menu artwork ==")
    copy_over(rel(ASSETS, "background.png"), rel(cgui_images, "background.png"))
    copy_over(rel(ASSETS, "background_logo.png"), rel(cgui_images, "background_logo.png"))
    copy_over(rel(ASSETS, "version.png"), rel(cgui_images, "version.png"))
    for fn in sorted(os.listdir(rel(ASSETS, "menu", "en_US"))):
        copy_over(rel(ASSETS, "menu", "en_US", fn), rel(locale_dir, "en_US", fn))

    print("== 2. recolour other locales' menu text ==")
    count = 0
    for loc in sorted(os.listdir(locale_dir)):
        loc_path = rel(locale_dir, loc)
        if loc == "en_US" or not os.path.isdir(loc_path):
            continue
        for fn in sorted(os.listdir(loc_path)):
            if fn.startswith("menu_") and fn.endswith(".png") or fn == "latest_news.png":
                warm_recolor_menu_image(rel(loc_path, fn))
                count += 1
    print(f"  recoloured {count} locale images")

    print("== 3. XMP Premium skin ==")
    src_skin = rel(data, "skins", "Default 2023")
    dst_skin = rel(data, "skins", "XMP Premium")
    os.makedirs(dst_skin, exist_ok=True)
    for fn in ("CGUI.xml", "CGUI.is.xml"):
        copy_over(rel(src_skin, fn), rel(dst_skin, fn))
    warm_charcoal_atlas(rel(src_skin, "CGUI.png"), rel(dst_skin, "CGUI.png"))
    print(f"  {os.path.relpath(rel(dst_skin, 'CGUI.png'))} (recoloured)")
    lnf = rel(src_skin, "CGUI.lnf.xml")
    dst_lnf = rel(dst_skin, "CGUI.lnf.xml")
    shutil.copyfile(lnf, dst_lnf)
    replace_in_file(dst_lnf, [
        ("FF607FFF", "FFC9A96A"),  # ActiveSelectionColour: blue -> champagne gold
    ])

    print("== 4. icons ==")
    ico = rel(ASSETS, "xmp.ico")
    for target in [
        ("Client", "launch", "NEU", "gameicon_NEU.ico"),
        ("Client", "launch", "resource", "mtaicon.ico"),
        ("Shared", "installer", "mta.ico"),
        ("Shared", "data", "mta.ico"),
    ]:
        p = rel(upstream, *target)
        if os.path.exists(p):
            copy_over(ico, p)
        else:
            print(f"  skip (not present): {p}")

    print("== 5. source string replacements ==")
    replace_in_file(rel(upstream, "Client", "core", "CGUI.cpp"), [
        ('DEFAULT_SKIN_NAME = "Default 2023"', 'DEFAULT_SKIN_NAME = "XMP Premium"'),
    ])
    replace_in_file(rel(upstream, "Client", "core", "CMainMenu.cpp"), [
        (r"static const SColor headlineColors\[\] = \{SColorRGBA\(233, 234, 106, 255\),"
         r"\s*SColorRGBA\(233 / 6 \* 4, 234 / 6 \* 4, 106 / 6 \* 4, 255\),\s*"
         r"SColorRGBA\(233 / 7 \* 3, 234 / 7 \* 3, 106 / 7 \* 3, 255\)\};",
         "static const SColor headlineColors[] = {SColorRGBA(232, 207, 154, 255), SColorRGBA(201, 169, 106, 255),\n"
         "                                        SColorRGBA(154, 123, 69, 255)};",
         True),
    ])
    replace_in_file(rel(upstream, "Client", "core", "CTrayIcon.cpp"), [
        ('#define TRAY_ICON_TOOLTIP_TEXT L"Multi Theft Auto: San Andreas"',
         '#define TRAY_ICON_TOOLTIP_TEXT L"XMP"'),
    ])
    replace_in_file(rel(upstream, "Client", "core", "Core.cpp"), [
        ('SetCurrentProcessExplicitAppUserModelID(L"Multi Theft Auto "',
         'SetCurrentProcessExplicitAppUserModelID(L"XMP "'),
    ])
    replace_in_file(rel(upstream, "Client", "launch", "Main.cpp"), [
        ('SetCurrentProcessExplicitAppUserModelID(L"Multi Theft Auto "',
         'SetCurrentProcessExplicitAppUserModelID(L"XMP "'),
    ])
    replace_in_file(rel(upstream, "Client", "core", "CCredits.cpp"), [
        ('"Multi Theft Auto: San Andreas " MTA_DM_BUILDTAG_SHORT',
         '"XMP: San Andreas " MTA_DM_BUILDTAG_SHORT'),
    ])
    replace_in_file(rel(upstream, "Client", "core", "CDiscordRichPresence.cpp"), [
        ('constexpr char DEFAULT_APP_ASSET_TEXT[] = "Multi Theft Auto";',
         'constexpr char DEFAULT_APP_ASSET_TEXT[] = "XMP";'),
    ])
    replace_in_file(rel(upstream, "Client", "launch", "launch.rc"), [
        ('VALUE "CompanyName", "Multi Theft Auto"', 'VALUE "CompanyName", "XMP"'),
        ('VALUE "FileDescription", "Multi Theft Auto Launcher"', 'VALUE "FileDescription", "XMP Launcher"'),
        ('VALUE "LegalCopyright", "(C) 2003 - 2025 Multi Theft Auto"',
         'VALUE "LegalCopyright", "(C) 2003 - 2025 Multi Theft Auto contributors; XMP branding"'),
        ('VALUE "ProductName", "MTA San Andreas"', 'VALUE "ProductName", "XMP San Andreas"'),
    ])

    print("XMP branding applied OK ->", upstream)


if __name__ == "__main__":
    main()
