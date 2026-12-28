# SPDX-License-Identifier: MPL-2.0
"""Alpha 16. From the app folder. Uses disposable disks and the host audio output."""
from pathlib import Path
import zlib,struct,shutil
exec(Path('tests/seq_audio.py').read_text().split('times=init+')[0])
bank=out/'restore16.img'
shutil.copyfile(out/'cal.img',bank)
load=['wait 930','master 3900','usbdrive build/host/restore16.img','tap SEL','tap SEL',
      'wait 490','tap SEL','wait 500','expect loaded 42000']
run('create-revisions',load+['turn SELECT -8','tap SAVE','tap SAVE','wait 1700','expect presult 2',
    'turn SELECT 21','turn K1 7','tap SAVE','tap SAVE','tap SAVE','wait 1700','expect presult 2'])
mount=['wait 920','usbdrive build/host/restore16.img','tap SAVE','turn K1 1','wait 850',
       'expect pair16 1','expect savedbpm16 133','tap OCT-','expect previous16 1','expect savedbpm16 112']
before=bank.read_bytes()
run('read-older',mount+['wait 250','shot backup16.png','tap EDIT','expect pnaming 0','tap SAVE',
    'expect manager 1','expect pconfirm 0','tap OCT+','expect previous16 0','expect savedbpm16 133',
    'tap OCT-','tap SEL','wait 950','expect presult 4','expect tune 0','expect bpm 112',
    'expect loaded 42000','expect consistent 1'])
assert before==bank.read_bytes()
run('dirty-older',load+['tap SAVE','tap OCT-','tap SEL','expect pconfirm 2','wait 3700',
    'expect pconfirm 0','tap SEL','expect pconfirm 2','tap SEL','wait 800','expect bpm 112',
    'expect manager 0','expect presult 4','expect consistent 1'])
assert before==bank.read_bytes()
pos=next(i for i in range(0,len(before),512) if before[i+4:i+8]==b'TKP1' and struct.unpack_from('<I',before,i+16)[0]==1)
bad=bytearray(before)
bad[pos+4096+99]^=7
bank.write_bytes(bad)
run('damaged-older',mount+['tap SEL','wait 750','expect presult 6','expect manager 1',
    'expect loaded 0','expect bpm 120','tap OCT+','tap SEL','wait 800','expect presult 3',
    'expect loaded 42000','expect tune 7','expect bpm 133','expect consistent 1'])
assert bad==bank.read_bytes()
# Test every interior marker, including one above frame 32767.
exec(Path("tests/fixture.py").read_text().split("tree=")[0])
n=44000
pcm=bytearray(2*n)
edges=[0,9800,23300,33700,n]
for k,frame in enumerate(edges[:-1]):
    for i in range(3300):
        v=(1 if (i//39)%2 else -1)*(20000-6*i)
        struct.pack_into('<h',pcm,(frame+i)*2,v)
folder({'Swing.wav':wav(n,44100)[:44]+pcm})
(out/'snap16.img').write_bytes(data)
start=['wait 940','master 3900','usbdrive build/host/snap16.img','tap SEL','tap SEL',
       'wait 500','tap SEL','wait 500','expect loaded 44000','tap EDIT','tap OCT+']
checks=start+['expect right16 11000','tap FX','expect edges16 1','expect right16 9800',
   'tapkey w1','expect left16 9800','expect right16 23300','wait 320','shot markers16.png',
   'turn K1 2','turn ALGO -1','expect left16 9887','turn K2 -2','turn ALGO 1',
   'expect right16 23213','tapkey w0','expect right16 9887','tapkey w2','expect left16 23213',
   'tapkey w3','expect left16 33700','expect right16 44000','wait 35','expect voices 1',
   'wait 480','expect voices 0','tap REC','expect edges16 0','expect left16 33000',
   'tap FX','tapkey w1','turn K1 2','turn ALGO -1','turn K2 -2','turn ALGO 1','tap SEL',
   'tap HOME','turn PRESET 1','expect loaded 13326',
   f'expect checksum {zlib.crc32(pcm[9887*2:23213*2])&0x7fffffff}','expect consistent 1']
run('snap-verify',checks)
run('marker-limits',start+['tap ENV','spin K1 1024','wait 80','expect left16 10744',
    'spin K2 -1024','wait 80','expect right16 11000','expect consistent 1',
    'tap ENV','turn ALGO 2','tap FX','expect parts15 16','expect consistent 1',
    'tapkey w15','spin K2 1024','wait 70','expect right16 44000','expect consistent 1'])
# With REC and the first key received in one batch, one live note and
# one replay on each later pass. A 160 ms simulated panel stall is deliberate.
lines=init[:-1]+['wav first-loop16.wav','stallpanel 160','press REC','wait 12','release REC',
    'key w0 down','wait 15','key w0 up','wait 200','tap REC','expect step0 60',
    'wait 4040','tap PLAY','wavstop','expect attacks13 3','expect consistent 1']
run('first-loop16',lines)
onsets=attacks(samples('first-loop16'))
print('REC cluster hit, two following loops',onsets)
assert len(onsets)==3 and max(abs(onsets[i]-onsets[i-1]-88200) for i in (1,2))<=2
# Keep the original pulse train during load, including drive errors.
live=['wait 930','master 3900','usbdrive build/host/cal.img','tap SEL','tap SEL','wait 450',
      'turn K2 -1','turn SELECT 1','tap SEL','wait 580','expect loaded 9500',
      'tap SEQ','tapkey w0','tapkey w4','tapkey w8','tapkey w12','tap HOME','wait 350',
      'wav hot16.wav','tap PLAY','wait 200','tap SEL','wait 250',
      'tap SEL','tap SEL','expect page 10','expect seq 1','expect loaded 9500',
      'turn SELECT -1','tapkey w1','tap SEL','wait 1000','expect seq 1','expect consistent 1']
os.environ.update(FM1B_HOST_USB_BLOCK_US='2500',FM1B_HOST_USB_CMD_US='1500')
for test in (None,'TAKT_TEST_READ_ERROR'):
    expected=['expect page 10','tap HOME','turn PRESET 1','expect loaded 0'] if test else ['expect page 0','expect pad 1','expect loaded 42000']
    run('hot16',live+expected+['wait 750','wavstop','tap PLAY','turn PRESET -1','expect checksum 1308617023','expect consistent 1'],test)
    x=samples('hot16')
    starts=[]
    for i,y in enumerate(x):
        if abs(y)>150 and (not starts or i-starts[-1]>19600): starts.append(i)
    print('USB live load onsets',starts,flush=True)
    assert len(starts)>=6 and all(abs(t-starts[0]-i*22050)<=2 for i,t in enumerate(starts))
print('All Alpha 16 regressions passed')
