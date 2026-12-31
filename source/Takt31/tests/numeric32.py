# SPDX-License-Identifier: MPL-2.0
"""Check float at the mixer boundary, before 24-bit conversion. Private host only."""
from support28 import *
import sys
import tempfile
with tempfile.TemporaryDirectory() as td:
    root=Path(td)
    base=Path('../base').resolve()
    (root/'base').symlink_to(base,target_is_directory=True)
    src=root/'check';src.mkdir()
    for path in Path.cwd().iterdir():
        if path.is_file() and path.name!='.git':
            (src/path.name).write_bytes(path.read_bytes())
    p=src/'audio.inc'
    s=p.read_text()
    anchor='            if (fm_fabsf(left) > peak)'
    assert s.count(anchor)==1
    s=s.replace(anchor,'''            for (int c32=0;c32<2;c32++) {
                union {float f; uint32_t i;} num32={.f=c32?right:left};
                unsigned mag=num32.i&0x7fffffffu;
                if (mag>=0x7f800000u || (mag && mag<0x00800000u) || mag>=0x43800000u) exit(mag<0x00800000u ? 32 : 33);
            }
'''+anchor)
    p.write_text(s)
    subprocess.run([sys.executable,base/'tools/build.py',src,'--host'],check=True)
    host=src/'build/host/takt-404_host'
    failures=[]
    # Exit 32 is a subnormal, 33 is non-finite or outside the cast range.
    boot=fixture('numeric32',{'Mono.wav':wav(tone(42000,44100,277,31000))})+['tap SEL','wait 1000','tapkey b1','tap ENV','spin K3 100','tap HOME','master 3900','tap FX']
    for i in range(51):
        program=39 if i==50 else i
        a=boot+[f'spin ALGO {program}',f'expect mfx {program}']
        if i==50:a+=['tap ARP','tap ENV','expect punch32 65','tap OCT+','turn ALGO 3','tap OCT+','tap EDIT','tap OCT+','tap EDIT','expect post 7','tap OCT+']
        a+=[f'midi TRS 90 {60+j:02x} 7f' for j in range(20)]
        a+=['wait 100','expect voices 6','wait 400']
        if i:
            a+=['spin K1 100','spin K2 100','spin K3 100','spin K4 100','wait 250','spin K1 -100','spin K2 -100','spin K3 -100','wait 250']
        test=root/'test.txt'
        test.write_text('\n'.join(a+['midi TRS B0 78 00','wait 2700','expect voices 0','expect consistent 1','']))
        ret=subprocess.run([host,test,root],capture_output=True)
        if ret.returncode:
            failures.append((i,ret.returncode,ret.stdout[-160:]))
        else:print(i,'OK',flush=True)
    assert not failures,failures
