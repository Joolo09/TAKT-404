# SPDX-License-Identifier: MPL-2.0
"""Optional path to Alpha 15 host. Use canonical storage/latency fixtures."""
from pathlib import Path
exec(Path('tests/response14.py').read_text().split('if len(sys.argv)>1: old=')[0])
if len(sys.argv)>1:
    old=trial(Path(sys.argv[1]),'alpha15')
new=trial(host,'current')
if len(sys.argv)>1:
    assert all(n<o for n,o in zip(new[:3],old[:3]))
    assert all(n<=o for n,o in zip(new[3:],old[3:]))
    print('Preview improvement (ms):',[round((o-n)/44.1,2) for o,n in zip(old[:3],new[:3])])
    print('Loaded pads reach the measurement threshold no later than before')
