"""Abdeckung: je Spec-Scenario das sparsim-Szenario (Felder req + scenario) und erwartete Fehlschläge.

Aufruf: uv run python tools/coverage.py [openspec/changes/<change>/specs]   (Vorgabe: avr-firmware-v1)
Exit 1, wenn ein Spec-Scenario kein YAML hat oder ein YAML auf kein Spec-Scenario zeigt.
"""
import re
import sys
from pathlib import Path

import yaml

SIM = Path(__file__).resolve().parent.parent
SPECS = SIM.parents[2] / "openspec/changes/avr-firmware-v1/specs"


def spec_scenarios(specs):
    for spec in sorted(specs.glob("*/spec.md")):
        req = None
        for line in spec.read_text().splitlines():
            if m := re.match(r"### Requirement: (.+)", line):
                req = m[1].strip()
            elif m := re.match(r"#### Scenario: (.+)", line):
                yield f"{spec.parent.name}/{req}", m[1].strip()


def main(specs=SPECS):
    yamls = {}
    for path in sorted((SIM / "scenarios").rglob("*.yaml")):
        s = yaml.safe_load(path.read_text())
        if s.get("req"):
            yamls.setdefault((s["req"], s.get("scenario")), []).append((path, s))
    rows, missing = [], 0
    for key in spec_scenarios(specs):
        found = yamls.pop(key, [])
        if not found:
            missing += 1
            rows.append((*key, "FEHLT", ""))
        for path, s in found:
            fws = s.get("firmware", "comet")
            fws = [fws] if isinstance(fws, str) else fws
            notes = [f"{fw}:" + ("xfail" if fw in (s.get("xfail") or {}) else "grün") for fw in fws]
            if s.get("slow"):
                notes.append("slow")
            rows.append((*key, str(path.relative_to(SIM / "scenarios")), " ".join(notes)))
    w = [max(len(r[i]) for r in rows) for i in range(3)]
    for r in rows:
        print(f"{r[0]:{w[0]}}  {r[1]:{w[1]}}  {r[2]:{w[2]}}  {r[3]}")
    for key, found in yamls.items():
        for path, _ in found:
            print(f"OHNE SPEC: {path.relative_to(SIM)} → {key}")
    total = len(rows)
    print(f"\n{total - missing}/{total} Spec-Scenarios mit sparsim-Szenario")
    return missing == 0 and not yamls


if __name__ == "__main__":
    sys.exit(0 if main(Path(sys.argv[1]) if len(sys.argv) > 1 else SPECS) else 1)
