# SPDX-License-Identifier: MPL-2.0
"""Verify TR timing on actual stereo renders and build a synthetic pattern-chain demo."""
from pathlib import Path
import array, subprocess, sys, os, wave
exec(Path("tests/fixture.py").read_text().split("tree=")[0])
folder({'Tick.wav':wav(880,44100)})
(out/'ticks.img').write_bytes(data)
def run(name,lines,mode=None):
    f=out/(name+'.txt')
    f.write_text('\n'.join(lines)+'\n')
    env=dict(os.environ)
    if mode:env[mode]='1'
    p=subprocess.run([out/'takt-404_host',f,out],env=env,text=True,stdout=subprocess.PIPE,stderr=subprocess.STDOUT)
    if p.returncode:
        print(p.stdout[-1800:])
        p.check_returncode()
    print(name,mode or 'normal',p.stdout.count('  ok '),'checks passed',flush=True)
def samples(name):
    with wave.open(str(out/(name+'.wav'))) as w:
        assert w.getframerate()==44100 and w.getnchannels()==2
        a=array.array('h',w.readframes(w.getnframes()))
    if sys.byteorder!='little':a.byteswap()
    return a[::2]
def attacks(a):
    starts=[]
    for i,x in enumerate(a):
        if abs(x)>250 and (not starts or i-starts[-1]>1500): starts.append(i)
    return starts
init=['wait 930','master 3900','usbdrive build/host/ticks.img','tap SEL','tap SEL','wait 500','tap SEL',
      'wait 490','expect loaded 880','tap SEQ']
times=init+['tapkey w0','tapkey w1','tapkey w4','tapkey w8','tapkey w12','tap OCT+','tapkey w1',
            'tapkey w0','tapkey w2','tapkey b6','turn K2 8','expect tick12 8','tapkey w4','tapkey w8',
            'tapkey w12','tapkey b10','tapkey w0','tapkey w1','turn K2 2','turn K3 20','expect swing 20',
            'wait 300','wav timing.wav','tap PLAY','wait 4100','wavstop','expect seq 0','expect consistent 1']
run('timing',times)
pcm=samples('timing')
onsets=attacks(pcm)
offsets=[i-onsets[0] for i in onsets]
# 120 BPM. Step 2 delayed by 20 percent. Second pattern has a half-step nudge.
expected=[round(t*5512.5) for t in (0,1.2,4,8,12,16,18.6,20,24,28)]
print('Measured onset offsets in frames',offsets,'expected',expected,flush=True)
assert len(offsets)==10 and max(abs(i-j) for i,j in zip(offsets,expected))<=2
for mode in ('TAKT_TEST_SINGLE','TAKT_TEST_DROP'):
    run('timing',times,mode)
    assert samples('timing')==pcm
# A late tap placed on the next step must not sound twice in its first cycle.
live=init+['tap OCT-','wav live.wav','tap REC','wait 10','midi TRS 99 24 65','wait 120',
           'midi TRS 89 24 00','tap REC','expect seq 1','expect rec 0','wait 2050','wavstop',
           'tap PLAY','tap SEQ','turn SELECT 1','expect hit12 60','expect vel12 101','tapkey b5','expect used12 0',
           'wait 1600','tap OCT-','spin K2 -10','wait 50','expect quant 0','tap REC','wait 100',
           'tapkey w0','tap REC','tap PLAY','expect layers 1','expect consistent 1']
run('live-seq',live)
pulses=attacks(samples('live'))
print('Monitored hit and following loop',pulses)
assert len(pulses)==2 and 88000<pulses[1]-pulses[0]<91000
# Exercise the shared bar pool and all additional event slots.
full=init+['tapkey w0','key b6 down','wait 45','tapkey w4','key b6 up','wait 45','expect pad 4','expect view 0','expect layers 0']
full += [f'tapkey w{i}' for i in range(16)]
full += ['turn ALGO -1']+[f'tapkey w{i}' for i in range(1,16)]+['expect layers 16']
full += ['tapkey b4','tapkey b4','tapkey b4','expect bars 4','expect layers 64','tapkey b4','expect bars 4',
         'expect layers 64','tap OCT+','tap REC','tapkey w1','expect allocated 4','expect pat 1','expect consistent 1']
run('layer-limit',full)
# Keep all sounds external. Reuse the four test WAV files and original 96 BPM beat.
song=(out/'performance.txt').read_text().split('tap HOME\nexpect pad 0')[0].splitlines()
song+=['tap OCT+','tap REC','tapkey w1','tapkey w0','tapkey w10','turn PRESET 1','tapkey w14',
       'turn PRESET -1','tap OCT+','tap REC','tapkey w2','tapkey w0','tapkey w10','turn PRESET 2',
       'tapkey w13','tapkey w14','tapkey w15','tapkey b10','turn K3 12','turn K2 2']
song += [f'tapkey w{p}' for p in (0,0,1,1,0,1,2,2)]
song += ['expect links 8','wait 300','wav pattern-chain.wav','tap PLAY','wait 5100','shot arrangement.png',
         'wait 15400','wavstop','expect seq 0','expect consistent 1']
run('chain-demo',song)
a=samples('pattern-chain')
print('Eight bars at 96 BPM, peak',max(map(abs,a)))
assert 20<len(a)/44100<21 and 2500<max(map(abs,a))<28400
for i in range(8):assert max(map(abs,a[i*110250:(i+1)*110250]))>2000
