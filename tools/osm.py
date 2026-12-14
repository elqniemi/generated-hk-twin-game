"""Read the Geofabrik snapshot once. Preserve identity, language and ground-level tags."""
from geo import *
import osmium as osm, pickle, re
from collections import Counter
roads=[]; buildings=[]; parks=[]; shops=[]; points=[]; rails=[]
# A named interchange outline is often kilometres long. Drawing it as a
# narrow service road creates fake crossings across every arm of the junction.
non_roads={'junction','traffic_island','traffic_signals','disused','ladder','bus_stop','trailhead',
           'bridleway','proposed','construction','raceway','platform','corridor','steps','elevator'}
def number(x,default=0):
    m=re.match(r'(\d+(?:\.\d+)?)',x or '')
    return float(m[1]) if m else default
def label(t):
    """Keep the supplied scripts on their own lines. A literal vertical
    bar in an OSM label is punctuation, not a third display line."""
    def clean(s):
        return ' '.join((s or '').replace('|','·').split()).strip(' ·/')
    en=clean(t.get('name:en') or t.get('brand:en'))
    zh=clean(t.get('name:zh-Hant') or t.get('name:zh-HK') or t.get('name:zh') or t.get('name:yue'))
    n=clean(t.get('name') or t.get('brand'))
    han=r'[\u3400-\u9fff]'
    def remainder(name,part):
        if not part:return name
        at=name.casefold().find(part.casefold())
        if at<0:return name
        return clean(name[:at]+name[at+len(part):]).strip('()（） ')
    if not zh and re.search(han,n):
        if not en:
            parts=re.fullmatch(r'([\u3400-\u9fff（）·－\d]+)\s+([A-Za-z].*)',n)
            if parts:zh,en=map(clean,parts.groups())
            else:
                parts=re.fullmatch(r'([A-Za-z][^一-鿿]*?)\s+([\u3400-\u9fff（）·－\d]+)',n)
                if parts:en,zh=map(clean,parts.groups())
        if not zh:zh=remainder(n,en)
    if zh and re.search(han,zh) and en and not re.search(han,en):
        shorter=remainder(zh,en)
        if re.search(han,shorter):zh=shorter
    if not en and n and n!=zh:
        candidate=remainder(n,zh)
        if not re.search(han,candidate):en=candidate
    if not zh:return en or n
    if not en or zh.casefold()==en.casefold():return zh
    if re.search(han,en) and not re.search(han,zh):zh,en=en,zh
    if re.search(han,en):
        shortened=remainder(en,zh)
        if not re.search(han,shortened):en=shortened
    return (zh+'|'+en).strip('|')
def shop(idx,t,p):
    typ=t.get('shop') or t.get('amenity') or t.get('tourism')
    if not t.get('shop') and typ not in ('restaurant','fast_food','cafe','bar','bank','pharmacy','pub','clinic','dentist','hotel','ice_cream','doctors','bureau_de_change','post_office'):return
    if (t.get('level','0').split(';')[0] not in ('0','G','G/F','ground','0.0','')) or t.get('location')=='underground':return
    if label(t):shops.append((idx,typ,label(t),p))
class Extract(osm.SimpleHandler):
    def node(self,n):
        if not len(n.tags):return
        t=n.tags
        kind={'crossing':1,'traffic_signals':2,'street_lamp':3,'bus_stop':4}.get(t.get('highway')) or {'bench':5,'waste_basket':6,'telephone':7,'taxi':8,'bicycle_parking':9}.get(t.get('amenity'))
        if kind==1:
            control=t.get('crossing')
            if control=='traffic_signals' or t.get('crossing:signals')=='yes':kind=12
            elif control in ('unmarked','no','informal') or t.get('crossing:markings')=='no':kind=None
        if t.get('natural')=='tree':kind=10
        if kind:points.append((n.id,kind,label(t),xy(n.location.lon,n.location.lat)))
        if 'shop' in t or 'amenity' in t or 'tourism' in t:shop(n.id,t,xy(n.location.lon,n.location.lat))
    def way(self,w):
        t=w.tags; hw=t.get('highway'); rail=t.get('railway')
        if not (hw or rail or any(k in t for k in ('shop','amenity','building','building:part','leisure','landuse','natural','tourism','waterway'))):return
        pts=[(n.lon,n.lat) for n in w.nodes if n.location.valid()]
        if len(pts)<2:return
        x,z=xy(*map(np.array,zip(*pts)));p=np.column_stack([x,z])
        idx=w.id
        if hw and t.get('area')!='yes' and hw not in non_roads and t.get('indoor')!='yes':
            cls={'motorway':1,'trunk':1,'primary':2,'secondary':3,'tertiary':4,'residential':5,'unclassified':5,'service':6,'living_street':6,'pedestrian':7,'footway':8,'path':8,'track':8,'cycleway':9}.get(hw.replace('_link',''),6)
            ow=t.get('oneway') in ('yes','1','-1') or hw=='motorway'
            if t.get('oneway')=='-1':p=p[::-1]
            lanes=max(1,min(10,int(number(t.get('lanes'),(3 if cls==1 else 2 if cls<5 else 1) if ow else (4 if cls<=2 else 2 if cls<=5 else 1)))))
            width=number(t.get('width') or t.get('est_width'),lanes*(3.45 if cls<=3 else 3.08) if cls<=5 else {6:3.9,7:5,8:1.75,9:2.5}[cls])
            flags=lanes+16*ow+32*(t.get('bridge','no')!='no')+64*(t.get('tunnel','no')!='no')+128*(hw.endswith('_link'))
            roads.append((idx,cls,flags,min(50,max(.7,width)),label(t),p))
        if rail in ('rail','light_rail','tram','subway') and t.get('tunnel','no')=='no':
            rails.append((idx,rail,t.get('bridge','no')!='no',p))
        if len(p)<4 or not w.is_closed():return
        g=sh.Polygon(p)
        if 'building' in t or 'building:part' in t:
            buildings.append((idx,t.get('building') or t.get('building:part'),number(t.get('height'),number(t.get('building:levels'))*3.1),label(t),g))
        if t.get('leisure') in ('park','garden','pitch','playground','recreation_ground','nature_reserve','common','golf_course') or t.get('landuse') in ('grass','forest','recreation_ground','village_green','cemetery','meadow') or t.get('natural') in ('wood','grassland','water','beach','scrub','wetland') or t.get('waterway')=='riverbank':
            typ=2 if t.get('natural')=='water' or 'waterway' in t else 3 if t.get('natural')=='beach' else 4 if t.get('leisure') in ('pitch','playground') else 1
            parks.append((idx,typ,label(t),g))
        shop(idx,t,g.representative_point().coords[0])
if __name__=='__main__':
    Extract().apply_file('raw/hong-kong-latest.osm.pbf',locations=True)
    for k,v in dict(roads=roads,buildings=buildings,parks=parks,shops=shops,points=points,rails=rails).items():
        print(k,len(v),flush=True)
        tmp=Path('raw/'+k+'.pickle.tmp')
        with tmp.open('wb') as f:pickle.dump(v,f,protocol=5)
        tmp.replace(tmp.with_suffix(''))
