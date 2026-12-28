# SPDX-License-Identifier: MPL-2.0
"""Repeat the hold/group scenarios with each simulated scheduling mode."""
from pathlib import Path
import os,subprocess
out=Path('build/host')
for mode in ('TAKT_TEST_SINGLE','TAKT_TEST_DROP'):
    for test in ('hold','groups'):
        result=subprocess.run([out/'takt-404_host',f'tests/{test}.txt',out],
            env={**os.environ,mode:'1'},check=True,stdout=subprocess.PIPE,text=True)
        print(mode,test,result.stdout.count('  ok '),'checks passed')
