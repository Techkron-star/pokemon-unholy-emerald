#!/usr/bin/env python3
"""Inject an isolated test fixture into unused ROM tail and execute real ARM code."""
import argparse, os, shlex, subprocess, tempfile
from pathlib import Path
p = argparse.ArgumentParser(description=__doc__)
p.add_argument('--core', required=True, type=Path)
p.add_argument('--rom', type=Path, default=Path('pokeemerald.gba'))
p.add_argument('--elf', type=Path, default=Path('pokeemerald.elf'))
p.add_argument('--ui-output', type=Path)
a = p.parse_args()
root = Path(__file__).resolve().parents[2]
build = a.core.resolve().parent
source = Path((build/'CMakeCache.txt').read_text().split('CMAKE_HOME_DIRECTORY:INTERNAL=')[1].splitlines()[0])
flags = (build/'CMakeFiles/mgba_libretro.dir/flags.make').read_text()
defs = shlex.split(next(l for l in flags.splitlines() if l.startswith('C_DEFINES =')).partition('=')[2])
with tempfile.TemporaryDirectory(prefix='unholy-enchantments-arm-') as folder:
    folder = Path(folder); obj = folder/'fixture.o'; elf = folder/'fixture.elf'; binary = folder/'fixture.bin'
    ld = folder/'fixture.ld'
    ld.write_text('SECTIONS { .text 0x09F00000 : { *(.text*) *(.rodata*) } /DISCARD/ : { *(.ARM.attributes) *(.comment) *(.data*) *(.bss*) } }')
    subprocess.run(['arm-none-eabi-gcc', '-mthumb', '-mthumb-interwork', '-mabi=apcs-gnu', '-mcpu=arm7tdmi', '-fno-short-enums', '-Os', '-std=gnu17', '-ffreestanding', '-fno-builtin', '-DMODERN=1', '-DTESTING=0', '-DEMERALD', '-D__INTELLISENSE__', '-iquote', 'include', '-c', 'tools/unholy/enchantments_arm_fixture.c', '-o', str(obj)], cwd=root, check=True)
    subprocess.run(['arm-none-eabi-ld', '-T', str(ld), '--just-symbols='+str(a.elf.resolve()), '--gc-sections', '--entry=Enchantment_ArmFixture', str(obj), '-o', str(elf)], cwd=root, check=True)
    subprocess.run(['arm-none-eabi-objcopy', '-O', 'binary', str(elf), str(binary)], check=True)
    symbols = {s[7]:int(s[1],16) for l in subprocess.check_output(['arm-none-eabi-readelf','-sW',str(elf)],text=True).splitlines() if len(s:=l.split())>=8 and s[0].endswith(':') and s[0][:-1].isdigit()}
    data = bytearray(a.rom.read_bytes()); injection = binary.read_bytes(); offset = 0x1F00000
    assert len(data) == 32*1024*1024 and len(injection) < 0x100000
    # Refuse to overwrite real game content if the ROM grows into this tail.
    assert set(data[offset:offset+len(injection)]) <= {0, 255}
    data[offset:offset+len(injection)] = injection
    rom = folder/'fixture.gba'; rom.write_bytes(data)
    probe = folder/'probe'
    subprocess.run(['cc','-O2','-std=c11',*defs,'-I'+str(source/'include'),'-I'+str(build/'include'),'tools/unholy/enchantments_arm_probe.c','-L'+str(build),'-Wl,-rpath,'+str(build),'-l:'+a.core.name,'-o',str(probe)], cwd=root, check=True)
    subprocess.run([str(probe),str(rom),f'{symbols["Enchantment_ArmFixture"]:x}',f'{symbols["AssertfCrashScreen"]:x}'], cwd=root, check=True)

    if a.ui_output:
        subprocess.run(['python3', 'tools/unholy/enchantments_ui_test.py', '--core', str(a.core.resolve()), '--rom', str(rom), '--entry', f'{symbols["Enchantment_ArmUiFixture"]:x}', '--current', f'{symbols["Enchantment_ArmUiCurrent"]:x}', '--output', str(a.ui_output)], cwd=root, check=True)
