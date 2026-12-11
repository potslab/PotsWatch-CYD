import sys
from PIL import Image

def crop(src, box, scale, dst):
    im = Image.open(src)
    c = im.crop(box).resize(((box[2]-box[0])*scale, (box[3]-box[1])*scale), Image.NEAREST)
    c.save(dst)
    print(dst, c.size)

def count565(src, centers):
    # PNG is 888; map pixel to 565 and count matches of centers (+-1 step tolerance)
    im = Image.open(src).convert('RGB')
    w,h = im.size
    px = im.load()
    def to565(r,g,b): return ((r>>3)<<11)|((g>>2)<<5)|(b>>3)
    wanted = {c:0 for c in centers}
    for y in range(h):
        for x in range(w):
            r,g,b = px[x,y]
            v = to565(r,g,b)
            for c in centers:
                if abs(((v>>11)&31)-((c>>11)&31))<=1 and abs(((v>>5)&31)-((c>>5)&31))<=1 and abs((v&31)-((c)&31))<=1:
                    wanted[c]+=1
                    break
    return wanted

if __name__ == '__main__':
    crop('frames-r2/pet-on.png', (230,150,320,240), 4, 'frames-r2/pet-crop.png')
    crop('frames-r2/pet-off.png', (230,150,320,240), 4, 'frames-r2/petoff-crop.png')
    crop('frames-r2/fresh320.png', (90,20,230,160), 3, 'frames-r2/face-fresh-crop.png')
    crop('frames-r2/legacy320.png', (90,20,230,160), 3, 'frames-r2/face-legacy-crop.png')
    # PET palette (drawLilGuy in theme.cpp): hair 0x07FE, skin 0xFE9E, body 0xBB3F
    pet = count565('frames-r2/pet-on.png', [0x07FE,0xFE9E,0xBB3F])
    petoff = count565('frames-r2/pet-off.png', [0x07FE,0xFE9E,0xBB3F])
    print('PET_ON palette565:', pet)
    print('PET_OFF palette565:', petoff)
    # tee/shorts/shoes paints
    for name in ('fresh320','legacy320'):
        d = count565(f'frames-r2/{name}.png', [0x2104,0x1A7B,0xFEE0,0x07E0,0x19D1,0x4810,0xFFFF,0xFF2B,0xCB88])
        print(name, d)
