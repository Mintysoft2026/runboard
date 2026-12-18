#!/usr/bin/env python3
"""Makes the files the firmware compiles in from the files people edit.

  firmware/TurboDMD/family.css            -> family_css.h   (the shared TurboDMD Family page style)
  firmware/TurboDMD/assets/logo-480x120.png  -> logo.h         (the logo at the top of every web page)
  firmware/TurboDMD/assets/splash-128x32.png -> logo.h         (the logo on the LED panel at start-up)
  firmware/TurboDMD/assets/icon-180.png      -> icons.h        (home-screen icon, iPhone)
  firmware/TurboDMD/assets/icon-192.png      -> icons.h        (home-screen icon, Android)

Run it from the top of the repository after changing any of those files:

  python3 tools/make_assets.py          writes the .h files
  python3 tools/make_assets.py --check  exits 1 if a .h file is out of date (used by the tests)

Needs Python 3 with Pillow (pip install pillow).
"""
import hashlib
import os
import sys

from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
SKETCH = os.path.join(HERE, "..", "firmware", "TurboDMD")


def c_string(text):
    out = []
    for line in text.splitlines():
        out.append('  "%s\\n"' % line.replace("\\", "\\\\").replace('"', '\\"'))
    return "\n".join(out)


def c_bytes(data):
    rows = []
    for i in range(0, len(data), 24):
        rows.append("  " + ",".join(str(b) for b in data[i:i + 24]) + ",")
    return "\n".join(rows)


def family_css_h():
    css = open(os.path.join(SKETCH, "family.css"), "rb").read()
    text = css.decode("utf-8")
    # comments are for people; the board doesn't need to store or send them
    import re
    small = re.sub(r"/\*.*?\*/\s*", "", text, flags=re.S)
    return ("// Made by tools/make_assets.py from family.css. Do not edit by hand.\n"
            "// SHA-256 of family.css: %s\n"
            "const char FAMILY_CSS[] PROGMEM =\n%s;\n" % (hashlib.sha256(css).hexdigest(), c_string(small)))


def logo_h():
    png = open(os.path.join(SKETCH, "assets", "logo-480x120.png"), "rb").read()
    im = Image.open(os.path.join(SKETCH, "assets", "splash-128x32.png")).convert("RGB")
    assert im.size == (128, 32), "the panel logo must be exactly 128 x 32"
    # The panels have red and green LEDs only. One byte per pixel: red level in the high
    # four bits, green level in the low four bits (0-15 each). Blue is dropped.
    splash = bytes(((r + 8) // 17) << 4 | ((g + 8) // 17) for r, g, _b in zip(*[iter(im.tobytes())] * 3))
    return ("// Made by tools/make_assets.py from assets/logo-480x120.png and assets/splash-128x32.png.\n"
            "// Do not edit by hand.\n"
            "const unsigned int LOGO_PNG_LEN = %d;\n"
            "const uint8_t LOGO_PNG[] PROGMEM = {\n%s\n};\n"
            "// 128 x 32, row by row: red level << 4 | green level\n"
            "const uint8_t LOGO_PANEL[4096] PROGMEM = {\n%s\n};\n" % (len(png), c_bytes(png), c_bytes(splash)))


def icons_h():
    out = "// Made by tools/make_assets.py from assets/icon-180.png and assets/icon-192.png.\n// Do not edit by hand.\n"
    for size in (180, 192):
        path = os.path.join(SKETCH, "assets", "icon-%d.png" % size)
        assert Image.open(path).size == (size, size), "icon-%d.png must be exactly %d x %d" % (size, size, size)
        png = open(path, "rb").read()
        out += ("const unsigned int ICON%d_PNG_LEN = %d;\nconst uint8_t ICON%d_PNG[] PROGMEM = {\n%s\n};\n"
                % (size, len(png), size, c_bytes(png)))
    return out


# family.css is shared with TurboDMD Colour and must be the same file, byte for byte, in both
# repositories. When it changes, change it in both and put the new SHA-256 here and in
# turbodmd-colour/tests/test_family.py.
FAMILY_CSS_SHA256 = "1c4ac405468b937c5c7c38cf22283406a722609c6f2f5868b85cd6422a91f459"


def main():
    check = "--check" in sys.argv
    bad = 0
    import hashlib
    got = hashlib.sha256(open(os.path.join(SKETCH, "family.css"), "rb").read()).hexdigest()
    if got != FAMILY_CSS_SHA256:
        print("family.css: NOT the shared family file (SHA-256 %s)" % got)
        bad = 1
    else:
        print("family.css: same as the shared family file")
    for name, make in (("family_css.h", family_css_h), ("logo.h", logo_h), ("icons.h", icons_h)):
        path = os.path.join(SKETCH, name)
        want = make()
        have = open(path).read() if os.path.exists(path) else ""
        if have == want:
            print(name + ": up to date")
        elif check:
            print(name + ": OUT OF DATE, run python3 tools/make_assets.py")
            bad = 1
        else:
            open(path, "w").write(want)
            print(name + ": written")
    sys.exit(bad)


if __name__ == "__main__":
    main()
