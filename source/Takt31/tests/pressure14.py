# SPDX-License-Identifier: MPL-2.0
"""Force the same polyphony reduction the board requests at >90% load."""
from pathlib import Path
import subprocess, wave, array, sys
out=Path('build/host')
start=['wait 930','master 3900','usbdrive build/host/cal.img','tap SEL','tap SEL','wait 500','turn K2 -1']
def run(name,lines):
    path=out/(name+'.txt')
    path.write_text('\n'.join(lines+['expect consistent 1'])+'\n')
    p=subprocess.run([out/'takt-404_host',path,out],stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True)
    print(name,p.stdout,flush=True)
    p.check_returncode()
def read(name):
    with wave.open(str(out/(name+'.wav'))) as w:
        assert w.getframerate()==44100 and w.getnchannels()==2
        a=array.array('h',w.readframes(w.getnframes()))
    if sys.byteorder!='little':a.byteswap()
    return a
for count in [1,2,3,4]:
    key=start+['tap SEL','wait 450','expect loaded 42000']
    for stress in [0,1]:
        name=f'pressure{count}-{stress}'
        run(name,key+['wav '+name+'.wav']+['midi TRS 90 3C 55']*count+
             ['wait 120',f'expect voices {count}','expect budget14 6']+(['pressure14'] if stress else [])+
             ['wait 200',f'expect voices {count}',f'expect budget14 {4 if stress else 6}','wait 530','wavstop',
              'wait 1850','expect budget14 6','expect voices 0'])
    a=read(f'pressure{count}-0')
    b=read(f'pressure{count}-1')
    assert a==b and max(map(abs,b))>2000
    print(count,'voices: identical PCM before and after simulated overload')
run('hold-overload',start+['tap SEL','wait 400','tapkey b0','key w0 down','wait 50','tap OCT+','key w0 up',
    'wait 80','expect hold 1','pressure14','wait 50','expect voices 1','expect hold 1','tap OCT+','wait 310',
    'expect hold 0','expect voices 0'])
pads=start[:]
for i in range(6):
    pads+=['turn SELECT 1',f'tapkey w{i}','tap SEL','wait 360','expect loaded 9500']
    if i<5:pads+=['tap SEL','wait 50']
run('six-overload',pads+sum([[f'key w{k} down','wait 9'] for k in range(6)],[])+
    ['wait 15','expect voices 6','expect padmask 63','pressure14','wait 30','expect budget14 4',
     'expect voices 4','expect padmask 60']+[f'key w{k} up' for k in range(6)]+
    ['wait 2600','expect budget14 6','expect voices 0','expect held13 0'])
