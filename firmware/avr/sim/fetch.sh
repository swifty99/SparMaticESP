#!/bin/sh
# Holt Fremdquellen mit fester Version nach ext/ (gitignored).
# simavr ist GPL-3.0; der Simulator wird dadurch GPL-3.0, die Firmware nicht.
set -eu
cd "$(dirname "$0")"
SIMAVR_REV=13d4ed32433ad7a37bb757b7e0f7dbb5373396c0 # v1.8-41, 2026-11-19
mkdir -p ext
[ -d ext/simavr ] || git clone -q https://github.com/buserror/simavr.git ext/simavr
git -C ext/simavr fetch -q origin
git -C ext/simavr checkout -q "$SIMAVR_REV"

# dl8dtl/sparmatic C/ (Public Domain): erste echte Comet-Firmware und LCD-Tabellen
DL8DTL_REV=f69ddae5bea868b0a6d852a46643f89dbf5fe6a4 # 2019-01-02
[ -d ext/dl8dtl ] || git clone -q https://github.com/dl8dtl/sparmatic.git ext/dl8dtl
git -C ext/dl8dtl checkout -q "$DL8DTL_REV"
