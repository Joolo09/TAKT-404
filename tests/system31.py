# SPDX-License-Identifier: MPL-2.0
from support28 import *
boot=['wait 975','expect prefs31 0','expect backlight 16','tap GLO','expect menu30 1']
sys=['tapkey w10','expect menu30 4']
run('info31',boot+['shot menu31.png','tapkey w11','expect menu30 5','shot about31.png',
    'tapkey w1','wait 500','shot stats31.png','tap HOME','turn SELECT 10','tap SEL',
    'expect menu30 4','shot sys31.png','tap HOME','turn SELECT 11','tap SEL',
    'expect menu30 5','expect store_writes 0'])
run('saved31',boot+sys+['tap SAVE','expect store_writes 0','tapkey w0','expect backlight 4',
    'tapkey w0','expect backlight 8','tapkey w1','tapkey w2','tapkey w3','expect prefs31 960',
    'tap HOME','tapkey w9','tapkey w0','tapkey w1','tapkey w2','tapkey w3','expect prefs31 983',
    'tap SAVE','expect store_writes 1','tap SAVE','expect store_writes 1','reboot','wait 950',
    'expect prefs31 983','expect backlight 8','expect menu30 1','tap HOME','tap FX','expect map29 1',
    'expect hold29 1','tap HOME','tap SEQ','expect piano 1','tap HOME','tap HOME',
    'tap GLO']+sys+['tapkey w1','tap SAVE','reboot','wait 950','expect menu30 0','expect prefs31 855'])
run('failure31',boot+sys+['tapkey w0','tap SAVE','expect store_writes 1','flash_fail 1',
    'tapkey w0','tap SAVE','expect store_writes 1','flash_fail 0','reboot','wait 950',
    'expect prefs31 96','expect backlight 4','tap GLO']+sys+['tapkey w0','expect backlight 8',
    'reboot','wait 950','expect backlight 4'])
run('blocked31',['wait 950','tap PLAY','expect seq 1','tap GLO']+sys+['tapkey w0','tap SAVE',
    'expect store_writes 0','expect seq 1'])
# The startup project and preferences must survive writes in either order.
run('separate31',['wait 950','turn SELECT 4','expect bpm 124','tap SAVE','spin SELECT -40',
    'wait 80','tap SAVE','wait 1000','expect store_writes 1','expect page 0',
    'tap GLO']+sys+['tapkey w0','tap SAVE','expect store_writes 2','reboot','wait 960',
    'expect bpm 124','expect backlight 4','turn SELECT 3','tap SAVE','spin SELECT -40',
    'wait 80','tap SAVE','wait 1000','reboot','wait 960','expect bpm 127','expect backlight 4'])
