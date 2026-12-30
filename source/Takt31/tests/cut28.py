# SPDX-License-Identifier: MPL-2.0
"""Tempo grid, exact edits and RAM loop monitoring vs committed PCM."""
from support28 import *

x=tone(44100*13,f=705)
boot=fixture('cut28',{'Long.wav':wav(x)})
active=boot+['tap EDIT','expect region 1','expect mode28 0','expect short28 1','tap SEQ','expect loop28 0',
    'tap ENV','expect mode28 1','tapkey b0','expect length 5513','turn SELECT 1','expect first 5513',
    'turn SELECT 1','expect first 11025','turn SELECT 1','expect first 16538','turn ALGO 1','expect first 104738',
    'turn K1 -2','expect first 60638','turn K2 3','expect length 22050','tap SEQ','wait 850',
    'expect loop28 1','expect cue 1','expect cue_open 0','expect cached 22050','shot grid28.png',
    'tap GLO','shot gridhelp28.png','tap GLO','tap ENV','expect mode28 2','turn SELECT 7',
    'expect first 60645','turn ALGO -9','expect length 22041','turn K1 1','expect first 60689',
    'turn K2 1','expect length 22085','wait 1250','expect loop28 1','expect cue 1',
    'shot fine28.png','tap GLO','shot finehelp28.png','tap GLO','expect short28 0']
run('cut28',active+['tap SEL','wait 1250','expect loop28 0','expect region 0','expect loaded 22085',
    'expect rate 44100',crc(x[60689:60689+22085])])
run('cancel_cut28',active+['tap SEQ','expect cue 0','expect loop28 0','tap HOME','expect region 0',
    'expect page 10','expect loaded 0','tap EDIT','expect mode28 0','expect loop28 0','tap HOME',
    'expect region 0','tap HOME','expect page 0'])
def grid(hz,ticks,tempo):
    return (hz*15*ticks+tempo//2)//tempo
t=137
cmd=boot[:2]+['turn SELECT 17','expect bpm 137']+boot[2:]+['tap EDIT','tap ENV','tapkey b2',
    f'expect length {grid(44100,4,t)}']
for i in range(1,111):
    cmd+=['turn SELECT 1',f'expect first {grid(44100,i,t)}']
cmd+=['tapkey b8',f'expect first {grid(44100,111,t)}','tapkey b6',f'expect first {grid(44100,107,t)}',
      'tapkey b10','expect first 0','tap ENV','spin ALGO -1024','wait 30','expect consistent 1',
      'spin SELECT 1024','wait 30','expect consistent 1','tap HOME']
run('grid137_28',cmd)
# In each 1/16 the stimulus is silent except for a short reference burst.
# A phase reset or a block-sized gap per loop accumulates enough error to
# fail at 32 and 48 kHz. Keep expected source length rounded to whole frames.
for rate in (32000,44100,48000,96000):
    period=grid(rate,1,t)
    a=np.zeros(4*period,dtype='<i2')
    a[period//4:period//4+300]=tone(300,rate,950)
    name=f'wrap28_{rate}'
    b=fixture(name,{'Ref.wav':wav(a,rate)})
    run(name,b[:2]+['turn SELECT 17']+b[2:]+['tap EDIT','tap ENV','tapkey b0','tap SEQ',
        'wait 700','expect loop28 1',f'expect length {period}','expect cue 1',f'wav {name}.wav',
        'wait 4900','wavstop','expect cue 1','expect consistent 1','tap HOME','expect cue 0','expect loop28 0'])
    sig=abs(readwav(name+'.wav')[:,0])
    idx=np.flatnonzero(sig>.002)
    starts=idx[np.r_[True,np.diff(idx)>900]][1:-1]
    expected=44100*(period//2*2 if rate==96000 else period)/rate
    diff=np.diff(starts)
    assert len(starts)>38 and np.max(abs(diff-expected))<3,(rate,diff)
    assert abs(starts[-1]-starts[0]-expected*(len(starts)-1))<2
    print(name,len(starts),'wraps; interval',float(np.mean(diff)),'expected',expected,flush=True)
print('PASS: cached import, cut modes, frame precision, grid at 137 BPM, wrap cadence at four rates')
