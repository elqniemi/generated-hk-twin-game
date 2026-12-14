"""Bake two coverage masks per waterfront sign. No photographs are used.

Each row contains two 512x128 panels. The two channels carry independently
lit wordmarks and emblems. Shapes are intentionally simplified for reading at
harbour distance. See docs/skyline.md for sites, dates and approximations.
"""
from functools import lru_cache
from math import cos, sin, pi
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

S = 3
W, H = 512, 128
LATO = "/usr/share/fonts/truetype/lato/Lato-Black.ttf"
HEAVY = "/usr/share/fonts/truetype/lato/Lato-Heavy.ttf"
SERIF = "/usr/share/fonts/truetype/liberation/LiberationSerif-Bold.ttf"
HAN = "/usr/share/fonts/opentype/noto/NotoSansCJK-Bold.ttc"


@lru_cache(maxsize=8)
def letterform(face):
    return ImageFont.truetype(face, 96 * S, index=4 if face == HAN else 0)


class Mark:
    def __init__(self):
        self.paper = [Image.new("L", (W*S, H*S)) for _ in range(2)]
        self.draw = [ImageDraw.Draw(im) for im in self.paper]

    def word(self, text, bounds, face=LATO, k=0):
        font = letterform(face)
        x, y, x1, y1 = font.getbbox(text)
        stamp = Image.new("L", (x1-x, y1-y))
        ImageDraw.Draw(stamp).text((-x, -y), text, font=font, fill=255)
        l, t, r, b = bounds
        mask = stamp.resize(((r-l)*S, (b-t)*S), Image.Resampling.LANCZOS)
        self.paper[k].paste(255, (l*S, t*S), mask)

    def shape(self, pts, k=1, value=255):
        self.draw[k].polygon([(x*S, y*S) for x,y in pts], fill=value)

    def circle(self, x, y, radius, k=1, value=255):
        self.draw[k].ellipse(((x-radius)*S, (y-radius)*S, (x+radius)*S, (y+radius)*S), fill=value)

    def stroke(self, pts, width, k=1, value=255):
        self.draw[k].line([(x*S, y*S) for x,y in pts], width=width*S, fill=value, joint="curve")

    def emblem(self, index):
        if index == 0:  # HSBC
            self.shape([(16,64),(66,14),(166,14),(216,64),(166,114),(66,114)])
            for tri in [[(66,14),(116,64),(66,114)],[(166,14),(116,64),(166,114)]]:
                self.shape(tri, 1, 0)
                self.shape(tri, 0)
            self.word("HSBC", (235,20,496,108), SERIF)
        elif index == 1:  # AIA
            self.circle(100,67,56)
            self.shape([(42,73),(57,64),(67,52),(77,60),(97,32),(117,58),
                        (127,50),(140,64),(158,74),(158,125),(40,125)],1,0)
            self.stroke([(44,85),(65,78),(82,64),(97,44),(114,68),(125,60),(153,85)],5)
            self.stroke([(49,94),(80,81),(97,58),(112,80),(147,93)],4)
            self.stroke([(59,103),(89,92),(97,75),(107,92),(141,103)],3)
            self.word("AIA", (185,12,470,116), HEAVY)
        elif index == 2:  # YF Life
            self.shape([(16,20),(70,20),(99,64),(77,103)])
            self.shape([(97,17),(143,17),(85,112),(62,112)],0)
            self.word("YF LIFE", (151,16,493,80), HEAVY)
            self.word("萬 通 保 險", (200,87,436,118), HAN)
        elif index == 3:  # FWD
            self.word("FWD", (27,20,391,109))
            self.shape([(406,19),(445,19),(491,65),(446,110),(407,110),(452,65)])
        elif index == 4:
            self.word("SAMSUNG", (17,24,495,104))
        elif index == 5:  # Prudential
            self.circle(63,62,48)
            self.circle(63,62,41,1,0)
            self.shape([(29,56),(27,43),(42,28),(61,21),(76,25),(85,35),(84,43),
                        (76,49),(82,57),(75,59),(76,68),(65,67),(64,78),(86,100),
                        (32,100),(48,69),(43,57)])
            self.stroke([(38,53),(41,47),(53,44),(61,29),(73,28)],4,1,0)
            self.stroke([(37,94),(56,85),(73,92)],4,1,0)
            self.word("PRUDENTIAL", (119,32,497,91), SERIF)
        elif index == 6:  # CCB
            self.shape([(49,13),(89,13),(122,46),(82,46),(68,32),(36,64),
                        (68,96),(88,76),(121,76),(86,113),(50,113),(5,64)])
            self.shape([(53,63),(68,48),(83,63),(68,78)])
            self.word("中國建設銀行", (139,16,488,77), HAN)
            self.word("China Construction Bank", (144,84,482,112), HEAVY)
        elif index == 7:  # CITIC
            self.shape([(70,10),(126,63),(70,118),(15,63)])
            self.shape([(70,27),(108,63),(70,100),(33,63)],1,0)
            self.shape([(70,41),(94,63),(70,86),(46,63)])
            self.shape([(70,54),(80,63),(70,73),(60,63)],1,0)
            self.word("CITIC", (148,19,484,109))
        elif index == 8:  # China Resources
            for i in range(4):
                a = i*pi/2
                self.shape([(71+x*cos(a)-y*sin(a),64+x*sin(a)+y*cos(a))
                            for x,y in [(-4,-6),(-39,-40),(-22,-55),(6,-55),(6,-32),(25,-32),(10,-6)]])
            self.word("華 潤", (157,10,470,88), HAN)
            self.word("CHINA RESOURCES", (162,92,469,119), HEAVY)
        elif index == 9:
            self.word("新 鴻 基 地 產", (29,11,483,87), HAN)
            self.word("SUN HUNG KAI PROPERTIES", (41,93,471,117), HEAVY)
        elif index == 10:  # COSCO
            self.circle(68,64,50)
            self.circle(68,64,40,1,0)
            for y in [49,64,79]:
                self.stroke([(15,y),(47,y-6),(81,y+5),(124,y-1)],6,0)
            self.word("COSCO", (143,18,486,83))
            self.word("S H I P P I N G", (148,90,480,118), HEAVY)
        elif index == 11:
            self.word("永安", (14,19,158,109), HAN)
            self.word("WING ON", (183,28,499,100), SERIF)
        elif index == 12:
            self.circle(68,64,52)
            self.circle(68,64,41,1,0)
            self.stroke([(39,40),(97,40)],11)
            self.stroke([(39,88),(97,88)],11)
            self.stroke([(68,42),(68,86)],13)
            self.stroke([(17,64),(49,64)],10)
            self.stroke([(87,64),(119,64)],10)
            self.word("ICBC", (143,18,491,108))
        elif index == 13:
            self.word("standard", (32,14,353,58), HEAVY)
            self.word("chartered", (32,67,365,115), HEAVY)
            self.stroke([(468,15),(402,40),(465,66),(404,93)],18)
            self.stroke([(407,14),(474,43),(405,71),(467,108)],16,0)
        elif index == 14:
            self.circle(80,64,52)
            for x in [61,99]:
                self.circle(x,49,6,1,0)
            self.stroke([(46,69),(54,82),(67,89),(80,91),(96,88),(108,80),(114,68)],6,1,0)
            self.word("LEAD", (157,17,475,82))
            self.word("C A P I T A L", (166,89,468,113), HEAVY)
        elif index == 15:
            self.word("S.A.S.", (19,17,274,107))
            self.word("時捷電氣", (289,27,489,101), HAN, 1)
        return tuple(im.resize((W,H), Image.Resampling.LANCZOS) for im in self.paper)


def atlas():
    channels = [Image.new("L", (2*W,8*H)) for _ in range(2)]
    for i in range(16):
        for plane, tile in zip(channels, Mark().emblem(i)):
            plane.paste(tile, ((i % 2)*W, (i//2)*H))
    return Image.merge("LA", channels)


if __name__ == "__main__":
    atlas().save(Path(__file__).resolve().parents[1] / "data/harbour_marks.png", optimize=True)
