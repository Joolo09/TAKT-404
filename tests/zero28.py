# SPDX-License-Identifier: MPL-2.0
"""Snap and magnify waveforms without crossing a trim or a neighbour."""
from support28 import *

x=tone(44100)
bias=np.full(4000,7500,dtype='<i2')
tiny=tone(1024)
boot=fixture('zero28',{'Sine.wav':wav(x),'Flat.wav':wav(bias),'Tiny.wav':wav(tiny)})
sel=['tap SEL','wait 1350','tap EDIT','tap OCT+']
run('zeros28',boot+sel+['tapkey w1','expect left16 11025','expect right16 22050',
    'tap GLO','expect left16 11000','expect right16 22050','tap ARP','expect zoom28 1',
    'turn ALGO 8','expect left16 11008','shot before_zero28.png','tap GLO','expect left16 11000',
    'shot zero28.png','turn K2 1','expect right16 22094','tap GLO','expect right16 22100',
    'shot out28.png','turn ALGO -1','expect right16 22099','tap GLO','expect right16 22100',
    'tap PLAY','expect voices 1','tap SEL','tap HOME',crc(x),'turn PRESET 1',
    'expect loaded 11100',crc(x[11000:22100])])
run('flat28',boot+['turn SELECT 1']+sel+['tapkey w1','tap GLO','expect left16 1000',
    'expect right16 2000','tap ARP','turn K1 -8','tap GLO','expect left16 648',
    'tap ENV','expect zoom28 0','tap HOME',crc(bias)])
run('tiny28',boot+['turn SELECT 2']+sel+['tap ARP','tap GLO','expect left16 0',
    'expect right16 256','spin ALGO 1024','wait 90','expect left16 0','tapkey w3',
    'spin K2 1024','wait 90','tap GLO','expect right16 1024','expect left16 768',
    'tap ARP','expect zoom28 0','tap HOME',crc(tiny)])
print('PASS: start and end, exclusive end, four minimum cuts, copied PCM, DC with no crossings')
