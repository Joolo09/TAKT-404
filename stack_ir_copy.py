# SPDX-License-Identifier: MPL-2.0
# Enable fm1-base's optimised IR output for stack analysis, preserving the IR.
from shutil import copyfile
import sys
copyfile(sys.argv[1], sys.argv[2])
