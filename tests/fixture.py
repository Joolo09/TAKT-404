# SPDX-License-Identifier: MPL-2.0
"""Disposable FAT32 fixture. No audio data from this test goes into firmware."""
from pathlib import Path
import math, struct, wave
out=Path('build/host')
out.mkdir(parents=True,exist_ok=True)
def wav(n,hz=22050,bits=16,ch=1,fmt=1,ext=False):
    width=bits//8
    values=[]
    for i in range(n):
        t=i/hz
        s=.77*math.sin(2*math.pi*(262*t+.15*math.sin(32*t)))*math.exp(-1.6*t)
        if fmt==3:v=struct.pack('<f',s)
        elif width==1:v=bytes([128+int(s*127)])
        else:v=int(s*((1<<(bits-1))-1)).to_bytes(width,'little',signed=True)
        values.append(v*ch)
    data=b''.join(values)
    f=struct.pack('<HHIIHH',65534 if ext else fmt,ch,hz,hz*width*ch,width*ch,bits)
    if ext:f+=struct.pack('<HHII',22,bits,0,fmt)+bytes.fromhex('00001000800000aa00389b71')
    chunks=b'fmt '+struct.pack('<I',len(f))+f+b'data'+struct.pack('<I',len(data))+data
    return b'RIFF'+struct.pack('<I',4+len(chunks))+b'WAVE'+chunks
(out/'input.wav').write_bytes(wav(44100,44100,16,2))
data=bytearray(70000*512)
def put(i,fmt,*args):struct.pack_into('<'+fmt,data,i,*args)
put(0,'3s8sHBHBHHBHHHII',bytes.fromhex('eb5890'),b'MSWIN4.1',512,1,32,1,0,0,248,0,63,255,0,70000)
put(36,'IHHIHH',550,0,0,2,1,6)
put(64,'BBBI11s8s',128,0,41,1234567,b'FM1TEST    ',b'FAT32   ')
put(510,'H',0xaa55)
data[3072:3584]=data[:512]
put(512,'I',0x41615252)
put(996,'III',0x61417272,0xffffffff,0xffffffff)
put(1020,'I',0xaa550000)
fat=32*512
start=(32+550)*512
put(fat,'II',0x0ffffff8,0xffffffff)
next_c=2
def alloc(n):
    global next_c
    c=next_c
    next_c+=(n+511)//512
    for j in range(c,next_c):put(fat+4*j,'I',j+1 if j<next_c-1 else 0x0fffffff)
    return c
def write(c,b):
    pos=start+512*(c-2)
    data[pos:pos+len(b)]=b
def entry(name,c,attr,size=0):
    return struct.pack('<11sB14xHI',name,attr,c,size)
def lfn(name,short):
    chk=0
    for b in short:chk=((chk>>1)+128*(chk&1)+b)&255
    s=(name+'\0').encode('utf-16le')
    s+=b'\xff'*(-len(s)%26)
    rows=[]
    for i in range(0,len(s),26):
        t=s[i:i+26]
        rows.append(struct.pack('<B10sBBB12sH4s',1+i//26+(64 if i+26==len(s) else 0),t[:10],15,0,chk,t[10:22],0,t[22:]))
    return b''.join(reversed(rows))
def folder(items,parent=0):
    raw=bytearray()
    c=alloc(512 if len(items)<6 else 8192)
    if parent:raw+=entry(b'.',c,16)+entry(b'..',0 if parent==2 else parent,16)
    for i,(name,item) in enumerate(items.items()):
        isdir=isinstance(item,dict)
        short=(f'DIR{i:05d}   ' if isdir else f'SND{i:05d}'+name.split('.')[-1].upper()).encode()
        raw+=lfn(name,short)
        if isdir:raw+=entry(short,folder(item,c),16)
        else:
            file=alloc(len(item))
            write(file,item)
            raw+=entry(short,file,32,len(item))
    assert len(raw)<=(512 if len(items)<6 else 8192)
    write(c,raw)
    return c
tree={'TAKT':{'Keys.wav':wav(31752)},
      'Drum Kits':{'House':{'Kick.WaV':wav(100000,44100,24,2),'Bad.WAV':b'RIFF'+b'\xff'*4+b'WAVE'+bytes(22)},
                   'Bass':{'Kick.wav':wav(4032,32000,32,1,3,True)},'cover.jpg':b'123'},
      'Звуки':{'Удар.WAV':wav(6016,16000,8)},
      'Root.WAV':wav(7776,48000,32,2),
      'Empty':{'skip.txt':b'abc'},
      'Large':{('A'*95 if i==64 else '')+f'Hit {i:03}.wav':wav(512+i,22050) for i in range(76)}}
assert folder(tree)==2
(out/'stick.img').write_bytes(data)
