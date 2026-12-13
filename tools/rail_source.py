from geo import *
import osmium as osm,pickle
class Relations(osm.SimpleHandler):
 def __init__(self):super().__init__();self.relations={};self.want=set()
 def relation(self,r):
  if r.tags.get('route') in ('train','subway','light_rail','railway','monorail','tram'):
   mem=[(m.type,m.ref,m.role) for m in r.members]
   self.relations[r.id]=(dict(r.tags),mem)
   self.want.update(m[1] for m in mem if m[0]=='w')
class Geometry(osm.SimpleHandler):
 def __init__(self,want):super().__init__();self.ways={};self.want=want
 def way(self,w):
  if w.id not in self.want and w.tags.get('railway') not in ('rail','subway','light_rail'):return
  pts=[(n.lon,n.lat) for n in w.nodes if n.location.valid()]
  if len(pts)<2:return
  x,z=xy(*map(np.array,zip(*pts)));p=np.column_stack([x,z])
  self.ways[w.id]=(dict(w.tags),p)
if __name__=='__main__':
 path='raw/hong-kong-latest.osm.pbf'
 r=Relations();r.apply_file(path)
 for i,(t,m) in r.relations.items():
  if t.get('route') not in ('tram','light_rail'):print(i,t.get('ref'),t.get('name:en',t.get('name')),t.get('from'),t.get('to'),len(m),flush=True)
 g=Geometry(r.want);g.apply_file(path,locations=True)
 pickle.dump((r.relations,g.ways),open('raw/routes.pickle','wb'))
