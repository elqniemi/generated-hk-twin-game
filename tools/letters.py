"""Subset fonts as equal-grid glyphs so Chinese shop names work offline."""
from PIL import Image,ImageFont,ImageDraw
from pathlib import Path
import pickle,struct,json,math,zlib
from inspect_tile import all_tiles, read
letters=set(map(chr,range(32,127)))
letters.update('香港街市有限公司新發藥房餐廳大酒樓粉麵茶冰室金行珠寶電器銀行便利店美食茶莊港式餅家燒味海鮮小館車站入口出口往乘客務中心月台客務中心售票機洗手間請勿靠近車門小心月台空隙化妝品超級市場眼鏡公司水果潮流服飾麵包花店紅綠的士巴士九龍新界通道隧道行人天橋升降機東南西北廣場大廈上海粥粉雲吞奶茶港鐵道網絡樓層維多利亞海港風雨晴夜景探索連接地圖前往街道魚蛋深井燒鵝永安和興榮華昌記明美德寶龍祥順生利福萬豐樂好佳景泰星百合成蘭香翠日富豪茶莊百貨銀行地產中心麥當勞百佳商店地下出閘入閘客務中心自動扶梯路行人專用區的士請排隊急凍肉類藥業士多手機數碼攝影電訊商城找換外幣時裝鞋履購物中心零食物語廚房廚具酒吧工業聖文學校街景旅程本地地鐵觀塘荃灣島綫東鐵屯馬迪士尼機場快綫南港島將軍澳大嶼山動感體驗街頭世界金鐘旺角紅磡堅尼地城路網交通路線深水埗銅鑼灣尖沙咀→←↓↑↗↘·—°©…×＋－')
for k,i in [('roads',4),('shops',2),('buildings',3),('points',2),('parks',2)]:
 for row in pickle.load(open('raw/'+k+'.pickle','rb')):letters.update(row[i])
for f in Path('src').rglob('*'):
 if f.suffix in ('.cpp','.hpp'):letters.update(f.read_text())
letters.update(Path('data/stations.txt').read_text())
plates=Path('raw/surface/names.txt')
if plates.exists():letters.update(plates.read_text())
for f in Path('raw/maps/extracted').rglob('*.geojson'):
 if f.name in ['amenity.geojson','occupant.geojson']:
  for u in json.load(open(f))['features']:
   for s in (u['properties'].get('name') or {}).values():letters.update(s or '')
# Include names recorded only as indoor observations or official addresses.
# Public geographic labels are copied as text rather than approximated in
# an image. This also covers bilingual labels absent from the source PBF.
for dataset in ('blocks','indoor','metro','stops','addresses'):
 for key,items in all_tiles(dataset):
  for *_,name,p,extra in items:letters.update(name)
for *_,name,p,extra in read("atlas",1000,1000):letters.update(name)
# Pedestrian streets and named estates are stored once per graph.
with open('data/routes.hk','rb') as routes:
 n,=struct.unpack('<I',routes.read(4))
 directory=routes.read(n*16)
 for _,_,offset,size,_ in struct.iter_unpack('<hhIII',directory):
  routes.seek(offset)
  records=zlib.decompress(routes.read(size))
  count,=struct.unpack_from('<I',records,12)
  at=16
  for j in range(count):
   size,=struct.unpack_from('<H',records,at)
   at+=2
   letters.update(records[at:at+size].decode())
   at+=size
letters=sorted(c for c in letters if c.isprintable())
# A small per-glyph distance field preserves edge shape across mip levels,
# including thin arrows and Latin punctuation next to Chinese text.
import numpy as np
from scipy.ndimage import distance_transform_edt
print('letters',len(letters),flush=True)
cn=ImageFont.truetype('/usr/share/fonts/opentype/noto/NotoSansCJK-Bold.ttc',120,index=4)
en=ImageFont.truetype('/usr/share/fonts/truetype/lato/Lato-Bold.ttf',120)
N=48
assert len(letters)<=6800, "letter grid exceeds 4096 pixels"
im=Image.new('L',(80*N,math.ceil(len(letters)/80)*N));draw=ImageDraw.Draw(im)
with open('raw/letters.hk','wb') as out:
 for i,c in enumerate(letters):
  font=en if ord(c)<256 else cn
  patch=Image.new('L',(144,144))
  ImageDraw.Draw(patch).text((72,108),c,font=font,fill=255,anchor='ms')
  encoded=np.asarray(patch)>127
  if encoded.any():
   dist=distance_transform_edt(encoded)-distance_transform_edt(~encoded)
   spacing=np.clip(127.5+dist*10.4,0,255)
   value=spacing.reshape(N,3,N,3).mean(axis=(1,3))
   value[[0,-1]]=0;value[:,[0,-1]]=0
   im.paste(Image.fromarray(np.uint8(value)),((i%80)*N,(i//80)*N))
  out.write(struct.pack('<If',ord(c),font.getlength(c)/(N*3)))
im.save('raw/letters.png',compress_level=7)
for suffix in ['png','hk']:
 Path('raw/letters.'+suffix).replace('data/letters.'+suffix)
print(len(letters),im.size)
