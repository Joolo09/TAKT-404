# SPDX-License-Identifier: MPL-2.0
"""Compare each stem with independently soloed exports using the panel API."""
from pathlib import Path
import io, os, wave, struct, subprocess, sys
import numpy as np
out=Path('build/host')
host=out/'takt-404_host'
disk=out/'stems.img'
kit=Path(sys.argv[1]) if len(sys.argv)>1 else Path('../Pocket90')
project=(kit/'TAKT404/P30A.TKT').read_bytes()
def run(name,steps,limit=0):
    ns={}
    exec(Path("tests/fixture.py").read_text().split("tree=")[0],ns)
    ns['folder']({'TAKT404':{'P30A.TKT':project}})
    if limit:
        for i in range(ns['next_c']+limit,70000):
            ns['put'](ns['fat']+4*i,'I',0xffffff7)
    with disk.open('wb') as f:
        f.write(ns['data'][:ns['start']+512*ns['next_c']])
        f.truncate(len(ns['data']))
    script=Path('tests/export24.txt').read_text().split('tap PLAY')[0].replace('out.img','stems.img')
    p=out/(name+'.txt')
    p.write_text(script+'tap HOME\nexpect mute 0\n'+
                 '\n'.join(steps+['expect seq 0','expect consistent 1','']))
    if os.getenv("FM1B_HOST_USB_BLOCK_US"):
        p.write_text(p.read_text().replace('wait 1900','wait 8500').replace('wait 38000','wait 85000').replace('wait 10500','wait 25000'))
    result=subprocess.run([host,p,out],capture_output=True,text=True,timeout=120)
    (out/(name+'.log')).write_text(result.stdout+result.stderr)
    bad=[line for line in result.stdout.splitlines() if 'FAIL' in line]
    assert not result.returncode and not bad,(name,bad[:10],result.stderr[-600:])
    print(name,result.stdout.count('  ok '),'checks passed',flush=True)
    data=disk.read_bytes()
    assert project in data
    return data
def pull(data,name):
    pos=data.index(name.encode())
    c,n=struct.unpack_from('<HI',data,pos+26)
    p=bytearray()
    while 2<=c<70000:
        assert len(p)<n
        a=(582+c-2)*512
        p+=data[a:a+512]
        c=struct.unpack_from('<I',data,32*512+4*c)[0]
    assert c>=0xffffff8 and len(p)>=n
    with wave.open(io.BytesIO(p[:n])) as f:
        assert (f.getframerate(),f.getsampwidth(),f.getnchannels(),f.getnframes())==(44100,2,2,470400)
        assert n==44+4*f.getnframes()
        return np.frombuffer(f.readframes(f.getnframes()),'<i2')
begin=['tapkey b7','expect mute 1','tap SAVE','wait 500','tap FX','expect pconfirm 5']
stem=['tap FX','wait 38000','expect pconfirm 0','expect mute 1','expect manager 1']
p=begin+['shot stems27.png','tap HOME','expect pconfirm 0','tap FX']+stem+['tap HOME']
mask=1
for lane in range(4):
    target=15^(1<<lane)
    p+=['tapkey b'+str(i+7) for i in range(4) if (target^mask)&(1<<i)]
    p+=['expect mute '+str(target),'tap SAVE','wait 500','tap PLAY','tap PLAY','wait 10500',
        'expect manager 1','tap HOME','expect mute '+str(target)]
    mask=target
data=run('stems27',p)
assert b'SET001     ' in data and b'WIP001     ' not in data
stems=[]
for j in range(1,5):
    x=pull(data,'TRK%d    WAV'%j)
    y=pull(data,'MIX%03d  WAV'%j)
    print('TRK%d'%j,'RMS',round(np.std(x)/32768,5),'vs solo delta',max(abs(x.astype(int)-y)))
    assert np.array_equal(x,y)
    assert all(not np.array_equal(x,z) for z in stems)
    stems.append(x)
assert sum(bool(x.any()) for x in stems)>=3
# Fail halfway through lane two. No partial set should be visible.
small=run('fullstems27',begin+stem+['tap HOME','tap PLAY','wait 200','expect seq 1','tap PLAY'],4200)
assert b'SET001     ' not in small and b'WIP001     ' not in small
print('PASS: 4 stereo stems, solo identity, mute recall, cancel, storage failure')
