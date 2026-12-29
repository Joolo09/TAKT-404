# SPDX-License-Identifier: MPL-2.0
"""Run the self-contained Alpha 28 checks. No external audio or device needed."""
import os,subprocess,sys
from pathlib import Path
app=Path(__file__).resolve().parents[1]
os.chdir(app)
if not Path(os.environ.get("TAKT_HOST","build/host/takt-404_host")).is_file():
    subprocess.run([sys.executable,'../base/tools/build.py','.','--host'],check=True)
for suite in 'pages memory history part sound cut loop zero panel'.split():
    subprocess.run([sys.executable,'tests/'+suite+'28.py'],check=True)
print('All nine Alpha 28 suites passed.')
