"""Erzeugt data/lcd-comet.json aus den LCD-Tabellen von dl8dtl/sparmatic C/comet.c
(Public Domain, https://github.com/dl8dtl/sparmatic). Aufruf: python3 tools/extract_lcd.py"""
import json
import re
import sys
from pathlib import Path

root = Path(__file__).resolve().parent.parent
src = (root / "ext/dl8dtl/C/comet.c").read_text()


def table(name):
    m = re.search(name + r"\[[^]]*\](?:\[[^]]*\])?\s*=\s*\{(.*?)\n\};", src, re.S)
    body = re.sub(r"//[^\n]*", "", m.group(1))
    return body


def segs(body):
    return [[int(x), int(y)] for x, y in re.findall(r"S\((\d+),\s*(\d+)\)", body)]


names = "a b c d e f g1 g2 h i j k l m".split()
digits = []
for block in re.findall(r"\{([^{}]*)\}", table("LCD_Segment_Table")):
    s = segs(block)
    assert len(s) == 14, s
    digits.append(dict(zip(names, s)))
assert len(digits) == 4

codes = [int(b, 2) for b in re.findall(r"0b([01]{16})", table("LCD_Character_Table"))]
chars = "0123456789-" + "Δ<+> °" + "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
assert len(codes) == len(chars), (len(codes), len(chars))

symbols = segs(table("SymbolTable"))
sym_names = "auto manu batt radio inhouse outhouse moon snow therm lock".split()
assert len(symbols) == len(sym_names)

out = {
    "quelle": "dl8dtl/sparmatic C/comet.c (Public Domain); [LCDDR-Index, Bit]",
    "digits": digits,
    "charset": {c: code for c, code in zip(chars, codes)},
    "symbols": dict(zip(sym_names, symbols)),
    "weekdays": dict(zip("Mo Di Mi Do Fr Sa So".split(), segs(table("WDayTable")))),
    "bargraph": segs(table("Bargraph_Table")),
    # nicht in Tabellen, sondern direkt gesetzt (Show_Current_Temp/Time): zwischen Ziffer 2 und 3
    "point": [7, 7],
    "colon": [16, 7],
}
lines = [f" {json.dumps(k)}: {json.dumps(v, ensure_ascii=False)}" for k, v in out.items()]
(root / "data/lcd-comet.json").write_text("{\n" + ",\n".join(lines) + "\n}\n")
print("ok", len(digits), "Ziffern,", len(codes), "Zeichen,", len(out["bargraph"]), "Balken", file=sys.stderr)
