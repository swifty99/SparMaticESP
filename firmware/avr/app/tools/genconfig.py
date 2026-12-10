"""config.yaml → config.h (CFG_*-Makros) + cfg_rt.h (laufzeitänderbare Parameter). Design F4."""
import re
import sys
from pathlib import Path

import yaml

SCALE = {"°C": 100, "K": 100}   # Temperaturen in 1/100 °C
STATUS = {"dl8dtl", "kb", "vorläufig", "hw", "gemessen", "Jan"}


def main(src, out_dir):
    cfg = yaml.safe_load(Path(src).read_text())
    out = Path(out_dir)
    out.mkdir(parents=True, exist_ok=True)
    h = ["/* Erzeugt aus config.yaml von tools/genconfig.py — nicht von Hand ändern. */",
         "#pragma once", "#include <avr/io.h>", ""]
    rt = []
    for sec, items in cfg.items():
        h.append(f"/* {sec} */")
        for name, e in items.items():
            macro = f"CFG_{sec}_{name}".upper()
            if sec == "pins":
                macro = f"CFG_PIN_{name}".upper()
                m = re.fullmatch(r"P([A-G])([0-7])", str(e))
                if not m:
                    sys.exit(f"{name}: Pin '{e}' ungültig")
                p, b = m.groups()
                h += [f"#define {macro}_PORT PORT{p}", f"#define {macro}_PIN PIN{p}",
                      f"#define {macro}_DDR DDR{p}", f"#define {macro}_BIT {b}"]
                continue
            if e.get("st") not in STATUS:
                sys.exit(f"{sec}.{name}: Status '{e.get('st')}' fehlt/ungültig")
            v = e["v"] * SCALE.get(e.get("unit"), 1)
            if abs(v - round(v)) > 1e-9:
                sys.exit(f"{sec}.{name}: {e['v']} {e.get('unit')} ist keine Ganzzahl")
            v = int(round(v))
            suffix = "UL" if abs(v) > 32767 else ""
            unit = e.get("unit", "")
            unit = f"1/100 {unit}" if unit in SCALE else unit
            h.append(f"#define {macro} {v}{suffix} /* {unit} {e['st']} */")
            if e.get("rt"):
                rt.append((f"{sec}_{name}", macro))
        h.append("")
    h += ["#ifndef F_CPU", "#define F_CPU CFG_SYSTEM_F_CPU", "#endif", ""]
    (out / "config.h").write_text("\n".join(h))
    r = ["/* Erzeugt von tools/genconfig.py — laufzeitänderbare Parameter (Link 'C', EEPROM). */",
         "#pragma once", "#include <stdint.h>", '#include "config.h"', "", "enum cfg_rt_id {"]
    r += [f"\tRT_{n.upper()}," for n, _ in rt] + ["\tRT_COUNT", "};", "",
          "#define CFG_RT_DEFAULTS { \\"] + [f"\t{m}, \\" for _, m in rt] + ["}",
          "#define CFG_RT_NAMES { \\"] + [f'\t"{n}", \\' for n, _ in rt] + ["}", ""]
    (out / "cfg_rt.h").write_text("\n".join(r))


if __name__ == "__main__":
    main(*sys.argv[1:3])
