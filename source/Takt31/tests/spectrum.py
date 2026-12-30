# SPDX-License-Identifier: MPL-2.0
"""Measure wanted vs aliased tones at the output of the file browser."""
from pathlib import Path
import math,sys,struct,wave
def test(path,want,alias):
    with wave.open(str(path)) as f:
        assert f.getframerate()==44100 and f.getnchannels()==2
        data=[v[0]/32768 for v in struct.iter_unpack('<hh',f.readframes(f.getnframes()))][1500:23550]
    assert len(data)==22050
    def level(freq):
        a,b=[sum(x*trig(i*(2*math.pi*freq/44100)) for i,x in enumerate(data)) for trig in (math.sin, math.cos)]
        return 20*math.log10(max(1.e-8,2*math.hypot(a,b)/len(data)))
    a,b=level(want),level(alias)
    print(f'{path.name}: original {want} Hz {a:.2f} dBFS, alias {alias} Hz {b:.2f} dBFS (floor -160)')
    if '--verify' in sys.argv:assert abs(a-(-1.85 if want==440 else -1.25))<.25 and b<-75
root=Path(sys.argv[1])
test(root/'test48.wav',12000,4000)
test(root/'test44.wav',16000,6050)
if '--verify' in sys.argv:test(root/'last.wav',440,1200)
if '--verify' in sys.argv:test(root/'slow.wav',16000,6050)
