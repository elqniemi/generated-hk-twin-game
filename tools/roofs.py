"""Conflation of tagged OSM roof shapes, surface colours and roof hardware.

Use the simulated building elevations but measure plan positions only from
surveyed ground footprints. No orthophoto or user location is needed.
"""
from pathlib import Path
from collections import Counter, defaultdict
import re
import numpy as np
import osmium as osm
import shapely as sh
from PIL import ImageColor
from geo import xy, record, pack
from inspect_tile import all_tiles

PBF = Path('raw/hong-kong-latest.osm.pbf')
SHAPES = {'flat':1, 'gabled':2, 'skillion':3, 'round':4, 'hipped':5, 'pyramidal':6,
          'half-hipped':5, 'dome':7, 'gambrel':2, 'pyramid':6, 'onion':7,
          'flat_with_four_terraces':1, 'flat_with_three_terraces':1}
SURFACES = {'metal':1, 'metal_sheet':1, 'zinc':1, 'aluminium':1, 'iron':1,
            'concrete':2, 'glass':3, 'roof_tiles':4, 'tiles':4, 'ceramic_tiles':4,
            'grass':5, 'plastic':6, 'wood':7, 'asphalt':8, 'slate':9}
HOUSES = {'house','detached','semidetached_house','terrace','bungalow','villa'}


def value(raw):
    m = re.fullmatch(r'\s*(\d*\.?\d+)\s*m?\s*', str(raw))
    return float(m.group(1)) if m else 0.


def colour(tags):
    text = tags.get('roof:colour',tags.get('roof:color','')).lower().strip().split(';')[0]
    if not text:
        return ''
    text = text.replace('_','').replace(' ','').replace('grey','gray')
    try:
        return '%02x%02x%02x' % ImageColor.getrgb(text)[:3]
    except (ValueError,TypeError):
        return ''


def observations():
    result=[]
    for o in osm.FileProcessor(str(PBF),osm.osm.NODE|osm.osm.WAY).with_locations():
        if not o.is_way() or not o.is_closed() or len(o.nodes)<4:
            continue
        t=o.tags
        kind=81 if t.get('generator:source')=='solar' else 82 if t.get('aeroway')=='helipad' else 80
        if kind==80 and t.get('building') not in HOUSES and not (
                             t.get('roof:shape') or t.get('roof:material') or t.get('roof:colour') or
                             t.get('roof:color') or t.get('roof:height') or t.get('roof:levels')):
            continue
        if kind==81 and t.get('location')=='ground':continue
        pos = [(n.lon,n.lat) for n in o.nodes if n.location.valid()]
        if len(pos)<4:continue
        poly=sh.Polygon(np.column_stack(xy(*map(np.array,zip(*pos)))))
        if poly.is_empty or not poly.is_valid or poly.area<2.5:continue
        result.append((poly,kind,o.id,dict(t)))
    print('Tagged areas',Counter(k for _,k,_,_ in result),flush=True)
    return result


def axis(polygon,cross=False):
    p=sh.get_coordinates(polygon.minimum_rotated_rectangle)[:4]
    delta=np.roll(p,-1,axis=0)-p
    length=np.linalg.norm(delta,axis=1)
    j=int(np.argmin(length) if cross else np.argmax(length))
    u,v=delta[j]/max(.001,length[j])
    return p.mean(0), (u,v), length[j], length[(j+1)%4]


def compile_tiles(features):
    shapes=np.array([p for p,_,_,_ in features])
    index=sh.STRtree(shapes)
    tiles=defaultdict(bytearray)
    counts=Counter()
    mounts=defaultdict(list)
    for key,buildings in all_tiles('blocks'):
        for k,sub,flags,bid,base,top,name,pts,shops in buildings:
            if k!=1 or sub>=10 or top<base+2.25 or len(pts)<3:continue
            coords=pts[:,[0,2]]
            match=index.query(sh.box(*coords.min(0),*coords.max(0)))
            if not len(match):continue
            building=sh.Polygon(coords)
            if not building.is_valid:building=building.buffer(0)
            if building.area<7:continue
            best,selected=0,None
            for j in sorted(match):
                polygon,kind,oid,t=features[j]
                overlap=polygon.intersection(building).area
                if kind!=80:
                    if overlap/polygon.area>.85 and top-base>4:
                        mounts[oid].append((float(top),bid,key,pts[0].copy(),j))
                    continue
                ratio=overlap/float(building.area+polygon.area-overlap)
                if ratio>=.55 and ratio>best:best,selected=ratio,j
            if selected is None:continue
            polygon,_,oid,t=features[selected]
            shape=SHAPES.get(t.get('roof:shape'),0)
            finish=SURFACES.get(t.get('roof:material'),0)
            hue=colour(t)
            house=(t.get('building') in HOUSES and sub==0 and not shops
                   and 5<=top-base<17 and 10<building.area<395)
            number=t.get('addr:housenumber','').strip() if house else ''
            if not re.fullmatch('[a-zA-Z0-9 -]{1,14}',number):number=''
            rise=value(t.get('roof:height'))
            levels=value(t.get('roof:levels'))
            if rise<=0 and levels>0:rise=min(levels,3)*2.1
            if shape==0 and not finish and not hue and not house:continue
            center,along,length,width=axis(building,t.get('roof:orientation')=='across')
            if shape>=2 and (top-base<3.6 or width<1.6 or width>94 or length>190):shape=0
            if shape>=2:
                if not rise:rise=min(4.6,max(.47,width*(.12 if shape==3 else .184)))
                rise=min(rise,top-base-2.6,.38*(top-base),width*.56)
            else:rise=0
            x,z=center
            entry=[pts[0],(x,width,z),(along[0],length,along[1])]
            tiles[key]+=record(80,bid,entry,shape,finish+128*house,rise,best,hue+'|'+number)
            if house:counts['house']+=1
            if number:counts['number']+=1
            counts['shape '+str(shape)]+=1
            if hue:counts['colour']+=1
            if finish:counts['material']+=1
    for oid,choices in sorted(mounts.items()):
        top,bid,key,first,j=max(choices,key=lambda a:a[0])
        polygon,kind,oid,t=features[j]
        (x,z),(ux,uz),length,width=axis(polygon)
        if length>100 or width>68 or width*length>polygon.area*1.35:continue
        if kind==82 and min(width,length)<8:continue
        tiles[key]+=record(kind,bid,[first,(x,top,z),(ux,0,uz)],0,0,width,length)
        counts['solar' if kind==81 else 'helipad']+=1
    print(dict(counts),flush=True)
    return tiles


if __name__=='__main__':
    pack('data/roofs.hk',compile_tiles(observations()))
