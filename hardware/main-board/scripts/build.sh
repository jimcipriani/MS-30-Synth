#!/bin/bash
# Regenerate the rev C board from scratch into ../build/ (the checked-in files are not touched).
# Needs KiCad 7 with its Python module, Python 3 and g++. Routing can take up to 25 minutes.
set -eo pipefail
cd "$(dirname "$0")"
S="$PWD"
mkdir -p ../build && cd ../build
cp "$S/widen.py" .
python3 "$S/gen.py"
python3 "$S/run.py"
g++ -O3 -march=native -std=c++17 "$S/route.cpp" -o route
timeout 1500 ./route | tail -4
python3 "$S/apply.py" | tail -8
python3 "$S/fixusb.py"
python3 "$S/export.py"
python3 "$S/test_circuit.py" ms30_main_revC.kicad_pcb | tee electrical_test.txt | tail -5
