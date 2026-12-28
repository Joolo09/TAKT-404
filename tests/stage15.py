# SPDX-License-Identifier: MPL-2.0
"""All-in-one rehearsal from one external break, no built-in sounds."""
from pathlib import Path
import array, subprocess, sys, wave
exec(Path('tests/dj_demo.py').read_text().split('folder({name+')[0])
# Four equal slices fit alongside the source in the four lane arenas.
hits=[sample(s,8400/44100,g)[44:] for s,g in
      [('Kick',.99),('Snare',.93),('Hat',.54),('Vox',.58)]]
pcm=b''.join(hits)
assert len(pcm)==67200
header=b'RIFF'+struct.pack('<I',36+len(pcm))+b'WAVEfmt '+struct.pack('<IHHIIHH',16,1,1,44100,88200,2,16)+b'data'+struct.pack('<I',len(pcm))
folder({'Break.wav':header+pcm})
(out/'break15.img').write_bytes(data)
lines=['wait 930','master 3770','usbdrive build/host/break15.img','tap SEL','tap SEL',
       'wait 490','tap SEL','wait 500','expect loaded 33600','tap EDIT','tap OCT-',
       'tap OCT+','wait 150','shot slices15.png']
for i in range(4):
    lines += [f'expect dest15 {i+1}',f'expect part15 {i}','tap SEL']
lines+=['tap HOME','turn PRESET 4','expect loaded 8400','turn K1 -5',
        'turn PRESET -4','expect tune 0','expect loaded 33600','expect lock15 1',
        'spin SELECT -20','wait 120','expect bpm 100','turn PRESET 4','tap SEQ']
for pad,steps in [(4,[3,10,14]),(1,[0,3,7,10,11]),(2,[4,12]),(3,[0,2,4,6,8,10,12,14])]:
    lines += [f'expect pad {pad}']+[f'tapkey w{i}' for i in steps]
    if pad==4:lines+=['turn K4 5']
    if pad!=3:lines+=['turn PRESET 1']
lines+=['tap OCT-','turn K3 8','tap HOME','wait 400','expect page 0',
        'wav beat15.wav','tap PLAY','wait 2320','key b6 down','wait 10',
        'spin SELECT 1','wait 220','shot groove15.png','wait 957',
        'key w3 down','wait 790','key w3 up','key b6 up','wait 416',
        'spin PRESET 1','wait 280','spin K1 7','wait 20','expect tune 2',
        'wait 2099','spin K1 -7','wait 1199','key b6 down','wait 298',
        'key w3 down','wait 690','key w3 up','key b6 up','wait 202','tap PLAY',
        'wait 220','wavstop','expect roll 0','expect seq 0','expect consistent 1']
path=out/'stage15.txt'
path.write_text('\n'.join(lines)+'\n')
subprocess.run([out/'takt-404_host',path,out],check=True)
with wave.open(str(out/'beat15.wav')) as w:
    assert w.getframerate()==44100 and w.getnchannels()==2
    a=array.array('h',w.readframes(w.getnframes()))
if sys.byteorder!='little':a.byteswap()
a=a[::2]
for j in range(4):assert max(map(abs,a[j*105840:(j+1)*105840]))>4000
assert 9.6<len(a)/44100<10.1 and max(map(abs,a))<29000
print('4 bars of 100 BPM at 44100 Hz. Peak',max(map(abs,a)))
