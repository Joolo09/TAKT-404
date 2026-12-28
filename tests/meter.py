# SPDX-License-Identifier: MPL-2.0
import math,sys,wave,struct
from pathlib import Path
def take(name):
    with wave.open(str(Path('build/host')/(name+'.wav'))) as f:
        assert f.getframerate()==44100 and f.getnchannels()==2
        return [a/32768 for a,b in struct.iter_unpack('<hh',f.readframes(f.getnframes()))]
def db(a):return 20*math.log10(max(1.e-10,a))
x=take('sine')[6000:26000]
assert len(x)==20000
def harmonic(k):
    z=sum(v*math.sin(i*2*math.pi*k/100) for i,v in enumerate(x))
    w=sum(v*math.cos(i*2*math.pi*k/100) for i,v in enumerate(x))
    return 2*math.hypot(w,z)/len(x)
thd=100*math.sqrt(sum(harmonic(i)**2 for i in range(2,11)))/harmonic(1)
y=take('mix')
print('441 Hz, Drive 0, Echo 0. Peak %.2f dBFS, harmonics 2..10 THD %.5f%%'%(db(max(map(abs,x))),thd))
print('Six unison voices + computer playback. Peak %.2f dBFS, samples over 99%% FS %d'%(db(max(map(abs,y))),sum(abs(i)>.99 for i in y)))
if '--verify' in sys.argv:
    assert .85<harmonic(1)<.87 and thd<.1
    assert .86<max(map(abs,y))<.91
