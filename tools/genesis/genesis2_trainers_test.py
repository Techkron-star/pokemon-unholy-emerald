#!/usr/bin/env python3
"""Verify production trainer adapters and reproducible native bindings."""
import argparse
import os
from pathlib import Path
import subprocess
import tempfile
from genesis2_trainer_assets import ROOT, extract, render


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--sanitize', action='store_true')
    a = p.parse_args()
    assert (ROOT/'include/genesis2/trainers.generated.h').read_text() == render(ROOT), 'regenerate trainer assets'
    anchors, levels = extract(ROOT)
    assert anchors[('MAP_ROUTE102', 'TRAINER_CALVIN_1')] == anchors[('MAP_ROUTE102', 'TRAINER_CALVIN_5')]
    assert ('MAP_RUSTBORO_CITY_GYM', 'TRAINER_ROXANNE_1') not in anchors
    assert ('MAP_ROUTE119', 'TRAINER_BRENDAN_ROUTE_119_TREECKO') not in anchors
    assert levels['SPECIES_GLALIE'] == 42 and levels['SPECIES_SEALEO'] == 32
    flags = ['-std=gnu17', '-O1' if a.sanitize else '-O2', '-ffunction-sections', '-fdata-sections',
             '-DMODERN=1', '-DTESTING=0', '-DEMERALD', '-D__INTELLISENSE__',
             '-iquote', 'include', '-iquote', 'src', '-Wall', '-Wextra', '-Werror',
             '-Wno-pointer-to-int-cast', '-Wno-int-to-pointer-cast', '-Wno-attributes',
             '-include', 'tools/unholy/host_test_compat.h', '-Wno-sign-compare',
             '-Wno-ignored-qualifiers', '-Wno-unused-variable', '-Wno-unused-const-variable', '-Wno-unused-parameter']
    if a.sanitize:
        flags += ['-g', '-fno-omit-frame-pointer', '-fsanitize=address,undefined', '-fno-sanitize-recover=all', '-no-pie']
    with tempfile.TemporaryDirectory(prefix='genesis2-trainers-') as folder:
        binary = str(Path(folder)/'test')
        sources = ['src/genesis2/trainers.c', 'src/genesis2/trainer_ecology.c', 'src/genesis2/fauna.c',
                   'tools/genesis/genesis2_trainers_test.c']
        subprocess.run([os.environ.get('CC', 'gcc'), *flags, *sources, '-Wl,--gc-sections', '-o', binary],cwd=ROOT,check=True)
        subprocess.run([binary],cwd=ROOT,check=True)
    print(f'{len(anchors)} reproducible trainer/map bindings; {len(levels)} native evolution thresholds')


if __name__ == '__main__':
    main()
