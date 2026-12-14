#pragma once
// Ground-colour evidence from the same 2025 sheets as the terrain. The pack
// only holds plausible centres. No inferred positions enter the tree survey.
namespace gardens {
inline void plant(Mesh&terrain,Groups&details,const Feature&f,int lod,int quality){
 vec3 p=db.floorPoint(f.p[0]);
 if(p.y<1.17f)return;
 if(f.sub==1){
  if(lod>=2&&quality)nature::shrub(details.get(p,16),p,f.id,f.a,9,3);
  return;
 }
 nature::Tree t(p,f.id,f.a);
 t.radius=clamp(.015f*f.a,.046f,.132f);
 t.width=clamp(f.b,1.3f,f.a*1.1f);
 t.tint*=vec3(.895f,.968f,.848f);
 if(!t.fit())return;
 t.crown(terrain,lod==2&&quality>0?1:0);
 if(lod==2&&quality)t.detail(details.get(p,14),false);
}
inline void draw(Mesh&terrain,Groups&details,Key k,int lod,int quality){
 if(lod==0||(!quality&&lod==1))return;
 static Pack cache;
 if(cache.file.empty())cache.open("gardens");
 auto items=cache.load(k);
 for(auto&f:items)plant(terrain,details,f,lod,quality);
}
}
