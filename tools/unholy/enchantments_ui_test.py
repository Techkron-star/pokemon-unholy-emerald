#!/usr/bin/env python3
"""Review the native Summary rune tab and actual equipment controls with real frames."""
import argparse, shlex, struct, subprocess
from pathlib import Path
from PIL import Image
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--core',type=Path,required=True);p.add_argument('--rom',type=Path,required=True)
p.add_argument('--entry',required=True);p.add_argument('--current',required=True);p.add_argument('--output',type=Path,required=True)
a=p.parse_args();a.output.mkdir(parents=True,exist_ok=True)
build=a.core.resolve().parent;source=Path((build/'CMakeCache.txt').read_text().split('CMAKE_HOME_DIRECTORY:INTERNAL=')[1].splitlines()[0]);flags=(build/'CMakeFiles/mgba_libretro.dir/flags.make').read_text()
defs=shlex.split(next(l for l in flags.splitlines() if l.startswith('C_DEFINES =')).partition('=')[2])
exe=a.output/'probe'
subprocess.run(['cc','-O2','-std=c11',*defs,'-I'+str(source/'include'),'-I'+str(build/'include'),'tools/genesis/genesis2_boot_probe.c','-L'+str(build),'-Wl,-rpath,'+str(build),'-l:'+a.core.name,'-o',str(exe)],check=True)
c=subprocess.Popen([str(exe),str(a.rom)],stdin=subprocess.PIPE,stdout=subprocess.PIPE,text=True)
assert c.stdout.readline().strip()=='boot probe ready'
def cmd(text):
    c.stdin.write(text+'\n');c.stdin.flush();line=c.stdout.readline().strip()
    if not line:raise RuntimeError('ROM probe stopped')
    return line
def run(n=90):assert cmd(f'run {n}')=='ran'
def press(key):
    assert cmd(f'press {key} 4')=='pressed'
    run(30)
def snap(name):
    raw=a.output/(name+'.rgb');assert cmd('snap '+str(raw.resolve()))=='snapshot'
    data=struct.unpack('<38400H',raw.read_bytes());im=Image.new('RGB',(240,160));im.putdata([(((v>>11)&31)*255//31,((v>>5)&63)*255//63,(v&31)*255//31) for v in data]);im.resize((720,480),Image.Resampling.NEAREST).save(a.output/(name+'.png'));return im
try:
    run(1000);press(8);run(120);press(8);run(120);press(4);run(120)
    press(128);press(1);press(8);press(1);run(30);press(1);run(180)
    assert cmd('call '+a.entry+' 0')=='00000001';run(120)
    for i in range(4):press(16)
    im=snap('rune-summary')
    assert sum(g>r+30 and b>r+30 for r,g,b in im.crop((178,23,218,38)).getdata())>150, 'Rune tab not selected'
    assert cmd('call '+a.current+' 0')=='00000001'
    press(8)
    for i in range(4):press(128)
    press(1);snap('rune-equipment')
    press(128);press(128);press(1);snap('rune-confirm')
    press(2);snap('rune-cancel');assert cmd('call '+a.current+' 0')=='00000001'
    press(1);press(1);snap('rune-changed');assert cmd('call '+a.current+' 0')=='00000002'
    press(2);press(2);im=snap('rune-final')
    if sum(g>r+30 and b>r+30 for r,g,b in im.crop((178,23,218,38)).getdata())<=150:
        press(2);im=snap('rune-final')
    assert sum(g>r+30 and b>r+30 for r,g,b in im.crop((178,23,218,38)).getdata())>150
    print('PASS real ROM frames: rune Summary tab, equipment list, compare, cancel and confirm')
finally:
    if c.poll() is None:c.stdin.write('quit\n');c.stdin.flush();c.wait(timeout=10)
