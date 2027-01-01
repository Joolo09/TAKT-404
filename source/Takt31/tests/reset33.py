# SPDX-License-Identifier: MPL-2.0
from support28 import *
boot=['wait 975']
system=['tap GLO','tapkey w10','expect menu30 4']
ask=['tap HOME','tapkey w14','expect menu30 6','turn SELECT 1']
dirty=['tapkey w0','tapkey w1','tapkey w2','tapkey w3','expect prefs31 992']
run('defaults33',boot+system+['shot settings33.png']+ask+['shot ask33.png','tap HOME','expect menu30 1','tapkey w10','expect store_writes 0']+dirty+ask+['tap SAVE','expect menu30 1','expect prefs31 0','expect backlight 16','expect store_writes 0'])
run('saved33',boot+['turn SELECT 4','tap SAVE','spin SELECT -40','wait 80','tap SAVE','wait 1000','expect store_writes 1']+system+dirty+['tap HOME','tapkey w9','tapkey w0','tapkey w1','tapkey w2','tapkey w3','expect prefs31 1015','tap SAVE','expect store_writes 2','reboot','wait 950','expect menu30 1','turn SELECT 14','tap SEL','expect menu30 6','turn SELECT 1','tap SAVE','expect prefs31 0','expect hold29 0','expect backlight 16','expect store_writes 3','reboot','wait 960','expect menu30 0','expect prefs31 0','expect bpm 124'])
run('failed33',boot+system+['tapkey w0','tap SAVE','tapkey w0','expect backlight 8','flash_fail 1']+ask+['tap SAVE','expect prefs31 64','expect backlight 8','flash_fail 0','reboot','wait 950','expect prefs31 96','expect backlight 4'])
run('playing33',boot+['tap PLAY','expect seq 1']+system+['tapkey w0']+ask+['tap SAVE','expect seq 1','expect prefs31 96','expect store_writes 0'])
a=fixture('pad33',{'Keep.wav':wav(tone(22050))})
run('pad33',a+['tap SEL','wait 1200','expect loaded 22050']+system+['tapkey w0','tap SAVE']+ask+['tap SAVE','expect prefs31 0','tap HOME','expect loaded 22050',crc(tone(22050))])
