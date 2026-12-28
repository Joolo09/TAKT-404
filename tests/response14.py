# SPDX-License-Identifier: MPL-2.0
"""Run from the app directory. Optionally pass the Alpha 13 host for comparison."""
from pathlib import Path
import array, os, sys, wave, subprocess
out=Path('build/host')
host=out/'takt-404_host'
def run(exe,name,lines,slow=0):
    path=out/(name+'.txt')
    path.write_text('\n'.join(lines+['expect consistent 1'])+'\n')
    env=dict(os.environ,FM1B_HOST_USB_BLOCK_US=str(slow),FM1B_HOST_USB_CMD_US=str(1500 if slow else 0))
    p=subprocess.run([exe,path,out],env=env,text=True,stdout=subprocess.PIPE,stderr=subprocess.STDOUT)
    if p.returncode:print(p.stdout,flush=True)
    p.check_returncode()
    with wave.open(str(out/(name+'.wav'))) as w:
        assert w.getframerate()==44100 and w.getnchannels()==2
        y=array.array('h',w.readframes(w.getnframes()))
    if sys.byteorder!='little':y.byteswap()
    x=y[::2]
    first=next(i for i,v in enumerate(x) if abs(v)>100)
    print(name,'onset',first,'samples, %.2f ms'%(first/44.1),flush=True)
    return first,x
def trial(exe,tag):
    start=['wait 930','master 3900','usbdrive build/host/cut.img','tap SEL','tap SEL','wait 400','spin SELECT 3','wait 700']
    m=[]
    for slow in [0,2500,6000]:
        name=tag+'-cue-'+str(slow)
        lines=start+['wav '+name+'.wav','spin SELECT -2','wait 6400','wavstop']
        if tag=='current':lines+=['expect stalls14 0','expect cue 0','expect cue_open 0']
        first,x=run(exe,name,lines,slow)
        m.append(first)
        for i in range(first+100,first+87900,128):
            assert max(map(abs,x[i:i+128]))>2000,(slow,i)
        assert max(map(abs,x[first+88500:]))<20
    key=['wait 930','master 3900','usbdrive build/host/cal.img','tap SEL','tap SEL','wait 500','tap SEL','wait 600']
    for mode,extra in [('Pads',[]),('Keys',['tap HOME']),('FX',['tap FX']),('Live',['tap SEQ','tap OCT-'])]:
        name=tag+'-'+mode
        first,x=run(exe,name,key+extra+['wait 100','wav '+name+'.wav','tapkey w0','wait 250','wavstop'])
        assert first<550
        m.append(first)
    return m
if len(sys.argv)>1: old=trial(Path(sys.argv[1]),'alpha13')
new=trial(host,'current')
if len(sys.argv)>1:
    assert all(n<o for n,o in zip(new,old)),(old,new)
    print('Saved frames per mode',[o-n for o,n in zip(old,new)])
assert new[0]<44100*.14 and new[1]<44100*.35
