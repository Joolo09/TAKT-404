# SPDX-License-Identifier: MPL-2.0
"""Exercise the actual .fwsc through fm1-base's simulated MIDI transport."""
import sys
import tempfile
from pathlib import Path
src = Path(__file__).resolve().parents[2] / "base/tests/install_test.py"
ns = {"__file__":str(src)}
with tempfile.TemporaryDirectory() as work:
    tempfile.tempdir = work
    # Import the test doubles without running the module's command-line test suite.
    exec(compile(src.read_text().split("\nwire()\n")[0], str(src), "exec"), ns)
    package = sys.argv[1]
    ident, image, digest = ns["I"].load_package(package, False)
    assert ident == "FM-1_89200"
    assert ns["I"].LOADER_MARK in image
    class FullRead(ns["FakeFM1"]):
        def next(self):
            if self.identity.startswith("ota-") and self.queue and self.queue[0][0]==0:
                self.queue = [(i, min(len(image)-i,512)) for i in range(0,len(image),512)] + [(ns["I"].FINISH_WRITE,8)]
            super().next()
    dev = FullRead(image,after_write=ident)
    rc, out, err = ns["cli"]([package],dev)
    assert rc == 0 and not dev.bad and dev.served == 5+(len(image)+511)//512, (rc,dev.served,dev.bad,out[-500:],err)
    print("Mock USB MIDI transaction OK",ident,len(image),"bytes",dev.served,"requests",digest.hex())
