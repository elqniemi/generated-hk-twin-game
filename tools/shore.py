"""Reconcile coastline limits with the 3D terrain plates. Some source
sheets contain sloped infill triangles over navigable harbour water.
"""
from geo import *
from scipy import ndimage as nd
import osmium as osm
import pickle
def extract():
    lines=[];piers=[]
    class Coast(osm.SimpleHandler):
        def way(self,w):
            coast=w.tags.get('natural')=='coastline'
            pier=w.tags.get('man_made') in ('pier','breakwater','groyne')
            if not (coast or pier):return
            pts=np.array([(n.lon,n.lat) for n in w.nodes if n.location.valid()])
            if len(pts)<2:return
            p=np.column_stack(xy(*pts.T))
            if coast:lines.append(sh.LineString(p))
            if pier:
                if w.is_closed() and len(pts)>=4:poly=sh.Polygon(p)
                else:poly=sh.LineString(p).buffer(1.7,cap_style=2)
                if not poly.is_empty:piers.append(poly)
    Coast().apply_file('raw/hong-kong-latest.osm.pbf',locations=True)
    pickle.dump((lines,piers),open('raw/shore.pickle','wb'))
    return lines,piers
def water():
    cache=Path('raw/sea.npy')
    if cache.exists():return np.load(cache,mmap_mode='r')
    import rasterio
    from rasterio.features import rasterize
    lines,piers=pickle.load(open('raw/shore.pickle','rb')) if Path('raw/shore.pickle').exists() else extract()
    transform=rasterio.Affine(5,0,-35002.5,0,5,-28002.5)
    src=np.load('raw/terrain.npy',mmap_mode='r')
    land=[]
    for part in sh.line_merge(sh.MultiLineString(lines)).geoms:
        pts=list(part.coords)
        if not part.is_closed:
            # Extract boundaries cut the two mainland shoreline chains at
            # the northern border. Close beyond the northern HK lattice.
            pts.extend([(pts[-1][0],-28100),(pts[0][0],-28100)])
        if len(pts)<4:continue
        g=sh.Polygon(pts)
        if not g.is_valid:g=sh.make_valid(g)
        land.append(g)
    sea=rasterize(land+piers,out_shape=src.shape,transform=transform,dtype='uint8')==0
    print(len(lines),'arcs',len(land),'land polygons',len(piers),'piers',sea.sum(),'water samples')
    print('nominally dry cells over 8 m in sea',np.sum(sea&(src>8)))
    for x,z in [(595,2912),(0,3400),(100,3080),(605,3110),(-250,3390),(-15,3680),(0,0),(548,-92),(-300,4080),(-300,4400),(-5259,-23083)]:print(x,z,'sea' if sea[5600+int(z/5),7000+int(x/5)] else 'land')
    np.save(cache,sea)
    return sea
if __name__=='__main__':water()
