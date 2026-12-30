# SPDX-License-Identifier: MPL-2.0
"""Exercise SAVE against disposable FAT32 volumes. Run after probe.py and long.py."""
from pathlib import Path
from struct import unpack_from
import os, shutil, subprocess, zlib
out = Path('build/host')
disk = out / 'projects.img'
def run(title, script, slow=False):
    print('====',title,flush=True)
    env = dict(os.environ)
    if slow:
        env.update(FM1B_HOST_USB_BLOCK_US='2500',FM1B_HOST_USB_CMD_US='1500')
    script_file = out / 'project-run.txt'
    script_file.write_text(script+'\n')
    subprocess.run([out/'takt-404_host',script_file,out],env=env,check=True)
def u32(data,off):
    return unpack_from('<I',data,off)[0]
def locate(data,slot,seq):
    # Test disk uses contiguous allocation for these files.
    for i in range(0,len(data),512):
        if data[i+4:i+8]==b'TKP1' and u32(data,i+12)==slot and u32(data,i+16)==seq:
            return i
    raise AssertionError((slot,seq))
def check(data,slot,seq,length):
    off=locate(data,slot,seq)
    assert u32(data,off)==zlib.crc32(data[off+4:off+4096])
    assert u32(data,off+20)==length
    pcm=data[off+4096:off+4096+length]
    assert u32(data,off+24)==zlib.crc32(pcm)
    print('CRC32 verified',slot,seq,length,hex(zlib.crc32(pcm)),flush=True)
    return pcm
def erase_wavs(data):
    # Delete WAV directory entries and zero the source PCM data on the test image.
    root=582*512
    for j in range(17):
        e=root+64*j+32
        assert data[e+8:e+11]==b'WAV'
        first=root+512*(int.from_bytes(data[e+26:e+28],'little')-2)
        n=u32(data,e+28)
        data[first:first+n]=bytes(n)
        data[e-32]=data[e]=229
    assert b'RIFF' not in data
mount="""wait 930
usbdrive build/host/projects.img
tap SAVE
turn K1 1
wait 1100
expect project 1
expect pvalid 1
"""
shutil.copyfile(out/'cal.img',disk)
run('slots, switching, naming, confirmations, restart and removal',Path('tests/projects.txt').read_text())
saved=bytearray(disk.read_bytes())
assert saved[locate(saved,1,1)+28:][:4]==b'BEAT'
check(saved,1,1,19000)
check(saved,1,2,19000)
check(saved,2,1,38000)
check(saved,32,1,19000)
erase_wavs(saved)
disk.write_bytes(saved)
run('new simulator with erased WAVs and empty internal flash',mount+"""expect loaded 0
tap SEL
wait 1200
expect bpm 116
expect checksum 1308617023
tap SAVE
turn SELECT 1
tap SEL
wait 1200
expect bpm 137
expect checksum 1953260345
expect step0 60
expect consistent 1
""")
broken=saved[:]
broken[locate(broken,1,2)+4096+35]^=16
disk.write_bytes(broken)
run('corrupt latest USB payload, use previous, then repair',mount+"""tap SEL
wait 700
expect presult 4
expect bpm 128
expect checksum 1308617023
turn SELECT 1
tap SAVE
tap SAVE
expect pconfirm 1
tap SAVE
wait 1500
expect presult 2
expect consistent 1
""")
repaired=disk.read_bytes()
check(repaired,1,1,19000)
check(repaired,1,3,19000)
broken[locate(broken,1,1)+4096+30]^=1
disk.write_bytes(broken)
run('both versions corrupt, preserve live RAM',mount+"""turn SELECT 1
tap SEL
wait 800
expect presult 3
expect checksum 1953260345
tap SAVE
turn SELECT -1
tap SEL
wait 1000
expect presult 6
expect manager 1
expect checksum 1953260345
expect bpm 137
expect consistent 1
""")
# Validate structure independently from integrity. A writer can make
# an internally inconsistent header and compute a matching checksum.
for tag,offset in [(b'SQ12',4),(b'PM15',20),(b'PM15',38)]:
    bad=saved[:]
    start=locate(bad,1,2)
    where=bad.index(tag,start+4,start+4096)
    bad[where+offset]=255
    bad[start:start+4]=zlib.crc32(bad[start+4:start+4096]).to_bytes(4,'little')
    disk.write_bytes(bad)
    run(f'invalid {tag!r} field at {offset}, valid CRC',mount+"""tap SEL
wait 700
expect presult 4
expect bpm 128
expect checksum 1308617023
expect consistent 1
""")
    assert disk.read_bytes()==bad
broken=saved[:]
broken[locate(broken,1,2)+72]^=1
disk.write_bytes(broken)
run('header corruption and name collision protection', mount+"""tap SEL
wait 600
expect bpm 128
expect presult 4
turn SELECT 6
tap SAVE
tap SAVE
tap SAVE
wait 1000
expect presult 6
expect dirty 1
expect checksum 1308617023
""")
assert disk.read_bytes()==broken
flash=bytearray((out/'second.bin').read_bytes())
assert flash[0x97000:0x97004]==b'FMF1' and u32(flash,0x97004)==3
flash[0x97000+32+512+50]^=1
(out/'broken.bin').write_bytes(flash)
run('startup PCM fallback to previous generation',"""wait 950
flash_load out:broken.bin
reboot
wait 1000
expect backup 1
expect used 19000
expect checksum 1308617023
turn PRESET 4
expect checksum 1953260345
expect consistent 1
""")
shutil.copyfile(out/'cal.img',disk)
kit=Path('tests/kit.txt').read_text().split('tap SAVE')[0].replace('cal.img','projects.img')
run('write all 16 pads including the grid and edits',kit+"""tap SAVE
tap SAVE
wait 3200
expect presult 2
expect dirty 0
expect consistent 1
""")
data=bytearray(disk.read_bytes())
pcm=check(data,1,1,304000)
expected=[]
for i in range(16):
    e=582*512+64*(i+1)+32
    first=582*512+512*(int.from_bytes(data[e+26:e+28],'little')-2)
    sample=data[first+44:first+44+19000]
    assert sample==pcm[i*19000:(i+1)*19000]
    expected.append(zlib.crc32(sample)&0x7fffffff)
erase_wavs(data)
disk.write_bytes(data)
run('load complete bank, compare every pad, no source WAVs, slow USB',mount+"""expect ppads 16
wait 250
shot kit-project.png
tap SEL
wait 6500
expect presult 3
expect pad 4
expect mode 3
expect choke 1
expect row0 1
expect consistent 1
"""+''.join(f'tapkey w{i}\nexpect checksum {crc}\nexpect used 38000\n' for i,crc in enumerate(expected))+"""tapkey w0
expect start 17
expect end 90
expect consistent 1
""",slow=True)
shutil.copyfile(out/'cut.img',disk)
full=Path('tests/full.txt').read_text().split('tap SAVE')[0].replace('cut.img','projects.img')
run('full 352800-byte bank with flash settings failure',full+"""flash_fail 1
tap SAVE
tap SAVE
wait 3200
expect presult 5
expect dirty 1
expect consistent 1
""")
check(disk.read_bytes(),1,1,352800)
run('reload full bank',mount+"""tap SEL
wait 3200
expect presult 3
expect consistent 1
"""+''.join(f'tapkey w{i}\nexpect loaded 44100\n' for i in range(4)))
# Simulate a full drive, leaving just 10 free sectors for a partial second file.
full=bytearray(saved)
remaining=10
for cluster in range(2,70000-582+2):
    k=32*512+4*cluster
    if not u32(full,k):
        if remaining:
            remaining-=1
        else:
            full[k:k+4]=bytes.fromhex('ffffff0f')
disk.write_bytes(full)
run('insufficient space, retain original slot 2',mount+"""turn SELECT 1
tap SEL
wait 600
turn SELECT 5
tap SAVE
tap SAVE
tap SAVE
wait 1300
expect presult 6
expect dirty 1
expect bpm 142
expect checksum 1953260345
expect consistent 1
""")
run('reopen protected project after a short write',mount+"""turn SELECT 1
tap SEL
wait 800
expect bpm 137
expect checksum 1953260345
expect consistent 1
""")
# Overwrite the older file with a shorter (now empty) bank. No stale pad data.
disk.write_bytes(saved)
run('stop guard, remove pad and truncate the reused file',mount+"""tap SEL
wait 700
tap PLAY
tap SAVE
expect manager 0
expect seq 1
tap PLAY
tap HOME
tap EDIT
tap REC
tap REC
tap HOME
expect loaded 0
tap SAVE
tap SAVE
tap SAVE
wait 1200
expect presult 2
expect dirty 0
expect consistent 1
""")
trimmed=disk.read_bytes()
check(trimmed,1,3,0)
run('shorter A reopens without deleted pads',mount+"""expect ppads 0
tap SEL
wait 500
expect presult 3
expect loaded 0
expect bpm 116
expect consistent 1
""")
shutil.copyfile(out/'cal.img',disk)
run('switch directly from preview to SAVE and reenter the browser',"""wait 950
usbdrive build/host/projects.img
tap SEL
tap SEL
wait 420
turn SELECT 1
wait 125
expect cue 1
tap SAVE
expect manager 1
expect cue 0
expect cue_open 0
tap HOME
expect page 0
tap SEL
wait 125
expect cue 1
tap SEL
wait 650
expect checksum 1308617023
expect consistent 1
""")
print('Project tests passed')
