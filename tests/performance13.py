# SPDX-License-Identifier: MPL-2.0
"""Run after fixture.py and seq_audio.py, from the app directory."""
from pathlib import Path
import array, subprocess, sys, wave
out=Path('build/host')
start=['wait 930','master 3900','usbdrive build/host/cal.img','tap SEL','tap SEL','wait 500','tap SEL','wait 650','expect loaded 42000']
def run(name,lines):
    f=out/(name+'.txt')
    f.write_text('\n'.join(lines+['expect pending13 0','expect held13 0','expect queuefull13 0','expect consistent 1'])+'\n')
    p=subprocess.run([out/'takt-404_host',f,out],text=True,stdout=subprocess.PIPE,stderr=subprocess.STDOUT)
    print(name,p.stdout[-1200:],flush=True)
    assert p.returncode==0 and not any(x in p.stdout for x in ('FAIL','Sanitizer','runtime error:'))
def hit(k,ms=8,gap=8):
    return [f'key {k} down']+([f'wait {ms-2}'] if ms>2 else [])+[f'key {k} up']+([f'wait {gap-2}'] if gap>2 else [])
def counts(n):
    return ['wait 120',f'expect downs13 {n}',f'expect ups13 {n}',f'expect attacks13 {n}','expect overflow13 0']
run('allkeys',start+['tap HOME','expect layout 1']+sum([hit(n) for n in range(27)],[])*25+counts(675))
run('repeats',start+hit('w0')*250+hit('w0',2)*250+counts(500))
run('brief-lifts',start+hit('w0',8,2)*100+counts(100))
run('change-mode',start+['tapkey b1','tapkey w0','expect voices 1','tapkey b3','tapkey w0','expect attacks13 2','expect voices 1'])
run('delayed',start+['stallpanel 220']+hit('w0')*12+['expect pending13 24']+counts(12))
run('recovery',start+['tapkey b0','key w0 down','wait 50','expect voices 1','stallpanel 750','key w0 up']+hit('w1',2)*70+
    ['wait 550','expect overflow13 1','expect voices 0','expect held13 0','tapkey w0','wait 450','expect attacks13 2','expect voices 0'])
run('steps-fast',start+['tap SEQ']+hit('w0',2)*25+['expect step0 60']+hit('w0',2)+['wait 100','expect step0 0','expect downs13 26','expect ups13 26'])
settings=['tap GLO']*3
run('feedback',start+['expect light13 2']+settings+['turn K3 -1','tap HOME','expect light13 1','leds','expect bright13 0',
    'midi TRS 99 24 7F','wait 25','leds','expect bright13 1','wait 130','expect bright13 0','tapkey b7','leds','expect bright13 131072',
    'tapkey b7','tapkey b5','expect bright13 8192','tapkey b5','key b6 down','wait 30','expect bright13 32768','key b6 up','wait 40','expect bright13 0',
    'tap SEQ','tapkey w4','leds','expect bright13 128','turn SELECT 1','wait 15','expect medium13 128','tap HOME']+settings+['turn K3 -1','tap HOME','tapkey w0','leds','expect light13 0','expect bright13 0','expect medium13 0','expect dim13 0'])
run('idle',['wait 10000','expect ledWrites13 <32','expect draws13 <300'])
short=[l.replace('cal.img','ticks.img').replace('loaded 42000','loaded 880') for l in start]
for gate in (0,1):
    run('physical-audio',short+(['tapkey b0'] if gate else [])+['wav hits.wav']+hit('w0',2,38)*40+['wait 200','wavstop','expect attacks13 40','expect voices 0'])
    with wave.open(str(out/'hits.wav')) as w:
        assert w.getframerate()==44100 and w.getnchannels()==2
        a=array.array('h',w.readframes(w.getnframes()))
    if sys.byteorder!='little':a.byteswap()
    y=a[::2]
    starts=[]
    for i,x in enumerate(y):
        if abs(x)>150 and (not starts or i-starts[-1]>1200):starts.append(i)
    print('Gate' if gate else 'Shot','hits:',len(starts),'peak:',max(map(abs,a)),'first onset:',starts[:1],flush=True)
    assert len(starts)==40 and max(map(abs,a))<28400 and max(map(abs,y[-3000:]))<=1
    assert max(abs(j-i-1764) for i,j in zip(starts,starts[1:]))<=129
