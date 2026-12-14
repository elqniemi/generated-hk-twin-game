"""Build the six harbour carriageways from the local OSM extract.

Run from the root with the same roads and terrain used by routes.py.
The chain lists are in traffic order, including the open portions of
the approaches below the continuous in-game harbour plane.
"""
from pathlib import Path
import math
import pickle
from geo import dem

# Approach, covered ways, exit. These are OSM way ids, not road numbers.
# Negative / positive bounds retain just the end / start of a long approach.
BORES = (
    ([1194667106,1194667103,244383755],
     [33679999,673124000,958534955,958534958,681882518],
     [45740986,681882519,1194667085]),
    ([1194667084,681882515,247846256],
     [45740459,958534957,958534956,673101210],
     [247847302,775538981]),
    ([1195057124,1195057158,243927739,1195057126,1195057157],
     [681882530,1195057123,681882521],
     [1195057119,30343291,(947010924,3)]),
    ([(492198959,-3),492198964,1195057118],
     [1195057122,30343323,492202660],
     [1195057127,1195057121,1195057125,251341766,1195057129]),
    ([(925402129,-14),252479760,758594174],
     [157811791,1028883828,310075912],
     [28868548,758594177,1028883832,1028883827]),
    ([1028883833,310075911,1028883831,758594176,681882503],
     [157811796,1028883829,681882496,310075913,310075914],
     [249896958,758594173,925402133,(157811792,13)]),
)


def terrain(p):
    """Match the two triangles per five metre cell in Database::ground."""
    x,z=p[0]/5,p[1]/5
    i,j=math.floor(x),math.floor(z)
    x,z=x-i,z-j
    a,b,c,d=[round(float(t),1) for t in dem[j+5600:j+5602,i+7000:i+7002].flat]
    return a+(b-a)*x+(c-a)*z if x+z<1 else d+(c-d)*(1-x)+(b-d)*(1-z)


def profiles(roads):
    """Return control sections and replacements in OSM order for routing."""
    ways={r[0]:r for r in roads}
    rows=[]
    replacements={}
    for index,groups in enumerate(BORES):
        points=[]
        positions=[]
        ranges=[]
        limits=[]
        for group in groups:
            for item in group:
                uid,cut=item if isinstance(item,tuple) else (item,None)
                _,kind,flags,_,_,path=ways[uid]
                assert kind==1 and flags&16 and bool(flags&64)==(len(limits)==1)
                start=max(0,len(path)+cut) if cut and cut<0 else 0
                end=cut if cut and cut>0 else len(path)
                section=path[start:end]
                if points:
                    assert math.dist(points[-1],section[0])<.001
                else:
                    points.append(section[0])
                    positions.append(0.)
                begin=len(points)-1
                for a,b in zip(section,section[1:]):
                    # Keep every OSM node. Subdivide long edges for the
                    # vertical curve and the open retaining walls.
                    n=math.ceil(math.dist(a,b)/(24 if len(limits)==1 else 8))
                    for j in range(1,n+1):
                        p=a+(b-a)*(j/n) if j<n else b
                        positions.append(positions[-1]+math.dist(points[-1],p))
                        points.append(p)
                ranges.append((uid,start,end,begin,len(points)))
            limits.append(len(points)-1)
        entrance,exit_,last=[positions[i] for i in limits]
        a,b=terrain(points[0]),terrain(points[-1])
        assert min(a,b)>1.5
        # The extract contains no vertical survey under water. Ease the
        # grade at the shoulders and over a level immersed central section.
        drop=(26.,29.,30.)[index//2]
        def height(p,s):
            d=min(s-entrance,exit_-s)
            if d<0:
                run,depth=(entrance,a) if s<entrance else (last-exit_,b)
                y=1.28+(depth-1.28)*(-d/run)**2
                return y
            # Round the change of slope into the flat over 120 metres.
            grade=drop/(min(775.,(exit_-entrance)*.45)-60.)
            left=drop/grade-d
            return 1.28-drop+grade*(left if left>=60 else max(0.,left+60)**2/240)
        alignment=[(float(p[0]),height(p,s),float(p[1])) for p,s in zip(points,positions)]
        rows.append((alignment,*limits[:2]))
        for uid,start,end,begin,stop in ranges:
            path=ways[uid][-1]
            def outside(segment):
                return [(float(x),None,float(z)) for x,z in segment]
            assert uid not in replacements
            replacements[uid]=outside(path[:start])+alignment[begin:stop]+outside(path[end:])
    # The northbound Western exit splits in two below the surface.
    # Carry the slab height along the left branch until it meets grade.
    _,replacements[116287698]=split_profile(rows,ways[116287698][-1])
    return rows,replacements


def split_profile(rows,slip):
    """Project the left-hand Kowloon exit onto the through-road sections."""
    import numpy as np
    # The untagged fork is already in the motor graph. It diverges before
    # the end of the cut and needs room for two lanes alongside the highway.
    path=rows[2][0]
    points=np.array([(x,z) for x,_,z in path])
    first=int(np.argmin(np.linalg.norm(points-slip[0],axis=1)))
    assert math.dist(points[first],slip[0])<.001
    offsets=[]
    samples=[(0.,path[first][1])]
    def unit(v):
        return v/np.linalg.norm(v)
    for j in range(first+1,len(points)):
        p=points[j]
        prev=p-points[j-1]
        following=points[j+1]-p if j+1<len(points) else prev
        d=unit(unit(prev)+unit(following))
        across=np.array([-d[1],d[0]])
        for i,(a,b) in enumerate(zip(slip,slip[1:])):
            t=np.dot(d,p-a)/np.dot(d,b-a)
            if 0<=t<=1:
                q=a+t*(b-a)
                offsets.append(-np.dot(across,q-p))
                # Match the 14 m camber blend in road_tunnel_path.hpp.
                remaining=np.linalg.norm(np.diff(points[j:],axis=0),axis=1).sum()
                x=min(1.,remaining/14.)
                y=path[j][1]
                samples.append((i+t,y+(terrain(q)-y)*(1-x*x*(3-2*x))))
                break
        else:
            raise ValueError('Western slip no longer reaches the road join')
    # Preserve original way vertices for the existing directed junctions.
    stations,heights=zip(*samples)
    path=[]
    for t in sorted(set(stations)|set(range(len(slip)))):
        i=min(int(t),len(slip)-2)
        x,z=slip[i]+(slip[i+1]-slip[i])*(t-i)
        y=float(np.interp(t,stations,heights)) if t<=stations[-1] else None
        path.append((float(x),y,float(z)))
    return offsets,path


def header(rows,roads):
    lines=['// Generated by tools/road_tunnels.py from the local OpenStreetMap extract.',
           '#pragma once','#include "base.hpp"','namespace road_tunnels {',
           'struct Alignment {const vec3* path;int count,entry,exit;};']
    for i,(path,_,_) in enumerate(rows):
        lines.append('inline constexpr vec3 path%d[]={'%i)
        for x,y,z in path:
            lines.append(' {%.4ff,%.4ff,%.4ff},'%(x,y,z))
        lines.append('};')
    lines.append('inline constexpr Alignment routes[]={')
    for i,(path,start,end) in enumerate(rows):
        lines.append(' {path%d,%d,%d,%d},'%(i,len(path),start,end))
    offsets,_=split_profile(rows,next(row[-1] for row in roads if row[0]==116287698))
    lines.extend(['};','// Left exit centre offsets at the final sections of routes[2].',
                  'inline constexpr float kowloonFork[]={',
                  ' '+','.join('%.4ff'%x for x in offsets)])
    return '\n'.join(lines+['};','} // namespace road_tunnels',''])


if __name__=='__main__':
    with Path('raw/roads.pickle').open('rb') as f:
        roads=pickle.load(f)
        rows,_=profiles(roads)
    out=Path('src/road_tunnel_data.hpp')
    temp=out.with_suffix('.hpp.tmp')
    temp.write_text(header(rows,roads))
    temp.replace(out)
