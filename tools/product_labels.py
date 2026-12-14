"""Generate original miniature bilingual labels for the shop's 3D stock.

Run with Pillow 10+ and the same Lato and Noto fonts as tools/letters.py.
One colour layer in the frontage sampler holds 55 labels and 11 notices.
The cell grid and the assignment of departments match shop_goods.hpp.
"""
from functools import lru_cache
import math
from pathlib import Path
import random

from PIL import Image, ImageDraw, ImageFont

LATIN = '/usr/share/fonts/truetype/lato/Lato-Black.ttf'
ITALIC = '/usr/share/fonts/truetype/lato/Lato-BlackItalic.ttf'
SANS = '/usr/share/fonts/opentype/noto/NotoSansCJK-Bold.ttc'
SERIF = '/usr/share/fonts/opentype/noto/NotoSerifCJK-Bold.ttc'

# zh, en, field, highlight, illustration. All products are fictional.
DEPARTMENTS = [
    [
        ('檸檬茶', 'LEMON TEA', 'f7bb20', 'b71c15', 'lemon'),
        ('烏龍', 'Oolong', '2b6352', 'efca79', 'leaf'),
        ('綠茶', 'JASMINE', 'd4e5ac', '126c37', 'leaf'),
        ('豆奶', 'Soy', 'f7ead3', '14456a', 'soy'),
        ('港式奶茶', 'Milk Tea', 'db823e', '662a24', 'cup'),
        ('特濃', 'DARK ROAST', '352c31', 'd89c57', 'cup'),
        ('蜜桃紅茶', 'PEACH', 'ed8c92', '9c2049', 'peach'),
        ('紅豆冰', 'RED BEAN', '6f3145', 'f7b9b2', 'soy'),
        ('茉莉', 'JASMINE TEA', 'f7f2ce', '3b735e', 'leaf'),
        ('菊花茶', 'Gold tea', 'eab129', 'bd4117', 'sun'),
        ('焙茶', 'ROAST TEA', '69201d', 'd9a153', 'leaf'),
    ],
    [
        ('氣泡', 'Spark', '1d8da2', 'c5f6ef', 'bubbles'),
        ('凍檸', 'Lime', '79af26', 'ffee91', 'lime'),
        ('純水', 'Pure', 'd8f6fa', '137dba', 'bubbles'),
        ('香橙', 'Orange', 'f98517', 'ffe72d', 'orange'),
        ('可樂', 'Cola', 'b71928', 'fff8df', 'bubbles'),
        ('藍莓', 'Berry', '4c2b83', 'ef80b5', 'berry'),
        ('牛乳', 'DAIRY', 'faf3e6', '1574b2', 'milk'),
        ('芒果', 'Mango', 'ffb815', '1c7747', 'orange'),
        ('蘋果汁', 'Apple', '8fb51b', '1f6930', 'lime'),
        ('椰汁', 'Coconut', '156361', 'e1f3a5', 'milk'),
        ('能量', 'SURGE', '182431', 'aef245', 'bolt'),
    ],
    [
        ('風味薯片', 'Crisps', 'e4b822', 'a20729', 'chips'),
        ('燒烤味', 'SMOKY BBQ', '9c251b', 'fbd32d', 'chips'),
        ('紫菜', 'SEAWEED', '114939', 'b1d93c', 'leaf'),
        ('花生', 'PEANUTS', 'e6933a', '711c12', 'soy'),
        ('曲奇', 'Cookie', '145399', 'fde9b9', 'cookie'),
        ('香脆', 'Crunch', 'be3221', 'ffce1d', 'chips'),
        ('蝦片', 'PRAWN', 'f1b199', 'bd2544', 'chips'),
        ('朱古力', 'Cacao', '481c19', 'f39e45', 'cookie'),
        ('紅莓糖', 'Sweet', 'be265d', 'f4e3a8', 'berry'),
        ('芝士', 'CHEESE', 'f79923', 'bd2e17', 'chips'),
        ('海鹽', 'Sea Salt', '285081', '83d1dc', 'chips'),
    ],
    [
        ('雲吞麵', 'WONTON', 'b61715', 'ffe29f', 'soup'),
        ('香辣麵', 'HOT HOT', '121f2b', 'ef3717', 'soup'),
        ('魚蛋粉', 'FISH BALL', 'fff1b7', 'e53522', 'soup'),
        ('咖喱麵', 'CURRY', 'f8a91b', '9b241f', 'soup'),
        ('小米', 'GRAINS', 'efe3bf', '326947', 'soy'),
        ('雞湯', 'Soup', '408032', 'fff1c8', 'soup'),
        ('粟米', 'Sweet Corn', '198168', 'ffc61c', 'soy'),
        ('香米', 'Rice', '913523', 'ffbe4a', 'soy'),
        ('抹茶', 'MATCHA', '8eb84e', '204435', 'leaf'),
        ('燕麥', 'Oats', '034677', 'ffdf72', 'cookie'),
        ('糯米糍', 'Mochi', 'f3ddd4', '86224c', 'berry'),
    ],
    [
        ('面紙', 'Soft', 'e1f5f2', '189a98', 'leaf'),
        ('泡泡浴', 'SOAP', 'dbf1ff', '2264af', 'bubbles'),
        ('牙膏', 'WHITE', 'ebf0ec', 'b32942', 'bolt'),
        ('花香', 'Bloom', 'f4d8ec', 'a11263', 'berry'),
        ('洗髮', 'HERBAL', '184f43', 'cdeaa3', 'leaf'),
        ('清新', 'FRESH', '125981', 'a5f2f4', 'bubbles'),
        ('香皂', 'Pure', 'f2ede1', '526488', 'sun'),
        ('桂花', 'FLORA', 'fec368', '894129', 'sun'),
        ('檸檬', 'CITRUS', 'f2edbc', '568338', 'lemon'),
        ('溫和', 'Mild', 'f5f0e2', '057468', 'leaf'),
        ('潤手', 'VELVET', 'f7e4ca', 'a9513d', 'peach'),
    ],
    [
        ('第二件半價', '2ND ITEM', 'dd2d16', 'ffde3d', '50%'),
        ('早晨優惠', 'BREAKFAST', '055e5f', 'ffd779', '$19'),
        ('新到', 'JUST IN', 'fea815', '9d2219', 'NEW'),
        ('今期精選', 'PICKS', '19477c', 'ffd328', '$12'),
        ('冰涼一夏', 'CHILLED', '5db3d5', '153c75', '2+1'),
        ('特價', 'DEAL', 'ffdb2e', 'bf271a', '$8'),
        ('每日新鮮', 'FRESH', '146448', 'f7d259', '$16'),
        ('會員優惠', 'MEMBERS', '7b1537', 'ffdb77', '-20%'),
        ('晚市優惠', 'EVENING', '152333', 'f8ac3b', '$25'),
        ('人氣之選', 'BEST SELLER', 'd34522', 'f7e48c', '$9'),
        ('限定優惠', 'TODAY ONLY', 'dcd7ad', '7a191e', '2/$15'),
    ],
]

W, H, S = 114, 209, 3


@lru_cache(maxsize=256)
def font(path, size):
    return ImageFont.truetype(path, size * S, index=4 if path in (SANS, SERIF) else 0)


def rgb(code):
    return tuple(bytes.fromhex(code))


def tint(a, b, t):
    return tuple(round(x + t * (y - x)) for x, y in zip(a, b))


def label(index, spec):
    zh, en, bg, accent, art = spec
    field, spot = rgb(bg), rgb(accent)
    rng = random.Random(396 + 1531 * index)
    off, ink = rgb('fffae7'), rgb('1f2933')
    dark = sum(x * k for x, k in zip(field, (.28, .58, .14))) < 146
    fg = off if dark else ink
    image = Image.new('RGB', (W * S, H * S), field)
    d = ImageDraw.Draw(image)

    def xy(points):
        return [(round(x * S), round(y * S)) for x, y in points]

    def oval(x, y, rx, ry, col):
        d.ellipse(xy([(x - rx, y - ry), (x + rx, y + ry)]), fill=col)

    def bar(x, y, a, b, col):
        d.rectangle(xy([(x, y), (a, b)]), fill=col)

    def poly(pts, col):
        d.polygon(xy(pts), fill=col)

    def line(pts, col, width=1.):
        d.line(xy(pts), fill=col, width=max(1, round(width * S)), joint='curve')

    def type_at(x, y, text, col, size=14, face=SANS, limit=96):
        f = font(face, size)
        while f.getlength(text) > limit * S and size > 3:
            size -= 1
            f = font(face, size)
        d.text((round(x * S), round(y * S)), text, fill=col, anchor='mm', font=f)

    for y in range(H):
        c = tint(field, off, .07 * (1 + math.cos(y * .055 + index)))
        bar(0, y, W, y + 1, c)
    # Different die cuts and bands across the print runs.
    style = index % 5
    if style == 0:
        poly([(-4, 192), (120, 139), (120, 212), (-4, 212)], spot)
        line([(0, 187), (W, 138)], off, 2)
    if style == 1:
        for i in range(-5, 14):
            line([(i * 13, 0), (i * 13 - 78, H)], tint(field, spot, .17), 4.)
    if style == 2:
        oval(82, 155, 110, 82, tint(field, spot, .3))
        oval(80, 155, 102, 79, tint(field, spot, .27))
    if style == 3:
        for i in range(13):
            line([(x, 18 + i * 14 + 5 * math.sin(.077 * x + i * .45))
                  for x in range(-1, 120, 2)], tint(field, spot, .21), 1.2)
    if style == 4:
        line([(8, 8), (106, 8), (106, 201), (8, 201), (8, 8)], spot, 1.5)
        line([(11, 11), (103, 11), (103, 198), (11, 198), (11, 11)], spot, .4)

    if index >= 55:
        bar(1, 12, 113, 40, spot)
        type_at(57, 25, en, field, 17, LATIN)
        type_at(57, 62, zh, fg, 26, SANS)
        oval(57, 124, 49, 45, spot)
        type_at(57, 124, art, field, 46, ITALIC, 92)
        type_at(57, 179, '精選貨品', fg, 10)
        type_at(57, 190, 'WHILE STOCKS LAST', fg, 6, LATIN)
        return image

    if style in (0, 4):
        type_at(57, 24, '香 港 製 造', fg, 7)
        type_at(57, 55, zh, fg, 30, SERIF, 87)
        type_at(57, 80, en, fg, 18, ITALIC, 86)
    elif style == 1:
        bar(0, 10, W, 28, spot)
        type_at(57, 19, 'SPECIAL SELECTION', field, 8, LATIN)
        type_at(57, 50, en, fg, 31, ITALIC, 97)
        type_at(57, 78, zh, fg, 20)
    elif style == 2:
        oval(57, 40, 50, 26, spot)
        type_at(57, 39, zh, field, 24)
        type_at(57, 79, en, fg, 16, LATIN)
    else:
        type_at(57, 25, en, fg, 20, LATIN)
        type_at(57, 58, zh, fg, 34, SERIF)
        bar(12, 83, 102, 85, spot)
    tea = rgb('357140')
    brown = rgb('673922')
    if art in ('lemon', 'lime', 'orange', 'peach', 'berry'):
        color = rgb({'lemon':'ffe135', 'orange':'f7821b', 'lime':'9ac918',
                     'peach':'fd9270', 'berry':'d43965'}[art])
        poly([(56, 110), (39, 101), (37, 88), (51, 96)], tea)
        poly([(54, 108), (75, 96), (84, 98), (64, 112)], rgb('8ab843'))
        for x, y, r in [(52, 126, 28), (77, 146, 21)]:
            oval(x, y + 2, r + 1, r + 1, tint(color, brown, .55))
            oval(x, y, r, r, color)
            if art in ('peach', 'berry'):
                oval(x - r * .35, y - r * .34, r * .16, r * .2, tint(color, off, .54))
            else:
                oval(x, y, r - 2, r - 2, off)
                for j in range(9):
                    points = [(x, y)]
                    for u in range(1, 9):
                        a = (j + u / 9) * math.tau / 9
                        points.append((x + math.cos(a) * (r - 5), y + math.sin(a) * (r - 5)))
                    poly(points, tint(color, off, rng.uniform(.06, .36)))
    elif art == 'leaf':
        for x, y, a in [(29, 100, 1), (88, 98, -1), (11, 128, 1), (96, 142, -1)]:
            poly([(x, y), (x + a * 16, y + 2), (x + a * 30, y + 27),
                  (x + a * 7, y + 18)], tea)
            poly([(x, y), (x + a * 16, y + 2), (x + a * 30, y + 27)], rgb('8cbd44'))
        line([(24, 97), (48, 122), (55, 142), (81, 110)], tea, 1.5)
    elif art == 'cup':
        oval(89, 134, 15, 17, off)
        oval(89, 134, 9, 10, field)
        oval(50, 156, 42, 8, off)
        oval(50, 126, 34, 29, off)
        bar(16, 113, 84, 130, off)
        oval(50, 113, 34, 10, off)
        oval(50, 114, 31, 8, brown)
        oval(50, 114, 23, 6, rgb('d29656'))
        oval(50, 115, 21, 5, brown)
    elif art in ('chips', 'soy', 'cookie'):
        count = {'chips': 8, 'soy': 21, 'cookie': 4}[art]
        for j in range(count):
            x, y = rng.randrange(26, 89), rng.randrange(107, 148)
            r = rng.randrange(5, 9) if art == 'soy' else rng.randrange(13, 19)
            height = r * (.58 if art == 'chips' else .86)
            oval(x, y + 2, r, height, brown)
            oval(x, y, r, height, rgb('f3bc47' if art != 'soy' else 'f2d89e'))
            oval(x, y - 2, r * .77, height * .74, rgb('f7cd64' if art != 'soy' else 'fbe7bb'))
            if art == 'cookie':
                for i in range(7):
                    oval(x + rng.randrange(-8, 9), y + rng.randrange(-8, 9), 2., 2., brown)
    elif art == 'soup':
        oval(57, 132, 41, 28, off)
        oval(57, 130, 41, 16, rgb('ffe7b0'))
        oval(57, 130, 38, 13, rgb('b24718'))
        for j in range(10):
            line([(x, 129 + j * .9 + math.cos(.39 * x + j) * 3) for x in range(29, 84)],
                 rgb('ffc953'), 1.1)
        for x, y in ((36, 128), (58, 135), (72, 131)):
            oval(x, y, 7, 5, off)
        for i in range(2):
            line([(53 + 7 * i, 126), (83 + 11 * i, 92)], brown, 2.8)
    elif art == 'bolt':
        poly([(72, 85), (27, 135), (54, 129), (37, 163), (91, 107), (62, 115)], spot)
    elif art == 'milk':
        for i in range(9):
            oval(10 + i * 11, 142 + 12 * math.sin(i), 18, 19, rgb('fffdf6'))
        poly([(0, 141), (W, 144), (W, 167), (0, 167)], rgb('fffdf6'))
    elif art == 'sun':
        for i in range(14):
            a = i * math.tau / 14
            oval(57 + math.sin(a) * 22, 126 + math.cos(a) * 22, 8, 7, off)
        oval(57, 126, 18, 18, rgb('f9a419'))
    else:
        for i in range(22):
            x, y, r = rng.randrange(15, 105), rng.randrange(91, 164), rng.randrange(3, 10)
            oval(x, y, r, r, off)
            oval(x + 1, y + 1, r - 1, r - 1, tint(field, spot, .42))
    # Weight, seam, and fine print are below the main supermarket eye-line.
    band = field if style != 0 else spot
    contrast = off if sum(band) < 389 else ink
    bar(12, 169, 102, 194, band)
    quantity = ['330 ml', '400 ml', '120 g', '230 g', '5 pcs'][index // 11]
    type_at(57, 176, quantity, contrast, 11, LATIN)
    type_at(57, 187, 'HONG KONG   •   QUALITY', contrast, 5, LATIN)
    for yy in (5, 203):
        bar(0, yy, W, yy + 1, tint(field, fg, .49))
    return image


def main():
    atlas = Image.new('RGB', (W * 11 * S, H * 6 * S))
    for j, items in enumerate(DEPARTMENTS):
        assert len(items) == 11
        for i, spec in enumerate(items):
            atlas.paste(label(j * 11 + i, spec), (i * W * S, j * H * S))
    atlas = atlas.resize((1254, 1254), Image.Resampling.LANCZOS)
    atlas.save(Path(__file__).resolve().parents[1] / 'data/packaging.jpg',
               quality=95, subsampling=0, optimize=True)


if __name__ == '__main__':
    main()
