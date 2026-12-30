# SPDX-License-Identifier: MPL-2.0
"""Run after the other host tests, including dj_demo.py. Uses only synthetic samples."""
from pathlib import Path
import array, os, subprocess, wave, sys
out=Path('build/host')
def run(lines,mode=None):
    cmd=out/'audio-check.txt'
    cmd.write_text('\n'.join(lines)+'\n')
    env=dict(os.environ)
    if mode: env[mode]='1'
    p=subprocess.run([out/'takt-404_host',cmd,out],env=env,text=True,stdout=subprocess.PIPE,stderr=subprocess.STDOUT)
    if p.returncode:
        print(p.stdout[-1800:])
        p.check_returncode()
def read(name):
    with wave.open(str(out/(name+'.wav'))) as w:
        assert (w.getframerate(),w.getnchannels(),w.getsampwidth())==(44100,2,2)
        pcm=array.array('h',w.readframes(w.getnframes()))
        if sys.byteorder!='little':pcm.byteswap()
        return pcm
start=['wait 920','master 3680','usbdrive build/host/cal.img','tap SEL','tap SEL','wait 500','tap SEL',
       'wait 650','expect loaded 42000','tap EDIT','turn K4 12','tap HOME','tap FX']
def record(n,extra=[]):
    run(start+[f'spin ALGO {n}','wait 100',f'expect mfx {n}']+extra+['wait 800','wav fx.wav',
        'tapkey w0','wait 1450','wavstop','expect consistent 1'])
    return read('fx')
dry=record(0)
assert max(dry[1::2])>max(dry[0::2])
for n in range(1,50):
    a=record(n)
    # Audio callback boundaries may shift by one block with the host's UI clock.
    assert abs(len(a)-len(dry))<=1024
    peak=max(map(abs,a))
    delta=max(abs(x-y) for x,y in zip(a,dry))
    print('%02d peak %5d  delta %5d  tail %5d'%(n,peak,delta,max(map(abs,a[-9000:]))),flush=True)
    assert 20<peak<28400 and delta>10,n
    if n in (5,49):assert max(map(abs,a[-9000:]))>150
for changes in (['spin K4 -110'],['tapkey b5'],['tapkey b7'],['tap EDIT']):
    a=record(1,changes)
    # Keep the trigger at the identical frame within the callback.
    duration=1 if changes[0].startswith('spin') else 90 if 'key' in changes[0] else 80
    assert a==record(0,[f'wait {duration}']),changes
print('Mix 0, bypass, unassigned lane and latch off match dry.')
lines=start+['spin ALGO 1','tap OCT+','turn ALGO 3','tap OCT+','tap EDIT','turn K1 15',
             'tap OCT+','tap EDIT','tap OCT+','expect post 7','wav extremes.wav']
for n in range(1,50):
    if n>1:lines+=['spin ALGO 1']
    lines+=['wait 25',f'expect mfx {n}','spin K4 110','tapkey w0']
    for d in (-100,100):
        lines+=[f'spin K{i} {d}' for i in [1,2,3]]+['wait 150']
    lines+=['expect consistent 1']
lines+=['wait 900','wavstop']
run(lines)
hot=read('extremes')
print('49 programs + BUS 2 Phaser + master EQ and Comp. Peak at extremes',max(map(abs,hot)))
assert 2000<max(map(abs,hot))<28400
for mode in ('TAKT_TEST_SINGLE','TAKT_TEST_DROP'):
    run(lines,mode)
    assert read('extremes')==hot
    print(mode,'four-bus sweep matches byte for byte')
# Two bars dry/processed per 5 seconds at 96 BPM. No postprocessing.
lines=(out/'performance.txt').read_text().split('tap FX')[0].splitlines()
lines+=['tap FX','wav performance-fx.wav','tap PLAY']
elapsed=80
def at(ms,cmd,dt=1):
    global elapsed
    assert ms>=elapsed
    if ms>elapsed:lines.append('wait '+str(ms-elapsed))
    lines.extend(cmd.splitlines())
    elapsed=ms+dt
last=0
for bar,n in enumerate((0,18,20,22,6,5,28,3,1,0)):
    ms=bar*2500
    if bar:
        at(ms,f'spin ALGO {n-last}\nexpect mfx {n}')
    last=n
    at(ms+310,'tapkey w0',90)
    if n==5:
        at(ms+625,'spin K2 28')
        at(ms+1250,'spin K3 -1')
        at(ms+1700,'spin K2 6')
        at(ms+1875,'spin K3 1')
    if n==1:
        for i in range(42):
            at(ms+500+i*40,'spin K1 '+('-1' if i<18 else '1'))
at(24980,'tap PLAY',80)
at(25400,'wavstop\nexpect consistent 1',0)
run(lines)
song=read('performance-fx')
print('Performance %.2fs peak %d'%(len(song)/88200,max(map(abs,song))))
assert 25<len(song)/88200<26 and 2000<max(map(abs,song))<28400
