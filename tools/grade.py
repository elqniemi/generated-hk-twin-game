"""Generate the shared collision/rendering elevation from the bare terrain
triangles, measured walkway heights, terrain raster and mapped road network.
"""
from pathlib import Path
import math,sys,ctypes,subprocess,pickle,os,glob
from collections import Counter
import numpy as np
from scipy import ndimage as nd
import shapely as sh
from bit_terrain import load3ds,ROOT
from geo import T,pack
def terrain():
    return np.load('raw/terrain.npy',mmap_mode='r')
def compile_native():
    subprocess.run(['c++','-O3','-std=c++17','-shared','-fPIC','tools/resample.cpp','-o','raw/resample.so'],check=True)
def bare():
    src=terrain()
    lib=ctypes.CDLL('./raw/resample.so')
    sample=lib.sample
    sample.argtypes=[ctypes.c_void_p,ctypes.c_int,ctypes.c_int,ctypes.c_void_p,ctypes.c_void_p,ctypes.c_int]
    out=np.full(src.shape,np.nan,dtype='f4')
    count=0;n=0
    paths=sorted((ROOT/'3DS').glob('*/T*.3ds'))
    for path in paths:
        for obj in load3ds(path.read_bytes()):
            v=np.ascontiguousarray(obj['v'],dtype='f4')
            f=np.ascontiguousarray(obj['f'],dtype='<u2')
            if f.max()>=len(v):raise RuntimeError('invalid mesh '+str(path))
            n+=sample(out.ctypes.data,src.shape[1],src.shape[0],v.ctypes.data,f.ctypes.data,len(f))
        count+=1
    print(count,'triangulated sheets',n,'samples',flush=True)
    np.save('raw/bare.npy',out)
    return out
def walks():
    cache=Path('raw/groundwalks.npy')
    if cache.exists():return np.load(cache)
    import pyogrio as ogr
    frame=ogr.read_dataframe(glob.glob('raw/52265/*.gdb')[0],columns=['Location','FeatureType'],layer='PedestrianRoute')
    pts=sh.get_coordinates(frame[(frame.Location==1)&(frame.FeatureType.isin([1,23]))].geometry,include_z=True)
    x,y,z=pts.T
    result=np.asarray([(x-800000)*.2,(848000-y)*.2,z])
    np.save(cache,result)
    return result
def streetMask():
    maskfile=Path('raw/roadmask.npy')
    if maskfile.exists():return np.load(maskfile)
    import rasterio
    from rasterio.features import rasterize
    roads=pickle.load(open('raw/roads.pickle','rb'))
    drive=[r for r in roads if r[1]<=6 and not r[2]&96]
    lines=sh.linestrings(np.vstack([r[-1] for r in drive]),indices=np.repeat(np.arange(len(drive)),[len(r[-1]) for r in drive]))
    # Include the 5 m triangles on each side so the interpolated edges of
    # a road cannot pick up a cliff lying just outside its centreline.
    r=np.asarray([r[3]*.5 for r in drive])
    poly=sh.buffer(lines,r+4.2,quad_segs=2)
    transform=rasterio.Affine(5,0,-35002.5,0,5,-28002.5)
    mask=rasterize(poly,out_shape=terrain().shape,transform=transform,dtype='uint8')
    np.save(maskfile,mask)
    return mask
def scatter(a,b,z,w):
    cols=12751
    j=np.rint(b).astype('i4');i=np.rint(a).astype('i4')
    keep=(i>=0)&(i<cols)&(j>=0)&(j<9601)
    ids=j[keep]*cols+i[keep]
    uniq,idx=np.unique(ids,return_inverse=True)
    acc=np.bincount(idx,weights=w[keep])
    height=np.bincount(idx,weights=z[keep]*w[keep])/np.maximum(acc,.0001)
    return uniq,height.astype('f4'),acc.astype('f4')
def approaches(grid):
    # A bridge crosses space without touching the 5 m surface in between.
    # Couple only its abutments if both meet ordinary roads and the implied
    # slope has an infeasible vertical step. Feather the correction radially
    # before the same road-grade projection as every other street sample.
    from junctions import key
    from profiles import ground
    roads=pickle.load(open('raw/roads.pickle','rb'))
    surface=set()
    for idx,cls,flags,w,name,p in roads:
        if cls<=6 and not flags&96:surface.update(map(key,p))
    joins=[]
    for idx,cls,flags,w,name,p in roads:
        if cls>6 or not flags&32 or flags&64:continue
        if key(p[0]) not in surface or key(p[-1]) not in surface:continue
        d=np.linalg.norm(np.diff(p,axis=0),axis=1).sum()
        if 6<d<235:joins.append((p[0],p[-1],d))
    if not joins:return
    a,b,length=map(np.asarray,zip(*joins))
    affected=set()
    for iteration in range(3):
        difference=ground(a,grid)-ground(b,grid)
        problem=np.flatnonzero(abs(difference)>length*.187+.18)
        for k in problem:
            rise=math.copysign(min(5.,(abs(difference[k])-.178*length[k])*.54),difference[k])
            affected.add(k)
            for pt,sign in ((a[k],-1),(b[k],1)):
                x,y=pt*.2+[7000,5600]
                j,i=round(y),round(x)
                radius=max(3.2,min(6.,length[k]*.11))
                if i<8 or j<8 or j+8>=len(grid) or i+8>=grid.shape[1]:continue
                q,r=np.mgrid[j-7:j+8,i-7:i+8]
                d=np.hypot(r-x,q-y)
                w=np.clip(1.-(d-1.42)/(radius-1.42),0.,1.)
                grid[q,r]+=sign*rise*w*w*(3.-2*w)
    print('bridge approach pairs corrected',len(affected),flush=True)

def street_track_grade(grid,bare,raw):
    """Stop hillside grade constraints from propagating across a flat tramway."""
    import heapq
    from scipy.spatial import cKDTree
    from profiles import ground
    rails=pickle.load(open('raw/rails.pickle','rb'))
    network=[p for _,kind,bridge,p in rails if kind=='tram' and not bridge]
    ends=Counter(tuple(t) for w in network for t in (w[0],w[-1]))
    tracks=[sh.LineString(w) for w in network if max(ends[tuple(w[0])],ends[tuple(w[-1])])>1]
    if not tracks:return
    p=sh.get_coordinates(sh.segmentize(tracks,3))
    # Compare street points to independent TIN and raster samples. The
    # latter also sees overhead decks, so it cannot be a road height target.
    # An isolated spur off the street network is not an anchor.
    measured=ground(p,bare)
    actual=ground(p,grid)
    raster=ground(p,raw)
    good=(measured>1.5)&(abs(measured-raster)<2.1)
    # A distant grade projection can create an artificial crest with an
    # impossible drop on a street-running tram. Fix only the uphill side.
    low=(measured>1.5)&(abs(actual-measured)<1.6)
    high=(good&(actual>measured+1.65))|((raster>measured+5)&(abs(actual-measured)<.86))
    ix,iy=cKDTree(p[high]).sparse_distance_matrix(cKDTree(p[low]),95,output_type='coo_matrix').nonzero()
    a=np.flatnonzero(high)[ix];b=np.flatnonzero(low)[iy]
    distance=np.linalg.norm(p[a]-p[b],axis=1)
    obstruction=(abs(measured[a]-measured[b])<3.)&(actual[a]-actual[b]>.09*distance+.46)
    controls=np.unique(b[obstruction])
    if not len(controls):return
    # The rail and the road use the same terrain triangles. Limit the
    # rise along the street and ease outward into the next road cells.
    controls=np.flatnonzero(low&(cKDTree(p[controls]).query(p)[0]<70))
    pairs=cKDTree(p).sparse_distance_matrix(cKDTree(p[controls]),230,output_type='coo_matrix')
    bound=np.full(len(p),np.inf)
    np.minimum.at(bound,pairs.row,actual[controls[pairs.col]]+.062*pairs.data)
    decks=sh.STRtree([sh.LineString(xy).buffer(width*.5+1.) for _,cls,flags,width,_,xy
                      in pickle.load(open('raw/roads.pickle','rb')) if cls<=6 and flags&96==32])
    under=np.zeros(len(p),bool)
    under[decks.query(sh.points(p),predicate='intersects')[0]]=True
    active=np.flatnonzero((actual>bound+.05)&((measured<bound+2.)|under))
    covered=set()
    for k in active[under[active]]:
        a,b=p[k]/5+[7000,5600]
        for j in (int(b),int(b)+1):
            for i in (int(a),int(a)+1):
                covered.add((i,j))
    work=[]
    def lower(i,j,v):
        # Allow more of the buried street to be recovered where the
        # raster also contains a flyover. Preserve actual hillside faces.
        slack=4.2 if raw[j,i]>bare[j,i]+5 else 1.95
        if not (1.<bare[j,i]<v+slack or (i,j) in covered):return
        if grid[j,i]>v+.0001 and grid[j,i]>.5:
            grid[j,i]=v
            heapq.heappush(work,(float(grid[j,i]),i,j))
    for k in active:
        a,b=p[k]/5+[7000,5600]
        for j in (int(b),int(b)+1):
            for i in (int(a),int(a)+1):
                lower(i,j,bound[k]+.12*np.hypot(i-a,j-b))
    while work:
        level,i,j=heapq.heappop(work)
        if grid[j,i]<level-.0001:continue
        for da,db in ((1,0),(-1,0),(0,1),(0,-1),(1,1),(1,-1),(-1,1),(-1,-1)):
            lower(i+da,j+db,level+(.76 if da*db==0 else 1.075))
    print(len(controls),"street tram anchors",flush=True)

def clean(grid, *, survey=False):
    orig=terrain()
    mask=streetMask()
    from shore import water
    sea=water() & (nd.maximum_filter(mask,size=3)==0)
    # Mask the sloped peripheral faces of terrain sheets under open water.
    grid[sea]=0
    mask[sea]=0
    # Sparse controls allow the numerical solve to work in road corridors,
    # leaving escarpments, hiking areas and non-urban terrain untouched.
    a,b,z=walks()
    d=z-nd.map_coordinates(orig,[b,a],order=1)
    measured=nd.map_coordinates(grid,[b,a],order=1,prefilter=False,cval=np.nan,mode='constant')
    trusted=np.isfinite(measured)
    error=np.where(trusted,z-measured,d+1)
    use=(np.abs(error)<np.where(trusted,1.35,3.8))&np.isfinite(z)
    print('height anchors',use.sum(),'TIN sources',trusted.sum(),'residual metres',np.percentile(error[trusted],[2,50,98]),flush=True)
    idx,heights,weight=scatter(a[use],b[use],z[use],np.maximum(.12,1-np.abs(error[use])*.3))
    # Add station threshold measurements where an opening is at grade.
    from inspect_tile import read
    doors=[]
    for i in range(98):
        for k,t,flags,fid,x,y,n,p,_ in read('metro',i,0):
            if k!=10 or t!=1:continue
            px,py,pz=p[0]
            col,row=round(7000+px/5),round(5600+pz/5)
            h=grid[row,col]
            if not np.isfinite(h):h=orig[row,col]-1
            if abs(py-h)<1.4:doors.append((row*12751+col,py))
    # The 2019 raster contains vegetation, elevated roads and bridges. Use
    # it only as a boundary fallback if a mesh is unavailable.
    good=np.isfinite(grid)
    missing=~good
    grid[missing]=orig[missing]
    dirty=missing & (mask>0) & (grid>1.6)
    grid[dirty]-=.88
    w=grid.shape[1];flat=grid.ravel()
    mask.ravel()[idx]=1
    for i,h in doors:mask.ravel()[i]=1
    mask=nd.maximum_filter(mask,size=3)
    mask[sea]=0
    mask[:2]=mask[-2:]=0
    mask[:,:2]=mask[:,-2:]=0
    extended=nd.maximum_filter(mask,size=3)
    # Smooth the footprint of an isolated spike. The terrain raster is only
    # meaningful as bare ground away from transport structures.
    inds=np.flatnonzero(extended).astype('i4')
    inds=inds[(inds>w)&(inds<flat.size-w-1)]
    center=flat[inds]
    adj=np.asarray([flat[inds+d] for d in (-w-1,-w,-w+1,-1,1,w-1,w,w+1)])
    median=np.median(adj,axis=0)
    active=mask.ravel()[inds]>0
    correction=np.clip(median-center,-9.,9.)
    flat[inds]+=np.where(active,.87,.19)*correction*np.clip(abs(correction)*.65,.23,1)
    # Anchor vertices to agreeing public-route elevations. Do not bend
    # waterfront quays down towards the sea or stamp overpass heights.
    alpha=np.minimum(.75,weight*.31)
    flat[idx]+=alpha*np.clip(heights-flat[idx],-2.7,2.7)
    for i,h in doors:flat[i]+=.82*np.clip(h-flat[i],-1.6,1.6)
    interior=inds[active]
    nbh=np.array([-w,-1,1,w],dtype='i4')
    seeds=flat[interior].copy()
    keep=np.asarray([mask.ravel()[interior+d]>0 for d in nbh])
    # Robust constrained diffusion reduces steps while retaining genuine
    # grade changes. 0.18 represents 90 cm over one 5 m terrain sample.
    road=flat[interior].copy()
    for iteration in range(22):
        smooth=np.zeros_like(road);grad=np.zeros_like(road);cnt=np.zeros_like(road)
        for link,d in zip(keep,nbh):
            step=flat[interior+d]-road
            smooth+=np.where(link,np.clip(step,-1.45,1.45),0)
            grad+=np.where(link,step-np.clip(step,-.88,.88),0)
            cnt+=link
        relax=(smooth*.39 if iteration<3 else smooth*.055)
        road+=((grad*.79+relax)/np.maximum(cnt,1)+np.clip(seeds-road,-1,1)*(.055 if iteration<6 else .012))
        flat[interior]=road
    for i,h in doors:flat[i]+=.45*np.clip(h-flat[i],-.51,.51)
    approaches(grid)
    solve=ctypes.CDLL('./raw/resample.so').grades
    ptr=ctypes.c_void_p
    solve.argtypes=[ptr,ptr,ptr,ctypes.c_int,ctypes.c_int,ptr,ptr,ctypes.c_float]
    upper=np.zeros_like(grid);lower=np.zeros_like(grid)
    passes=solve(grid.ctypes.data,mask.ctypes.data,interior.ctypes.data,len(interior),w,upper.ctypes.data,lower.ctypes.data,.92)
    print('grade-limiting passes',passes,flush=True)
    del upper,lower
    fringe=inds[~active]
    # One-cell shoulder blend for new streets at the edge of steep ground.
    slope=np.zeros_like(flat[fringe]);cnt=np.zeros_like(slope)
    for d in nbh:
        use=mask.ravel()[fringe+d]>0
        slope+=np.where(use,flat[fringe+d]-flat[fringe],0);cnt+=use
    flat[fringe]+=.31*np.clip(slope/np.maximum(cnt,1),-8,8)
    if survey:
        # Determine pedestrian topology before terrain adjustments for
        # entrances, vehicles and street access change the local grade.
        grid[sea]=0
        return grid
    from portal_grade import anchor_streets
    anchor_streets(grid, streetMask(), np.load('raw/bare.npy',mmap_mode='r'), walks())
    street_track_grade(grid,np.load('raw/bare.npy',mmap_mode='r'),orig)
    from urban_grade import urban_grade
    urban_grade(grid,np.load('raw/bare.npy',mmap_mode='r'),streetMask(),walks())
    grid[sea]=0
    print(len(interior),'samples regularised, station thresholds',len(doors),flush=True)
    return grid
def check(grid):
    from scipy.ndimage import map_coordinates
    raw=terrain()
    roads=pickle.load(open('raw/roads.pickle','rb'))
    drive=[r for r in roads if r[1]<=6 and not r[2]&96]
    g=np.vstack([r[-1] for r in drive])
    a,b=g.T
    l=np.linalg.norm(np.diff(g,axis=0),axis=1)
    l[np.cumsum([len(r[-1]) for r in drive])[:-1]-1]=1e10
    for data in [raw,grid]:
        hh=map_coordinates(data,[5600+b*.2,7000+a*.2],order=1)
        slope=abs(np.diff(hh))/np.maximum(.01,l)
        print('slope 50/95/99/99.9 & max',np.round(np.percentile(slope,[50,95,99,99.9,100]),3),
              'segments over 30% & 1 m',np.sum((slope>.30)&(abs(np.diff(hh))>1)))
def publish(grid):
    from geo import write_terrain
    write_terrain(grid)
    np.save('raw/city_ground.npy',grid)
if __name__=='__main__':
    compile_native()
    grid=bare() if '--reuse' not in sys.argv else np.load('raw/bare.npy')
    if '--bare' not in sys.argv:
        grid=clean(grid);check(grid)
        if '--publish' in sys.argv:publish(grid)
