# SPDX-License-Identifier: MPL-2.0
"""Sample Lab repeating A/B, DC correction, native print and cancellation."""
from support28 import *

x=tone(42000,f=441,amp=15000)+9000
boot=fixture('loop28',{'Biased.wav':wav(x)})
lab=boot+['tap SEL','wait 1300',crc(x),'tap EDIT','tap OCT+','tap LFO','expect lab27 1','expect dst27 1']
run('loop28',lab+['tap SEQ','expect loop28 1','expect cue 1','wait 2500','expect cue 1',
    'tap REC','expect loop28 1','expect dry27 1','wait 1050','expect cue 1','expect dry27 1',
    'tap ARP','expect dc28 1','wait 450','expect loop28 1','expect ready27 1','shot clean28.png',
    'turn SELECT 1','wait 600','expect loop28 1','expect frames27 42420','expect ready27 1',
    'turn SELECT -1','wait 450','expect loop28 1','tap GLO','shot labhelp28.png','tap GLO',
    'tap SAVE','tap SAVE','wait 4700','expect loop28 0','expect cue 0','expect saving27 0',crc(x),
    'tap SEQ','expect loop28 1','tap SEQ','expect loop28 0','expect cue 0','tap SEL',
    'expect loaded 42000',crc(x-9000),'expect pad 1','turn PRESET -1',crc(x)])
with wave.open(io.BytesIO(fatfile('loop28','PAD001  WAV'))) as f:
    y=np.frombuffer(f.readframes(f.getnframes()),'<i2')
    assert np.array_equal(y,x-9000)
    print('DC',x.mean(),'->',y.mean(),'peak',abs(y.astype(float)).max(),flush=True)
run('dry28',lab+['tap ARP','tap SEQ','expect loop28 1','tap REC','tap HOME',
    'expect loop28 0','expect lab27 0','expect cue 0','expect loaded 42000',crc(x)])
# The maximum size of the positive sample sum exceeds INT32_MAX.
for name,s in [('positive28',np.full(88000,30500,dtype='<i2')),
               ('negative28',np.full(88000,-30300,dtype='<i2'))]:
    s[500:504]=[-32768,-1024,32767,0]
    boot=fixture(name,{'Bias.wav':wav(s)})
    run(name,boot+['tap LFO','tap OCT+','tap SEL','tap SEL','wait 2400','expect loaded 88000',
        'tap EDIT','tap OCT+','tap LFO','tap ARP','tap SEQ','wait 700','expect loop28 1',
        'tap SAVE','tap SAVE','wait 6200','expect saving27 0','tap HOME',crc(s)])
    with wave.open(io.BytesIO(fatfile(name,'PAD001  WAV'))) as f:
        y=np.frombuffer(f.readframes(f.getnframes()),'<i2').astype(float)
        assert len(y)==88000 and abs(y.mean())<1 and np.max(np.abs(y))<=32767
        assert np.argmin(y)==500 and np.argmax(y)==502
        print(name,'mean before/after, range',s.mean(),y.mean(),y.min(),y.max(),flush=True)
print('PASS: Lab A/B and looping, source protected, DC, asymmetric peaks, native USB print')
