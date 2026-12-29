# SPDX-License-Identifier: MPL-2.0
"""Exercise the actual firmware panel, PCM cache and FAT32 writes on the host."""
import io, os, random, struct, subprocess, sys, wave, zlib
from pathlib import Path
import numpy as np

out=Path('build/host')
host=out/'takt-404_host'
kit=Path(sys.argv[1]) if len(sys.argv)>1 else Path('../Pocket90')
disk=out/'lab.img'
slow=bool(os.getenv('FM1B_HOST_USB_BLOCK_US'))
if slow: print('USB delay per command and sector, microseconds:',os.getenv('FM1B_HOST_USB_CMD_US'),os.getenv('FM1B_HOST_USB_BLOCK_US'))
def fixture(samples,hz=44100,full=False):
    ns={}
    exec(Path("tests/fixture.py").read_text().split("tree=")[0],ns)
    if type(samples)==dict: files=samples
    else:
        blob=io.BytesIO()
        with wave.open(blob,'wb') as f:
            f.setparams((1,2,hz,0,'NONE',''))
            f.writeframes(samples.astype('<i2').tobytes())
        files={'Source.wav':blob.getvalue()}
    ns['folder'](files)
    if full:
        for i in range(ns['next_c']+10,70000):
            ns['put'](ns['fat']+4*i,'I',0xffffff7)
    with disk.open('wb') as f:
        f.write(ns['data'][:ns['start']+512*ns['next_c']])
        f.truncate(len(ns['data']))
def run(name,actions):
    p=out/(name+'.txt')
    if slow:
        # Project I/O and initial loading are synchronous. Leave enough
        # simulated time for every packet before checking the next screen.
        actions=[{'wait 1600':'wait 5200','wait 1800':'wait 8500','wait 500':'wait 1350'}.get(a,a) for a in actions]
    p.write_text('\n'.join(actions+['expect consistent 1','']))
    result=subprocess.run([host,p,out],capture_output=True,text=True,timeout=90)
    (out/(name+'.log')).write_text(result.stdout+result.stderr)
    bad=[line for line in result.stdout.splitlines() if 'FAIL' in line]
    assert not result.returncode and not bad,(name,bad[:10],result.stderr[-600:])
    print(name,result.stdout.count('  ok '),'checks passed',flush=True)
def extract(i,hz=44100):
    data=disk.read_bytes()
    pos=data.index(('PAD%03d  WAV'%i).encode())
    c,n=struct.unpack_from('<HI',data,pos+26)
    p=bytearray()
    while 2<=c<70000:
        assert len(p)<n
        a=(582+c-2)*512
        p+=data[a:a+512]
        c=struct.unpack_from('<I',data,32*512+4*c)[0]
    assert c>=0xffffff8 and len(p)>=n
    with wave.open(io.BytesIO(p[:n])) as f:
        assert (f.getframerate(),f.getsampwidth(),f.getnchannels())==(hz,2,1)
        assert n==44+2*f.getnframes()
        return np.frombuffer(f.readframes(f.getnframes()),'<i2')
def checkcrc(x):
    return 'expect checksum '+str(zlib.crc32(x.astype('<i2').tobytes())&0x7fffffff)
def tone(n,hz=44100,f=441):
    return np.rint(32760*np.sin(np.arange(n)*2*np.pi*f/hz)).astype('<i2')
def checkpitch(x,hz=44100,f=441):
    p=x.astype(float)
    spec=abs(np.fft.rfft(p*np.hanning(len(p)),hz*10))
    peak=np.argmax(spec)/10
    rms=np.std(p)/32768.
    print('WSOLA',len(x),'frames',hz,'Hz. Peak',peak,'Hz. RMS',round(rms,4))
    assert abs(peak-f)<1.5 and .30<rms<.85 and max(abs(p))<32767
boot=['wait 920','master 2590','usbdrive build/host/lab.img','tap SEL','tap SEL','wait 500']
load=boot+['tap SEL','wait 500']
chop=load+['tap EDIT','tap OCT+','expect parts15 4']
lab=chop+['tap LFO','expect lab27 1','expect dst27 1']
save=['tap SAVE','expect confirm 1','tap SAVE','wait 3000','expect saving27 0','expect confirm 0']
x=tone(42000)
fixture(x)
run('export27',lab+['expect frames27 42000',checkcrc(x),'tap GLO','shot help27.png','tap GLO',
    'tap REC','expect dry27 1','tap PLAY','expect ready27 1','expect cue 1',
    'tap SAVE','turn K1 1','expect confirm 0','tap OCT-']+save+['tap FX']+save+
    ['tap FX','turn K1 10','expect frames27 63000']+save+
    ['turn K1 -20','expect frames27 21000']+save+
    ['turn K1 30','expect frames27 84000']+save+
    ['tap OCT-','turn ALGO 1','expect grid27 8','expect frames27 44100',
    'turn K2 4','turn K3 12','turn K4 29','tap FX','tap PLAY','expect cue 1',
    'wait 220','shot lab27.png','wait 1000','expect cue 0','shot hold27.png']+save+
    ['expect pads27 1',checkcrc(x),'tap SEL','expect lab27 0','expect pad 1',
    'expect loaded 44100','expect rate 44100','expect pads27 2',
    'turn PRESET -1',checkcrc(x),'turn PRESET 1','tap SAVE','wait 500',
    'tap SAVE','wait 1600','expect presult 2','tap HOME','turn PRESET -1',
    'tap SAVE','wait 500','tap SEL','tap SEL','wait 1600','expect presult 3',
    'expect pads27 2','expect pad 1','expect loaded 44100','turn PRESET -1',checkcrc(x)])
assert np.array_equal(extract(1),x) and np.array_equal(extract(2),x[::-1])
for i,n in [(3,63000),(4,21000),(5,84000),(6,44100)]:
    y=extract(i)
    assert len(y)==n
    checkpitch(y)
assert y[0]==y[-1]==0 and max(abs(y))==23198
assert np.std(y[:100])<1500 and np.std(y[-100:])<500
assert b'PAD007  WAV' not in disk.read_bytes()
print('WAV identity, reverse, 8/16 beat fit, -3 dB peak, both fades, project save/reload OK')
fixture(x)
run('reload27',lab+['tap FX']+save+['tap HOME','tap SEL','wait 500','expect count 2',
    'turn SELECT 1','tap SEL','wait 500','expect count 1','turn PRESET 1','tap SEL',
    'wait 1350','expect pad 1',checkcrc(x[::-1]),'turn PRESET -1',checkcrc(x)])
fixture(x)
run('cancel27',lab+['turn K1 20','tap SAVE','tap SAVE','expect saving27 1',
    'tap SEL','spin K1 -5','tapkey w1','shot write27.png','tap HOME','wait 850',
    'expect saving27 0','expect lab27 1','expect pads27 1','expect frames27 84000',checkcrc(x)])
assert b'PAD001  WAV' not in disk.read_bytes() and b'PAD001  TMP' not in disk.read_bytes()
run('decimate27',lab+['turn K1 20','expect factor27 2','tap PLAY','expect ready27 1',
    'tap SEL','expect confirm 1','turn K1 -1','expect confirm 0','turn K1 1',
    'tap SEL','tap SEL','expect pad 1','expect rate 22050','expect loaded 42000',
    'turn PRESET -1',checkcrc(x),'turn PRESET 1','tap EDIT','tap OCT+','tap LFO']+save)
y=extract(1,22050)
assert len(y)==42000
checkpitch(y[100:-100],22050)
run('chop27',chop+['shot chop27.png','turn ALGO 2','tap SEQ','tap SEQ','expect pads27 1',
    'turn ALGO -2','tap SEQ','expect confirm 1','tapkey w2','expect confirm 0',
    'tap OCT-','turn K1 3','expect parts15 7','turn K3 3','tap SEQ','tap SEQ',
    'expect parts15 0','expect pads27 8','expect pad 1','expect group 3',checkcrc(x[:6000]),
    'turn PRESET 3','expect loaded 0','turn PRESET 1',checkcrc(x[18000:24000]),
    'turn PRESET 4',checkcrc(x[36000:]),'turn PRESET -9',checkcrc(x)])
run('locked27',load+['tap EDIT','tap OCT-','expect lock15 1','tap OCT+','tap LFO',
    'turn PRESET -1','tap SEL','expect pads27 1','expect lab27 1','tapkey w2',
    'expect src27 10500','turn PRESET 1','tap SEL','expect pad 1',checkcrc(x[21000:31500]),
    'turn PRESET -1','expect lock15 1',checkcrc(x)])
run('tap27',['wait 920','tap OCT-','tap PLAY','wait 520','tap PLAY','expect bpm 100',
    'tap PLAY','expect bpm 100','wait 440','tap PLAY','expect bpm 100','shot tap27.png',
    'wait 1800','tap PLAY','expect bpm 100','wait 320','tap PLAY','expect bpm 150',
    'wait 420','tap PLAY','expect bpm 133','tap OCT-','turn SELECT 1','expect bpm 134'])
run('unplug27',lab+['tap PLAY','expect cue 1','usbdrive out','wait 600','tap PLAY',
    'expect cue 1','tap SAVE','tap SAVE','expect confirm 0','tap EDIT','expect cue 0',
    'expect parts15 4','tap HOME','expect page 0',checkcrc(x)])
fixture(x)
run('detach27',lab+['turn K1 20','tap SAVE','tap SAVE','expect saving27 1',
    'usbdrive out','wait 500','expect saving27 0','expect lab27 1','expect pads27 1',
    'tap PLAY','expect cue 1','tap HOME',checkcrc(x)])
assert b'PAD001  WAV' not in disk.read_bytes()
fixture(x,full=True)
run('full27',lab+save+['expect pads27 1',checkcrc(x),'expect lab27 1'])
assert b'PAD001  WAV' not in disk.read_bytes()
z=np.r_[np.zeros(1000),np.full(2000,-32768),np.zeros(1500)].astype('<i2')
fixture(z)
run('trim27',lab+['tap ENV','expect src27 2176','turn K2 5']+save+
    ['tap ENV','expect src27 4500','tap OCT+','expect src27 1125','tap HOME',checkcrc(z)])
a=extract(1)
assert len(a)==2176 and a[88]==-29204 and a[2087]==-29204 and np.count_nonzero(a)==2000
z=np.zeros(256,dtype='<i2')
fixture(z)
run('minimum27',load+['tap EDIT','tap OCT+','tap LFO','tap ENV','turn K2 5',
    'turn K1 -10','tap PLAY','expect ready27 0','tap SEL','expect pads27 1',
    'turn K1 30','tap PLAY','expect ready27 1','tap SEL','expect loaded 512'])
# Non-power-of-two slicing right up to the last free pad.
short=tone(13500)
fixture(short)
run('fifteen27',chop+['turn ALGO 2','tap OCT-','turn K1 -1','expect parts15 15',
    'tap SEQ','tap SEQ','expect pads27 16','turn PRESET 14',checkcrc(short[-900:]),
    'turn PRESET 1',checkcrc(short)])
for f in [39,55,110,220,440,523,880,2111]:
    fixture(tone(44100,44100,f))
    run('frequency27',lab+['turn K1 10']+save+['turn K1 -20']+save)
    for i in [1,2]: checkpitch(extract(i),44100,f)
fixture(tone(15001,32000,329),32000)
run('odd27',lab+['turn SELECT 27','expect frames27 19051']+save)
checkpitch(extract(1,32000),32000,329)
files={p.name:p.read_bytes() for p in sorted((kit/'WAV').glob('*.wav'),reverse=True)}
assert len(files)==16
fixture(files)
run('kit27',boot+['tap FX','tap FX','wait 1800','expect pads27 16','tap EDIT','tap OCT+',
    'tap SEQ','tap SEQ','expect pads27 16','tap LFO','tap OCT+','turn K2 3','turn K4 20',
    'tap PLAY','wait 120','shot drum27.png','expect ready27 1','tap SEL','expect lab27 1']+
    save+['expect pads27 16','tap HOME','expect loaded 17199'])
assert len(extract(1,44100))==17199//4
fixture(x)
r=random.Random(27404)
p=lab.copy()
for i in range(600):
    if i%2: p+=['spin '+r.choice('ALGO PRESET SELECT K1 K2 K3 K4'.split())+' '+str(r.choice([-1024,-1,1,1024])),'wait 25']
    elif i%4: p+=['tap '+r.choice('REC PLAY ENV FX OCT+ OCT- GLO'.split())]
    else: p+=['tapkey w'+str(r.randrange(4))]
    p+=['expect lab27 1','expect consistent 1']
run('stress27',p+['tap HOME','expect held13 0','expect overflow13 0','expect pads27 1',checkcrc(x)])
print('PASS: sample lab, tap tempo, chop all, USB export, 16-pad kit and 600 random actions')
