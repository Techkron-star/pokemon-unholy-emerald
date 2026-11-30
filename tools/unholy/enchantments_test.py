#!/usr/bin/env python3
"""Test production rune persistence/equipment/field/battle services on the host.

Only native mon codec, inventory, and battle-context boundaries are fake.
The actual ARM codec and renderer are checked separately against the built ROM.
"""
import argparse, os, subprocess, tempfile
from pathlib import Path

p = argparse.ArgumentParser(description=__doc__)
p.add_argument('--sanitize', action='store_true')
a = p.parse_args()
root = Path(__file__).resolve().parents[2]
flags = ['-std=gnu17', '-O1' if a.sanitize else '-O2', '-ffunction-sections', '-fdata-sections',
         '-DMODERN=1', '-DTESTING=0', '-DEMERALD', '-D__INTELLISENSE__',
         '-iquote', 'include', '-iquote', 'src', '-Wall', '-Wextra', '-Werror',
         '-Wno-pointer-to-int-cast', '-Wno-int-to-pointer-cast', '-Wno-attributes',
         '-include', 'tools/unholy/host_test_compat.h', '-Wno-sign-compare', '-Wno-ignored-qualifiers', '-Wno-unused-variable', '-Wno-unused-const-variable', '-Wno-unused-parameter']
if a.sanitize:
    flags += ['-g', '-fno-omit-frame-pointer', '-fsanitize=address,undefined',
              '-fno-sanitize-recover=all', '-no-pie']
sources = ['src/unholy_enchantments.c', 'src/battle_enchantments.c',
           'src/unholy_mon_identity.c', 'src/unholy_equipment.c', 'src/unholy_save.c',
           'src/unholy_cofradia_vault.c', 'tools/unholy/enchantments_test.c']
with tempfile.TemporaryDirectory(prefix='unholy-enchantments-') as folder:
    binary = str(Path(folder) / 'test')
    subprocess.run([os.environ.get('CC', 'gcc'), *flags, *sources, '-Wl,--gc-sections', '-o', binary], cwd=root, check=True)
    subprocess.run([binary], cwd=root, check=True)
