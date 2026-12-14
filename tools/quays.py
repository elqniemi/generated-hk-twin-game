"""Cut urban seawalls at the actual OSM coastline and pier boundaries.
Regenerate the thin band around each wall, leaving surveyed land inland.
"""
from collections import defaultdict, Counter
import math
import pickle
from pathlib import Path
import numpy as np
from scipy import ndimage
import shapely as sh
from geo import dem,record,pack
from shore import extract

# Keep the apron beyond both ends of the game coverage, so clipping never
# introduces an invented wall at the ends. Work in Hong Kong metres.
bounds=(-4800,-800,6400,6400)
focus=sh.box(*bounds)
pad=focus.buffer(240,join_style="mitre")
def make_land(include_piers=True):
    cache=Path('raw/shore.pickle')
    lines,piers=pickle.load(open(cache,'rb')) if cache.exists() else extract()
    shapes=[]
    for part in sh.line_merge(sh.MultiLineString(lines)).geoms:
        if not pad.intersects(part):continue
        pts=list(part.coords)
        if not part.is_closed:
            pts.extend([(pts[-1][0],-28100),(pts[0][0],-28100)])
        if len(pts)<4:continue
        g=sh.Polygon(pts)
        if not g.is_valid:g=sh.make_valid(g)
        shapes.append(g.intersection(pad))
    if include_piers:
        for p in piers:
            if not pad.intersects(p):continue
            if not p.is_valid:p=sh.make_valid(p)
            shapes.append(p.intersection(pad))
    land=sh.union_all(shapes,grid_size=.003)
    return sh.simplify(land,.107,preserve_topology=True)

def triangles(g,height):
    vertices=[]
    for a in sh.get_parts(g):
        if a.geom_type!='Polygon' or a.area<.0001:continue
        for piece in sh.get_parts(sh.constrained_delaunay_triangles(a)):
            if piece.area<.00001:continue
            p=sorted(sh.get_coordinates(piece)[:3].tolist())
            if len(p)<3:continue
            if (p[1][0]-p[0][0])*(p[2][1]-p[0][1])-(p[2][0]-p[0][0])*(p[1][1]-p[0][1])>0:p[1],p[2]=p[2],p[1]
            vertices.extend((x,height(x,z),z) for x,z in p)
    return vertices

def build():
    from boardwalks import add_decks,seat_landings,shore_routes
    land=make_land()
    sh.prepare(land)
    routes=list(shore_routes(land))
    startx,startz=bounds[0]//5-48,bounds[1]//5-48
    heights=dem[startz+5600:bounds[3]//5+5648,startx+7000:bounds[2]//5+7048].copy()
    adjusted,landing=seat_landings(land,routes,heights,startx,startz)
    lines=sh.get_parts(land.boundary.intersection(focus))
    candidates=adjusted.copy()
    for part in lines:
        if part.length<.05:continue
        for x,z in sh.get_coordinates(part.segmentize(1.69)):
            i,j=math.floor(x/5),math.floor(z/5)
            for u in (-1,0,1):
                for v in (-1,0,1):
                    candidates.add((i+u,j+v))
    print('Coastline',len(lines),'arcs',round(sum(g.length for g in lines),1),'metres',len(candidates),'cells',flush=True)
    mask=np.array(sorted(candidates),dtype='i4')
    x,z=mask.T*5
    cells=sh.box(x,z,x+5,z+5)
    shore=sh.intersection(cells,land.boundary)
    band=sh.length(shore)>.0001
    # Replace the bank where the waterline actually crosses a cell. In an
    # adjacent cell that is wholly sea, also suppress a protruding DTM node.
    fragment=(~sh.intersects(land,cells))|band|np.array([tuple(pt) in adjusted for pt in mask])
    # Parts touching a line at only a corner, or extremely small islands.
    cut=sh.intersection(land,cells[fragment])
    # Store heights at crossings from the nearest dry sample. Level quays
    # may have water at all four corners, notably on narrow piers.
    nearest=ndimage.distance_transform_edt(heights<1.6,return_distances=False,return_indices=True)
    bank=heights[tuple(nearest)]
    sx=mask[:,0]-startx;sz=mask[:,1]-startz
    # Highly sloping remote hillsides are outside the engineered waterfront.
    eligible=(bank[sz,sx]<14)&(bank[sz+1,sx+1]<14)
    def height(x,z):
        j=round(z/5)-startz;i=round(x/5)-startx
        if abs(x/5-round(x/5))<1e-4 and abs(z/5-round(z/5))<1e-4 and heights[j,i]>1.2:
            return round(float(heights[j,i]),1)
        # Interpolate dry heights so independently clipped cells meet.
        u,v=(x/5)%1,(z/5)%1
        i,j=math.floor(x/5)-startx,math.floor(z/5)-startz
        h=bank[j:j+2,i:i+2]
        y=float(np.clip((1-v)*((1-u)*h[0,0]+u*h[0,1])+v*((1-u)*h[1,0]+u*h[1,1]),1.62,13.8))
        return round(landing(x,z,y),2)
    tiles=defaultdict(bytearray)
    stats=Counter()
    walls=[]
    for n,g in zip(np.flatnonzero(fragment),cut):
        if not eligible[n]:continue
        i,j=map(int,mask[n]);key=(i//32,j//32);offset=(i%32)*32+j%32
        if g.area<=.0001 and max(heights[sz[n]:sz[n]+2,sx[n]:sx[n]+2].ravel())<.7:continue
        vertices=triangles(g,height)
        # A lattice cell with corners on the dry side but an edge in water
        # must still be removed completely.
        tiles[key]+=record(85,offset,vertices)
        stats['cells']+=1;stats['triangles']+=len(vertices)//3
        if not band[n]:continue
        for wall in sh.get_parts(shore[n]):
            pts=sh.get_coordinates(wall)
            if len(pts)<2 or wall.length<.01:continue
            verts=[(x,height(x,z),z) for x,z in pts]
            walls.extend(zip(verts,verts[1:]))
            tiles[key]+=record(86,offset,verts)
            stats['walls']+=len(verts)-1
    print(dict(stats),flush=True)
    add_decks(tiles,land,np.asarray(walls)[:,:,[0,2,1]],routes)
    pack('data/quays.hk',tiles)

if __name__=='__main__':build()
