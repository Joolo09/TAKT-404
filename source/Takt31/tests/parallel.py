# SPDX-License-Identifier: MPL-2.0
"""Byte-exact comparison against the same mixer with and without retries."""
from pathlib import Path
import os,subprocess,tempfile
ref=Path('build/host')
for mode in ['TAKT_TEST_SINGLE','TAKT_TEST_DROP']:
    with tempfile.TemporaryDirectory() as test:
        (Path(test)/"input.wav").write_bytes((ref/"input.wav").read_bytes())
        for name in ['signal','listen']:
            subprocess.run([ref/'takt-404_host',f'tests/{name}.txt',test],env={**os.environ,mode:'1'},check=True,stdout=subprocess.DEVNULL)
        for file in ['mix.wav','sine.wav','test44.wav','test48.wav']:
            assert (ref/file).read_bytes()==(Path(test)/file).read_bytes(),(mode,file)
        print(mode,'four output recordings match')
