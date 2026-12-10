"""Spec firmware-config: keine Parameterwerte im Code. Meldet Zahlenliterale ≥ 2 in src/ außerhalb hal/.
Erlaubt: Bitpositionen hinter <<, Zeilen mit /* hw */ (Bitpositionen, Feldgrößen, Protokollkonstanten mit Beleg)."""
import re
import sys
from pathlib import Path

NUM = re.compile(r"(?<!<<\s)(?<!<<)(?<![\w.])(0[xX][0-9a-fA-F]+|\d+)(?:[uUlL]*)(?![\w.])")


def strip(line):
    line = re.sub(r'"(\\.|[^"\\])*"', '""', line)
    line = re.sub(r"'(\\.|[^'\\])*'", "''", line)
    return re.sub(r"//.*|/\*.*?\*/", "", line)


def main(root):
    bad = []
    for f in sorted(Path(root).rglob("*.[ch]")):
        if "hal" in f.parts:
            continue
        for n, line in enumerate(f.read_text().splitlines(), 1):
            if "/* hw */" in line or line.lstrip().startswith("#include"):
                continue
            for m in NUM.finditer(strip(line)):
                if int(m.group(1), 0) >= 2:
                    bad.append(f"{f}:{n}: Literal {m.group(1)} → config.yaml oder /* hw */")
    print("\n".join(bad))
    sys.exit(1 if bad else 0)


if __name__ == "__main__":
    main(sys.argv[1])
