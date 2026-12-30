# SPDX-License-Identifier: MPL-2.0
"""A/B the same quiet test tone at fixed master volume. Run from app directory."""
from pathlib import Path
import math,sys,subprocess,array,wave,os
exec(Path("tests/fixture.py").read_text().split("tree=")[0])
pcm=b''.join(struct.pack('<h',round(4096*math.sin(2*math.pi*i/100))) for i in range(42000))
folder({'Tone.wav':wav(42000,44100)[:44]+pcm})
(out/'level17.img').write_bytes(data)
exec('def samples('+Path('tests/seq_audio.py').read_text().split('def samples(')[1].split('def attacks')[0])
def check(lines,host=out/'takt-404_host'):
    script=out/'workflow17.txt'
    script.write_text('\n'.join(lines)+'\n')
    p=subprocess.run([host,script,out],text=True,stdout=subprocess.PIPE,stderr=subprocess.STDOUT)
    if p.returncode: print(p.stdout[-1200:])
    p.check_returncode()
mount=['wait 930','master 4096','usbdrive build/host/level17.img']
load=mount+['tap SEL','tap SEL','wait 300','wav cue17.wav','wait 340','wavstop',
            'wait 800','tap SEL','wait 510','expect loaded 42000']
def measure(host):
    check(load+['wav pad17.wav','tapkey w0','wait 470','wavstop'],host)
    def db(file):
        a=samples(file)[4410:13210]
        return 10*math.log10(sum(x*x for x in a)/len(a)/32768**2)
    result=[db(f) for f in ('pad17','cue17')]
    print(host,'RMS pad, preview (dBFS)',result,flush=True)
    return result
old=measure(sys.argv[1])
current=measure(out/'takt-404_host')
assert abs(current[0]-old[0]-6)<.04 and abs(current[1]-old[1]-9)<.04
assert abs(current[0]-current[1])<1
check(load+['turn K4 -100','expect level 0','wait 500','wav zero17.wav','tapkey w0','wait 370','wavstop',
            'tap SEL','turn K3 -100','expect previewGain 0','wait 450','wav off17.wav','wait 320','wavstop'])
for file in ('zero17','off17'):assert max(map(abs,samples(file)))<=1
print('Pad level 0 and cue 0 silent')
setup=['tap SEQ','turn K2 1','expect bars 2','tapkey w0','tapkey w5','tap ENV','expect view 4',
       'tapkey w0','expect hit12 60','turn K1 -8','turn K2 3','turn K4 2','tapkey w0','expect hit12 62',
       'expect vel12 95','expect tick12 3','wait 140','shot step17.png','tap EDIT','expect hit12 0',
       'turn K2 5','expect hit12 0','tapkey b5','expect hit12 62','tap SEQ','expect view 0',
       'tap PLAY','tap GLO','expect setup17 1','expect seq 1','expect boost17 6','expect cue17 9',
       'turn ALGO 1','turn SELECT 1','tap EDIT','turn K3 -4','turn K4 2','expect length17 12',
       'wait 130','shot setup17.png','tapkey w0','expect hit12 62','expect seq 1',
       'turn PRESET 1','tap EDIT','turn SELECT 1','tap EDIT','expect options17 15','tap GLO',
       'expect setup17 0','expect view 0','tap PLAY','expect seq 0','turn K3 -4','turn SELECT -1',
       'expect bar 1','expect cursor 11','expect options17 14','tap EDIT','expect cursor 0',
       'expect consistent 1']
check(load+setup)
print('Step selection / edit / undo / setup while playing / wrap and next OK')
check(load+['tap SEQ','turn K2 1','tap GLO','turn ALGO 1','tap SEL','tap PLAY','wait 2130',
            'expect playingBar 1','expect bar 1','turn K3 -1','expect options17 0','wait 340','expect bar 0',
            'tap PLAY','tap OCT-','tap REC','wait 140','tap GLO','expect rec 1','tapkey w0',
            'tap SEQ','expect view 1','expect rec 1','expect used12 0','tap PLAY','expect consistent 1'])
print('Follow, manual takeover and non-recording audition OK')
settings=['expect boost17 3','expect cue17 0','expect options17 13','expect length17 10','expect loaded 42000']
check(load+['tap SEQ','tap GLO','turn K1 15','expect boost17 9','turn K1 -2','turn K2 -6','tap EDIT',
            'turn SELECT 2','tap EDIT','turn SELECT 1','tap EDIT','turn K3 -6','tap HOME','expect setup17 0']+
            settings+['tap SAVE','tap SAVE','wait 1900','expect presult 2','flash_dump out:flash17.bin'])
check(['flash_load out:flash17.bin','reboot','wait 930']+settings)
check(mount+['tap SAVE','turn K1 1','wait 850','tap SEL','wait 950','expect presult 3']+settings)
print('Flash and USB settings round trip OK')
# Include the seek and wrap paths at both ends of a project, plus edits during PLAY.
import random
r=random.Random(170404)
actions=['tap GLO','tap ENV','tap EDIT','tap PLAY','tap REC','tap OCT-','tap OCT+','tapkey b5','tapkey b6',
         'tapkey w0','tapkey w15','tapkey b10','tapkey b4','tapkey w8','tapkey w4','tapkey b7']
sequence=load+['tap SEQ','turn K2 15','tap GLO','turn SELECT 3','tap EDIT','tap GLO','turn SELECT -1',
               'expect bar 15','expect cursor 15','turn SELECT 1','expect bar 0','expect cursor 0']
for i in range(1600):
    if i%50==0:
        sequence+=['tap HOME','tap SEQ','tap GLO','expect setup17 1']
    role=r.choice(('K1','K2','K3','K4','SELECT','PRESET','ALGO'))
    cmd=f'spin {role} {r.choice((-70,-1,1,16,70))}' if r.randrange(2) else r.choice(actions)
    sequence+=[cmd,'expect consistent 1']
check(sequence)
print('1600 mixed sequencer and settings gestures OK')
