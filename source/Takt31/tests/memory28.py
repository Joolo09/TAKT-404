# SPDX-License-Identifier: MPL-2.0
"""Pair sharing, forward/backward moves, rollback and old/new project loads."""
from support28 import *

long=np.r_[tone(65536,f=220),tone(88200-65536,f=880)]
short=tone(11001,f=327)
boot=fixture('memory28',{'Long.wav':wav(long),'Short.wav':wav(short),'Long2.wav':wav(long[::-1])})
enable=['tap LFO','expect ram28 1','tap OCT+','tap SEL','expect ram28 0','expect capA 88200','expect capC 0']
loaded=boot+enable+['tap SEL','wait 2400','expect loaded 88200','expect rate 44100',crc(long)]
run('memory28',loaded+['tap EDIT','tap OCT+','tapkey w3','wait 20','expect left16 66150',
    'expect right16 88200','expect attacks13 1','expect voices 1','wait 750','expect voices 0',
    'tap LFO','expect src27 88200','turn K1 -5','expect frames27 66150','tap PLAY',
    'expect ready27 1','expect cue 1','wait 1800','tap HOME',crc(long),
    'tap OCT-','tap GLO','shot used28.png','tap OCT-','tap SEL','expect capC 0',
    'tap SAVE','wait 550','tap SAVE','wait 5500','expect presult 2',
    'reboot','wait 1200','expect loaded 88200','expect rate 44100','expect capA 88200',
    'expect capC 0','tap SAVE','turn K1 1','wait 650','expect pvalid 1','tap SEL',
    'wait 4900','expect presult 3','expect loaded 88200',crc(long)])
# A protected upper-lane neighbour moves up, then back down with overlap.
run('shift28',boot+['turn SELECT 1','tapkey w2','tap SEL','wait 650',crc(short),
    'tap EDIT','tap OCT-','expect lock15 1','tap HOME','tap OCT-','tap GLO','expect ram28 1',
    'turn K1 1','tap SEL','expect capA 46305','expect capC 41895','turn PRESET 2',crc(short),
    'tap OCT-','tap GLO','turn K3 3','tap SEL','expect capC 48510',crc(short),
    'tap OCT-','tap GLO','tapkey w0','tap OCT+','shot balance28.png','tap GLO','shot memhelp28.png',
    'tap SEL','expect capA 77199','expect capC 11001','expect pad 0','turn PRESET 2',crc(short),
    'expect lock15 1','tap OCT-','tap GLO','tap OCT-','tap HOME','expect capA 77199',
    'tap OCT-','turn PRESET -2','tap SEL','turn SELECT -1','tap SEL','wait 2400',
    'expect pad 0','expect rate 22050','expect loaded 44100','turn PRESET 2',crc(short)])
# Commit in both pairs, then fail to replace a long sample.
run('rollback28',loaded+['tap SEL','turn SELECT 2','tap SEL','expect confirm 1',
    'tap SEL','wait 1400','expect page 10','expect loaded 88200',crc(long),
    'tapkey w1','tap LFO','tap OCT+','tap SEL','expect capB 88200','expect capD 0',
    'tap SEL','wait 2300','expect loaded 88200',crc(long[::-1]),
    'turn PRESET -1',crc(long),'expect pads27 2'],{'TAKT_TEST_READ_ERROR':'1'})
# The largest input and a long stretch must preserve the correct FIR rate
# on the destination. Both initial and final CHOP markers exceed 16 bits.
x=tone(77199,f=573)
boot=fixture('wide28',{'A.wav':wav(x)})
run('wide28',boot+enable+['tap SEL','wait 2000','expect loaded 77199','tap EDIT','tap OCT+',
    'turn ALGO 2','tapkey w15','expect left16 72374','expect right16 77199','tap SEL',
    'tap HOME','turn PRESET 1','expect loaded 4825',crc(x[72374:]),'turn PRESET -1',crc(x),
    'tap EDIT','tap OCT+','tap LFO','turn K1 1','expect frames27 81059','tap PLAY',
    'expect ready27 1','tap SAVE','tap SAVE','wait 4000','expect saving27 0','tap HOME',crc(x)])
with wave.open(io.BytesIO(fatfile('wide28','PAD001  WAV'))) as f:
    assert f.getnframes()==81059
    y=np.frombuffer(f.readframes(81059),'<i2').astype(float)
    peak=np.argmax(abs(np.fft.rfft(y*np.hanning(len(y)),441000)))/10
    print('wide WSOLA frequency',peak)
    assert abs(peak-573)<1
print('PASS: 88200 native, two independent pairs, settings and PCM after reload, protection, rollback, CHOP, WSOLA')
