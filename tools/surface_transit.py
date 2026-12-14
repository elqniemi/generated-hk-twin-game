"""Pack a selection of rideable Hong Kong tram, Light Rail and bus services.

OSM relations provide directional geometry and stop/platform associations.
TD GTFS supplies a weekday headway sample and the tram stop sequences.
See docs/surface_transit.md for the source snapshots and simulation choices.
"""
import argparse
import csv
import hashlib
import io
import math
from pathlib import Path
import pickle
import re
import struct
import subprocess
from urllib.request import urlretrieve
import zipfile

import numpy as np
import osmium as osm
import shapely as sh
from scipy.ndimage import gaussian_filter1d

from geo import dem, pack, string, xy
from roadflow import nudge

CACHE = Path("raw/surface-transit")
PBF = Path("raw/hong-kong-latest.osm.pbf")
TRAM, LIGHT_RAIL, GREEN, DECKER = range(4)

# Members are in travel order. Each direction has its own relation. Never
# reverse a line to synthesize the return service on a one-way street.
# (stable key, public code, [(OSM id, TD route, bound), ...])
TRAMS = [
    ("kt-skw", "HKT", [(4088262,4007,2), (4088263,4007,1)]),
    ("kt-hv",  "HKT", [(3263757,4003,1), (4088000,4003,2)]),
    ("hv-skw", "HKT", [(4088517,4002,2), (4088518,4002,1)]),
    ("wm-skw", "HKT", [(4088368,4001,2), (4088321,4001,1)]),
    ("st-cwb", "HKT", [(4088087,4004,1), (4088086,4004,2)]),
    ("st-np",  "HKT", [(4088481,4005,2), (4088457,4005,1)]),
]
# Representative service intervals (minutes), within MTR's published
# ranges. The Transport Department road GTFS feed excludes Light Rail.
LIGHT = [
    ("761p","761P",8,2942633,6485221),
    ("610","610",10,6481420,3680161),
    ("614","614",16,3680323,6485194),
    ("615","615",17,3680520,6481434),
    ("751","751",10,2926506,6485218),
    ("505","505",10,3515354,6481282),
    ("507","507",9,3679916,6481316),
    ("614p","614P",12,5955256,5955257),
    ("615p","615P",12,5955258,5955259),
    ("705","705",6,2941692),
    ("706","706",6,2941790),
]
MINIBUSES = [
    ("27m","27M",[(6455211,2000998,2), (6455210,2000998,1)]),
    ("74","74",[(12486617,2008554,1), (12486618,2008554,2)]),
    ("12","12",[(11746455,2002285,1)]),
    ("13","13",[(11746627,2002286,1)]),
]
BUSES = [
    ("2","2",[(3718943,1054,1), (2743035,1054,2)]),
    ("5b","5B",[(3536887,1557,1), (3957797,1557,2)]),
    ("5b-short","5B",[(3579498,8336,1), (20413684,8339,1)]),
]


def patterns():
    rail = [(k,c,[(r,0,mins) for r in rels]) for k,c,mins,*rels in LIGHT]
    for kind, prefix, group in ((TRAM,"tram",TRAMS), (LIGHT_RAIL,"lrt",rail),
                                (GREEN,"gmb",MINIBUSES), (DECKER,"bus",BUSES)):
        for key, code, trips in group:
            ids = [f"{prefix}-{key}-{j+1}" for j in range(len(trips))]
            for i,(relation,td,bound) in enumerate(trips):
                yield (kind,ids[i],code,relation,td,bound,ids[1-i] if len(ids)>1 else "")


class Relations(osm.SimpleHandler):
    def __init__(self):
        super().__init__()
        self.want = {p[3] for p in patterns()}
        self.routes = {}
        self.ways = set()
        self.stops = set()

    def relation(self, r):
        if r.id not in self.want:
            return
        members = [(m.ref,m.role,m.type) for m in r.members]
        self.routes[r.id] = members
        self.ways.update(k for k,_,typ in members if typ == 'w')
        self.stops.update(k for k,_,typ in members if typ == 'n')


class Paths(osm.SimpleHandler):
    def __init__(self, selection):
        super().__init__()
        self.selection = selection
        self.nodes = {}
        self.ways = {}

    def node(self, n):
        if n.id in self.selection.stops:
            self.nodes[n.id] = dict(n.tags), xy(n.location.lon,n.location.lat)

    def way(self, w):
        if w.id in self.selection.ways:
            # Missing coordinates indicate a clipped extract. Do not join
            # over the gap, which could send a service through a building.
            assert len(w.nodes)>1 and all(n.location.valid() for n in w.nodes)
            self.ways[w.id] = dict(w.tags), [xy(n.lon,n.lat) for n in w.nodes]


def extract(use_cache):
    CACHE.mkdir(parents=True, exist_ok=True)
    cache = CACHE/"paths.pickle"
    if not use_cache or not cache.exists():
        r = Relations()
        r.apply_file(str(PBF))
        assert set(r.routes)==r.want
        p = Paths(r)
        p.apply_file(str(PBF),locations=True)
        with cache.open("wb") as out:
            pickle.dump((r.routes,p.ways,p.nodes),out)
    with cache.open("rb") as f:
        return pickle.load(f)


def gtfs():
    en = CACHE/"gtfs.zip"
    tc = CACHE/"stops_tc.txt"
    if not en.exists():
        urlretrieve("https://static.data.gov.hk/td/pt-headway-en/gtfs.zip",en)
    if not tc.exists():
        urlretrieve("https://static.data.gov.hk/td/pt-headway-tc/stops.txt",tc)
    for filename in (PBF,en,tc):
        with filename.open("rb") as f:
            print(filename,hashlib.file_digest(f,"sha256").hexdigest())
    # Choose the Wednesday trip nearest noon in each direction and keep
    # its published interval. Ignore calendar exceptions in the simulation.
    with zipfile.ZipFile(en) as z:
        def rows(table):
            return csv.DictReader(io.TextIOWrapper(z.open(table+".txt"),encoding="utf-8-sig"))
        services = {t["service_id"] for t in rows("calendar") if t["wednesday"]=="1"}
        trips = {t["trip_id"] for t in rows("trips") if t["service_id"] in services}
        wanted = {(td,b) for _,_,_,_,td,b,_ in patterns() if td}
        intervals = {}
        for row in rows("frequencies"):
            trip = row["trip_id"]
            if trip not in trips:
                continue
            key = tuple(map(int,trip.split("-")[:2]))
            if key not in wanted:
                continue
            def seconds(field):
                h,m,s = map(int,row[field].split(":"))
                return h*3600+m*60+s
            distance = max(0,seconds("start_time")-43200,43201-seconds("end_time"))
            candidate = distance, trip, int(row["headway_secs"])
            intervals[key] = min(intervals.get(key,candidate),candidate)
        assert set(intervals)==wanted
        tram_trips = {t for (rid,_),(_,t,_) in intervals.items() if 4001<=rid<=4007}
        trams = {t:[] for t in tram_trips}
        stops = {row["stop_id"]:row for row in rows("stops")}
        with tc.open(encoding="utf-8-sig") as f:
            chinese = {row["stop_id"]:row["stop_name"] for row in csv.DictReader(f)}
        # Only a tiny fraction of this multi-million row table is needed.
        trip_keys = {t.encode() for t in tram_trips}
        for line in z.open("stop_times.txt"):
            if line.split(b",",1)[0] not in trip_keys:
                continue
            trip,_,_,stop,seq,*_ = line.decode().split(",")
            st = stops[stop]
            p = xy(float(st["stop_lon"]),float(st["stop_lat"]))
            name = re.sub(r" \((?:WEST|EAST) BOUND\)$","",st["stop_name"]).title()
            name = name.replace("Kennnedy","Kennedy").replace("Patht","Path").replace("'S ","'s ")
            zh = re.sub(r" \([東西]行方向\)$","",chinese[stop])
            trams[trip].append((int(seq),name,zh,p))
        return {k:(headway,[row[1:] for row in sorted(trams.get(t,[]))]) for k,(_,t,headway) in intervals.items()}


def chain(members,ways,first_stop):
    ids = [k for k,role,typ in members if typ=="w" and role in ("","forward","backward","hail_and_ride")]
    pieces = [ways[k][1] for k in ids]
    if pieces[0][-1] not in (pieces[1][0],pieces[1][-1]):
        pieces[0] = pieces[0][::-1]
    result = []
    for k,path in zip(ids,pieces):
        if result and result[-1][2]==path[-1]:
            path = path[::-1]
        assert not result or result[-1][2]==path[0],("disconnected route",k)
        result.extend((k,a,b) for a,b in zip(path,path[1:]) if a!=b)
    if result[0][1]==result[-1][2]:
        # A circular relation can start anywhere in its way list.
        split = min(range(len(result)),key=lambda i:math.dist(first_stop,result[i][1]))
        result = result[split:]+result[:split]
    return result


def samples(line, spacing=1.6):
    s = np.linspace(0,line.length,1+math.ceil(line.length/spacing))
    return s, sh.get_coordinates(sh.line_interpolate_point(line,s))


def surface(points):
    # Same 5 m triangles and decimetre samples as Atlas::ground.
    grid = points*.2
    ij = np.floor(grid).astype(np.int32)
    x,z = (grid-ij).T
    i,j = (ij+[7000,5600]).T
    def h(a,b):
        return np.rint(dem[j+b,i+a].astype(float)*10)*.1
    a,b,c,d = h(0,0),h(1,0),h(0,1),h(1,1)
    return np.where(x+z<1,a+(b-a)*x+(c-a)*z,d+(c-d)*(1-x)+(b-d)*(1-z))


def bus_lanes(paths):
    roads = {k:(flags,width) for k,_,flags,width,_,_ in pickle.load(open("raw/roads.pickle","rb"))}
    lanes = {}
    for relation,pieces in paths.items():
        p = np.array([a for _,a,b in pieces]+[pieces[-1][-1]])
        s,points = samples(sh.LineString(p))
        tangent = np.gradient(points,axis=0)
        tangent /= np.maximum(.001,np.linalg.norm(tangent,axis=1,keepdims=True))
        normal = np.column_stack((tangent[:,1],-tangent[:,0]))
        # Keep to the left on two-way streets and favour the outer kerb
        # on one-way streets. Smooth lane changes over intersections.
        delta = []
        for k,_,_ in pieces:
            flags,width = roads[k]
            count = flags&15
            margin = width*.5-width/(2*count) if flags&16 else width*.25
            delta.append(max(0,min(width*.5-1.6,margin,3.8)))
        to = np.cumsum(np.linalg.norm(np.diff(p,axis=0),axis=1))
        offset = np.asarray(delta)[np.minimum(np.searchsorted(to,s),len(delta)-1)]
        pts = points+normal*gaussian_filter1d(offset,3.9,mode="nearest")[:,None]
        lanes[relation] = sh.LineString(gaussian_filter1d(pts,1.56,axis=0,mode="nearest"))
    return nudge(lanes,open_paths=True)


def lung_wah(line):
    # On the uphill bend at Kwun Lung Lau the way runs up to 11 metres
    # east of the actual pavement survey, beyond both roadside railings.
    # Fit the shared carriageway between the two kerbs, then take the
    # left side in each direction of the circular minibus service.
    axis = sh.LineString([
        (-3706.7,4344.9),(-3698.9,4354.9),(-3694.5,4360.8),
        (-3692.6,4365.6),(-3691.8,4372.1),(-3692.6,4379.6),
        (-3696.3,4401.6),(-3696.1,4406.5),(-3694.0,4412.5),
        (-3689.6,4417.0),(-3683.7,4420.1),(-3677.5,4421.6),
        (-3671.3,4421.3)])
    _,centre = samples(axis,1.3)
    centre = gaussian_filter1d(centre,1.8,axis=0,mode="nearest")
    tangent = np.gradient(centre,axis=0)
    tangent /= np.linalg.norm(tangent,axis=1,keepdims=True)
    side = np.column_stack((tangent[:,1],-tangent[:,0]))*1.48
    source = sh.get_coordinates(line)
    keep = np.flatnonzero(source[:,0]>-3670)
    return sh.LineString(np.vstack([centre+side,source[keep[0]:keep[-1]+1],(centre-side)[::-1]]))


def elevations(kind,pieces,ways,s,points,decks):
    y = surface(points)
    bridges = [k for k,a,b in pieces if ways[k][0].get('bridge','no')!='no']
    if kind==LIGHT_RAIL and bridges:
        # Gently approach the simulated viaduct level on either side of
        # a bridge. Keep short river crossings close to the embankment.
        on = np.array([k in bridges for k,_,_ in pieces])
        to = np.cumsum([math.dist(a,b) for _,a,b in pieces])
        mask = on[np.minimum(np.searchsorted(to,s),len(on)-1)]
        y += 5.4*gaussian_filter1d(mask.astype(float),20,mode="nearest")
    if kind>=GREEN:
        # A flyover can extend beyond its bridge tag. Match the closest
        # fitted fragment of the actual route, never an unrelated road
        # passing overhead. Supply this level to the game contact fitter.
        probes = sh.points(points)
        best = np.full(len(points),5.)
        for k in sorted({k for k,_,_ in pieces} & decks.keys()):
            for deck in decks[k]:
                centre = sh.LineString(deck[:,:2])
                distance = sh.distance(probes,centre)
                candidates = np.flatnonzero(distance<best)
                at = sh.line_locate_point(centre,probes[candidates])
                chain = np.r_[0,np.cumsum(np.linalg.norm(np.diff(deck[:,:2],axis=0),axis=1))]
                y[candidates] = np.interp(at,chain,deck[:,2])
                best[candidates] = distance[candidates]
    # The terrain survey includes embankments and occasional abrupt changes
    # along the edges of viaducts. Approach them gradually, keeping both
    # ends of a rail car above the terrain instead of pitching into it.
    grade = (.08,.065,.20,.155)[kind]
    envelope = np.maximum.accumulate(y+s*grade)-s*grade
    envelope = np.maximum(envelope,np.maximum.accumulate((y-s*grade)[::-1])[::-1]+s*grade)
    return gaussian_filter1d(envelope,1.8 if kind==LIGHT_RAIL else 1.,mode="nearest") + (.21 if kind==LIGHT_RAIL else .11 if kind==TRAM else .064)


def stop_data(kind,relation,members,nodes,tram_stops):
    if kind==TRAM:
        return tram_stops
    role = "stop" if kind==LIGHT_RAIL else "platform"
    result = []
    for k,r,typ in members:
        if typ!="n" or not r.startswith(role):
            continue
        t,p = nodes[k]
        result.append((t["name:en"],t.get("name:zh","").replace("\u200e",""),p))
    if relation==5955256:
        # This OSM relation ends with the ferry pier platform polygon but
        # lacks the final stop node. The same terminal is 614P's origin.
        result.append(("Tuen Mun Ferry Pier","屯門碼頭",None))
    return result


def join_stops(kind,stops,line,s,p,y):
    # Assign platform observations in sequence. Repeated stops on circular
    # services must use the final passage on the return to the terminus.
    result = []
    for j,(name,zh,point) in enumerate(stops):
        q = point if point is not None else p[-1]
        dist = np.linalg.norm(p-q,axis=1)
        if result:
            dist[s<result[-1][2]+25.] = np.inf
        end = j==len(stops)-1
        if end:
            dist[s<s[-1]*.83] = np.inf
        if j==0:
            dist[s>s[-1]*.17] = np.inf
        i = dist.argmin()
        assert dist[i]<45,(name,round(dist[i],1),j)
        direction = p[min(i+3,len(p)-1)]-p[max(i-3,0)]
        direction /= np.linalg.norm(direction)
        left = np.array([direction[1],-direction[0]])
        # Route::pos is the vehicle centre. Stop::p sits on its boarding
        # side, near the observed bus flag or clear of the street rails.
        offset = (1.93 if kind==TRAM else 2.45 if kind==LIGHT_RAIL
                  else np.clip(np.dot(q-p[i],left),2.3,5.6))
        pad = p[i]+left*offset
        result.append((name,zh,s[i],pad,y[i]))
    return result


def fit_lanes(program, plans, lanes, ways, decks):
    """Run the actual game contact geometry over all bus routes in one pass."""
    jobs = []
    request = bytearray()
    for kind,_,_,relation,_,_,_,pieces in plans:
        if kind < GREEN:
            continue
        s,p = samples(lanes[relation])
        y = elevations(kind,pieces,ways,s,p,decks)
        jobs.append((relation,len(s)))
        request += struct.pack("<ii",kind,len(s))
        request += np.column_stack((p[:,0],y,p[:,1])).astype("<f4").tobytes()
    response = subprocess.run([program],input=request,stdout=subprocess.PIPE,check=True)
    points = np.frombuffer(response.stdout,dtype="<f4").reshape(-1,3)
    assert len(points)==sum(n for _,n in jobs) and np.isfinite(points).all()
    corrected = {}
    for relation,n in jobs:
        p = points[:n,[0,2]].astype(float)
        y = points[:n,1].astype(float)
        points = points[n:]
        steps = np.linalg.norm(np.diff(p,axis=0),axis=1)
        assert steps.min()>.04 and steps.max()<3.95, (relation,steps.min(),steps.max())
        corrected[relation] = np.r_[0,np.cumsum(steps)],p,y
    return corrected


def service_lanes(paths, use_cache):
    """Street-level bus alignment shared by grading and the vehicle fitter."""
    lane_cache = CACHE/"lanes.pickle"
    if not use_cache or not lane_cache.exists():
        lanes = bus_lanes(paths)
        with lane_cache.open("wb") as f:
            pickle.dump(lanes,f)
    with lane_cache.open("rb") as f:
        lanes = pickle.load(f)
    lanes[11746455] = lung_wah(lanes[11746455])
    return lanes


def compile_feed(use_cache,fit=None):
    relations,ways,nodes = extract(use_cache)
    feed = gtfs()
    from highways import route_decks
    paths = {}
    plans = []
    for kind,key,code,relation,td,bound,reverse in patterns():
        headway,tram_stops = feed[td,bound] if td else (bound*60,[])
        stops = stop_data(kind,relation,relations[relation],nodes,tram_stops)
        pieces = chain(relations[relation],ways,stops[0][-1])
        if kind>=GREEN:
            paths[relation] = pieces
        plans.append((kind,key,code,relation,reverse,headway,stops,pieces))
    decks = route_decks({k for pieces in paths.values() for k,_,_ in pieces})
    lanes = service_lanes(paths, use_cache)
    fitted = fit_lanes(fit,plans,lanes,ways,decks) if fit else {}
    data = bytearray(struct.pack("<4sH",b"HKS1",len(plans)))
    total = length = 0
    for kind,key,code,relation,reverse,headway,stops,pieces in plans:
        line = (lanes[relation] if kind>=GREEN else
                sh.LineString([a for _,a,_ in pieces]+[pieces[-1][-1]]))
        if relation in fitted:
            s,p,y = fitted[relation]
        else:
            s,p = samples(line)
            y = elevations(kind,pieces,ways,s,p,decks)
        platforms = join_stops(kind,stops,line,s,p,y)
        first,last = (int(np.searchsorted(s,platforms[i][2])) for i in (0,-1))
        p,y = p[first:last+1],y[first:last+1]
        # Save compact integer coordinates. Stop positions reference sample
        # indices so the unpacked arc lengths agree exactly on every client.
        xz = np.rint(p*100).astype("<i4")
        delta = np.diff(xz,axis=0)
        assert np.all(np.abs(delta)<32768) and len(p)<65536
        assert np.all(np.any(delta!=0,axis=1))
        assert (headway>0 and len(platforms)>1 and len(platforms)<256)
        data += struct.pack("<BIHBH",kind,relation,headway,len(platforms),len(p))
        data += string(key)+string(code)+string(reverse)
        data += xz[0].tobytes()+delta.astype("<i2").tobytes()+np.rint(y*100).astype("<i2").tobytes()
        for name,zh,d,pad,height in platforms:
            i = int(np.searchsorted(s,d))-first
            data += string(name)+string(zh)+struct.pack("<Hfff",i,pad[0],height,pad[1])
        total += len(platforms)
        length += s[last]-s[first]
        print(key,relation,headway,len(platforms),round(s[last]-s[first]),
              platforms[0][0],"→",platforms[-1][0])
    print(len(plans),"directions",total,"stop calls",round(length/1000,1),"km")
    pack("data/surface_transit.hk",{(0,0):data})


if __name__=="__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cache",action="store_true",help="reuse locally generated geometry and lane pickles")
    parser.add_argument("--fit", type=Path, help="path to the native harbour_surface_fit executable")
    CACHE.mkdir(parents=True,exist_ok=True)
    args = parser.parse_args()
    compile_feed(args.cache,args.fit)
