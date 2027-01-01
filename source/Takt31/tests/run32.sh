#!/bin/bash
# SPDX-License-Identifier: MPL-2.0
# From the app directory. Uses disposable files under build/host.
set -euo pipefail
cd "$(dirname "$0")/.."
python3 ../base/tools/build.py . --host
out=build/host
host=$out/takt-404_host
for t in route32 live32 tempo; do "$host" tests/$t.txt "$out"; done
for t in transport32 punch32 timing32 keys29 menu30 system31 reset33 reset34; do python3 tests/$t.py; done
for t in probe long edge fixture; do python3 tests/$t.py; done
for t in controls drive visual poly compressed folders cue tracks signal kit bounce long listen full edge; do
    "$host" tests/$t.txt "$out"
done
cp --sparse=always "$out/cal.img" "$out/fx.img"
"$host" tests/mfx.txt "$out"
python3 tests/meter.py --verify
FM1B_HOST_USB_BLOCK_US=2500 FM1B_HOST_USB_CMD_US=1500 "$host" tests/slow.txt "$out"
python3 tests/spectrum.py "$out" --verify
python3 tests/parallel.py
python3 tests/matrix32.py "$host"
python3 tests/audio23.py "$host" "$host" "$out/signals32"
python3 tests/numeric32.py
python3 tests/soak32.py
python3 tests/seq_stress.py
python3 tests/stress.py
