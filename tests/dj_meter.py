# SPDX-License-Identifier: MPL-2.0
"""Check recordings made by vinyl.txt, then compare alternate CPU paths."""
import struct,wave,os,tempfile,subprocess
from pathlib import Path
out=Path('build/host')
def read(name):
    with wave.open(str(out/('dj'+name+'.wav'))) as w:
        assert w.getframerate()==44100 and w.getnchannels()==2
        a=[l for l,r in struct.iter_unpack('<hh',w.readframes(w.getnframes()))]
    assert 4000<max(map(abs,a))<28400
    return a
def freq(a,ms):
    p=round(44.1*ms)
    return 20*sum(x<=0<y for x,y in zip(a[p:p+2205],a[p+1:p+2206]))
loop=read('repeat')
assert len(loop)>30000
err=max(abs(x-y) for x,y in zip(loop[5000:],loop[16025:]))
print('At 120 BPM eighth notes repeat every 11025 frames. Max difference in steady state',err,'LSB')
assert err<=2
assert 420<=freq(read('forward'),150)<=460
for name in ['stop','spin','jog']:
    x=read(name)
    assert max(map(abs,x[-2048:]))<=1
    if name!='jog':
        f=[freq(x,t) for t in (50,150,250,350,450)]
        print(name,'absolute frequency estimates in Hz at 100 ms intervals',f)
        assert all(i>j for i,j in zip(f,f[1:]))
        assert (f[0]>950 if name=='spin' else 340<=f[0]<=430)
for mode in ('TAKT_TEST_SINGLE','TAKT_TEST_DROP'):
    with tempfile.TemporaryDirectory() as test:
        subprocess.run([out/'takt-404_host','tests/vinyl.txt',test],check=True,
                       stdout=subprocess.DEVNULL,env={**os.environ,mode:'1'})
        for t in ('forward','repeat','stop','spin','jog'):
            n='dj'+t+'.wav'
            assert (out/n).read_bytes()==(Path(test)/n).read_bytes(),n
        print(mode,'five DJ recordings match byte for byte')
