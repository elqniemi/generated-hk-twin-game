"""Near field rain and focus for the four passenger takes.

All dimensions here are in metres. The rays come from the engine after
body pitch, road grade and the camera operator have been applied. Three
planes of water live on the two side windows and the windscreen. The
opaque scene depth holds out mullions, handles and other passengers.
"""
import math
from functools import lru_cache

import cv2 as cv
import numpy as np


def ease(t):
    x = float(np.clip(t, 0, 1))
    return x*x*(3-2*x)


@lru_cache(maxsize=256)
def cap(radius, stretch, skew):
    # Small drops sit on the glass. Surface tension holds up the cap and
    # gravity biases its lower lip, most noticeably on the larger beads.
    r = radius/2.
    ys = r*(1.+stretch*.12)
    w, h = math.ceil(r*1.36), math.ceil(ys*1.25)
    y, x = np.ogrid[-h:h+1, -w:w+1]
    y = y/ys
    q = 1.-((x/r+y*skew*.061)/(1.+y*.21))**2-y*y
    return (np.sqrt(np.maximum(q, 0))*r*(1.+.23*y)).astype('f')


def bead(field, x, y, d):
    h, w = d.shape
    x, y = round(x)-w//2, round(y)-h//2
    if y < 0 or y+h > field.shape[0] or x < 0 or x+w > field.shape[1]:
        return
    local = field[y:y+h, x:x+w]
    np.maximum(local, d, out=local)


class Panel:
    """Continuous glass in vehicle space, independent of screen resolution."""
    def __init__(self, seed, side):
        self.pxm = 1080.
        self.shape = (1780, 2700)
        self.side = side
        self.still = np.zeros(self.shape, 'f')
        rng = np.random.default_rng(seed)
        h, w = self.shape
        self.streaks = []
        # A long-tailed size distribution removes any regular spacing.
        for _ in range(10820):
            x, y = rng.uniform([0, 0], [w, h])
            scale = min(7.5, .82+rng.pareto(2.12)*1.46)
            if scale > 3.8 and rng.random() < .61:
                continue
            stretch = int(min(6, scale*rng.random()))
            bead(self.still, x, y, cap(round(scale*2), stretch, int(rng.integers(-2,3))))
        for _ in range(42):
            x, y = rng.uniform(0, w), rng.uniform(-h*.33, h*1.08)
            size = rng.uniform(.72, 1.32)
            speed = rng.uniform(64, 230)*size
            self.streaks.append((x, y, size, speed, rng.uniform(.6, 8.)))
        self.still = cv.GaussianBlur(self.still,(3,3),.52)

    def field(self, t):
        height = self.still.copy()
        for x, y, s, speed, start in self.streaks:
            age = t+start
            head = (y+(age+.214*math.sin(3.92*age))*speed)%(height.shape[0]+370)-130
            if head < 0:
                continue
            steps = 18
            travel = np.arange(steps, dtype='f')*(11.5*s)
            y = head-travel
            wave = 2.71*np.sin(y*.038+x)+1.4*np.sin(y*.082+start)
            xx = x+wave+self.side*y*.106
            path = np.stack((xx,y), axis=1).round().astype('int32')
            # The heavier runlets collect small beads they encounter.
            cv.polylines(height,[path],False,0.,round(8*s),cv.LINE_8)
            cv.polylines(height,[path[:13]],False,.8*s,round(2.65*s),cv.LINE_8)
            cv.polylines(height,[path[:5]],False,1.9*s,round(3.22*s),cv.LINE_8)
            bead(height,float(xx[0]),head,cap(round(10*s),6,self.side))
            bead(height,float(xx[4]),float(y[4]),cap(round(4*s),2,self.side))
        return height


class Glass:
    def __init__(self, name, size, rows):
        self.rays = np.fromfile(rows,'<f').reshape(-1,5,3)
        w,h = self.size = size
        self.x, self.y = np.meshgrid(np.arange(w,dtype='f'),np.arange(h,dtype='f'))
        self.to_clip = np.array([[2/w,0,1/w-1],[0,-2/h,1-1/h],[0,0,1]],'f')
        self.name = name
        self.seed = 2852+sum(map(ord,name))
        self.plates = {}

    def project(self, i, t, depth):
        bounds,eye,centre,dx,dy = self.rays[i]
        ray = np.column_stack((dx,dy,centre))@self.to_clip
        # The four corners bound a linear ray bundle completely. Skip
        # panes behind the operator without allocating their droplet field.
        corners=ray@np.array([[0,0,self.size[0],self.size[0]],[0,self.size[1],0,self.size[1]],[1,1,1,1]])
        surface = np.zeros_like(depth)
        inverse = np.zeros_like(depth)
        for side in (-1,0,1):
            axis = 0 if side else 2
            sign = side if side else 1
            dis = sign*bounds[axis]-eye[axis]
            if np.max(corners[axis]*sign) <= abs(dis)*.34:
                continue
            if side not in self.plates:
                self.plates[side] = Panel(self.seed+side,side)
            p = self.plates[side]
            # Projection of the homogeneous ray onto one finite pane.
            q = ray[axis]/dis
            a = 2-axis
            anchor = eye[a]-(bounds[2]-1.23 if side else 0.)
            level = 3.54 if eye[1]>2.8 else eye[1]
            u = (anchor*q+ray[a])*(p.pxm*(side or 1))+p.shape[1]*.5*q
            v = ((level-eye[1])*q-ray[1])*p.pxm+p.shape[0]*.5*q
            persp = np.stack((u,v,q))
            field = cv.warpPerspective(p.field(t),persp,self.size,
                                       flags=cv.INTER_LINEAR|cv.WARP_INVERSE_MAP)
            # q is inverse optical depth, in dioptres, just like depth.
            diop = q[0]*self.x+q[1]*self.y+q[2]
            mask = (diop>inverse)&(diop>depth*1.022+.004)
            np.copyto(surface,field,where=mask)
            np.copyto(inverse,diop,where=mask)
        return surface,inverse

    def composite(self, i, t, depth, sharp, background, focus, strength):
        field, inverse = self.project(i,t,depth)
        # Refract the sharp moving street, not the pre-defocused image.
        # The meniscus spreads out highlights on the illuminated side.
        height=cv.GaussianBlur(field,(3,3),.62)
        sx = cv.Sobel(height,cv.CV_32F,1,0,scale=.13)
        sy = cv.Sobel(height,cv.CV_32F,0,1,scale=.13)
        # A fused magnitude kernel can round the same gradient differently
        # as buffer alignment changes. At a remap boundary this selects a
        # different sample. Round the two products before summing them.
        gain = self.size[1]*.171/(.81+np.sqrt(sx*sx+sy*sy))
        ref = cv.remap(sharp, self.x-sx*gain,self.y-sy*gain,
                       cv.INTER_LINEAR,borderMode=cv.BORDER_REFLECT_101)
        caprim = np.clip(.46*sx-.96*sy,0,1)**3
        rim = np.clip(-sy+.37*sx,-.75,.95)
        colour = ref*(.69+.38*rim[...,None])+caprim[...,None]*np.array([.78,.84,.86],'f')
        # Defocus premultiplied droplet colour and coverage together, so
        # each retains its energy as the focus moves through the glass.
        wet = .84*np.minimum(1.,height*.79)
        image = np.dstack((colour*wet[...,None],wet)).astype('f')
        circle = np.minimum(12.,np.abs(inverse-focus)*strength*.75)
        blurred = cv.GaussianBlur(image,(7,7),1.37)
        soft = cv.resize(image,(self.size[0]//3,self.size[1]//3),interpolation=cv.INTER_AREA)
        soft = cv.resize(cv.GaussianBlur(soft,(9,9),1.71),self.size)
        a = np.minimum(1.,circle*.44)[...,None]
        b = np.maximum(0.,np.minimum(1.,(circle-2.31)/6.7))[...,None]
        mix = image+(blurred-image)*a
        mix += (soft-mix)*b
        return background*(1.-mix[:,:,3:])+mix[:,:,:3]
