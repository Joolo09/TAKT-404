# SPDX-License-Identifier: MPL-2.0
"""Regressions for USB changes, local-off, overlay exits and rapid gestures."""
from support28 import *

x=tone(43500)
boot=fixture('panel28',{'Room.wav':wav(x)})
loaded=boot+['tap SEL','wait 1200',crc(x)]
lab=loaded+['tap EDIT','tap OCT+','tap LFO','expect lab27 1','tap SEQ','expect loop28 1']
reconnect=['usbdrive out','wait 350','expect connected28 0','expect cue 1','expect loop28 1',
    'usbdrive build/host/panel28.img','wait 1400','expect connected28 1','expect cue 1','expect loop28 1']
run('cable28',lab+reconnect+['tap REC','expect dry27 1']+reconnect+[
    'tap HOME','expect lab27 0','expect cue 0',crc(x)])
run('local28',loaded+['tap GLO','turn K4 -1','expect local28 0','tap HOME','tap OCT-','tap EDIT',
    'expect sound28 1','tap SEL','wait 90','expect voices 0','tap HOME','tap GLO','turn K4 1','expect local28 1',
    'tap HOME','tap OCT-','tap EDIT','tap SEL','wait 90','expect voices 1','tap HOME',crc(x)])
# A file audition must stop on disconnect, unlike the independent RAM loop.
run('cut_detach28',boot+['tap EDIT','tap SEQ','wait 850','expect loop28 1','usbdrive out',
    'wait 550','expect connected28 0','expect region 0','expect loop28 0','expect cue 0',
    'usbdrive build/host/panel28.img','wait 1400','expect root 1','expect connected28 1',
    'tap EDIT','expect region 1','tap HOME','tap LFO','expect ram28 1','tap OCT+','tap HOME',
    'expect capA 44100','expect capC 44100','tap SEL','wait 1400',crc(x)])
# Repeatedly strike the same key while changing controls, including when
# the secondary worker declines a job. No held pad or unbalanced note-off.
p=loaded+['tapkey w0','wait 390','shot bank28.png','wait 800']
for i in range(32):
    p+=['tap OCT-','tap EDIT','tap FX','tapkey w0','turn SELECT 1','tap HOME','expect sound28 0',
        'tap OCT-','tap GLO','turn K1 2','tap HOME','tap HOME','expect page 0',
        'expect group_pad 0','expect ram28 0','expect capC 44100','expect consistent 1']
p+=['wait 1400','expect padmask 0','expect voices 0','expect hq28 0','expect bpm 152',crc(x)]
run('rush28',p,{'TAKT_TEST_DROP':'1'})
print('PASS: Local off, reconnect in Lab, disconnect in CUT, rapid controls and dropped jobs')
