# SPDX-License-Identifier: MPL-2.0
"""Run after tests/probe.py. Uses a disposable copy of the FAT calibration drive."""
from pathlib import Path
import numpy as np
import random,subprocess,wave
out=Path('build/host')
host=out/'takt-404_host'
def run(name,lines):
    p=out/(name+'.txt')
    p.write_text('\n'.join(lines+['expect consistent 1','']))
    result=subprocess.run([host,p,out],capture_output=True,text=True)
    (out/(name+'.log')).write_text(result.stdout+result.stderr)
    bad=[line for line in result.stdout.splitlines() if 'FAIL' in line]
    assert not result.returncode and not bad,(name,bad[:5],result.stderr[-500:])
    print(name,result.stdout.count('  ok '),'checks passed',flush=True)
d=(out/'cal.img').read_bytes()
with (out/'piano.img').open('wb') as f:
    f.write(d.rstrip(b'\0')); f.truncate(len(d))
run('roll26',Path('tests/piano26.txt').read_text().splitlines())
def duration(name,expected):
    with wave.open(str(out/(name+'.wav'))) as f:
        assert (f.getframerate(),f.getsampwidth(),f.getnchannels())==(44100,2,2)
        y=np.frombuffer(f.readframes(f.getnframes()),'<i2')[::2].astype(float)/32768.
    assert .01<max(abs(y))<1
    nz=np.flatnonzero(abs(y)>.001)
    elapsed=(nz[-1]-nz[0])/44100
    print(name,'seconds',round(elapsed,5),'target',expected)
    assert abs(elapsed-expected)<.008 and not y[-3000:].any()
duration('gate26',.25)
base=['wait 930','master 2590','usbdrive build/host/cal.img','tap SEL','tap SEL',
      'wait 540','tap SEL','wait 500','tap SEQ']
# Swing at 120 BPM. One 16th = 125 ms plus 20% for the even step.
run('swing26',base+['tap OCT-','turn K3 20','expect swing 20','tap OCT-','tap GLO','tap ENV',
     'turn K2 1','tap EDIT','wait 1200','wav swung.wav','tap PLAY','wait 500','wavstop',
     'expect voices 0','tap PLAY','expect len26 1'])
duration('swung',.15)
# Fill all 64 layer records. Failure must not corrupt a previously stored chord.
p=['wait 920','tap SEQ','tap GLO','tap ENV','turn K2 1']
for j in range(16):
    p+=['tap EDIT']+['turn ALGO 1','tap EDIT']*3+['turn ALGO -3','turn SELECT 1']
p+=['expect layers 64','expect len26 1','expect pitch26 60','turn ALGO 4','tap EDIT',
    'expect layers 64','expect velocity26 0','turn ALGO -4','expect velocity26 111',
    'turn K2 -1','expect layers 63','turn ALGO 4','tap EDIT','expect layers 64',
    'expect velocity26 111','tap ENV','expect layers 63','tap ENV','expect layers 64',
    'tap HOME','tapkey b4','expect bars 1','expect layers 64','tapkey w0','expect layers 60',
    'expect step0 0','tapkey b5','expect layers 64','expect step0 60']
run('capacity26',p)
# Shifted hits keep their offset on edits and moves. Other pads on the same lane survive.
run('shift26',base+['tapkey w0','tap ENV','turn K2 5','expect tick12 5','tap GLO','tap ENV',
    'turn K2 4','turn K1 2','turn K4 3','expect tick12 5','expect hit12 62','expect len26 4',
    'turn PRESET 4','tap EDIT','turn K2 1','expect len26 1','turn PRESET -4','tap EDIT',
    'expect len26 0','expect hit12 0','turn PRESET 4','expect len26 1','expect hit12 60'])
# Randomized panel operations while audio and LEDs run. Include both extremes of the grid.
for seed in [26,404]:
    r=random.Random(seed)
    p=base+['turn K2 2','tap GLO','tap ENV','expect piano 1']
    for i in range(1500):
        op=r.randrange(10)
        if op<5:
            p+=[f"spin {r.choice('ALGO PRESET SELECT K1 K2 K3 K4'.split())} {r.choice([-1024,-17,-1,1,16,1024])}",'wait 12']
        elif op<8:p+=['tap '+r.choice('PLAY REC ENV SEL EDIT EDIT OCT- OCT+ LFO'.split())]
        else:p+=['tapkey '+str(r.randrange(27))]
        p+=['expect piano 1','expect consistent 1']
    p+=['tap HOME','expect piano 0','expect held13 0','expect overflow13 0']
    run('stress26-'+str(seed),p)
print('PASS: gate audio, swing, multi-note steps, save, copy, memory limits, undo, 3000 actions')
