# SPDX-License-Identifier: MPL-2.0
"""Make a musical simulator fixture and a repeatable, timed DJ performance.
All audio in the resulting recording goes through the firmware's mixer."""
from pathlib import Path
import math,random,subprocess
exec(Path("tests/fixture.py").read_text().split("tree=")[0])
rng=random.Random(4049)
pi=math.pi
def sample(name,seconds,peak):
    n=int(44100*seconds)
    z=[]; phase=0; last=0
    for i in range(n):
        t=i/44100
        noise=rng.uniform(-1,1)
        high=noise-last;last=noise
        if name=='Vox':
            f=147+9*math.sin(5.5*t)+4*math.sin(37*t)-21*t
            phase+=f/44100
            # A voiced saw with three moving vowel formants.
            a=0
            for k in range(1,30):
                weight=sum(g*math.exp(-((f*k-center)/width)**2) for center,width,g in
                           [(710+110*math.sin(12*t),125,1),(1240+210*math.cos(10*t),145,.72),(2450,300,.32)])
                a+=math.sin(2*pi*k*phase+0.12*k*k)*(weight+.4/k)
            a=math.tanh(.91*a+.05*noise)*(.83+.12*math.sin(t*21))
        elif name=='Kick':
            a=math.tanh(1.6*math.sin(2*pi*(53*t+2.7*(1-math.exp(-56*t))))*math.exp(-9*t))
            a+=.29*noise*math.exp(-450*t)
        elif name=='Snare':
            a=.57*math.sin(2*pi*193*t)*math.exp(-26*t)+noise*math.exp(-16*t)
            a+=.26*high*math.exp(-36*t)
        else:
            a=(high+.25*math.sin(2*pi*8547*t))*math.exp(-48*t)
        z.append(a*min(1,i/32,(n-i)/140))
    scale=peak*32760/max(map(abs,z))
    pcm=b''.join(struct.pack('<h',round(v*scale)) for v in z)
    return b'RIFF'+struct.pack('<I',36+len(pcm))+b'WAVEfmt '+struct.pack('<IHHIIHH',16,1,1,44100,88200,2,16)+b'data'+struct.pack('<I',len(pcm))+pcm
folder({name+'.wav':sample(name,secs,g) for name,secs,g in
        [('Vox',.92,.76),('Kick',.39,1),('Snare',.28,1),('Hat',.135,.66)]})
(out/'performance.img').write_bytes(data)
lines=['wait 930','master 4030','usbdrive build/host/performance.img','tap SEL','tap SEL','wait 500','turn K2 -1','tap SEL','wait 450']
for i in range(1,4):
    lines+=['tap SEL','turn SELECT 1',f'tapkey w{i}','tap SEL','wait 450',f'expect pad {i}']
lines+=['spin SELECT -24','wait 50','expect bpm 96','tap SEQ']
for row,steps in [(3,[0,2,4,6,7,8,10,12,14,15]),(2,[4,12]),(1,[0,3,6,10,11])]:
    lines += [f'expect slot {row}']+[f'tapkey w{i}' for i in steps]+['turn PRESET -1']
lines+=['tap HOME','expect pad 0','wait 650','tap FX','tap FX','turn K2 1',
        'turn K4 -10','wait 300','expect dj 1','wav performance.wav','tap PLAY']
events=[]
def at(ms,action,dt=2):
    events.append((round(ms),action,dt))
def scratch(ms,seq,interval=39.0625):
    for i,d in enumerate(seq):
        if d: at(ms+i*interval,'spin SELECT '+str(d),1)
at(1250,'tapkey w0',90)
at(1875,'tapkey b0',90)
scratch(2500,[2,1,-3,-1,2,1,-2,-1]*2)
at(3125,'key b3 down')
scratch(3129,[3,1,-3,-1,2,1,-2,-2])
at(3203,'key b3 up')
at(3359,'key b3 down')
at(3440,'key b3 up')
scratch(3450,[2,1,-1,-1])
at(3750,'tapkey w0',90)
at(4062,'key b2 down')
at(4690,'key b2 up')
at(4700,'tapkey b0',90)
scratch(5000,[-3,-1,3,1,0,0,0,0,2,-2,3,-2,0,0,0,0]*2)
at(6250,'tapkey b1',90)
at(6960,'tapkey w0',90)
at(7350,'tapkey b4',90)
scratch(7500,[2,1,1,-3,2,-2,2,-2]*2)
at(8140,'tapkey w0',90)
at(8438,'key b2 down')
at(8750,'spin ALGO 1',1)
at(9062,'spin ALGO 1',1)
at(9375,'key b2 up')
at(9390,'tapkey b0',90)
scratch(10000,[3,-3,2,-2,2,1,-2,-1,2,-3,0,0,2,-2,0,0]*2)
at(11250,'tapkey w0',90)
at(11875,'tapkey b1',90)
at(12490,'tap PLAY',80)
at(12800,'wavstop',0)
elapsed=80
for ms,action,dt in sorted(events):
    assert ms>=elapsed,(ms,action,elapsed)
    if ms>elapsed: lines.append('wait '+str(ms-elapsed))
    if action:lines.append(action)
    elapsed=ms+dt
lines+=['expect seq 0','expect consistent 1','tap HOME','expect bpm 96','expect tune 0']
p=out/'performance.txt'
p.write_text('\n'.join(lines)+'\n')
subprocess.run([out/'takt-404_host',p,out],check=True)
