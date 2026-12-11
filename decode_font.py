import re

def load(path, const):
    txt=open(path).read()
    mb=re.search(const+r'Bitmaps\[\][^=]*=\s*\{(.*?)\};', txt, re.S)
    mg=re.search(const+r'Glyphs\[\][^=]*=\s*\{(.*?)\};', txt, re.S)
    bm=[int(x,16) for x in re.findall(r'0x([0-9A-Fa-f]+)', mb.group(1))]
    gl=[]
    for g in re.findall(r'\{\s*(-?\d+),\s*(-?\d+),\s*(-?\d+),\s*(-?\d+),\s*(-?\d+),\s*(-?\d+)\s*\}', mg.group(1)):
        gl.append(tuple(int(v) for v in g))
    return bm,gl

for path,const in [('include/ru_font.h','RuCyr8'),('include/ru_font16.h','RuCyr16')]:
    bm,gl=load(path,const)
    first=0x401
    labels={0x410:'A',0x411:'BE',0x412:'VE',0x416:'ZHE',0x419:'EN',0x41D:'EM',0x41E:'O',0x421:'SHORTI',0x425:'TE',0x42D:'E',0x445:'SHORTI_LOW',0x44D:'E_LOW',0x451:'IO_LOW'}
    for cp in [0x410,0x411,0x412,0x416,0x419,0x42D,0x451]:
        i=cp-first
        off,w,h,xa,xo,yo=gl[i]
        print(path, labels.get(cp,hex(cp)), f'w={w} h={h} adv={xa} off=({xo},{yo}) bytes={len(bm)}')
        for mode in ('MSB','LSB'):
            print(' ',mode)
            for yy in range(h):
                row=''
                for xx in range(w):
                    bit=yy*w+xx
                    b=bm[off+(bit>>3)]
                    on=((b>>(7-(bit&7)))&1) if mode=='MSB' else ((b>>(bit&7))&1)
                    row+='#' if on else '.'
                print('   ',row)
