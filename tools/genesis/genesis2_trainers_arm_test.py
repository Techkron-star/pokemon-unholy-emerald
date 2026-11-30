#!/usr/bin/env python3
"""Execute production ecological adaptation and Pokemon generation on ARM."""
import argparse
from pathlib import Path
import shlex
import subprocess
import tempfile


def symbols(path):
    return {s[7]:int(s[1],16) for line in subprocess.check_output(
        ['arm-none-eabi-readelf','-sW',str(path)],text=True).splitlines()
        if len(s:=line.split())>=8 and s[0].endswith(':') and s[0][:-1].isdigit()}


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--core',type=Path,required=True)
    p.add_argument('--rom',type=Path,default=Path('pokeemerald.gba'))
    p.add_argument('--elf',type=Path,default=Path('pokeemerald.elf'))
    a=p.parse_args()
    build=a.core.resolve().parent
    source=Path((build/'CMakeCache.txt').read_text().split('CMAKE_HOME_DIRECTORY:INTERNAL=')[1].splitlines()[0])
    flags=(build/'CMakeFiles/mgba_libretro.dir/flags.make').read_text()
    defs=shlex.split(next(l for l in flags.splitlines() if l.startswith('C_DEFINES =')).partition('=')[2])
    with tempfile.TemporaryDirectory(prefix='genesis2-trainers-arm-') as name:
        folder=Path(name);obj=folder/'fixture.o';elf=folder/'fixture.elf';binary=folder/'fixture.bin'
        ld=folder/'fixture.ld'
        ld.write_text('SECTIONS { .text 0x09F00000 : { *(.text*) *(.rodata*) } /DISCARD/ : { *(.ARM.attributes) *(.comment) *(.data*) *(.bss*) } }')
        subprocess.run(['arm-none-eabi-gcc','-mthumb','-mthumb-interwork','-mabi=apcs-gnu','-mcpu=arm7tdmi',
                        '-fno-short-enums','-Os','-std=gnu17','-ffreestanding','-fno-builtin',
                        '-DMODERN=1','-DTESTING=0','-DEMERALD','-D__INTELLISENSE__','-iquote','include',
                        '-c','tools/genesis/genesis2_trainers_arm_fixture.c','-o',str(obj)],check=True)
        subprocess.run(['arm-none-eabi-ld','-T',str(ld),'--just-symbols='+str(a.elf.resolve()),
                        '--gc-sections','--entry=G2Trainers_ArmFixture',str(obj),'-o',str(elf)],check=True)
        subprocess.run(['arm-none-eabi-objcopy','-O','binary',str(elf),str(binary)],check=True)
        native=symbols(elf);data=bytearray(a.rom.read_bytes());injection=binary.read_bytes();offset=0x1F00000
        assert len(data)==32*1024*1024 and len(injection)<0x100000
        assert set(data[offset:offset+len(injection)])<={0,255},'fixture would overwrite ROM data'
        data[offset:offset+len(injection)]=injection;rom=folder/'fixture.gba';rom.write_bytes(data)
        probe=folder/'probe'
        subprocess.run(['cc','-O2','-std=c11',*defs,'-I'+str(source/'include'),'-I'+str(build/'include'),
                        'tools/genesis/genesis2_trainers_arm_probe.c','-L'+str(build),'-Wl,-rpath,'+str(build),
                        '-l:'+a.core.name,'-o',str(probe)],check=True)
        subprocess.run([str(probe),str(rom),f'{native["G2Trainers_ArmFixture"]:x}',f'{native["AssertfCrashScreen"]:x}'],check=True)


if __name__=='__main__':main()
