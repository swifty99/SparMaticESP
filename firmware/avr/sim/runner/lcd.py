"""LCDDR-Rohbild (40 Hex-Zeichen von sparsim) → Text, Symbole, Wochentag, Balken."""
import json
from dataclasses import dataclass, field
from pathlib import Path

DATA = json.loads((Path(__file__).resolve().parent.parent / "data/lcd-comet.json").read_text())
SEG_ORDER = "a b c d e f g1 g2 h i j k l m".split()
PATTERN_TO_CHAR = {}
for ch, code in DATA["charset"].items():
    PATTERN_TO_CHAR.setdefault(code, ch)


@dataclass
class Lcd:
    text: str
    symbols: list = field(default_factory=list)
    weekdays: list = field(default_factory=list)
    bar: int = 0

    def __str__(self):
        extra = " ".join(self.symbols + self.weekdays)
        return f"[{self.text}] bar={self.bar:025b}" + (f" {extra}" if extra else "")


def decode(hexdump: str) -> Lcd:
    regs = bytes.fromhex(hexdump)

    def on(seg):
        return regs[seg[0]] >> seg[1] & 1

    text = ""
    for n, digit in enumerate(DATA["digits"]):
        code = sum(on(digit[name]) << i for i, name in enumerate(SEG_ORDER))
        text += PATTERN_TO_CHAR.get(code, "?")
        if n == 1:
            text += ":" if on(DATA["colon"]) else "." if on(DATA["point"]) else ""
    return Lcd(
        text=text,
        symbols=[n for n, s in DATA["symbols"].items() if on(s)],
        weekdays=[n for n, s in DATA["weekdays"].items() if on(s)],
        bar=sum(on(s) << i for i, s in enumerate(DATA["bargraph"])),
    )
