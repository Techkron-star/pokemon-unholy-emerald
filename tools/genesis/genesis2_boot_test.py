#!/usr/bin/env python3
"""Drive the real ROM from its title through both World Creator entry paths."""
import argparse,shlex,struct,subprocess,zlib
from pathlib import Path
from PIL import Image

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--core',type=Path,required=True);p.add_argument('--rom',type=Path,default=Path('pokeemerald.gba'));p.add_argument('--elf',type=Path,default=Path('pokeemerald.elf'));p.add_argument('--nm',default='arm-none-eabi-readelf');p.add_argument('--output',type=Path,default=Path('build/genesis2-boot-qa'));a=p.parse_args()
    a.output.mkdir(parents=True,exist_ok=True)
    build=a.core.resolve().parent;source=Path((build/'CMakeCache.txt').read_text().split('CMAKE_HOME_DIRECTORY:INTERNAL=')[1].splitlines()[0]);flags=(build/'CMakeFiles/mgba_libretro.dir/flags.make').read_text()
    defs=shlex.split(next(l for l in flags.splitlines() if l.startswith('C_DEFINES =')).partition('=')[2])
    symbols={s[7]:int(s[1],16) for l in subprocess.check_output([a.nm,'-sW',str(a.elf)],text=True).splitlines() if len(s:=l.split())>=8 and s[0].endswith(':') and s[0][:-1].isdigit()}
    exe=a.output/'probe'
    subprocess.run(['cc','-O2','-std=c11',*defs,'-I'+str(source/'include'),'-I'+str(build/'include'),'tools/genesis/genesis2_boot_probe.c','-L'+str(build),'-Wl,-rpath,'+str(build),'-l:'+a.core.name,'-o',str(exe)],check=True)
    c=subprocess.Popen([str(exe),str(a.rom)],stdin=subprocess.PIPE,stdout=subprocess.PIPE,text=True)
    assert c.stdout.readline().strip()=='boot probe ready'
    def cmd(text):
        c.stdin.write(text+'\n');c.stdin.flush();line=c.stdout.readline().strip()
        if not line:raise RuntimeError('ROM probe exited unexpectedly')
        return line
    def run(n=90):assert cmd(f'run {n}')=='ran'
    def press(key):assert cmd(f'press {key} 2')=='pressed'
    def read(addr):return int(cmd(f'read {addr:x}'),16)
    def task(name):
        target=symbols[name];base=symbols['gTasks']
        active=[read(base+40*i) for i in range(16) if read(base+40*i+4)&255]
        if target not in active:
            snap('failure-'+name)
            names={v:k for k,v in symbols.items()}
            raise AssertionError((name,[names.get(v,hex(v)) for v in active]))
    def snap(name):
        raw=a.output/(name+'.rgb');assert cmd('snap '+str(raw.resolve()))=='snapshot'
        data=struct.unpack('<38400H',raw.read_bytes());im=Image.new('RGB',(240,160));im.putdata([(((v>>11)&31)*255//31,((v>>5)&63)*255//63,(v&31)*255//31) for v in data]);im.resize((720,480),Image.Resampling.NEAREST).save(a.output/(name+'.png'));return im
    try:
        run(1000);press(8);run(120);press(8);run(120)
        press(4);run(120);task('Task_G2CreatorInput')
        im=snap('creator')
        assert sum(60<r<160 and abs(r-g)<15 and abs(g-b)<15 for r,g,b in im.getdata())>400,'unreadable creator palette'
        press(1);run(2);task('Task_G2CreatorSeed');press(64);press(2);task('Task_G2CreatorInput')
        assert read(symbols['sSeedChars'])&255==0,'cancel edited committed seed'
        press(1);press(64);press(1);assert read(symbols['sSeedChars'])&255==1
        press(128);press(1);assert (read(symbols['sCreator']+4)>>8)&255==1
        press(8);task('Task_G2CreatorConfirm');press(2);task('Task_G2CreatorInput')
        press(8);press(1);run(30);task('Task_G2CreatorBoot')
        stats=symbols['gGenesis2Stats'];assert read(stats+32)==5
        seed=2166136261
        seed=((seed^ord('A'))*16777619)&0xffffffff
        assert read(stats)==seed
        snap('native-ready');press(2);task('Task_G2CreatorInput')
        press(1);assert (read(symbols['sCreator']+4)>>8)&255==0
        # Supply a CRC-valid prior world/config extension; cancellation must
        # preserve it byte for byte while the new cache is being prepared.
        block=read(symbols['gSaveBlock3Ptr'])+4
        record=bytearray(1620)
        struct.pack_into('<IHH',record,0,0x554E4834,1,0)
        struct.pack_into('<IIII',record,12+1040,0x47325731,0x020200,3,0xDEADBEEF)
        record[12+1056:12+1068]=bytes([71,87,67,1,7,1,0,0,0,0,0,0])
        struct.pack_into('<I',record,8,zlib.crc32(record[4:8]+record[12:]))
        for i in range(0,len(record),4):assert cmd(f'write {block+i:x} {int.from_bytes(record[i:i+4],"little"):x}')=='written' 
        before=a.output/'save-before.bin';after=a.output/'save-after.bin'
        assert cmd(f'dump {block:x} 1620 {before.resolve()}')=='dumped'
        press(8);press(1);run(180);task('Task_G2CreatorBoot')
        assert read(stats+32)==2 and read(stats+36)>0
        assert read(symbols['sCreatorHasLotad'])&255
        snap('procedural-progress');press(2);task('Task_G2CreatorInput')
        assert read(stats+32)==0 and not read(symbols['sCreatorHasLotad'])&255
        assert cmd(f'dump {block:x} 1620 {after.resolve()}')=='dumped'
        assert before.read_bytes()==after.read_bytes(),'cancel changed existing extension'
        press(2);run(120);task('Task_HandleMainMenuInput')
        press(1);run(120);task('Task_G2CreatorInput');snap('new-game-entry')
        press(128);press(1);press(8);press(1);run(30);press(1);run(180)
        snap('birch-after-boot')
        assert not read(symbols['sCreatorHasLotad'])&255
        print('PASS real ROM boot: SELECT and New Game, readable menu, seed edit/cancel, terrain, confirm/cancel, Lotad progress, native start and save preservation')
    finally:
        if c.poll() is None:
            c.stdin.write('quit\n');c.stdin.flush();c.wait(timeout=10)
if __name__=='__main__':main()
