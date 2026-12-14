from geo import *
from feature_bytes import expand_page
def read(name,x,z):
 with open('data/'+name+'.hk','rb') as f:
  n,=struct.unpack('<I',f.read(4))
  entries=struct.iter_unpack('<hhIII',f.read(n*16))
  for i,j,o,s,l in entries:
   if x==i and z==j:break
  else:return
  f.seek(o)
  yield from decode(zlib.decompress(f.read(s)))
def all_tiles(name):
 with open('data/'+name+'.hk','rb') as f:
  n,=struct.unpack('<I',f.read(4))
  entries=struct.iter_unpack('<hhIII',f.read(n*16))
  for i,j,o,s,l in entries:
   f.seek(o)
   yield (i,j),decode(zlib.decompress(f.read(s)))
def decode(data):
  data=expand_page(data)
  offset=0
  def get(fmt):
   nonlocal offset
   res=struct.unpack_from('<'+fmt,data,offset);offset+=struct.calcsize('<'+fmt);return res
  def label():
   nonlocal offset
   n,=get('H');offset+=n;return data[offset-n:offset].decode()
  while offset<len(data):
   k,t,flags,idx,a,b,n=get('BBHIffH');text=label()
   p=np.frombuffer(data,dtype='f4',count=3*n,offset=offset).reshape(-1,3)
   offset+=12*n;extra=[]
   if k==1:
    for _ in range(get('H')[0]):extra.append((*get('HfB'),label()))
   if k==7:extra=get('H'*get('H')[0])
   yield k,t,flags,idx,a,b,text,p,extra
if __name__=='__main__':
 for k,t,flags,idx,a,b,text,p,extra in read('metro',48,0):
  if k==8 and p[0,1]<-16 and np.linalg.norm(p[0]-p[1])>5:print(t,flags,text,p.round(1).tolist())
  if k==7 and t==0 and p[0,1]<-16:print('floor',p.min(0),p.max(0),extra)
