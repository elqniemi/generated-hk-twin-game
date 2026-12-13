"""Generate the compact plant cutouts and tiled surface atlas.

The first twelve cells are procedurally drawn. Red and green hold premultiplied
leaf reflectance, blue holds coverage so the existing RGB loader can be used.
The bottom row holds wrapped full-colour CC0 Poly Haven diffuse textures.
"""
from pathlib import Path
from math import sin, cos, pi
from random import Random
import hashlib
import urllib.request
from PIL import Image, ImageDraw
import numpy as np

SURFACES = {
    'japanese_camphor_bark':'d7196246d2e0d368f1b983e27b98a582',
    'rocky_trail':'f515d1f026fe4a022d5c182f191d60dc',
    'mossy_rock':'a57fbbf55269eb64f8d40708fe3af26c',
    'stony_dirt_path':'8fd2cfd0f6498288510429bd5a0bf0a1',
}
SIZE = 512
S = 2

def surface(name, expected):
    path = Path('raw/nature-'+name+'.jpg')
    if not path.exists():
        url = f'https://dl.polyhaven.org/file/ph-assets/Textures/jpg/1k/{name}/{name}_diff_1k.jpg'
        request = urllib.request.Request(url,headers={'User-Agent':'HKCityExplorer/1.0 asset preparation'})
        path.write_bytes(urllib.request.urlopen(request,timeout=60).read())
    if hashlib.md5(path.read_bytes()).hexdigest()!=expected:
        raise ValueError(f'Unexpected checksum for {name}')
    im = Image.open(path).convert('RGB').resize((480,480),Image.Resampling.LANCZOS)
    return Image.fromarray(np.pad(np.array(im),((16,16),(16,16),(0,0)),mode='wrap'))

def pt(v):
    return v.real*S, v.imag*S

def vec(a):
    return complex(sin(a),-cos(a))

def tone(g, warmth):
    return (min(255,int(g*warmth)),min(255,int(g)),255)

def plant(cell):
    rng = Random(2319+cell*199)
    rand = rng.uniform
    im = Image.new('RGB',(SIZE*S,SIZE*S))
    draw = ImageDraw.Draw(im)

    def branch(a,b,width,shade):
        bend = (b-a)*1j*rand(-.15,.15)
        mid = (a+b)*.5+bend
        col = tone(shade,1.14)
        draw.line([pt(a),pt(mid),pt(b)],col,max(1,int(width*S)))
        if width>1.5:
            draw.line([pt(a-width*.3),pt(mid-width*.3),pt(b)],tone(shade*1.35,1.12),max(1,int(width*.25*S)))

    def blade(a,delta,w,g,warm):
        # Curved elliptical margins on the large shoots, simple facets where
        # a leaf occupies only a few texels in the distant crown.
        b = a+delta
        normal = delta*1j*w/max(.1,abs(delta))
        m = a+delta*rand(.36,.6)
        g1 = g*rand(.61,.95)
        for side,shade in ((1,g),(-1,g1)):
            curve = normal*side
            if w<=2:
                polygon = [a,m*.7+a*.3+curve*.88,m+curve,.57*m+.43*b+curve*.68,b]
            else:
                polygon = [a+delta*t+curve*sin(pi*t**.92)**.83 for t in (0,.12,.27,.39,.5,.68,.85,.96,1)]
            draw.polygon([pt(v) for v in polygon],tone(shade,warm))
        if w>2.65:
            draw.line([pt(a),pt(.22*a+.78*b)],tone(g*1.12,warm+.05),1)
        if w>5:
            for j in range(1,6):
                t = j*.14
                for side in (-1,1):
                    edge = a+delta*(t+.14)+normal*side*.85*sin((t+.14)*pi)
                    draw.line([pt(a+delta*t),pt(edge)],tone(g*.97,warm+.06),1)

    def spray(origin,angle,length,g,leaf,slim):
        tip = origin+vec(angle)*length
        branch(origin,tip,length*.019,g*.59)
        warmth = rand(.55,.89)
        n = rng.randint(4,7)
        for j in range(n):
            t = (j+1)/n
            p = origin+(tip-origin)*t
            for sign in (-1,1):
                size = leaf*rand(.67,1.27)*(1.2-.34*t)
                direction = angle+sign*rand(.39,1.36)*(1.24-.5*t)
                d = vec(direction)*size
                blade(p,d,size*rand(.085,slim),g*rand(.51,1.33)*(.69+.45*t),warmth+rand(-.07,.08))
        blade(tip,vec(angle)*leaf,leaf*.16,g*1.1,warmth)

    if cell<4:
        # Many low-contrast internal shoots with sparse sunlit tips. The stem
        # only extends as far as the fork, joined to a tapered mesh in game.
        base = complex(256,508)
        limbs = []
        scaffold = []
        for j in range(5):
            arm = complex(256+(j-2)*52+rand(-11,11),rand(298,351)+abs(j-2)*28)
            branch(base,arm,rand(5,9),rand(38,69))
            scaffold.append(arm)
        for i in range(17):
            x = (i-8)*20+rand(-15,15)
            y = 115+rand(-28,58)+abs(x)*(.83 if cell!=2 else .53)
            if i%4==0:
                y+=rand(63,142)
            center = complex(256+x,y)
            root = scaffold[min(4,i*5//17)]
            joint = .48*root+.52*center+complex(rand(-29,29),rand(-26,22))
            branch(root,joint,rand(2,5),rand(34,71))
            branch(joint,center,2.1,rand(30,57))
            for j in range(5):
                tip = center+complex(rand(-37,37),rand(-36,44))
                branch(joint,tip,1.7,rand(38,77))
                limbs.append((rand(0,1),tip,rand(.65,1.25)))
        for depth,tip,tint in sorted(limbs):
            light = (.69+.31*depth)*tint*(1.55-tip.imag/410)
            for i in range(28):
                p = tip+complex(rand(-19,19),rand(-12,23))
                a = rand(-2.87,2.87)
                g = light*(90+36*cos(a))*rand(.61,1.16)
                spray(p,a,rand(11,39),g,rand(5,10),.26 if cell%2 else .17)
    elif cell in (4,5,6,7,9):
        base = complex(257,506)
        for i in range(13 if cell==9 else 8):
            x = rand(-158,158)
            center = complex(256+x,rand(103,265)+abs(x)*.25)
            joint = (center+base)*.5+complex(rand(-40,40),rand(-21,21))
            branch(base,joint,rand(3,7),60)
            branch(joint,center,rand(1,4),65)
            for j in range(13 if cell==9 else 8):
                t = rand(.21,1)
                p = (joint if cell!=9 else base)
                p += (center-p)*t
                a = rand(-1.55,1.55)+x*.0022
                if cell==7:
                    a = rand(1.6,4.7)
                spray(p,a,rand(33,81),rand(65,162)*(.52+t*.63),rand(19,38),.15 if cell in (5,7) else .29)
    elif cell==8:
        # Arching bipinnate fronds.
        for j in range(15):
            base = complex(rand(202,304),506)
            a = (j-7)*.15+rand(-.13,.13)
            length = rand(290,448)-125*abs(a)
            p = base
            tint = rand(.57,.87)
            for i in range(1,26):
                t = i/25
                angle = a*(.71+t)+rand(-.06,.06)
                q = p+vec(angle)*length/25
                branch(p,q,3.7-2.85*t,104)
                for side in (1,-1):
                    size = length*.18*(sin(pi*t)**.46)*rand(.89,1.12)
                    d = vec(angle+side*(1.3-.76*t))*size
                    blade(q,d,rand(.07,.13)*size,(60+105*t)*rand(.8,1.29),tint)
                p = q
    elif cell==10:
        for i in range(188):
            base = complex(rand(126,386),510)
            a = rand(-.91,.91)
            h = rand(141,482)*(1-abs(a)*.56)
            bend = rand(.39,1.65)
            p = base
            w = rand(.8,5.9)
            tint = rand(.68,1.16)
            g = rand(91,195)
            for j in range(15):
                f = j/15
                q = p+vec(a*(.4+bend*f))*h/15
                draw.line([pt(p),pt(q)],tone(g*(.39+.68*f),tint),max(1,int(w*S*(1-f*f))))
                p = q
    else:
        # A single broad leaf for bent 3D rosettes. Venation curves toward
        # the tip, with torn margins and warm discoloration along the rim.
        y,x = np.mgrid[0:SIZE,0:SIZE]
        t = 1-y/(SIZE-1)
        width = .91*np.sin(np.pi*t**1.19)**.71
        center = .09*np.sin(t*7)
        dx = 2*x/(SIZE-1)-1-center
        u = np.abs(dx)
        vein = t*31-3.85*u+1.55*u*u+np.sin(13*t)*.46
        width *= .994+.007*np.sin(vein*np.pi*2)+.004*np.sin(178*t)
        active = (u<width)&(t>.061)
        for i in range(15):
            active &= ~((u>rand(.35,.91))&(np.abs(vein-rand(3,27))<rand(.02,.13))&(dx*rng.choice([-1,1])>0))
        mid = np.abs(dx)<(.009+.027*(1-t))
        active |= mid&(t<.98)
        nr = np.random.default_rng(1284)
        light = (106+43*t+22*np.sin(dx*4.9)+14*np.sin(vein*2*np.pi)+
                 11*np.cos(vein*4*np.pi)+nr.normal(0,5,t.shape)+26*mid)
        warm = .59+.15*t+.27*mid+.27*(width-u<.024)
        value = np.stack((light*warm,light,255*np.ones_like(t)),axis=2)
        return Image.fromarray(np.uint8(np.clip(value*active[:,:,None],0,255)))

    bounds = im.getbbox()
    # Leave space for the mip filter even where leaves approach the cell edge.
    im = im.crop(bounds).resize((488,492),Image.Resampling.LANCZOS)
    result = Image.new('RGB',(SIZE,SIZE))
    result.paste(im,(12,10))
    # Subtle pigment variation survives antialiasing on large foreground leaves.
    pixels = np.array(result).astype(np.float32)
    nr = np.random.default_rng(7346+cell)
    grain = nr.normal(1,.044,(SIZE,SIZE))
    pigment = np.array(Image.fromarray(nr.normal(128,12,(64,64)).astype('uint8')).resize((SIZE,SIZE)))
    pixels[:,:,:2] *= (grain*pigment/128)[:,:,None]
    return Image.fromarray(np.uint8(np.clip(pixels,0,255)))

def main():
    atlas = Image.new('RGB',(4*SIZE,4*SIZE))
    for i in range(12):
        atlas.paste(plant(i),(i%4*SIZE,i//4*SIZE))
    for i,(name,expected) in enumerate(SURFACES.items()):
        atlas.paste(surface(name,expected),(i*SIZE,3*SIZE))
    atlas.save('data/nature.jpg.tmp',format='JPEG',quality=89,subsampling=0,optimize=True)
    Path('data/nature.jpg.tmp').replace('data/nature.jpg')
    print(Path('data/nature.jpg').stat().st_size)

if __name__ == '__main__':
    main()
