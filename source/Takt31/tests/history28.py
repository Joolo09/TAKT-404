# SPDX-License-Identifier: MPL-2.0
"""History, crossing bar boundaries and restoring untouched layers."""
from support28 import *

seq=['wait 930','tap SEQ']
project=seq+[f'tapkey w{i}' for i in range(10)]+['expect undoN28 6','expect redoN28 0','tap GLO']
for i in range(6):
    project+=['tap OCT-',f'expect undoN28 {5-i}',f'expect redoN28 {i+1}','expect consistent 1']
project+=['tap OCT-','expect undoN28 0','tap GLO','expect hit12 0','turn SELECT -6',
    'expect hit12 60','turn SELECT 1','expect hit12 0','tap GLO']
for i in range(6):
    project+=['tap OCT+',f'expect undoN28 {i+1}',f'expect redoN28 {5-i}']
project+=['tap OCT+','expect undoN28 6','tap GLO','expect hit12 60','turn SELECT 5','expect hit12 60',
    'tapkey b5','expect hit12 0','tapkey b5','expect hit12 60','tap GLO','tap OCT-','tap OCT-',
    'tap GLO','tapkey w11','expect redoN28 0','tap GLO','tap OCT+','tap GLO','expect hit12 60',
    'turn SELECT -3','expect hit12 0','turn SELECT -1','expect hit12 60']
run('history28',project)
run('bars28',seq+['turn K2 1','expect bars 2','tap GLO','tap ENV','turn K2 3','tap EDIT',
    'turn ALGO 7','tap EDIT','expect layers 2','turn SELECT 16','tap EDIT','expect layers 3',
    'tap SEQ','tap GLO','tap OCT-','expect layers 2','expect hit12 0','tap OCT-','expect layers 1',
    'expect hit12 60','expect len26 3','tap OCT-','expect layers 0','expect hit12 0',
    'tap OCT+','tap OCT+','tap OCT+','expect layers 3','expect hit12 67','expect len26 3',
    'tap GLO','turn K2 1','expect bars 3','expect undoN28 0','expect redoN28 0'])
print('PASS: history overflow / redo / branch / bar navigation / resize / retained original shortcut')
