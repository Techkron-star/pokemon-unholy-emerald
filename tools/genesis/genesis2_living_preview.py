#!/usr/bin/env python3
"""Render the real C generator with the exact virtual GBA graphics banks."""
import argparse,json,struct,subprocess
from pathlib import Path
from PIL import Image,ImageDraw

def atlas(bank):
    data=bank['tiles'];pal=bank['palettes'];words=bank['metatiles']
    colors=[((v&31)*255//31,((v>>5)&31)*255//31,((v>>10)&31)*255//31) for v in pal]
    result=[]
    for mid in range(len(words)//8):
        im=Image.new('RGB',(16,16),colors[0])
        for layer in range(2):
            for part in range(4):
                v=words[mid*8+layer*4+part];tile=v&1023;p=(v>>12)*16
                for y in range(8):
                    for x in range(8):
                        sx=7-x if v&1024 else x;sy=7-y if v&2048 else y
                        b=data[tile*32+sy*4+sx//2];n=(b>>(4*(sx%2)))&15
                        if layer==0 or n:im.putpixel((part%2*8+x,part//2*8+y),colors[p+n])
        result.append(im)
    return result

def render(values,w,h,tiles):
    out=Image.new('RGB',(w*16,h*16))
    for k,v in enumerate(values):out.paste(tiles[v],(k%w*16,k//w*16))
    return out

def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--output',type=Path,default=Path('build/genesis2-living-previews'));a=p.parse_args()
    a.output.mkdir(parents=True,exist_ok=True)
    exe=a.output/'export'
    subprocess.run(['cc','-O2','-std=c99','-Iinclude',*['src/genesis2/'+n+'.c' for n in ['forest','world','topology','geography','climate','atlas','cache']],'tools/genesis/genesis2_export.c','-o',str(exe)],check=True)
    maps=json.loads(Path('build/genesis2-assets.json').read_text())['maps']
    names=['Route101','Route102','MauvilleCity','Route124','Underwater_Route124']
    panels=[]
    for name in names:
        m=next(m for m in maps if m['name']==name);tiles=atlas(m['visual']);w,h=m['width'],m['height']
        native=render([v&1023 for v in m['native']],w,h,tiles)
        cols=[native];labels=['Original']
        for seed in [1,12,25]:
            raw=a.output/f'{name}-{seed}.bin'
            subprocess.run([str(exe),str(seed),str(m['mapId']),str(raw),'appearance'],check=True,stderr=subprocess.DEVNULL)
            values=struct.unpack('<'+'H'*(w*h),raw.read_bytes());im=render(values,w,h,tiles)
            im.save(a.output/f'{name}-{seed}.png');cols.append(im);labels.append(f'Semilla {seed}')
        scale=min(1,1000/(4*w*16));cw,ch=int(w*16*scale),int(h*16*scale)
        panel=Image.new('RGB',(cw*4,ch+52),'#171c26');d=ImageDraw.Draw(panel);d.text((8,5),name,fill='#ffffff')
        for i,im in enumerate(cols):
            d.text((cw*i+8,26),labels[i],fill='#eeeeee');panel.paste(im.resize((cw,ch),Image.Resampling.NEAREST),(cw*i,52))
        panel.save(a.output/f'{name}-comparacion.png');panels.append(panel)
    sheet=Image.new('RGB',(max(p.width for p in panels),sum(p.height for p in panels)+16*(len(panels)-1)),'#11151c');y=0
    for im in panels:sheet.paste(im,(0,y));y+=im.height+16
    sheet.save(a.output/'Genesis_Mundo_Vivo_Comparacion.png')
    print(a.output/'Genesis_Mundo_Vivo_Comparacion.png')
if __name__=='__main__':main()
