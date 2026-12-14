"""Vector title lettering and bilingual location supers for the Harbour short.

All masks are rasterized from the same em grid, including the two wide
counter shapes. Use straight alpha for the title cut into the distant sky.
"""
from functools import lru_cache

import cv2 as cv
import numpy as np
from PIL import Image, ImageDraw, ImageFont

LATIN = '/usr/share/fonts/truetype/lato/Lato-Black.ttf'
REGULAR = '/usr/share/fonts/truetype/lato/Lato-Bold.ttf'
CJK = '/usr/share/fonts/opentype/noto/NotoSansCJK-Bold.ttc'
GOLD = (255,182,51)
PAPER = (255,250,231)
PLACES = {
    'rainbow':('CHOI HUNG ESTATE','彩虹邨'),
    'square':('TIMES SQUARE','時代廣場'),
    'gate':('TEMPLE STREET','廟街'),
    'central':('LAN KWAI FONG','蘭桂坊'),
}


def ease(x):
    x = np.clip(x,0.,1.)
    return x*x*(3-2*x)


@lru_cache(None)
def letter(char):
    s=6
    canvas=Image.new('L',(120*s,200*s))
    draw=ImageDraw.Draw(canvas)
    def rect(x,y,r,b,colour=255,radius=0):
        draw.rounded_rectangle((x*s,y*s,r*s-1,b*s-1),radius*s,fill=colour)
    def poly(*coords,colour=255):
        draw.polygon([v*s for v in coords],fill=colour)
    if char=='H':
        rect(2,2,43,198)
        rect(77,2,118,198)
        rect(40,81,80,117)
    if char in 'OG':
        rect(1,0,119,200,255,52)
        rect(43,34,77,166,0,17)
        if char=='G':
            rect(69,69,120,88,0)
            rect(60,88,119,120)
    if char=='N':
        rect(2,2,39,198)
        rect(81,2,118,198)
        poly(2,2,41,2,118,198,79,198)
    if char=='K':
        rect(2,2,43,198)
        poly(33,90,77,2,120,2,77,84,120,198,74,198,49,126,37,146)
    if char=='A':
        poly(0,198,30,2,90,2,120,198,77,198,60,37,43,198)
        rect(29,128,95,162)
    if char in 'RB':
        rect(2,2,43,198)
        rect(9,2,116,112,255,41)
        rect(29,2,70,111)
        if char=='R':
            poly(48,101,91,93,119,198,75,198)
        else:
            rect(10,91,118,198,255,39)
            rect(29,91,75,198)
            rect(40,117,77,166,0,14)
            rect(42,117,59,166,0)
        rect(42,34,76,82,0,14)
        rect(42,34,58,82,0)
    if char=='U':
        rect(1,-60,119,200,255,52)
        rect(43,-30,77,165,0,17)
        rect(0,0,120,2,0)
    return np.asarray(canvas)


def over(frame,mask,x,y,colour,alpha=1,matte=None):
    """Composite only the intersecting ROI, including partially risen type."""
    h,w=frame.shape[:2]
    l=max(x,0); r=min(w,x+mask.shape[1])
    a=max(y,0); b=min(h,y+mask.shape[0])
    if r<=l or b<=a or alpha<=0:
        return
    dst=frame[a:b,l:r]
    amount=mask[a-y:b-y,l-x:r-x].astype('f')*(alpha/255)
    if matte is not None:
        amount*=matte[a:b,l:r]
    dst[:]=dst+(np.asarray(colour,dtype='f')-dst)*amount[...,None]


def word(frame,text,cx,cy,width,height,spacing,colour,alpha=1,matte=None,rise=None):
    h,w=frame.shape[:2]
    pen=0
    glyphs=[]
    for c in text:
        if c==' ':
            pen+=48
            continue
        glyphs.append((c,pen))
        pen+=120+spacing
    scale=width*w/(pen-spacing)
    for i,(c,x) in enumerate(glyphs):
        v,a=rise(i) if rise else (0,1)
        if a<=0:
            continue
        left=round((cx-width*.5)*w+x*scale)
        y=round((cy+v-height*.5)*h)
        mask=cv.resize(letter(c),(round(120*scale),round(height*h)),interpolation=cv.INTER_AREA)
        over(frame,mask,left,y,colour,alpha*a,matte)


@lru_cache(60)
def lettering(text,size,face,tracking=0):
    font=ImageFont.truetype(face,size,index=4 if face==CJK else 0)
    w=sum(font.getlength(ch) + tracking for ch in text)
    im=Image.new('L',(int(w+size),size*2))
    draw=ImageDraw.Draw(im)
    x=size*.2
    for ch in text:
        draw.text((x,size*1.35),ch,font=font,fill=255,anchor='ls')
        x+=font.getlength(ch)+tracking
    return np.array(im.crop(im.getbbox()))


def centered(frame,mask,y,colour,alpha):
    h,w=frame.shape[:2]
    over(frame,mask,(w-mask.shape[1])//2,round(y*h-mask.shape[0]/2),colour,alpha)


def opener(frame,depth,near,index):
    # The IFC and Bank of China towers pass in front of the letters. Keep
    # the lens-space threshold fixed in metres when the near plane changes.
    h,w=frame.shape[:2]
    cutoff=(1-near/2100.)/(1-near/12800.)
    visible=cv.compare(depth,float(cutoff),cv.CMP_GT)
    matte=cv.GaussianBlur(visible,(0,0),max(.44,h/1530.)).astype('f')*(1/255)
    end=ease((89-index)/9.)
    def rise(i):
        t=np.clip((index-4-i*1.65)/23.,0.,1.)
        return .43*(1-t)**3, ease(t*2.7)
    vermilion=(232,53,24)
    if w<h:
        width=.748+.00038*index
        word(frame,'HONG',.5,.202,width,.193,6,vermilion,.965*end,matte,rise)
        word(frame,'KONG',.5,.404,width,.193,6,vermilion,.965*end,matte,lambda i:rise(4+i))
    else:
        word(frame,'HONG KONG',.514,.307+.00046*index,.796+.00041*index,.344,7,
             vermilion,.965*end,matte,rise)
    # Establish what viewers are seeing even with sound disabled.
    a=ease((index-16)/12)*end
    if a:
        band=round(.38*h)
        amount=.36*ease(np.arange(band,dtype='f')/(.28*h))*a
        frame[-band:]=frame[-band:]*(1-amount[:,None,None])
        mask=lettering('IN-GAME FOOTAGE',round((31 if w<h else 34)*h/1080),
                       LATIN,round(6*h/1080))
        centered(frame,mask,.849 if w<h else .843,PAPER,.986*a)


def location(frame,name,index,length):
    en,zh=PLACES[name]
    h,w=frame.shape[:2]
    s=h/1080
    a=ease((index-3)/9)*ease((length-index-3)/8)
    if not a:
        return
    width=round(w*(1.64 if w<h else .62));height=round(.36*h)
    y,x=np.ogrid[-1:0:complex(height),0:min(w/width,1):complex(min(w,width))]
    shade=.58*ease(1-x)*ease(1+y)*a
    block=frame[-height:,:width]
    block[:]=block*(1-shade[...,None])
    left=round(.062*w)
    mask=lettering(zh,round(s*36),CJK,round(5*s))
    b=ease((index-3)/10)
    over(frame,mask,left,round(h*(.793+.022*(1-b))),GOLD,a)
    tag=lettering(en,round(s*(50 if w<h else 58)),LATIN,round(1.7*s))
    over(frame,tag,left,round(h*(.846+.02*(1-b))),PAPER,a)


def closing(frame,index):
    h,w=frame.shape[:2]
    s=h/1080
    a=ease((index-5)/16)
    if not a:
        return
    frame[:]=frame*(1-.5*a)+np.array([3,5,10],'f')*a
    def lift(i):
        t=ease((index-5-i*.84)/14)
        return .057*(1-t),t
    tall=w<h
    word(frame,'HARBOUR',.5,.442,(.823 if tall else .595)+.00018*index,
         .177 if tall else .266,7,PAPER,1,None,lift)
    centered(frame,lettering('香港',round((47 if tall else 60)*s),CJK,round(12*s)),
             .278 if tall else .219,GOLD,a)
    centered(frame,lettering('PLAY IN YOUR BROWSER',round((20 if tall else 25)*s),LATIN,round(4*s)),
             .611 if tall else .679,GOLD,ease((index-14)/12))
    centered(frame,lettering('hongkongtwinthegame.elmeriniemi.com',round((34 if tall else 44)*s),REGULAR,0),
             .668 if tall else .746,PAPER,ease((index-17)/12))
    # Keep the source credit with the picture when the video is shared.
    credit='© OpenStreetMap contributors  ·  openstreetmap.org/copyright'
    centered(frame,lettering(credit,round((23 if tall else 25)*s),REGULAR),
             .859 if tall else .9,PAPER,.76*ease((index-21)/10))
