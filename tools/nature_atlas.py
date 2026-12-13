"""Generate the compact plant cutouts and tiled surface atlas.

Eleven cells hold leaves with premultiplied red and green reflectance
and blue coverage. Cell 7 is a tileable overhead forest texture.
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
    if path.exists():
        data = path.read_bytes()
    else:
        url = f'https://dl.polyhaven.org/file/ph-assets/Textures/jpg/1k/{name}/{name}_diff_1k.jpg'
        request = urllib.request.Request(url,headers={'User-Agent':'HKCityExplorer/1.0 asset preparation'})
        with urllib.request.urlopen(request,timeout=60) as response:
            data = response.read()
    if hashlib.md5(data).hexdigest()!=expected:
        raise ValueError(f'Unexpected checksum for {name}')
    if not path.exists():
        path.parent.mkdir(parents=True,exist_ok=True)
        path.write_bytes(data)
    im = Image.open(path).convert('RGB').resize((480,480),Image.Resampling.LANCZOS)
    return wrapped(litter(im) if name=='stony_dirt_path' else im)

def wrapped(im):
    return Image.fromarray(np.pad(np.array(im),((16,16),(16,16),(0,0)),mode='wrap'))

def canopy():
    """Toroidal overhead relief of overlapping, irregular tree crowns.

    At the scale where individual branch cutouts are culled, approximate
    occlusion by the local height envelope. Lighting at runtime still comes
    from the world shader and terrain normals.
    """
    size = 480
    rng = np.random.default_rng(74492)
    y,x = np.mgrid[:size,:size]

    def field(n):
        tile = rng.normal(0,1,(n,n))
        # Smooth periodic bilinear value noise.
        k = x*n//size
        j = y*n//size
        u = (x*n/size)%1
        v = (y*n/size)%1
        u = u*u*(3-2*u)
        v = v*v*(3-2*v)
        s = tile[j,k]*(1-u)+tile[j,(k+1)%n]*u
        t = tile[(j+1)%n,k]*(1-u)+tile[(j+1)%n,(k+1)%n]*u
        return s*(1-v)+t*v

    height = np.zeros_like(x,dtype=float)
    hue = np.zeros_like(height)
    offsets = np.mgrid[-58:59,-58:59]
    for _ in range(193):
        a,b = rng.integers(0,size,2)
        r = rng.uniform(15,38)
        aspect = rng.uniform(.72,1.31)
        dz,dx = offsets
        shape = 1-(dz/(r*aspect))**2-(dx/r)**2
        mound = np.maximum(0,shape)**.55*r*rng.uniform(.57,1.27)
        index = (a+dz)%size,(b+dx)%size
        wins = mound>height[index]
        height[index] = np.where(wins,mound,height[index])
        hue[index] = np.where(wins,rng.normal(),hue[index])

    # Distort outlines coherently before adding smaller secondary crowns.
    index = (y+np.rint(field(47)*3.1+field(144)*1.3).astype(int))%size, \
            (x+np.rint(field(48)*3.2+field(147)*1.4).astype(int))%size
    height = height[index]
    hue = hue[index]
    broad = field(53)
    leaf = field(141)
    height += 3.2*broad+1.6*leaf+field(293)*.77
    ambient = np.zeros_like(height)
    for step in (2,5,11):
        for axis in (0,1):
            for d in (-step,step):
                ambient += np.tanh((height-np.roll(height,d,axis=axis))/(step+2))
    irregular = .086*broad+.14*leaf+rng.normal(0,.146,x.shape)
    light = np.clip(.77+.005*height+.066*ambient+irregular,.26,1.89)
    red = (34+5.9*hue+2.6*broad)*light**1.14
    green = (56+4.4*hue)*light
    blue = (32-2.7*hue)*light**.64
    pixels = np.stack((red,green,blue),axis=-1)
    return wrapped(Image.fromarray(np.uint8(np.clip(pixels,1,255))))

def litter(im):
    """Dry fallen leaves and twigs on the stony forest floor."""
    rng = Random(2269)
    rand = rng.uniform
    draw = ImageDraw.Draw(im,'RGBA')
    def point(v):
        return v.real,v.imag
    for _ in range(38):
        start = complex(rand(29,451),rand(29,451))
        delta = vec(rand(-pi,pi))*rand(8,28)
        a = point(start)
        b = point(start+delta*.47+delta*1j*rand(-.16,.16))
        c = point(start+delta)
        draw.line([a,b,c],(30,18,8,121),3)
        draw.line([a,b,c],(132,106,77,178),1)
    for _ in range(580):
        origin = complex(rand(0,480),rand(0,480))
        line = vec(rand(-pi,pi))*rand(5,21)
        rib = line*1j*rand(.10,.31)
        warm = rng.choice([(146,100,49),(137,107,60),(110,95,54),(98,65,41),(90,72,48)])
        c = np.array(warm)*rand(.69,1.26)
        for sx in (-480,0,480):
            for sy in (-480,0,480):
                p = origin+complex(sx,sy)
                if not (-24<p.real<504 and -24<p.imag<504):
                    continue
                q = p+line
                mid = p+line*.46
                pts = [p,mid+rib,q,mid-rib]
                draw.polygon([point(t+1+1j) for t in pts],(22,16,8,196))
                for side in (-1,1):
                    edge = [point(p+line*t+side*rib*sin(pi*t)**.77) for t in (0,.23,.49,.79,1)]
                    draw.polygon(edge,(*map(int,c*(1+side*.17)),198))
                draw.line([point(p),point(mid)],(*map(int,c*1.27),169),1)
    return im

def vec(a):
    return complex(sin(a),-cos(a))

def tone(g, warmth):
    return (min(255,int(g*warmth)),min(255,int(g)),255)

def plant(cell):
    rng = Random(2319+cell*199)
    rand = rng.uniform
    # Draw beyond the cell before fitting it around the fixed stem. Cropping
    # to the bounding box alone moves asymmetric limbs off their attachments.
    pad = 180
    im = Image.new('RGB',((SIZE+2*pad)*S,)*2)
    draw = ImageDraw.Draw(im)

    def pt(v):
        return (pad+v.real)*S, (pad+v.imag)*S

    def branch(a,b,width,shade):
        # The tips and the next fork share the very same centre point.
        delta = b-a
        bend = delta*1j*rand(-.16,.16)
        p = a
        for j in range(1,5):
            t = j*.25
            q = a+delta*t+bend*(4*t*(1-t))
            w = max(1,round(width*S*(1.09-.44*t)))
            draw.line([pt(p),pt(q)],tone(shade,1.14),w)
            if w>3:
                offset = abs(w)*.16
                draw.line([pt(p-offset),pt(q-offset)],tone(shade*1.52,1.14),max(1,w//4))
            p = q
        return bend

    def blade(a,delta,w,g,warm):
        # Two slightly rolled lamina halves and a curved midrib. Some older
        # leaves have a copper margin, while the newest tips are lime green.
        b = a+delta
        normal = delta*1j*w/max(.1,abs(delta))
        m = a+delta*rand(.39,.61)
        bend = normal*rand(-.63,.63)
        ratio = rand(.58,1.11)
        if w<2.1:
            draw.polygon([pt(v) for v in (a,m+bend+normal,b,m+bend-normal)],tone(g,warm))
            return
        phase = rand(.76,1.32)
        points = []
        for t in (0,.12,.27,.39,.5,.68,.85,.96,1):
            points.append((a+delta*t+bend*(4*t*(1-t)),normal*sin(pi*t**phase)**.86))
        for side,shade in ((1,g),(-1,g*ratio)):
            edge = [pt(p+side*r) for p,r in points]
            draw.polygon(edge+[pt(p) for p,_ in reversed(points)],tone(shade,warm))
            if w>5 and g>108:
                draw.line(edge,tone(shade*1.13,warm+.11),1)
        if w>3.1:
            draw.line([pt(p) for p,r in points[:-2]],tone(g*1.18,warm+.11),1)
        if w>6:
            for j in range(1,6):
                p,_ = points[j]
                q,r = points[j+1]
                for side in (-1,1):
                    draw.line([pt(p),pt(q+r*side*.86)],tone(g*.95,warm+.07),1)

    def spray(origin,angle,length,g,leaf,slim):
        warmth = rand(.62,.95)
        n = rng.randint(4,7)
        p = origin
        bend = rand(-.73,.73)
        for j in range(n):
            t = (j+1)/n
            a = angle+bend*t
            q = p+vec(a)*length/n
            draw.line([pt(p),pt(q)],tone(g*.63,1.12),max(1,int(S*length*.026*(1-.5*t))))
            p = q
            for sign in (-1,1):
                size = leaf*rand(.62,1.31)*(1.25-.37*t)
                direction = a+sign*rand(.56,1.52)*(1.2-.49*t)
                d = vec(direction)*size
                blade(p,d,size*rand(.085,slim),g*rand(.57,1.29)*(.71+.42*t),warmth+rand(-.09,.09))
        blade(p,vec(a)*leaf,leaf*.16,g*1.07,warmth)

    if cell==7:
        return canopy()
    if cell<7 or cell==9:
        # Each cell is a bough with secondary forks, not a whole tree. A few
        # open gaps survive the mip chain. Depth ordering and upward-facing
        # shoot tips supply the local self-shadow that a single texel lacks.
        base = complex(256,505)
        fine = cell<4
        shoots = []
        count = (6,5,7,5,4,5,4,4,0,6)[cell]
        droop = cell==3
        for i in range(count):
            u = (i/(count-1)-.5)*2
            x = 178*u+rand(-37,37)
            y = rand(80,198)+abs(x)*(.63 if cell in (1,5,9) else .34)
            if i==count//2:
                y -= 42
            tip = complex(256+x,y)
            joint = base+(tip-base)*rand(.24,.51)+complex(rand(-44,44),rand(-34,29))
            branch(base,joint,rand(6,11) if fine else rand(4,8),rand(48,85))
            bend = branch(joint,tip,rand(3,6),rand(48,78))
            for j in range(6 if fine else 4):
                t = .19+j*(.81/(5 if fine else 3))
                root = joint+(tip-joint)*t+bend*(4*t*(1-t))
                target = root+complex(rand(-84,84),rand(-87,19)+(37 if droop else 0))
                branch(root,target,rand(1.7,3.8),rand(45,76))
                depth = rand(.0,1.)
                light = (.81+.24*depth)*rand(.8,1.15)*(.72+.31*t)
                for k in range(26 if fine else 12 if cell==9 else 8):
                    a = rand(-2.51,2.51)
                    if droop:
                        a += pi
                    p = target+vec(a)*rand(1,54)
                    branch(target,p,1.25,rand(44,81))
                    strength = light*(1.+cos(a)*.23)*rand(.69,1.26)
                    shoots.append((depth+.08*rand(-1,1),p,a,strength))
        for depth,p,a,light in sorted(shoots):
            leaf = rand(7,13) if fine else rand(13,23) if cell==9 else rand(17,31)
            slim = .16 if cell in (1,5) else .28
            spray(p,a,leaf*rand(1.69,3.75),light*(112 if fine else 133),leaf,slim)
    elif cell==8:
        # A single curved rachis. The fan and its drooping silhouette
        # are assembled from separate, bent fronds in the world mesh.
        p = complex(256,506)
        for i in range(1,38):
            t = i/37
            a = sin(t*7)*.098
            q = p+vec(a)*12.6
            branch(p,q,5.3-4.1*t,129)
            if i>=4:
                for side in (-1,1):
                    size = 147*sin(pi*t**.68)**.79*rand(.88,1.08)
                    angle = a+side*(1.46-.86*t)+rand(-.038,.038)
                    for k in range(3):
                        start = q+vec(angle)*size*k*.28
                        blade(start,vec(angle-side*k*.1)*size*(1-k*.27),
                              rand(3.2,6.6)*(.62+.52*sin(pi*t)),(83+94*t)*rand(.91,1.24),
                              rand(.65,.94))
            p = q
        blade(p,vec(0)*29,4.7,175,.83)
    elif cell==10:
        for i in range(212):
            base = complex(rand(171,341),rand(483,510))
            a = rand(-.91,.91)
            h = rand(141,482)*(1-abs(a)*.56)
            bend = rand(.39,1.65)
            p = base
            w = rand(.8,5.9)
            tint = rand(.68,1.21)
            g = rand(106,202)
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

    x0,y0,x1,y1 = im.getbbox()
    center = (pad+SIZE//2)*S
    radius = max(center-x0,x1-center)
    bounds = (center-radius,y0,center+radius,y1)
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
    Path('data').mkdir(exist_ok=True)
    atlas.save('data/nature.jpg.tmp',format='JPEG',quality=89,subsampling=0,optimize=True)
    Path('data/nature.jpg.tmp').replace('data/nature.jpg')
    print(Path('data/nature.jpg').stat().st_size)

if __name__ == '__main__':
    main()
