"""sim/data/lcd-comet.json → font.h (Segmenttabellen). Gleiche Quelle wie der Simulator-Dekoder (design F5)."""
import json
import sys
from pathlib import Path

SEG_ORDER = "a b c d e f g1 g2 h i j k l m".split()


def seg(s):
    return f"{{{s[0]}, {s[1]}}}"


def main(src, out):
    d = json.loads(Path(src).read_text())
    h = ["/* Erzeugt aus lcd-comet.json von tools/genfont.py — nicht von Hand ändern. */",
         "#pragma once", "#include <stdint.h>", "#include <avr/pgmspace.h>", "",
         "typedef struct { uint8_t reg, bit; } lcd_seg_t;", "",
         f"#define LCD_DIGITS {len(d['digits'])}", f"#define LCD_DIGIT_SEGS {len(SEG_ORDER)}",
         f"#define LCD_BAR_SEGS {len(d['bargraph'])}", ""]
    h.append("static const lcd_seg_t lcd_digit_seg[LCD_DIGITS][LCD_DIGIT_SEGS] PROGMEM = {")
    for dig in d["digits"]:
        h.append("\t{" + ", ".join(seg(dig[n]) for n in SEG_ORDER) + "},")
    h.append("};")
    h.append("static const lcd_seg_t lcd_bar_seg[LCD_BAR_SEGS] PROGMEM = {"
             + ", ".join(seg(s) for s in d["bargraph"]) + "};")
    h += ["", "enum lcd_sym {"] + [f"\tSYM_{n.upper()}," for n in d["symbols"]] + ["\tSYM_COUNT", "};"]
    h.append("static const lcd_seg_t lcd_sym_seg[SYM_COUNT] PROGMEM = {"
             + ", ".join(seg(s) for s in d["symbols"].values()) + "};")
    h.append(f"static const lcd_seg_t lcd_point_seg = {seg(d['point'])};")
    h.append(f"static const lcd_seg_t lcd_colon_seg = {seg(d['colon'])};")
    chars = {c: v for c, v in d["charset"].items() if len(c.encode()) == 1}
    lo, hi = 0x20, 0x7f
    table = [chars.get(chr(c), chars.get(chr(c).upper(), 0)) for c in range(lo, hi)]
    h += [f"#define LCD_FONT_FIRST {lo}", f"#define LCD_FONT_LAST {hi - 1}",
          "static const uint16_t lcd_font[] PROGMEM = {" + ", ".join(map(str, table)) + "};",
          f"#define LCD_CHAR_DEGREE {d['charset'].get('°', 0)}", ""]
    Path(out).write_text("\n".join(h))


if __name__ == "__main__":
    main(*sys.argv[1:3])
