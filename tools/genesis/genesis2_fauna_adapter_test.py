#!/usr/bin/env python3
"""Link native encounter/UI data code to an explicit save/world boundary."""
import argparse
import os
import subprocess
import tempfile
from pathlib import Path


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--sanitize', action='store_true')
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[2]
    cc = os.environ.get('CC', 'gcc')
    common = [cc, '-std=gnu17', '-O1' if args.sanitize else '-O2',
              '-ffunction-sections', '-fdata-sections', '-DMODERN=1',
              '-DTESTING=0', '-DEMERALD', '-D__INTELLISENSE__',
              '-iquote', 'include', '-iquote', 'src', '-Wall', '-Werror',
              '-Wno-pointer-to-int-cast', '-Wno-int-to-pointer-cast',
              '-Wno-attributes', '-Wno-unused-variable', '-Wno-unused-const-variable']
    if args.sanitize:
        common += ['-g', '-fno-omit-frame-pointer', '-fsanitize=address,undefined',
                   '-fno-sanitize-recover=all', '-no-pie']
    sources = ['src/wild_encounter.c', 'src/pokelocator_data.c',
               'src/genesis2/fauna.c', 'tools/genesis/genesis2_fauna_adapter_test.c']
    with tempfile.TemporaryDirectory(prefix='genesis2-fauna-native-') as folder:
        binary = str(Path(folder) / 'test')
        subprocess.run(common + sources + ['-Wl,--gc-sections', '-o', binary], cwd=root, check=True)
        subprocess.run([binary], cwd=root, check=True)


if __name__ == '__main__':
    main()
