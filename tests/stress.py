# SPDX-License-Identifier: MPL-2.0
"""Repeatable mixed panel/USB/MIDI soak. Check the project and memory after every gesture."""
from pathlib import Path
import random, subprocess, os
out=Path('build/host')
for seed in (404, 876, 44100):
    r=random.Random(seed)
    commands=['wait 900','usbdrive build/host/cal.img','tap SEL','tap SEL','wait 450','turn SELECT 1','tap SEL']
    for i in range(1200):
        op=r.randrange(100)
        if op<34:
            action='spin '+r.choice('K1 K2 K3 K4 PRESET SELECT ALGO'.split())+' '+str(r.choice([-128,-17,-3,-1,1,2,7,100]))
        elif op<65:
            action='tap '+r.choice('HOME HOME SEQ PLAY REC EDIT SEL SEL SEL LFO ENV ARP FX OCT+ OCT- GLO GLO SAVE'.split())
        elif op<85:
            action='tapkey '+str(r.randrange(27))
        elif op<91:
            action='midi TRS '+r.choice(['90 3C 7F','80 3C 00','99 24 6F','89 24 00','B0 7B 00','B9 78 00'])
        elif op<95:
            action='usbdrive '+r.choice(['out','build/host/cal.img','build/host/cut.img','build/host/stick.img'])
        else:
            action='wait '+str(r.randrange(50,550))
        commands += [action, 'expect consistent 1']
    p=out/f'stress-{seed}.txt'
    p.write_text('\n'.join(commands)+'\n')
    env=dict(os.environ)
    if seed==876:env['TAKT_TEST_SINGLE']='1'
    if seed==44100:env['TAKT_TEST_DROP']='1'
    proc=subprocess.run([out/'takt-404_host',p,out],env=env,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True)
    (out/f'stress-{seed}.log').write_text(proc.stdout)
    assert proc.returncode==0 and proc.stdout.count('ok consistent == 1')==1200, (seed, proc.stdout.count('ok consistent == 1'),proc.stdout[-600:])
    print('seed',seed,'1200 actions with state and clip checks OK',proc.stdout.splitlines()[-1],flush=True)
