# SPDX-License-Identifier: MPL-2.0
from support28 import *
boot=['wait 975']
menu=['tap GLO','expect menu30 1']
for i,what in enumerate(['piano 1','map29 1','page 6','part28 1','page 10','sound28 1','ram28 1','page 7','menu30 2','menu30 3']):
    for via in range(2):
        pick=[f'turn SELECT {i}','tap SEL'] if via else [f'tapkey w{i}']
        run(f'launch30_{i}_{via}',boot+menu+pick+['expect '+what,'expect held13 0','expect consistent 1',
            'expect voices 0','tap HOME','expect consistent 1'])
run('modes30',boot+['shot home30.png']+menu+['shot menu30.png','tapkey w8','tapkey w1',
    'shot guide30.png','tap HOME','tapkey w9','expect menu30 3','tapkey w0','tapkey w1','tapkey w2',
    'shot config30.png','tap HOME','tap HOME','expect page 0','tap SEQ','expect piano 1',
    'tap EDIT','expect step0 60','tap HOME','tap HOME','tap FX','expect map29 1','tapkey w0',
    'expect raw29 29','tap HOME','tap GLO','tapkey b1','tapkey w1','tap HOME','tap HOME',
    'press FX','wait 300','expect map29 1','release FX'])
run('arp30',boot+['tap ARP','tap HOME','expect arp 1']+menu+['tapkey w0','expect piano 1',
    'expect arp 0','expect step0 0','expect held13 0'])
run('layout30',boot+['tap HOME','expect layout 1']+menu+['tapkey w0','expect piano 1','tap HOME','tap HOME']+menu+['tapkey w1','expect map29 1'])
run('return30',boot+(menu+['tapkey w0','expect piano 1','tap HOME','tap HOME','expect page 0']+
    menu+['tapkey w1','expect map29 1','tap HOME','expect page 0'])*35+['expect overflow13 0','expect held13 0'])
