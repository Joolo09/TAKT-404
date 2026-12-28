# SPDX-License-Identifier: MPL-2.0
"""Deterministic sequencer-only soak with a mixed-length pattern bank."""
from pathlib import Path
import random,subprocess
out=Path('build/host')
for seed in (12,404):
    r=random.Random(seed)
    lines=['wait 930','tap SEQ','turn K2 2','tapkey w1','tapkey w13','tap OCT+','tap REC',
           'tapkey w1','turn K3 1','tapkey w10','tap OCT+','tapkey w4','tapkey w3',
           'tapkey b10','tapkey w0','tapkey w1','tapkey w4','turn K1 100','tap PLAY']
    for i in range(2200):
        case=r.randrange(8)
        if case<2:action='tapkey w'+str(r.randrange(16))
        elif case<4:action='tapkey b'+str(r.choice((1,2,4,5,6,7,8,9,10,9,10)))
        elif case<6:action='tap '+r.choice(['PLAY','REC','EDIT','OCT+','OCT-','EDIT'])
        elif case==6:action='spin '+r.choice(['SELECT','PRESET','ALGO','K1','K2','K3','K4'])+' '+str(r.choice([-70,-2,-1,1,3,40]))
        else:action='wait '+str(r.randrange(950))
        lines += [action,'expect consistent 1']
    p=out/f'bank-{seed}.txt'
    p.write_text('\n'.join(lines)+'\n')
    proc=subprocess.run([out/'takt-404_host',p,out],stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True)
    (out/f'bank-{seed}.log').write_text(proc.stdout)
    assert proc.returncode==0 and proc.stdout.count('ok consistent == 1')==2200,(seed,proc.stdout.find("FAIL"),proc.stdout[-280:])
    print('seed',seed,'2200 actions in sequencer OK')
