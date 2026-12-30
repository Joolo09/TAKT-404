# SPDX-License-Identifier: MPL-2.0
"""Page across many deep UTF-8 paths. Full paths exceed the new arena."""
from support28 import *

dir1='Папка'+'A'*205
dir2='Драмки'+'B'*202
keys=[f'{i:03}-'+'Бас-'+'x'*(208+i%7)+'.wav' for i in range(71)]
sounds=[tone(512+i,22050,151+i) for i in range(len(keys))]
files={key:wav(x,22050) for key,x in zip(keys,sounds)}
boot=fixture('pages28',{dir1:{dir2:files}})
p=boot+['tap OCT+','wait 1900','expect more 1','expect folders 0','expect index 0',
        'expect count 18']
i=0
for target in [17,18,19,37,69,70,37,36,35,17,1,69,0,44]:
    p+=[f'spin SELECT {target-i}','wait 1900',f'expect index {target}','expect seeking 0','expect consistent 1']
    i=target
p+=['tap SEL','wait 500',crc(sounds[44]),'tap SEL','tap OCT+','wait 700','expect root 1',
    'tap SEL','wait 700','tap SEL','wait 1300','expect index 0','spin SELECT 70',
    'wait 2200','expect index 70','turn PRESET 1','tap SEL','wait 500',crc(sounds[70]),
    'tap SEL','tap HOME','wait 450','expect folder 1','tap HOME','wait 450','expect root 1']
run('paths28',p)
# 16 long names must remain on one page, even in a deeply nested folder.
boot=fixture('pages28',{dir1:{dir2:{k:files[k] for k in keys[:16][::-1]}}})
p=boot+['tap SEL','wait 600','tap SEL','wait 1000','expect count 16','expect more 0',
        'tap FX','tap FX','wait 3200','expect pads27 16','expect pad 0',crc(sounds[0]),
        'turn PRESET 15',crc(sounds[15])]
run('longkit28',p)
print('PASS: packed path table, forward/backward search, long-name kit and PCM checksums')
