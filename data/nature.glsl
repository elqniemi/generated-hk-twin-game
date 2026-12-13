// Append to common.glsl before world.frag and lite.frag. See docs/nature.md.
uniform sampler2D natureAtlas;
vec3 natureSurface(vec2 st, float column){
 // Sixteen pixels of wrapped border on either side prevent texture bleeding.
 vec2 q=vec2(column,3.)*.25+(.03125+.9375*fract(st))*.25;
 return textureGrad(natureAtlas,q,dFdx(st)*.234375,dFdy(st)*.234375).rgb;
}
void natureLeaves(vec2 st,vec3 normal,float rangeToEye,inout vec3 n,inout vec3 albedo){
  vec3 leaf=texture(natureAtlas,st).rgb;
  if(leaf.b<.39-.13*smoothstep(12.,85.,rangeToEye))discard;
  vec2 rg=leaf.rg/max(.24,leaf.b);
  // Two-sided diffuse wrap. Card normals describe the whole crown, not a
  // mirror. Retain the cool blue fill on shaded lower leaves.
  n=normalize(normal+vec3(0.,.61,0.));
  albedo*=vec3(rg,.074+.38*rg.g)*(.99-.13*wet);
}
// The blue/green ratio distinguishes warm granite from the cooler forest
// floor, independent of the random per-vertex brightness.
float natureExposure(vec3 tint){
 return 1.-smoothstep(.817,.878,tint.b/max(.1,tint.g));
}
// One surface fetch per fragment except where the trail meets the verge.
void natureLite(int kind,vec2 st,vec3 p,vec3 normal,float rangeToEye,
                inout vec3 n,inout vec3 albedo){
 if(kind==34){
  natureLeaves(st,normal,rangeToEye,n,albedo);
 }else if(kind==35||kind==37){
  albedo*=natureSurface(st,float(kind-35))*(kind==35?.95-.18*wet:1.19-.29*wet);
 }else{
  float rock=natureExposure(albedo);
  albedo.b=albedo.g*.92;
  n=normalize(normal);
  vec3 moss=natureSurface(p.xz*.28,2.);
  vec3 base=mix(moss*vec3(.49,.65,.36),moss*1.07,rock);
  if(kind==36){
   vec3 path=natureSurface(p.xz*.37,1.);
   float edge=smoothstep(.43,.88,abs(st.x)+.39*(moss.g-.37));
   base=mix(mix(path*vec3(1.,.96,.89),moss,.4*rock),base,edge);
  }
  albedo*=base*(1.-.24*wet);
 }
}
void natureMaterial(int kind,vec2 st,vec3 p,vec3 normal,float rangeToEye,
                    inout vec3 n,inout vec3 albedo,inout float rough){
 if(kind==34){
  natureLeaves(st,normal,rangeToEye,n,albedo);
  rough=.74;
  return;
 }
 vec3 tex;
 rough=.91;
 if(kind==35||kind==37){
  tex=natureSurface(st,float(kind-35));
  albedo*=tex*(kind==35?.95-.18*wet:1.19-.29*wet);
 }else{
  // Trails and surrounding woodland share continuous world UVs. st.x on
  // path vertices is signed distance to the centreline in half-widths.
  vec2 q=p.xz;
  float exposed=natureExposure(albedo);
  albedo.b=albedo.g*.92;
  n=normalize(normal);
  // Cross-fade to a canopy-scale pattern where individual understorey
  // plants are culled. Use the same treatment on the coarse ridge grid.
  float farStart=quality>0?68.:38.;
  float farEnd=quality>0?104.:64.;
  vec3 ridge=vec3(0.);
  if(rangeToEye>farStart){
   float clusters=.65*noise(q*.13)+.35*noise(q*.38);
   ridge=mix(vec3(.136,.225,.124),vec3(.39,.36,.29),exposed)*(.58+.84*clusters);
  }
  if(rangeToEye>=farEnd){
   albedo*=ridge;
   return;
  }
  float canopy=noise(q*.34);
  float patches=noise(q*1.45);
  if(quality>0){
   canopy+=.28*noise(q*1.94)+.16*noise(q*7.7);
   patches+=.41*noise(q*6.7);
  }else{
   canopy+=.22;
   patches+=.205;
  }
  float shade=.81+.32*smoothstep(.53,.86,canopy);
  vec3 dirt=natureSurface(q*.49,3.);
  vec3 moss=natureSurface(q*.28,2.);
  vec3 floorColor=mix(dirt*vec3(1.,1.14,.91),moss*vec3(.39,.55,.31),
                       smoothstep(.34,1.08,patches));
  float cliff=smoothstep(.26,.64,1.-normal.y);
  vec3 stone=mix(moss,vec3(dot(moss,vec3(.32,.54,.14))),.54)*vec3(1.08,1.02,.94);
  floorColor=mix(floorColor,stone,max(cliff,exposed));
  if(kind==36){
   vec3 path=natureSurface(q*.37,1.);
   float wear=smoothstep(.18,.93,patches);
   float edge=smoothstep(.38,.91,abs(st.x)+.43*(patches-.7));
   vec3 tread=mix(path*vec3(.98,.91,.85),dirt*1.55,wear*.47);
   tex=mix(mix(tread,stone,.42*exposed),floorColor,edge);
   vec3 face=cross(dFdx(p),dFdy(p));
   if(abs(face.y)>.0000001)n=normalize(mix(n,normalize(face)*sign(face.y),.69));
  }else{
   tex=floorColor;
  }
  albedo*=mix(tex*shade*(1.-.24*wet),ridge,smoothstep(farStart,farEnd,rangeToEye));
 }
 // Screen-space derivative of the sampled diffuse, projected back onto the
 // actual tangent plane. Works on arbitrary rock faces and tree forks.
 vec3 dx=dFdx(p),dy=dFdy(p);
 float h=dot(tex,vec3(.30,.57,.13));
 vec2 dh=vec2(dFdx(h),dFdy(h));
 if(quality>0 && rangeToEye<25.){
  vec3 r=cross(dy,n),s=cross(n,dx);
  float det=dot(dx,r);
  vec3 slope=sign(det)*(dh.x*r+dh.y*s);
  n=normalize(n-clamp(slope*(kind==35?.019:.031)/max(abs(det),.000001),
                      vec3(-.39),vec3(.39))*(1.-smoothstep(10.,25.,rangeToEye)));
 }
}
