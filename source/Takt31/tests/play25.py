# SPDX-License-Identifier: MPL-2.0
"""Run after studio24.py and probe.py. Tests operate on disposable FAT volumes."""
from pathlib import Path
import subprocess,wave
import numpy as np
out=Path('build/host')
host=out/'takt-404_host'
# Avoid changing cal.img in performance25.txt. Fresh sparse copy, even on rerun.
def run(name,lines):
    p=out/(name+'.txt')
    p.write_text(lines+'\nexpect consistent 1\n')
    subprocess.run([host,p,out],check=True)
d=(out/'cal.img').read_bytes()
with (out/'save25.img').open('wb') as f:
    f.write(d.rstrip(b'\0')); f.truncate(len(d))
for test in ['performance25','euclid25','link25']:
    run(test,Path('tests/'+test+'.txt').read_text().replace('cal.img','save25.img'))
base="""wait 920
master 2180
usbdrive build/host/cal.img
tap SEL
tap SEL
wait 500
tap SEL
wait 550
tap OCT-
"""
def tone(name,lines):
    run('meter25',base+lines+'\nwait 200\nwav probe25.wav\nwait 35\ntapkey '+name+'\nwait 210\nwavstop\n')
    with wave.open(str(out/'probe25.wav')) as w:
        assert w.getframerate()==44100 and w.getnchannels()==2
        y=np.frombuffer(w.readframes(w.getnframes()),'<i2')[::2].astype(float)/32768.
        assert .001<np.max(abs(y))<.999
        return y[3400:10300]
levels=[np.std(tone('w'+str(i),'tap ENV')) for i in range(16)]
print('16 levels RMS',np.round(levels,5))
assert min(np.diff(levels))>0
assert np.max(abs(np.array(levels)/levels[-1]-(7+8*np.arange(16))/127))<.01
# One middle scale degree per mode plus a high key. Isolated instrument tests.
for idx,interval in enumerate([3,4,5,4,5,3]):
    y=tone('w2',f'tap LFO\nturn ALGO {idx}')
    freq=np.argmax(abs(np.fft.rfft(y*np.hanning(len(y)),44100*4)))/4
    print('Scale',idx,'key 3',freq)
    assert abs(freq-441*2**(interval/12))<1
run('octaves25',base+'tap LFO\n'+('tap OCT-\n'*8)+'expect oct25 -3\n'+('tap OCT+\n'*10)+'expect oct25 3\nturn ALGO 2\nexpect oct25 2\nkey w15 down\nwait 50\ntap HOME\nkey w15 up\nwait 1100\nexpect held13 0\nexpect voices 0\n')
# Every valid grid length and pulse count. Expected positions by ceiling division.
lines=['wait 930','tap SEQ']
for n in range(1,17):
    lines+=['tap GLO','spin K3 -90',f'turn K3 {n-1}','tap LFO','expect gen25 1']
    for hits in range(1,n+1):
        m=sum(1<<((h*n+hits-1)//hits) for h in range(hits))
        r=(m>>1)|((m&1)<<(n-1))
        lines+=[f'tapkey w{hits-1}',f'expect mask25 {m}','turn SELECT -1',f'expect mask25 {r}','turn SELECT 1','expect consistent 1']
    lines+=['tap HOME','expect notes25 0']
run('grids25','\n'.join(lines))
print('PASS: 16 levels, 6 scales, 136 grids and rotations, Pad Link, save/load, undo')
