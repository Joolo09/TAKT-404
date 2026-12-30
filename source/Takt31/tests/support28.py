# SPDX-License-Identifier: MPL-2.0
"""Shared FAT32 volume and panel helpers. Run from Takt28 after --host."""
from pathlib import Path
import io, os, struct, subprocess, wave, zlib
import numpy as np

OUT=Path('build/host')
HOST=Path(os.environ.get('TAKT_HOST',OUT/'takt-404_host'))
SLOW=bool(os.getenv('FM1B_HOST_USB_BLOCK_US'))

def tone(n,hz=44100,f=441,amp=24000):
    return np.rint(amp*np.sin(np.arange(n)*2*np.pi*f/hz)).astype('<i2')

def wav(x,hz=44100):
    buf=io.BytesIO()
    with wave.open(buf,'wb') as w:
        w.setparams((1 if x.ndim==1 else x.shape[1],2,hz,0,'NONE',''))
        w.writeframes(x.astype('<i2').tobytes())
    return buf.getvalue()

def readwav(path):
    with wave.open(str(OUT/path)) as w:
        assert (w.getframerate(),w.getsampwidth(),w.getnchannels())==(44100,2,2)
        return np.frombuffer(w.readframes(w.getnframes()),'<i2').reshape(-1,2).astype(float)/32768.

def crc(x):
    return 'expect checksum '+str(zlib.crc32(x.astype('<i2').tobytes())&0x7fffffff)

def fixture(name,files):
    # Same boot sector, cluster layout and LFN writer as the original test
    # volume. Reserve a larger directory chain for the longest UTF-8 paths.
    ns={}
    src=Path("tests/fixture.py").read_text().split("tree=")[0]
    exec(src.replace('512 if len(items)<6 else 8192','max(512,1024*(len(items)+1))'),ns)
    assert ns['folder'](files)==2
    path=OUT/(name+'.img')
    with path.open('wb') as f:
        f.write(ns['data'][:ns['start']+512*ns['next_c']])
        f.truncate(len(ns['data']))
    return ['wait 960','master 2680',f'usbdrive {path}','tap SEL','tap SEL','wait 850']

def run(name,lines,env=None):
    script=OUT/(name+'.txt')
    script.write_text('\n'.join(lines+['expect consistent 1','']))
    cmd=[HOST,script,OUT]
    result=subprocess.run(cmd,capture_output=True,text=True,timeout=180,env={**os.environ,**(env or {})})
    (OUT/(name+'.log')).write_text(result.stdout+result.stderr)
    bad=[line for line in result.stdout.splitlines() if 'FAIL' in line or 'runtime error:' in line]
    assert not result.returncode and not bad,(name,bad[:12],result.stdout[-300:],result.stderr[-600:])
    print(name,result.stdout.count('  ok '),'checks passed',flush=True)
    return result.stdout

def fatfile(name,short):
    data=(OUT/(name+'.img')).read_bytes()
    pos=data.index(short.encode('ascii'))
    c,n=struct.unpack_from('<HI',data,pos+26)
    c+=struct.unpack_from('<H',data,pos+20)[0]<<16
    p=bytearray()
    while 2<=c<70000:
        assert len(p)<n
        a=(582+c-2)*512
        p+=data[a:a+512]
        c=struct.unpack_from('<I',data,32*512+4*c)[0]
    assert c>=0xffffff8 and len(p)>=n
    return bytes(p[:n])
