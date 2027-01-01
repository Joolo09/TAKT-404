# SPDX-License-Identifier: MPL-2.0
"""Exercise the actual key, panel, display and audio paths in the host build."""
from support28 import *
import random, re
boot=['wait 970']
fx=['press FX','wait 450','release FX','expect map29 1']
piano=['press SEQ','wait 450','release SEQ','expect piano 1']
run('short29',boot+['shot bank29.png','tap FX','expect map29 0','tap GLO','expect map29 1',
    'tap FX','expect map29 0','tap HOME','tap SEQ','expect piano 0','tap LFO','expect piano 1',
    'tap HOME','tap HOME','expect page 0','press FX','tapkey w0','release FX','expect raw29 29',
    'expect map29 1','shot dj29.png','tapkey w12','tapkey w2','shot color29.png','tap GLO',
    'shot help29.png','tap GLO','shot black29.png','tap HOME','expect page 0','expect map29 0'])
for delay in [20,365,405,800]:
    run('pad29_'+str(delay),boot+['press SEQ',f'wait {delay}','tapkey w10','expect piano 1',
        'expect pad 10','tapkey w15','release SEQ','expect pad 15','expect cursor 0',
        'expect step0 0','expect held13 0','expect voices 0'])
run('jump29',boot+piano+['tap EDIT','turn SELECT 3','turn ALGO 4','tap EDIT','shot piano29.png',
    'tap REC','expect write26 1','tap ARP','shot jump29.png','tapkey w0','expect cursor 0',
    'expect jump29 0','expect step0 60','press ARP','tapkey b9','expect len26 4','tapkey w4',
    'expect cursor 4','expect step4 0','tapkey b4','expect cursor 5','release ARP','expect jump29 0',
    'key w0 down','wait 20','key w2 down','wait 20','key w0 up','wait 20','expect cursor 5','key w2 up','wait 20','expect cursor 6',
    'tap ARP','tapkey b3','expect pad 1','tap ARP','tapkey b2','expect pad 0','expect cursor 6',
    'tap REC','expect write26 0','expect held13 0'])
names=re.findall(r'X_[A-Z0-9]+',Path('rack.inc').read_text().split('enum {')[1].split('X_COUNT')[0])
ids=[names.index(x) for x in re.findall(r'X_[A-Z0-9]+',Path('keys29.inc').read_text().split('};')[0])]
assert sorted(ids)==list(range(50))
a=boot+fx
for i,x in enumerate(ids):
    if i%10==0: a+=['tapkey w'+str(10+i//10),'expect bank29 '+str(i//10)]
    a+=['tapkey w'+str(i%10),'expect raw29 '+str(x),'expect fxon 1','expect bypass 0']
    if x: a+=['tapkey w'+str(i%10),'expect fxon 0']
run('banks29',a+['turn ALGO 1','expect raw29 29','turn PRESET 1','expect bank29 1',
    'tap OCT+','expect bank29 2','tap OCT-','expect bank29 1','expect held13 0'])
run('hold29',boot+fx+['tapkey w2','tap ARP','tapkey b0','expect fav29 31','tapkey w1',
    'tapkey b0','expect raw29 31','tapkey b5','expect bypass 1','tap ENV','expect hold29 1',
    'key w0 down','wait 20','expect raw29 29','expect bypass 0','key w1 down','wait 20','expect raw29 28',
    'tapkey w11','key w0 up','wait 20','expect raw29 28','expect stack29 1','key w1 up','wait 20','expect raw29 31',
    'expect bypass 1','key w0 down','wait 20','key w1 down','wait 20','key w1 up','wait 20','expect raw29 1','tap HOME',
    'expect map29 0','expect raw29 31','expect bypass 1','key w0 up','wait 20','expect held13 0','expect stack29 0'])
drive=fixture('keys29',{'Kick.wav':wav(tone(43000)),'Perc.wav':wav(tone(18500))})
run('files29',drive+['expect index 0','tapkey b1','expect index 1','tapkey b0','expect index 0',
    'tapkey b2','wait 90','expect cue 1','shot files29.png','tapkey b3','expect region 1',
    'tap HOME','tapkey b4','expect sound28 1','tap HOME','tapkey b5','expect ram28 1',
    'tap HOME','expect index 0','expect loaded 0'])
run('folder29',fixture('dir29',{'Kit':{'A.wav':wav(tone(14000))}})+['expect folder 1',
    'tapkey b3','tap EDIT','wait 450','expect folder 1','expect region 0','expect loaded 0'])
sample=drive+['tap SEL','wait 1300','expect loaded 43000']
run('listen29',sample+fx+['tapkey w11','tapkey w0','wav listen29.wav','tapkey w15','wait 270',
    'expect voices >0','wait 1100','wavstop','expect voices 0','expect held13 0'])
assert .01<np.max(np.abs(readwav('listen29.wav')))<1
rng=random.Random(29)
a=sample+fx
for _ in range(500):
    a+=[rng.choice(['tapkey w'+str(i) for i in range(16)]+['tapkey b'+str(i) for i in range(11)]
              +['tap ENV','tap EDIT','tap GLO','tap ARP','turn ALGO 2','turn PRESET -1']),
        'expect stack29 0','expect map29 1','expect consistent 1']
run('rapid29',a+['wait 1400','expect held13 0','expect overflow13 0','expect voices 0'])
# Hold every possible effect trigger, then release in non-stack order.
chord=['b'+str(i) for i in range(5)]+['w'+str(i) for i in range(10)]
a=boot+fx+['tap ENV']
for i,k in enumerate(chord):
    a += [f'key {k} down','wait 15',f'expect stack29 {i+1}']
rng.shuffle(chord)
for i,k in enumerate(chord):
    a += [f'key {k} up','wait 15',f'expect stack29 {14-i}']
run('stack29',a+['expect raw29 0','expect held13 0','expect overflow13 0'])
run('recover29',boot+fx+['tapkey w0','tap ENV','key w2 down','wait 45','expect raw29 31',
    'stallpanel 750','key w2 up']+['key w1 down','key w1 up']*70+['wait 600',
    'expect overflow13 1','expect stack29 0','expect held13 0','expect raw29 29',
    'tapkey w4','expect stack29 0','expect raw29 29'])
run('local29',sample+['tap GLO','tapkey w7','turn K4 -1','expect local28 0','tap HOME']+fx+
    ['tapkey w15','wait 150','expect voices 0','expect held13 0'])
run('undo29',boot+piano+['tap EDIT','expect step0 60','tap ARP','tapkey b5','expect step0 0',
    'tap ARP','tapkey b6','expect step0 60','expect cursor 0','expect jump29 0'])
