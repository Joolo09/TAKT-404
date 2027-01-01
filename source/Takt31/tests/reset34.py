# SPDX-License-Identifier: MPL-2.0
from support28 import *
boot=['wait 975']
ask=['tap GLO','tapkey w14','expect menu30 6']
reset=ask+['tap SAVE','expect clean34 1','expect page 0']
empty=['expect loaded 0','expect mode 2','expect bpm 120','expect prefs31 0','expect level 85','expect step0 0','expect clean34 1']
save=['tap SAVE','spin SELECT -40','wait 100','tap SAVE','wait 1100','expect page 0']
restart=['reboot','wait 980']
run('menu34',boot+['tap GLO','shot menu34.png','tap GLO','expect page 0','tap GLO','tapkey w12','expect page 8','tap SEL','expect focus 1','tap GLO','turn SELECT 13','tap SEL','expect page 9','tap GLO','tapkey w7','expect page 7','tap HOME','expect page 0']+ask+['shot full34.png','tap HOME','expect menu30 1','expect store_writes 0'])
run('pattern34',boot+['tap GLO','tapkey w0','tap EDIT','expect step0 60','tap HOME','tap HOME']+save+restart+['expect step0 60']+reset+empty+restart+empty)
run('fail34',boot+['turn SELECT 4']+save+['flash_fail 1']+ask+['tap SAVE','expect bpm 124','expect clean34 0','flash_fail 0']+restart+['expect bpm 124'])
run('blocked34',boot+['tap PLAY']+ask+['tap SAVE','expect seq 1','expect clean34 0','expect store_writes 0'])
x=tone(22050)
loaded=fixture('pad34',{'Keep.wav':wav(x)})+['tap SEL','wait 1200',crc(x),'turn SELECT 4','turn K4 -10','expect level 65','turn ALGO 1','expect mode 3','tap GLO','tapkey w10','tapkey w0','tap SAVE','tap HOME','tap HOME']
run('persist34',loaded+save+restart+[crc(x),'expect level 65','expect mode 3','expect bpm 124','expect backlight 4']+reset+empty+restart+empty+['tap SAVE','spin SELECT -40','wait 100','tap SEL','wait 500','expect loaded 0','tap HOME','turn SELECT 9']+save+restart+['expect clean34 0','expect bpm 129','expect loaded 0'])
run('usb34',boot+reset+loaded[1:]+['tap SAVE','turn K1 1','wait 900','expect project 1','tap SAVE','wait 1900','expect clean34 1','expect page 0']+restart+['expect loaded 0','expect clean34 1','usbdrive build/host/pad34.img','tap SAVE','turn K1 1','wait 1200','expect pvalid 1','tap SEL','wait 1800',crc(x),'expect level 65'])
run('repeat34',boot+reset+['expect store_writes 1','turn SELECT 9']+reset+empty+['expect store_writes 1']+restart+empty)
run('safe34',boot+reset+['turn SELECT 9','flash_fail 1','tap SAVE','spin SELECT -40','wait 100','tap SAVE','wait 1000','expect clean34 1','flash_fail 0']+restart+empty)
