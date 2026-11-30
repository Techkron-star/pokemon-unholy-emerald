#!/usr/bin/env python3
"""Drive the real PokéMart to buy repeated/bulk runes and reject failed sales."""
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
    p.add_argument('--output',type=Path,default=Path('build/rune-vendor-qa'))
    a=p.parse_args();a.output.mkdir(parents=True,exist_ok=True)
    build=a.core.resolve().parent
    source=Path((build/'CMakeCache.txt').read_text().split('CMAKE_HOME_DIRECTORY:INTERNAL=')[1].splitlines()[0])
    flags=(build/'CMakeFiles/mgba_libretro.dir/flags.make').read_text()
    defs=shlex.split(next(l for l in flags.splitlines() if l.startswith('C_DEFINES =')).partition('=')[2])
    native=symbols(a.elf)
    with tempfile.TemporaryDirectory(prefix='rune-vendor-arm-') as folder:
        folder=Path(folder);obj=folder/'fixture.o';elf=folder/'fixture.elf';binary=folder/'fixture.bin'
        ld=folder/'fixture.ld'
        ld.write_text('SECTIONS { .text 0x09F00000 : { *(.text*) *(.rodata*) } /DISCARD/ : { *(.ARM.attributes) *(.comment) *(.data*) *(.bss*) } }')
        subprocess.run(['arm-none-eabi-gcc','-mthumb','-mthumb-interwork','-mabi=apcs-gnu','-mcpu=arm7tdmi',
                        '-fno-short-enums','-Os','-std=gnu17','-ffreestanding','-fno-builtin',
                        '-DMODERN=1','-DTESTING=0','-DEMERALD','-D__INTELLISENSE__','-iquote','include',
                        '-c','tools/unholy/rune_vendor_arm_fixture.c','-o',str(obj)],check=True)
        subprocess.run(['arm-none-eabi-ld','-T',str(ld),'--just-symbols='+str(a.elf.resolve()),
                        '--gc-sections','--undefined=RuneVendor_ArmRead','--undefined=RuneVendor_ArmSetMoney',
                        '--undefined=RuneVendor_ArmFillBag','--entry=RuneVendor_ArmShopSetup',
                        '--undefined=RuneVendor_ArmVisit',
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
        def read(address):return int(cmd(f'read {address:x}'),16)
        def has_task(name):
            target=native[name];base=native['gTasks']
            return any(read(base+40*i)==target and read(base+40*i+4)&255 for i in range(16))
        def require_task(name):
            assert has_task(name), 'Expected task '+name
        def snap(name):
            raw=a.output/(name+'.rgb');assert cmd('snap '+str(raw.resolve()))=='snapshot'
            values=struct.unpack('<38400H',raw.read_bytes());im=Image.new('RGB',(240,160))
            im.putdata([(((v>>11)&31)*255//31,((v>>5)&63)*255//63,(v&31)*255//31) for v in values])
            im.resize((720,480),Image.Resampling.NEAREST).save(a.output/(name+'.png'))
        def finish_message():
            for _ in range(8):
                if has_task('Task_BuyMenu'):return
                press(1)
            require_task('Task_BuyMenu')
        def choose_quantity(extra=0):
            press(1);run(30);require_task('Task_BuyHowManyDialogueHandleInput')
            for _ in range(extra):press(64)
            press(1);run(60)
        try:
            # Same real native-mode entry as the Summary UI test. No user save.
            run(1000);press(8);run(120);press(8);run(120);press(4);run(120)
            press(128);press(1);press(8);press(1);run(30);press(1);run(180)
            assert call('RuneVendor_ArmVisit')==1
            run(240);snap('rune-vendor-mtpyre')
            assert call('RuneVendor_ArmShopSetup',native['MtPyre_1F_Pokemart_Runes'])==1
            call('SetMainCallback2',native['CB2_InitBuyMenu']);run(120)
            require_task('Task_BuyMenu');snap('rune-counter')
            # A bag copy and PC copy already exist: neither makes stock unique.
            assert call('RuneVendor_ArmRead')==100000 and call('RuneVendor_ArmRead',1)==1
            choose_quantity(1);snap('rune-counter-confirm-two');press(1);run(60);finish_message()
            assert call('RuneVendor_ArmRead',1)==3,'two paid runes not delivered'
            assert call('RuneVendor_ArmRead')==84000,'local price/quantity mismatch'
            # Repeat another transaction, not merely two in the first order.
            choose_quantity();press(1);run(60);finish_message()
            assert call('RuneVendor_ArmRead',1)==4 and call('RuneVendor_ArmRead')==76000
            # Cancel a confirmed selection: no money or inventory mutation.
            choose_quantity();press(2);run(60)
            assert call('RuneVendor_ArmRead',1)==4 and call('RuneVendor_ArmRead')==76000
            finish_message()
            assert call('RuneVendor_ArmSetMoney',7999)==7999
            press(1);run(60);snap('rune-counter-insufficient-money')
            assert call('RuneVendor_ArmRead',1)==4 and call('RuneVendor_ArmRead')==7999
            finish_message()
            assert call('RuneVendor_ArmSetMoney',100000)==100000
            assert call('RuneVendor_ArmFillBag')==1
            choose_quantity();press(1);run(60);snap('rune-counter-full-bag')
            assert call('RuneVendor_ArmRead')==100000 and call('RuneVendor_ArmRead',1)==0
            finish_message()
            print('PASS real rune counter: local prices, existing bag/PC copies, bulk/repeated purchases, cancel, insufficient money and full bag')
        except Exception:
            snap('rune-counter-failure')
            raise
        finally:
            if c.poll() is None:c.stdin.write('quit\n');c.stdin.flush();c.wait(timeout=10)


if __name__=='__main__':main()
