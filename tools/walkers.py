"""Generate compact skinned walk cycles from Innerscene's two CC0 pedestrian rigs.
Run under Blender 4.5 (or bpy on CPython 3.11)."""
import os,bpy,numpy as np,struct,zlib
from pathlib import Path
from urllib.request import urlretrieve
models={'sam':'732f1206','maya':'2c6669a2'}
def export(model,lod):
    scene=bpy.context.scene
    targets={'eyebrow':(64,20),'eyelash':(44,0),'casualsuit':(2010,662),'anatomical body':(2620,480),
             'ponytail':(680,160),'short01':(480,128),'shoes':(500,120),'ankle':(100,30),'low-poly':(120,32)}
    objects=[]
    for o in list(scene.objects):
        if o.type!='MESH':continue
        name=o.name.lower()
        count=next((v[lod] for k,v in targets.items() if k in name),0)
        if not count:continue
        bpy.context.view_layer.objects.active=o
        if lod==0:
            import bmesh
            bm=bmesh.new();bm.from_mesh(o.data)
            bmesh.ops.remove_doubles(bm,verts=bm.verts[:],dist=.0001)
            bm.to_mesh(o.data);bm.free()
        mod=o.modifiers.new('Reduce','DECIMATE');mod.ratio=min(1.,count/len(o.data.polygons));mod.use_collapse_triangulate=True
        bpy.ops.object.modifier_move_to_index(modifier=mod.name,index=0)
        bpy.ops.object.modifier_apply(modifier=mod.name)
        objects.append(o)
    colors=[];indices=[];frames=[]
    nframes=24 if lod==0 else 12
    for frame in range(nframes):
        scene.frame_set(frame*48//nframes)
        graph=bpy.context.evaluated_depsgraph_get()
        vertices=[];normals=[]
        for o in objects:
            ob=o.evaluated_get(graph);m=ob.data
            for v in m.vertices:
                x,y,z=ob.matrix_world@v.co;vertices.append((x,z,-y))
                x,y,z=ob.matrix_world.to_3x3()@v.normal;normals.append((x,z,-y))
            if frame:continue
            base=len(colors);m.calc_loop_triangles()
            col=np.zeros((len(m.vertices),4),'u1')
            for tri in m.loop_triangles:
                mat=m.materials[tri.material_index].name.lower()
                rgb=(53,43,38);kind=0
                if 'top' in mat:rgb=(214,214,214);kind=1
                elif 'trousers' in mat or 'bottom' in mat:rgb=(201,201,201);kind=2
                elif '.body' in mat:rgb=(214,161,131);kind=3
                elif 'shoe' in mat:rgb=(45,46,48)
                elif 'low-poly' in mat:rgb=(73,57,51)
                elif 'hair' in mat or 'ponytail' in mat or 'short01' in mat:rgb=(39,32,28)
                for v in tri.vertices:col[v]=[*rgb,kind];indices.append(base+v)
            colors.extend(col)
        a=np.array(vertices);n=np.array(normals)
        if not frame:print(model,lod,a.shape,len(indices)//3,'bounds',a.min(0),a.max(0),flush=True)
        a[:,1]-=a[:,1].min()
        frames.append(np.concatenate([np.round(a*8192),np.round(n*2047)],axis=1).astype('<i2').tobytes())
    assert len(set(map(len,frames)))==1
    data=struct.pack('<III',len(colors),len(indices),nframes)+np.array(colors,dtype='u1').tobytes()+np.array(indices,dtype='<u2').tobytes()+b''.join(frames)
    Path(f'data/{model}{lod}.hk').write_bytes(zlib.compress(data))
for model,code in models.items():
    path=Path(f'raw/{model}.glb')
    if not path.exists():urlretrieve(f'https://www.innerscene.com/api/library/relaxed-walk-{model}-3d-person-animated-{code}/download',path)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=str(path.absolute()))
    export(model,0);export(model,1)
