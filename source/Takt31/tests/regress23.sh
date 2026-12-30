#!/bin/bash
set -e
cd "$(dirname "$0")/.."
export ASAN_OPTIONS=detect_leaks=0
for s in controls drive visual poly compressed folders cue tracks signal kit bounce long listen full;do
if [ -f tests/$s.txt ]; then
echo ==== $s
build/host/takt-404_host tests/$s.txt build/host
fi
done
python tests/meter.py --verify
FM1B_HOST_USB_BLOCK_US=2500 FM1B_HOST_USB_CMD_US=1500 build/host/takt-404_host tests/slow.txt build/host
python tests/spectrum.py build/host --verify
python tests/parallel.py
for name in mute navigation pattern; do
    echo ==== $name
    build/host/takt-404_host tests/$name.txt build/host
done
echo ==== rollback
TAKT_TEST_READ_ERROR=1 build/host/takt-404_host tests/rollback.txt build/host
echo ==== rapid
FM1B_HOST_USB_BLOCK_US=2500 FM1B_HOST_USB_CMD_US=1500 build/host/takt-404_host tests/rapid.txt build/host
echo ==== edge
build/host/takt-404_host tests/edge.txt build/host
for name in hold groups tempo vinyl; do
    echo ==== $name
    build/host/takt-404_host tests/$name.txt build/host
done
