# SPDX-License-Identifier: MPL-2.0
"""Staged part edits, polyphonic layers, overflow, transport and USB round trip."""
from support28 import *
import random
seq=['wait 930','tap SEQ']
enter=['tap GLO','shot seqsetup28.png','tap FX','expect part28 1']
piano=['tap GLO','tap ENV','expect piano 1']
# Apply all four transforms to a chord. Make sure metadata follows it and
# no real project data are touched until we explicitly press SEL.
chord=seq+['turn K2 1']+piano+['turn K2 3','tap EDIT','turn ALGO 7','tap EDIT','expect layers 2',
    'tap FX','expect part28 1','expect mask28 1','turn K1 -2','expect cursor 14',
    'turn K2 5','turn K3 -8','turn K4 3','expect mask28 2081','expect draft28 1',
    'expect layers 2','expect hit12 0','expect fault28 0','shot part28.png',
    'tap GLO','shot parthelp28.png','tap GLO','shot partcopy28.png','tap GLO',
    'tap SEL','expect hit12 65','expect vel12 95','expect layers 6','expect len26 3','expect draft28 0',
    'turn K4 3','tap SEL','expect layers 6','expect mask28 2081','tap REC','expect copied28 7',
    'tap FX','expect draft28 0','turn PRESET 4','tap FX','expect draft28 1','tap SEL',
    'expect hit12 65','expect len26 3','expect layers 13','turn PRESET -4','expect len26 3',
    'turn ALGO 1','expect bar 1','tap FX','turn K1 2','turn K2 -5','expect mask28 2081',
    'tap SEL','expect hit12 60','expect vel12 95','expect len26 3','expect layers 19',
    'tap EDIT','expect draft28 1','expect mask28 0','tap ENV','expect mask28 2081',
    'tap EDIT','tap SEL','expect hit12 0','expect len26 0','expect layers 13',
    'tap OCT-','expect layers 19','tap OCT+','expect layers 13',
    'turn ALGO -1','tapkey w14','turn K2 -12','expect draft28 1','tap HOME',
    'expect part28 0','expect piano 1','expect hit12 65','expect len26 3','expect velocity26 95',
    'turn ALGO 7','expect velocity26 95','turn PRESET 4','expect len26 3','expect hit12 65']
run('part_chord28',chord)
# Even in a completely full bank, a rejected transformation is atomic.
p=seq+piano+['turn K2 1']
for i in range(16):
    p+=['tap EDIT']+['turn ALGO 1','tap EDIT']*3+['turn ALGO -3','turn SELECT 1']
run('part_full28',p+['expect layers 64','tap FX','turn K4 4','expect fault28 3','expect draft28 0',
    'tap SEL','expect len26 1','expect layers 64','expect hit12 60','tap ENV','turn K2 -1',
    'tap SEL','expect hit12 59','expect len26 1','expect layers 64','tap OCT-','expect hit12 60',
    'expect layers 64','expect consistent 1'])
run('part_late28',seq+['tapkey w0','tap ENV','turn K2 15','expect tick12 15']+enter+
    ['turn K4 2','expect fault28 5','tap SEL','expect tick12 15','tap ENV','turn K1 1',
     'tap SEL','expect tick12 15','expect cursor 1','expect layers 1','tap OCT-','expect hit12 0',
     'tapkey w0','expect tick12 15','turn K4 2','tapkey w1','expect fault28 7','tap HOME','expect tick12 0'])
run('part_pitch28',seq+piano+['spin ALGO 127','tap EDIT','tap FX','turn K2 1','expect fault28 4',
    'tap SEL','expect hit12 127','tap ENV','turn K2 -24','tap SEL','expect hit12 103'])
run('part_protect28',seq+['tapkey w15']+enter+['tap REC','tap HOME','tap GLO','turn K3 -8',
    'expect steps 8','tap FX','turn PRESET 1','tap FX','expect fault28 6','tap SEL','expect hit12 0',
    'tap HOME','tap GLO','turn K3 8','tap GLO','spin SELECT 17','wait 60','expect cursor 15','expect hit12 0',
    'turn PRESET -1','expect hit12 60'])
# Four equal intervals from a mono burst. Editing must be audible before
# publishing. Writing and reloading the same part must play the same pattern.
x=tone(480,f=882)
boot=fixture('part28',{'Burst.wav':wav(x)})+['tap SEL','wait 500','tap SEQ','tapkey w0','tapkey w4',
    'tapkey w8','tapkey w12','wait 320']+enter+['tapkey w0','turn K4 4','expect mask28 4369','turn K2 12',
    'expect draft28 1','expect layers 0','wait 300']
def listen(name):
    return [f'wav {name}.wav','tap PLAY','wait 410','wavstop','tap PLAY','wait 400']
run('part_audio28',boot+listen('draft28')+['expect layers 0','expect hit12 60','tap SEL','expect hit12 72',
    'expect layers 3','expect vel12 111','tap HOME']+listen('commit28')+['tap SAVE','wait 500',
    'tap SAVE','wait 2100','expect presult 2','reboot','wait 1100','tap SAVE','turn K1 1',
    'wait 650','tap SEL','wait 1750','expect presult 3','tap SEQ','expect layers 3','expect hit12 72']+
    listen('reload28'))
segments=[]
for name in ['draft28','commit28','reload28']:
    a=readwav(name+'.wav')[:,0]
    idx=np.flatnonzero(abs(a)>.002)
    starts=idx[np.r_[True,np.diff(idx)>600]]
    assert len(starts)==4,starts
    assert np.max(abs(np.diff(starts)-44100/32))<2,starts
    segments.append(a[starts[0]:starts[0]+5000])
    print(name,'onsets at 120 BPM in samples',starts.tolist(),flush=True)
assert np.array_equal(segments[0],segments[1]) and np.array_equal(segments[0],segments[2])
for seed in (28,404):
    r=random.Random(seed)
    p=seq+['turn K2 2']+[f'tapkey w{i}' for i in [0,3,7,9,10,14]]+enter
    for _ in range(1400):
        op=r.randrange(10)
        if op<5:
            p+=[f"spin {r.choice('ALGO PRESET SELECT K1 K2 K3 K4'.split())} {r.choice([-1024,-17,-1,1,16,1024])}",'wait 12']
        elif op<9:
            p+=['tap '+r.choice('PLAY REC ENV SEL SEL EDIT OCT- OCT+ FX GLO'.split())]
        else:
            p+=['tapkey w'+str(r.randrange(16))]
        p+=['expect part28 1','expect consistent 1']
    p+=['tap HOME','expect part28 0','expect held13 0','expect overflow13 0']
    run('part_stress28_'+str(seed),p)
print('PASS: part rotation, transpose, velocity, ratchets, copy, protected paste, gates, polyphony, capacity, USB, random panel')
