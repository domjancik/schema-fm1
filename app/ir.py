"""Enable fm1-base's optimized IR stack analysis without modifying the program."""
import shutil
import sys

shutil.copyfile(sys.argv[1], sys.argv[2])
