#!/usr/bin/env python3
"""Execute Mirage native warp/gates and render the real facade/collapse scene."""
import argparse
from pathlib import Path
import shlex
import struct
import subprocess
import tempfile
from PIL import Image


def symbols(path):
    return {s[7]:int(s[1],16) for line in subprocess.check_output(
        ['arm-none-eabi-readelf','-sW',str(path)],text=True).splitlines()
        if len(s:=line.split())>=8 and s[0].endswith(':') and s[0][:-1].isdigit()}


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--core',type=Path,required=True)
    p.add_argument('--rom',type=Path,default=Path('pokeemerald.gba'))
    p.add_argument('--elf',type=Path,default=Path('pokeemerald.elf'))
    p.add_argument('--output',type=Path,default=Path('build/genesis2-mirage-qa'))
    a=p.parse_args();a.output.mkdir(parents=True,exist_ok=True)
    build=a.core.resolve().parent
    source=Path((build/'CMakeCache.txt').read_text().split('CMAKE_HOME_DIRECTORY:INTERNAL=')[1].splitlines()[0])
    flags=(build/'CMakeFiles/mgba_libretro.dir/flags.make').read_text()
    defs=shlex.split(next(l for l in flags.splitlines() if l.startswith('C_DEFINES =')).partition('=')[2])
    native=symbols(a.elf)
    with tempfile.TemporaryDirectory(prefix='mirage-arm-') as folder:
        folder=Path(folder);obj=folder/'fixture.o';elf=folder/'fixture.elf';binary=folder/'fixture.bin'
        ld=folder/'fixture.ld'
        ld.write_text('SECTIONS { .text 0x09F00000 : { *(.text*) *(.rodata*) } /DISCARD/ : { *(.ARM.attributes) *(.comment) *(.data*) *(.bss*) } }')
        subprocess.run(['arm-none-eabi-gcc','-mthumb','-mthumb-interwork','-mabi=apcs-gnu','-mcpu=arm7tdmi',
                        '-fno-short-enums','-Os','-std=gnu17','-ffreestanding','-fno-builtin',
                        '-DMODERN=1','-DTESTING=0','-DEMERALD','-D__INTELLISENSE__','-iquote','include',
                        '-c','tools/genesis/genesis2_mirage_arm_fixture.c','-o',str(obj)],check=True)
        subprocess.run(['arm-none-eabi-ld','-T',str(ld),'--just-symbols='+str(a.elf.resolve()),
                        '--gc-sections','--undefined=Mirage_ArmVisit','--undefined=Mirage_ArmState',
                        '--undefined=Mirage_ArmOtherFossilAvailable','--undefined=Mirage_ArmAtNativeExit',
                        '--undefined=Mirage_ArmCoords','--entry=Mirage_ArmRulesFixture',
                        str(obj),'-o',str(elf)],check=True)
        subprocess.run(['arm-none-eabi-objcopy','-O','binary',str(elf),str(binary)],check=True)
        fixture=symbols(elf);data=bytearray(a.rom.read_bytes());injection=binary.read_bytes();offset=0x1F00000
        assert len(data)==32*1024*1024 and len(injection)<0x100000
        assert set(data[offset:offset+len(injection)])<={0,255},'fixture would overwrite ROM data'
        data[offset:offset+len(injection)]=injection;rom=folder/'fixture.gba';rom.write_bytes(data)
        exe=folder/'probe'
        subprocess.run(['cc','-O2','-std=c11',*defs,'-I'+str(source/'include'),'-I'+str(build/'include'),
                        'tools/genesis/genesis2_boot_probe.c','-L'+str(build),'-Wl,-rpath,'+str(build),
                        '-l:'+a.core.name,'-o',str(exe)],check=True)
        c=subprocess.Popen([str(exe),str(rom)],stdin=subprocess.PIPE,stdout=subprocess.PIPE,text=True)
        assert c.stdout.readline().strip()=='boot probe ready'
        def cmd(value):
            c.stdin.write(value+'\n');c.stdin.flush();line=c.stdout.readline().strip()
            if not line:raise RuntimeError('ROM probe stopped: '+value)
            return line
        def run(n=90):assert cmd(f'run {n}')=='ran'
        def press(key):
            assert cmd(f'press {key} 4')=='pressed'
            run(30)
        def call(name,arg=0):
            return int(cmd(f'call {fixture.get(name,native.get(name)):x} {arg:x}'),16)
        def snap(name):
            raw=a.output/(name+'.rgb');assert cmd('snap '+str(raw.resolve()))=='snapshot'
            values=struct.unpack('<38400H',raw.read_bytes());im=Image.new('RGB',(240,160))
            im.putdata([(((v>>11)&31)*255//31,((v>>5)&63)*255//63,(v&31)*255//31) for v in values])
            im.resize((720,480),Image.Resampling.NEAREST).save(a.output/(name+'.png'))
        try:
            run(1000);press(8);run(120);press(8);run(120);press(4);run(120)
            press(128);press(1);press(8);press(1);run(30);press(1);run(180)
            context=0x0203F700
            for i,name in enumerate(('sRuntime','sMirageEntrance','sMirageEntranceValid','gGenesis2Stats')):
                assert cmd(f'write {context+4*i:x} {native[name]:x}')=='written'
            result=call('Mirage_ArmRulesFixture',context)
            assert result==1, 'Mirage ARM rules failed at fixture line '+str(result)
            assert call('Mirage_ArmVisit',0)==1;run(240);snap('mirage-facade')
            assert call('Mirage_ArmVisit',1)==1
            for _ in range(30):
                run(120)
                if call('Mirage_ArmState')==2:break
            assert call('Mirage_ArmState')==2,'native collapse did not reach fossil state'
            snap('mirage-collapse');press(1);run(90)
            assert call('Mirage_ArmOtherFossilAvailable')==1
            assert call('Mirage_ArmVisit',2)==1;run(240);snap('mirage-after-collapse')
            assert call('Mirage_ArmState')==3
            # Walk to the real nonanimated exit door; do not call its warp
            # policy directly. With no generated runtime this uses fallback.
            for goal,key in (((19,65),128),((11,65),32)):
                for _ in range(24):
                    coords=call('Mirage_ArmCoords')
                    if (coords&65535,coords>>16)==goal:break
                    press(key)
                assert (coords&65535,coords>>16)==goal,('walk approach',goal,hex(coords))
            for _ in range(5):
                press(64)  # Native cave doors are entered from the south.
                run(120)
                if call('Mirage_ArmAtNativeExit')==1:break
            assert call('Mirage_ArmAtNativeExit')==1,'capsule exit did not return safely'
            snap('mirage-native-return')
            print('PASS Mirage ARM: goggles gate, six native warp cases, marker retirement, real facade/collapse, other-fossil unlock and walkable native return')
        except Exception:
            snap('mirage-failure');raise
        finally:
            if c.poll() is None:c.stdin.write('quit\n');c.stdin.flush();c.wait(timeout=10)

if __name__=='__main__':main()
