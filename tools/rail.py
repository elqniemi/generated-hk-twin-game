"""Fit directed OSM railways to the MTR sequence and indoor-map platforms.
Station elevations use the mapped public floors. Interstation grades are
reconstructed. Coordinates are metres in HK1980/HKPD, east/up/south.
"""
import argparse, csv, itertools, pickle, re, struct, zlib
from pathlib import Path


def route_boards(rail):
    from fitout import read_services
    names = [s.split()[0] for s in Path('data/stations.txt').read_text().splitlines()]
    tiles = [bytearray() for _ in names]
    with rail.open('rb') as f:
        targets = read_services(f, names, tiles)
    if not all(tiles) or len(names) != 98:
        raise ValueError('Check rail station coverage before updating boards')
    return names, tiles, targets


def fitout_tiles(fitout, count):
    data = fitout.read_bytes()
    n, = struct.unpack_from('<I', data)
    if n != count:
        raise ValueError('Fitout and station counts differ')
    for index, (i, j, offset, size, raw) in enumerate(struct.iter_unpack('<hhIII', data[4:4+16*n])):
        tile = zlib.decompress(data[offset:offset+size])
        if (i, j) != (index, 0) or len(tile) != raw:
            raise ValueError(f'Check fitout directory at station {index}')
        yield i, tile


def check_fitout(rail, fitout):
    """Verify the route boards without the raw source files or a rebuild.
    fitout.py places the service records first in each station tile.
    """
    from fitout import counts
    names, tiles, _ = route_boards(rail)
    found = set()
    for i, tile in fitout_tiles(fitout, len(names)):
        prefix = tiles[i]
        if prefix and tile.startswith(prefix) and tile[len(prefix):len(prefix)+1] != b'\x0e':
            found.add(i)
    if len(found) != len(names):
        mismatches = ', '.join(name for i, name in enumerate(names) if i not in found)
        raise SystemExit(f'Stale route boards at {mismatches}. Run .venv/bin/python tools/fitout.py')
    print(len(found), 'stations,', sum(v for (k, sub), v in counts.items() if k == 14), 'matching route boards')


def sync_fitout(rail, fitout):
    """Refresh boards and pedestrian guidance after a rail-only change.
    The unchanged fixtures come from the supplied fitout pack. A change to
    the underlying indoor maps still needs the full tools/fitout.py build.
    """
    from fitout import bearings, metro
    names, tiles, targets = route_boards(rail)
    for i, walks, exits, _ in metro():
        bearings(walks, exits, targets[i], tiles[i])
    for i, tile in fitout_tiles(fitout, len(names)):
        cursor = 0
        while cursor < len(tile):
            kind, stop, _, _, _, _, points, length = struct.unpack_from('<BBHIffHH', tile, cursor)
            end = cursor + 20 + length + 12 * points
            if kind not in (13, 14, 15, 16) or end > len(tile):
                raise ValueError(f'Unexpected fitout record at {names[i]}')
            if kind == 14:
                record = tile[cursor+20:cursor+20+length].decode().split('|')
                if record[2].split()[stop] != names[i]:
                    raise ValueError('Changed station order. Rebuild with tools/fitout.py')
            if kind == 13:
                tiles[i].extend(tile[cursor:end])
            cursor = end
    pending = fitout.with_suffix(fitout.suffix + '.rail.tmp')
    with pending.open('wb') as f:
        f.write(struct.pack('<I', len(tiles)))
        f.seek(4 + 16 * len(tiles))
        directory = []
        for i, tile in enumerate(tiles):
            compressed = zlib.compress(tile, 9)
            directory.append(struct.pack('<hhIII', i, 0, f.tell(), len(compressed), len(tile)))
            f.write(compressed)
        f.seek(4)
        f.writelines(directory)
    pending.replace(fitout)
    print(fitout, 'updated rail boards, guidance and inlays for', len(tiles), 'stations')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output', type=Path, default=Path('data/rail.hk'), help='rail pack to write or check')
    parser.add_argument('--qa', type=Path, default=Path('raw/rail_qa.csv'))
    parser.add_argument('--routes', type=Path, default=Path('raw/routes.pickle'), help='local rail_source.py output')
    overlay = parser.add_mutually_exclusive_group()
    overlay.add_argument('--check-fitout', nargs='?', const=Path('data/fitout.hk'), type=Path,
                         help='check the two existing packs and exit without writing')
    overlay.add_argument('--sync-fitout', type=Path, metavar='PACK',
                         help='update an existing fitout pack after rail-only changes, keeping all fixtures')
    args = parser.parse_args()
    if args.sync_fitout:
        sync_fitout(args.output, args.sync_fitout)
        raise SystemExit(0)
    if args.check_fitout:
        check_fitout(args.output, args.check_fitout)
        raise SystemExit(0)


from inspect_tile import read
from geo import *
from collections import defaultdict
from dataclasses import dataclass
import networkx as nx
from scipy.ndimage import gaussian_filter1d, median_filter, maximum_filter1d
from scipy.linalg import solveh_banded
from scipy.spatial import cKDTree
services=[
 ('TWL',269669,9736530),('KTL',272125,6452935),('ISL',4432665,4432666),
 ('TML',6102298,6102299),('SIL',6827212,6827211),('DRL',4709540,4709541),
 ('AEL',5317238,5317239),('TCL',5317704,5317706),('TKL',9736611,269672),
 ('TKS',13352938,13352937),('EAL',4248590,4248592),('LMC',4248589,4248591),
 ('RAC',4250433,4250435)]
with (args.routes if __name__ == '__main__' else Path('raw/routes.pickle')).open('rb') as f:
    relations,ways=pickle.load(f)
cat=json.load(open('raw/mtr_data_complete.json'))
stations={};numbers={};screens=defaultdict(list);points=defaultdict(list)
for i,l in enumerate(open('data/stations.txt')):
    s=l.split('\t');code=s[0];stations[code]=np.array(s[4:7],float);numbers[code]=i
    features=list(read('metro',i,0))
    if code=='NAC':
        point,label=next((p[0],n) for k,t,_,_,_,_,n,p,_ in features if k==10 and t==8 and '4號月台' in n)
        axis=np.array([.746,.666])
        axis/=np.linalg.norm(axis)
        normal=np.array([-axis[1],axis[0]])
    for k,t,flags,idx,a,b,n,p,extra in features:
        if k==10 and t==8:
            ref=re.search(r'Platform\s*([0-9]+)',n,re.I)
            if ref:points[code].append((ref[1],p[0,[0,2]],p[0,1],n))
        # Match alignRailScreens in rail.hpp, leaving metro.hk unchanged.
        if code=='NAC' and k==8 and abs(p[0,1]-point[1])<.1:
            a,b=(p-point)[:,[0,2]]
            mid=(a+b)/2
            if abs(mid@axis)<=100 and abs(mid@normal)<=4:
                t=0
                if (b-a)@axis>.5 and min(a@normal,b@normal)>.65 and max(a@normal,b@normal)<3:
                    t,n=1,label
        if k!=8 or t!=1:continue
        ref=re.search(r'Platform\s*([0-9]+)',n,re.I) or re.search('([0-9]+)號月台',n)
        ref=ref[1] if ref else ''
        p=p.astype(float)
        a,b=p[:,[0,2]]
        if math.dist(a,b)<1.5:continue
        screens[code].append((ref,p[0,1],a,b,n))
def sequences():
    rows=defaultdict(dict)
    with open('raw/mtr_lines_and_stations.csv',encoding='utf-8-sig') as f:
        for row in csv.DictReader(f):
            if not row['Station Code']:continue
            branch,_,direction=row['Direction'].rpartition('-')
            key=branch or row['Line Code'],direction
            position=float(row['Sequence'])
            if position in rows[key]:raise ValueError(f'Duplicate {key} sequence {position}')
            rows[key][position]=row['Station Code']
    result={}
    for key,order in rows.items():
        if sorted(order)!=list(range(1,len(order)+1)):
            raise ValueError(f'Check station order on {key}')
        result[key]=[order[i] for i in sorted(order)]
    # OSM describes the through service from LOHAS Park to North Point.
    # The published TKS sequence ends at Tiu Keng Leng. Apply the remaining
    # TKL stops explicitly in each direction and retain the RAC variant.
    for direction in ('DT','UT'):
        eal=result['EAL',direction]
        if eal.count('FOT')!=1:raise ValueError('Check Racecourse diversion')
        result['RAC',direction]=['RAC' if code=='FOT' else code for code in eal]
        tks=result['TKS',direction]
        tkl=result['TKL',direction]
        j=tkl.index('TIK')
        if direction=='DT' and tks[-1]=='TIK':result['TKS',direction]=tks+tkl[j+1:]
        elif direction=='UT' and tks[0]=='TIK':result['TKS',direction]=tkl[:j]+tks
    return result

seq=sequences()
def norm(v):return v/max(.0001,np.linalg.norm(v))
def linegeom(rid,first):
    graph=nx.Graph()
    for k,j,role in relations[rid][1]:
        if k!='w' or j not in ways or 'platform' in role:continue
        tags,p=ways[j]
        if tags.get('railway') not in ('rail','subway','light_rail'):continue
        kind=TUBE if tags.get('tunnel','no')!='no' else 0
        if tags.get('gauge')=='1435':kind|=STANDARD
        if tags.get('bridge','no')!='no':
            kind|=BRIDGE
            if tags['bridge']=='covered':kind|=CANOPY
        graph.add_edge(tuple(p[0]),tuple(p[-1]),path=p,kind=kind)
    ends=sorted([p for p,d in graph.degree() if d==1],key=lambda p:math.dist(p,first))
    if len(ends)!=2 or not nx.is_tree(graph):
        raise ValueError(f"Check OSM relation {rid}, expected one continuous unbranched path")
    route=nx.shortest_path(graph,*ends)
    pts=[ends[0]];flags=[]
    for a,b in itertools.pairwise(route):
        t=graph[a][b];p=t['path']
        if tuple(p[0])!=a:p=p[::-1]
        pts.extend(p[1:]);flags.extend([t['kind']]*(len(p)-1))
    return sh.LineString(pts),np.cumsum(np.linalg.norm(np.diff(pts,axis=0),axis=1)),np.array(flags)
def edge(code,line,direction,curve,end):
    options=[];items=[]
    if code in cat['stations']:
        for key in cat['stations'][code]['platforms']:
            u=cat['platforms'][key];q=u['coordinates']
            dirs=[v['direction'] for v in u['lines_and_directions'] if v['line_code']==line]
            if not dirs:continue
            compatible=any(d.endswith(direction) for d in dirs)
            c=np.array(xy(q['lon'],q['lat']))
            items.append((str(u['ref']),c,q['z'],compatible))
    if (code,line) in [('KOT','EAL'),('MEF','TWL'),('KOW','AEL'),
                       ('UNI','EAL'),('TSY','AEL'),('AIR','AEL')]:
        # The catalogue conflates lines with identical numbers or assigns
        # both directions to one side. The indoor map labels disambiguate.
        # Use the per-floor source amenities instead.
        items=[]
        for num,c,y,n in points[code]:
            if code=='UNI' or (code=='TSY' and num in ('1','2')) or code=='AIR' or (code=='KOT' and y>10) or (code=='MEF' and y<0) or (code=='KOW' and y>-3):
                items.append((num,c,y,num==('2' if direction=='DT' else '1')))
    if not items:
        pos=stations[code]
        # The platform catalogue omits these termini. MTR Next Train
        # reports plat=1 for AWE to HOK and POA to NOP (2026-12-13 UTC).
        # Both directions share that physical road in this simulation.
        number={'POA':'1','AWE':'1','RAC':'2' if direction=='DT' else '1'}.get(code,'')
        items=[(number,pos[[0,2]],pos[1],True)]
    for number,c,y,compatible in items:
        for ref,z,a,b,n in screens[code]:
            if abs(y-z)>2.35:continue
            u=norm(b-a);l=math.dist(a,b)
            near=a+np.clip((c-a)@u,0,l)*u
            d=curve.project(sh.Point(near));tangent=norm(np.array(curve.interpolate(d+11).coords[0])-curve.interpolate(max(0,d-11)).coords[0])
            outward=np.array([-u[1],u[0]])
            train=near+outward*1.72;pad=near-outward*1.25
            err=curve.distance(sh.Point(train))
            score=np.linalg.norm(near-c)+12*abs(y-z)+65*(1-abs(u@tangent))+.42*err+max(0,8-l)*.65
            # Tai Po Market labels cover pairs of edges. Match the through
            # track on each side using the directed OSM relation. The outer
            # Admiralty-bound face is on the far side of the island.
            if code=='TAP':
                if direction=='DT':
                    if number!='4' or ref!='3':continue
                elif number!='1' or ref!='1':continue
                score+=2*err
            elif number and ref and ref!=number:score+=90
            if not compatible:score+=13 if end else 220
            if not ref and number:score+=3
            options.append((score,number or ref,train,pad,z,d,u*np.sign(tangent@u),err,ref,compatible))
    if not options:raise ValueError((code,line,direction,items,len(screens[code])))
    return min(options,key=lambda t:t[0])

# These bits are carried in the existing fifth float per sample. Sign preserves
# the old > .5 tunnel test. Flags describe the interval starting at the point.
TUBE, BRIDGE, PLATFORM, OPEN_LEFT, OPEN_RIGHT, SHARED = 1, 2, 4, 8, 16, 32
CANOPY, MOUTH, CHAMBER, NO_PIER, STANDARD, LOW_CLEARANCE = 64, 128, 256, 512, 1024, 2048
STEP=6.

def smooth(points,weight,scale):
    """Least squares fit with a quadratic penalty on second differences.
    Solve the positive definite five-diagonal system independently per axis.
    Scale is a smoothing length in metres on the almost-uniform sample grid.
    """
    n=len(points)
    d=(scale/STEP)**4
    m=np.empty((3,n))
    m[0]=6*d
    m[0,[0,-1]]=d
    m[0,[1,-2]]=5*d
    m[0]+=weight
    m[1]=-4*d
    m[1,[0,-2]]=-2*d
    m[2]=d
    return solveh_banded(m,points*weight.reshape((-1,)+(1,)*(points.ndim-1)),lower=True)

def chain(points):
    return np.r_[0,np.cumsum(np.linalg.norm(np.diff(points,axis=0),axis=1))]

def platform_curve(code,match,along):
    """Follow a curved screen even when the nearest amenity changes its
    label halfway down the island. Track the same outward normal and continue
    across tiny recesses. Never jump to the opposite face or another floor.
    """
    _,_,c,pad,y,d,tangent,*_=match
    side=(c-pad)/2.97
    edges=[]
    for _,z,a,b,_ in screens[code]:
        if abs(z-y)>.18 or math.dist(a,b)<6.5:continue
        u=norm(b-a)
        n=np.array([-u[1],u[0]])
        if n@side<.72:continue
        aa,bb=a+1.72*n-c,b+1.72*n-c
        x1,x2=aa@tangent,bb@tangent
        slope=((bb-aa)@side)/(x2-x1)
        edges.append((min(x1,x2),max(x1,x2),aa@side-x1*slope,slope))
    offsets=np.zeros_like(along)
    for sign in (-1,1):
        slope=height=prev=0.
        for k in np.flatnonzero(along*sign>0)[::sign]:
            x=along[k]
            predicted=height+(x-prev)*slope
            choices=[]
            for lo,hi,b,m in edges:
                gap=max(0,lo-x,x-hi)
                if gap>4.5 or abs(slope-m)>.2:continue
                diff=abs(m*x+b-predicted)
                if diff<1.35:choices.append((diff+gap*.3+abs(slope-m)*3,m*x+b,m))
            if choices:
                _,height,slope=min(choices)
            else:height=predicted
            offsets[k]=height
            prev=x
    # Retain exact centre-door position and tangent. Vehicles follow chords
    # between couplers 11 m either side of the car centre.
    offsets=gaussian_filter1d(offsets,1.3,mode='nearest')
    offsets*=np.clip((abs(along)-10)/14,0,1)
    return c+along[:,None]*tangent+offsets[:,None]*side

@dataclass
class Route:
    line:str
    branch:str
    direction:str
    rid:int
    stops:list
    matches:list
    idx:np.ndarray
    xy:np.ndarray
    tags:np.ndarray
    @property
    def name(self):return self.branch+self.direction[0]
    def at(self,code):return self.idx[self.stops.index(code)]

def platform_extent(line,code):
    # Legacy East Rail platforms extend well beyond a nine-car train.
    # The newer Hung Hom and Admiralty platforms have shorter approaches.
    if line in ('SIL','DRL'):return 42
    if line=='EAL' and code not in ('HUH','ADM'):
        return 178 if code=='UNI' else 162
    return 102

def plan(service,direction,rid):
    line={'TKS':'TKL','LMC':'EAL','RAC':'EAL'}.get(service,service)
    stops=seq[service,direction]
    path,steps,flags=linegeom(rid,stations[stops[0]][[0,2]])
    matches=[edge(code,line,direction,path,i in (0,len(stops)-1)) for i,code in enumerate(stops)]
    ds=np.array([v[5] for v in matches])
    if not (np.diff(ds)>300).all():raise ValueError((service,stops,ds))
    # Uniform spacing per leg avoids the near-zero segments that arise when
    # an independent sampling lattice passes within millimetres of a stop.
    tail=60 if line in ('SIL','DRL') else 126
    ends=np.r_[ds[0]-tail,ds,ds[-1]+tail]
    parts=[np.linspace(a,b,round((b-a)/STEP),endpoint=False) for a,b in itertools.pairwise(ends)]
    samples=np.concatenate([*parts,ends[-1:]])
    idx=np.cumsum([len(p) for p in parts[:-1]])
    mid=np.r_[(samples[1:]+samples[:-1])*.5,samples[-1]]
    tags=flags[np.minimum(np.searchsorted(steps,mid),len(flags)-1)]
    xy=sh.get_coordinates(sh.line_interpolate_point(path,np.clip(samples,0,path.length)))
    weight=np.ones(len(samples))
    for j,(code,match,k) in enumerate(zip(stops,matches,idx)):
        half=platform_extent(line,code)
        off=samples-match[5]
        near=np.abs(off)
        mask=near<half+2
        if not j:mask[off<0]=True
        if j==len(ds)-1:mask[off>0]=True
        xy[mask]=platform_curve(code,match,off[mask])
        # Permit a length of approach for the source curve to meet each
        # platform, without extending a tangent through the next real bend.
        weight[near<half+94]=.07
        weight[mask]=140
        weight[k-1:k+2]=1e7
    xy=smooth(xy,weight,24)
    # A coach is a rigid chord through two couplers 11 m either side of
    # its centre. Holding only the centre node and its immediate neighbours
    # on the tangent leaves the actual door off the pad on tight curves.
    # Ease the next pair of samples onto the same tangent over half a car.
    for k,match in zip(idx,matches):
        tangent=match[6]
        normal=np.array([-tangent[1],tangent[0]])
        for side in (-1,1):
            delta=(xy[k+side*2]-xy[k])@normal
            for step,w in enumerate((1.,.82,.38,.09),2):
                xy[k+step*side]-=normal*(delta*w)
    return Route(line,service,direction,rid,stops,matches,idx,xy,tags)

# Reconstruction controls, not surveyed rail elevations. Each distance is
# measured along the down line (negative before a station). Opposite directions
# have separate controls where the OSM layers or station levels separate.
# The sea crossings need a dip under the water, the Lantau Link a high span.
# A flat station-to-station interpolation would also put the stacked Tuen Ma
# tunnels by Austin, and the lines crossing at Yau Tong, on top of each other.
controls={
 'TWL':{'YMT':[(-325,-9.6,-10)],'TST':[(370,-18),(860,-25),(1400,-25),(1820,-14,-19.2)],
        'ADM':[(345,-8.93,-14.13)],'CEN':[(-213,-11.98)]},
 'KTL':{'PRE':[(-314,-3.3,-9.3)],'YMT':[(-325,-16,-16.2)],'YAT':[(-690,7,-6.8)]},
 'TML':{'KSR':[(2500,21)],'AUS':[(376,-10.7,-17.8),(1110,-10.7,-17.8)],
        'ETS':[(-385,-10.65,-10.65)],'HUH':[(408,.65)],
        'SUW':[(-257,-13.6,-8.05)]},
 'TKL':{'YAT':[(350,-6,1),(1070,-24),(2070,-29)]},
 'EAL':{'HUH':[(-500,-6.05),(820,-24),(1920,-27)],'ADM':[(-516,-25,-27.5)]},
 'TCL':{'TUC':[(2450,10,15)]},
 'AEL':{'AIR':[(5500,9,7.9)],'TSY':[(1250,20,27),(2670,13,16.6),(3970,14),(6000,7.8),(7400,7.2)]},
}
link=[(-15100,8.9),(-9180,7.8),(-8360,7.8),(-7590,14),(-5640,49),
      (-4840,57),(-3370,60),(-2650,56),(-1000,30,32),(-600,21,28)]
for name in ('AEL','TCL'):
    controls.setdefault(name,{}).setdefault('TSY',[]).extend(link)
    # The approach from the two levels at Hong Kong must finish its
    # vertical merge before the ways converge at the first crossover.
    controls[name]['HOK']=[(-1930,-13.4),(-1510,-21),(-910,-21),(-289 if name=='AEL' else -309,-8.92)]

def smooth_grade(r):
    arc=r.arc
    # A level envelope for every coupler at every stop. Leave 30 m for the
    # vertical curve before the end of the sill. Keep whole terminal tails flat.
    pad=np.array([102 if code in ('FOT','RAC') else min(150,platform_extent(r.line,code)) for code in r.stops])
    controls_s={}
    for k,m,width in zip(r.idx,r.matches,pad):
        for delta in (-width-31,width+31):
            controls_s[arc[k]+delta]=m[4]
    reverse=r.direction=='UT'
    for code,points in controls.get(r.line,{}).items():
        if code not in r.stops:continue
        for off,*heights in points:
            controls_s[arc[r.at(code)]+(-off if reverse else off)]=heights[-1 if reverse else 0]
    if r.branch=='LMC':
        # The Admiralty-bound fork ducks below the Lo Wu tracks. In the
        # other direction the common road runs a further 350 m before
        # diverging. A symmetric dip puts two decks on the same OSM way.
        sign=1 if reverse else -1
        split=[(670,9.42),(980,1.3)] if reverse else [(353,9.46),(690,2.1)]
        for distance,y in [*split,(1100,.4),(3500,.2)]:
            controls_s[arc[r.at('SHS')]+sign*distance]=y
    if r.line=='TKL' and reverse:
        # The LOHAS Park underpass starts on the common departure track.
        controls_s[arc[r.at('TKO')]+535]=-7.7
    if r.line=='EAL':
        # The Racecourse route uses short pieces of the opposite running
        # line on both approaches (shared OSM ways at the crossovers).
        sign=-1 if reverse else 1
        for code,delta,y in [('UNI',1220,10),('UNI',1440,10),('SHT',-1690,9),('SHT',-1410,9)]:
            controls_s[arc[r.at(code)]+delta*sign]=y
    xp,fp=zip(*sorted(controls_s.items()))
    h=np.interp(arc,xp,fp)
    ground=median_filter(r.ground,size=25)
    # DTM includes some flyovers and vegetation. Use a robust tendency on
    # stretches mapped at grade, never fit a train to every individual cell.
    open_rail=(r.tags&(TUBE|BRIDGE))==0
    if r.line in ('AEL','TCL'):
        open_rail&=(r.xy[:,0]<-13500)|(r.xy[:,0]>-2950)
    if r.line=='EAL':
        open_rail&=abs(arc-arc[r.at('HUH')])>960
        d=(arc-arc[r.at('UNI')])*(-1 if reverse else 1)
        open_rail&=(d<0)|(d>4350)
        # Ignore the high road crossings near the northern tunnel mouth
        # at Tai Wai. Sampling the flyovers puts the two tracks on
        # different decks for a few hundred metres.
        d=(arc-arc[r.at('TAW')])*(-1 if reverse else 1)
        open_rail&=(d<165)|(d>805)
    if r.branch=='TKL':
        # The Po Lam departure road is below the embankment. Terrain
        # alone would lift it towards the roof before the ways separate.
        open_rail&=abs(arc-arc[r.at('POA')])>690
    if r.line=='TML':open_rail&=abs(arc-arc[r.at('HUH')])>900
    goal=ground+1.6
    if r.line=='AEL':
        if reverse:open_rail&=abs(arc-arc[r.at('AIR')]+5500)>310
    if r.line=='DRL':open_rail&=abs(arc-arc[r.at('SUN')])>1220
    target=np.where(open_rail,goal,-1e6)
    # Lipschitz envelopes limit the grade of every approach to a rise in
    # terrain. Never let a terrain correction move an indoor-map anchor.
    def lower(a,slope):
        b=arc*slope
        return np.minimum(np.minimum.accumulate(a-b)+b,np.minimum.accumulate((a+b)[::-1])[::-1]-b)
    cap=h.copy()
    mask=np.all(abs(arc[:,None]-arc[r.idx])>pad+32,axis=1)
    cap[mask]=1e6
    cap[:r.idx[0]]=h[:r.idx[0]]
    cap[r.idx[-1]:]=h[r.idx[-1]:]
    limited=np.minimum(-lower(-target,.025),lower(cap,.033))
    if r.line=='EAL':
        if r.branch=='LMC':
            x=(arc-arc[r.at('SHS')])*(1 if reverse else -1)
            limited=np.where((x>300)&(x<4000),h,limited)
        protected=abs(arc-arc[r.at('HUH')])
        limited=np.minimum(limited,h+np.maximum(0,(protected-500)*.022))
    h=np.maximum(h,limited)
    # Range-limited smoothing keeps the full length of the train level.
    r.h=gaussian_filter1d(h,2.7,radius=5,mode='nearest')

def profile(r):
    r.arc=chain(r.xy)
    r.ground=np.array([ground(*p) for p in r.xy])
    smooth_grade(r)

def neighbours(a,b):
    # Project onto the nearest segment on the other relation, rather than
    # snapping to its nearest sample. Two copies have different arc origins.
    tree=cKDTree(b.xy)
    _,near=tree.query(a.xy)
    result=[]
    for j in (np.maximum(0,near-1),np.minimum(len(b.xy)-2,near)):
        e=b.xy[j+1]-b.xy[j]
        u=np.clip(np.sum((a.xy-b.xy[j])*e,axis=1)/np.sum(e*e,axis=1),0,1)
        delta=b.xy[j]+u[:,None]*e-a.xy
        result.append((np.linalg.norm(delta,axis=1),delta,j+u))
    pick=result[0][0]<result[1][0]
    return [np.where(pick[:,None] if left.ndim==2 else pick,left,right) for left,right in zip(*result)]

def double_track(a,b):
    # Small changes to the OSM fit on close parallel double track only.
    # Preserve the measured station locations and the single-track terminals.
    dist,delta,at=neighbours(a,b)
    dh=abs(a.h-np.interp(at,np.arange(len(b.h)),b.h))
    da=np.min(abs(a.arc[:,None]-a.arc[a.idx]),axis=1)
    ok=(dist>2.65)&(dist<4.2)&(dh<2.8)
    if a.line=='TWL':ok&=abs(a.arc-a.arc[a.at('TSW')])<600
    if a.line=='AEL':ok&=a.xy[:,0]<-10000
    if a.line not in ('TWL','TCL','AEL','EAL'):return
    amount=np.where(ok,.57*(4.22-dist),0)
    amount=gaussian_filter1d(maximum_filter1d(amount,size=9),3.)
    amount*=np.clip((da-100)/42,0,1)
    side=delta/np.maximum(dist[:,None],.01)
    a.xy-=amount[:,None]*side

def reconcile(routes):
    by_name={r.name:r for r in routes}
    for r in routes:
        double_track(r,by_name[r.branch+('U' if r.direction=='DT' else 'D')])
    # Racecourse and Fo Tan trains have already merged well before the
    # University curve (OSM ways 1442603919 and 584589619). Independent
    # fits to the very different preceding stops produced a spurious 80 m
    # turnout here. Share the actual sample positions around that curve.
    race,main=by_name['RACU'],by_name['EALU']
    delta=np.arange(-84,-10)
    a,b=race.at('UNI')+delta,main.at('UNI')+delta
    w=np.clip(np.minimum((delta+84)/18,(-delta-10)/11),0,1)[:,None]
    race.xy[a]+=w*(main.xy[b]-race.xy[a])
    for r in routes:
        r.arc=chain(r.xy)
        if r.line!='AEL':continue
        # Both airport services run on the same pair of tracks over parts
        # of Lantau and through the harbour tunnel. Use one vertical profile
        # there. Feather back onto the separate approaches to each station.
        t=by_name['TCL'+r.direction[0]]
        d,_,at=neighbours(r,t)
        s=(r.arc-r.arc[r.at('TSY')])*(1 if r.direction=='DT' else -1)
        hk=(r.arc-r.arc[r.at('HOK')])*(1 if r.direction=='DT' else -1)
        link=np.clip(np.minimum((-s-185)/120,(s+15170)/300),0,1)
        harbour=np.clip(np.minimum((-hk-316)/42,(hk+2020)/85),0,1)
        w=np.maximum(link,harbour)
        hh=np.interp(at,np.arange(len(t.h)),t.h)
        r.h=r.h*(1-w)+w*hh

def flags(r):
    arc=r.arc
    # Debounce DTM outliers; otherwise isolated trees and flyovers cause
    # the whole view to blink between an exterior and a bored tunnel.
    depth=median_filter(r.ground-r.h,size=9)
    tube=((r.tags&TUBE)!=0)|(depth>1.15)
    bridge=((r.tags&BRIDGE)!=0)|(depth< -3.)
    r.flags=np.where(tube,TUBE,np.where(bridge,BRIDGE|(r.tags&CANOPY),0))
    mid=np.r_[(arc[1:]+arc[:-1])*.5,arc[-1]]
    for j,k in enumerate(r.idx):
        side=(r.matches[j][3]-r.matches[j][2])
        tangent=r.matches[j][6]
        right=np.array([-tangent[1],tangent[0]])
        reach=platform_extent(r.line,r.stops[j])
        at_stop=abs(mid-arc[k])<reach+(2 if reach<50 else 6)
        front=OPEN_RIGHT if side@right>0 else OPEN_LEFT
        # A box behind the platform screen connects the two bore mouths.
        # It stays open on the surveyed boarding side.
        finish=CHAMBER if tube[k] or depth[k]>.6 else BRIDGE if bridge[k] else 0
        r.flags[at_stop]=PLATFORM|front|finish
    r.flags|=r.tags&STANDARD
    bore=(r.flags&TUBE)!=0
    transition=maximum_filter1d(~bore,size=21)&bore
    r.flags[transition]|=MOUTH


def mark_shared(routes):
    """Treat the track as physical infrastructure, independent of service ID.
    Near a merge or a single-track reversing section leave the common bore
    open and assign its mesh to only one service. Work on segment midpoints.
    """
    base=np.cumsum([0]+[len(r.xy)-1 for r in routes])
    start=np.concatenate([np.column_stack([r.xy[:-1],r.h[:-1]]) for r in routes])
    end=np.concatenate([np.column_stack([r.xy[1:],r.h[1:]]) for r in routes])
    mid=(start+end)*.5
    lines=np.repeat(np.arange(len(routes)),np.diff(base))
    delta=end-start
    length=np.linalg.norm(delta,axis=1)
    axis=delta/length[:,None]
    pairs=cKDTree(mid[:,:2]).query_pairs(7.5,output_type='ndarray')
    pairs=pairs[lines[pairs[:,0]]!=lines[pairs[:,1]]]
    flags=np.concatenate([r.flags[:-1] for r in routes])
    for i,j in [pairs.T,pairs.T[::-1]]:
        u=np.clip(np.sum((mid[i]-start[j])*axis[j],axis=1),0,length[j])
        gap=start[j]+u[:,None]*axis[j]-mid[i]
        lateral=gap[:,1]*axis[i,0]-gap[:,0]*axis[i,1]
        same=np.abs(np.sum(axis[i]*axis[j],axis=1))>.96
        flat=np.linalg.norm(gap[:,:2],axis=1)
        shared=same&(flat<.42)&(abs(gap[:,2])<.52)
        alias=shared&(j<i)
        flags[i[alias]]|=SHARED
        # No columns through a lower deck on vertically stacked viaducts.
        flags[i[(flat<3.6)&(gap[:,2]<-4.1)]]|=NO_PIER
        # The lower alignment uses a compact overhead conductor instead
        # of a tall mast under the crossing deck.
        flags[i[(flat<4.5)&(gap[:,2]>3.6)&(gap[:,2]<8.5)]]|=LOW_CLEARANCE
        near=(flat<4.96)&(abs(gap[:,2])<4.22)&~shared
        # The neighbouring segment of a coincident track should not knock
        # the lining out. Only open parallel walls facing another track.
        near&=(abs(lateral)>.42)|(abs(gap[:,2])>.52)
        flags[i[near&(lateral<0)]]|=OPEN_LEFT
        flags[i[near&(lateral>=0)]]|=OPEN_RIGHT
    for r,a,b in zip(routes,base,base[1:]):
        r.flags[:-1]=flags[a:b]
        # Share the same rim across the transition into a merging bore.
        for bit in (OPEN_LEFT,OPEN_RIGHT,LOW_CLEARANCE):
            open_side=maximum_filter1d((r.flags&bit)!=0,size=3)
            r.flags[open_side]|=bit

def stitch(routes):
    """Join the ends of rendered branches to the common track.

    The centreline of the first distinct interval can still be half a metre
    away from the last shared rail. Match its projection and approximately
    match the tangent with a compact Hermite correction on each side.
    Preserve the station stops and the other end of every short crossover.
    """
    starts,ends=[],[]
    for r in routes:
        p=np.column_stack([r.xy,r.h])
        shared=(r.flags[:-1]&SHARED)!=0
        cuts=np.flatnonzero(np.diff(shared))+1
        if cuts.size:
            a,b=np.concatenate(starts),np.concatenate(ends)
            tree=cKDTree((a+b)*.5)
            arc=chain(p)
            corrections=np.zeros_like(p)
            for k in cuts:
                nearby=tree.query_ball_point(p[k],7.)
                if not nearby:raise ValueError(f'No joint on {r.name} at {k}')
                e=b[nearby]-a[nearby]
                t=np.clip(np.sum((p[k]-a[nearby])*e,axis=1)/np.sum(e*e,axis=1),0,1)
                gap=a[nearby]+e*t[:,None]-p[k]
                best=np.argmin(np.linalg.norm(gap,axis=1))
                axis=norm(e[best])
                direction=norm(p[k+1]-p[k-1])
                if np.linalg.norm(gap[best])>.85 or abs(axis@direction)<.97:
                    raise ValueError(f'Check joint on {r.name} at {k}')
                slope=axis*np.sign(axis@direction)-direction
                span=min(44.,min(abs(arc[r.idx]-arc[k]))-14.,
                         min(abs(arc[cuts[cuts!=k]]-arc[k]),default=44.))
                if span<12:raise ValueError(f'Check short turnout on {r.name} at {k}')
                dx=arc-arc[k]
                mask=abs(dx)<span
                x=dx[mask,None]
                u=abs(x)/span
                corrections[mask]+=((1+2*u)*gap[best]+x*slope)*(1-u)**2
            p+=corrections
            r.xy,r.h=p[:,:2],p[:,2]
        starts.append(p[:-1][~shared])
        ends.append(p[1:][~shared])

def write(routes,output,qa):
    tracks=bytearray(struct.pack('<I',len(routes)))
    log=[]
    for r in routes:
        pts=np.column_stack([r.xy[:,0],r.h,r.xy[:,1]])
        t=chain(pts)
        if not np.isfinite(pts).all() or np.min(np.diff(t))<2 or np.max(np.diff(t))>9:
            raise ValueError(f'Broken track spacing on {r.name}')
        if np.max(abs(np.diff(r.h)/np.diff(t)))>=.04:
            raise ValueError(f'Recheck grades on {r.name}')
        tag=np.where(((r.flags&TUBE)!=0)&((r.flags&MOUTH)==0),r.flags,-r.flags)
        tracks+=string(r.line)+string(r.branch)+string(r.direction)+struct.pack('<II',len(t),len(r.stops))
        tracks+=np.column_stack([pts,t,tag]).astype('<f4').tobytes()
        for code,match,k in zip(r.stops,r.matches,r.idx):
            score,number,c,pad,y,d,tangent,err,ref,compatible=match
            if abs(r.h[k]-y)>.005 or math.dist(r.xy[k],c)>.005 or not r.flags[k]&PLATFORM:
                raise ValueError(f'Lost platform anchor at {r.name} {code}')
            if not compatible and k not in (r.idx[0],r.idx[-1]):
                raise ValueError(f'Recheck platform direction at {r.name} {code}')
            tracks+=struct.pack('<Iffff',numbers[code],t[k],pad[0],y,pad[1])+string(number)
            log.append([r.branch,r.direction,r.rid,code,number or '?',ref or '?',round(y,3),round(err,2),round(score,2),compatible,*np.round(pad,3)])
        print(r.name,len(r.stops),round(t[-1]),'m max grade',round(max(abs(np.diff(r.h)/np.diff(t))),4))
    if len(routes)!=26 or len(log)!=304 or set(row[3] for row in log)!=set(stations):
        raise ValueError('Network coverage changed. Check the service list and station catalogue.')
    if qa:
        with open(qa,'w') as f:csv.writer(f).writerows(log)
    pending=output.with_suffix('.hk.tmp')
    pending.write_bytes(tracks)
    pending.replace(output)
    print(len(log),'stops,',len(stations),'stations,',len(tracks),'bytes')

def compile(output=Path('data/rail.hk'),qa=Path('raw/rail_qa.csv')):
    routes=[plan(service,direction,rid) for service,down,up in services for direction,rid in [('DT',down),('UT',up)]]
    for r in routes:profile(r)
    reconcile(routes)
    for r in routes:flags(r)
    mark_shared(routes)
    stitch(routes)
    write(routes,output,qa)

if __name__=='__main__':
    compile(args.output,args.qa)
