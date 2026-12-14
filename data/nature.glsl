// Append to common.glsl before world.frag and lite.frag. See docs/nature.md.
uniform sampler2D natureAtlas;
vec3 natureTile(vec2 st,vec2 cell){
 // Preserve a wrapped, half-texel guard band even at the last usable mip.
 vec2 q=cell*.25+(.03125+.9375*fract(st))*.25;
 vec2 dx=dFdx(st)*.234375,dy=dFdy(st)*.234375;
 float k=min(.84,.0155*inversesqrt(max(1.e-12,max(dot(dx,dx),dot(dy,dy)))));
 return textureGrad(natureAtlas,q,dx*k,dy*k).rgb;
}
vec3 natureSurface(vec2 st, float column){
 return natureTile(st,vec2(column,3.));
}
void natureLeaves(vec2 st,vec3 normal,float rangeToEye,inout vec3 n,inout vec3 albedo){
  // Thin out narrow edge-on boughs before they become bright slivers.
  float cutoff=.387-.071*smoothstep(12.,85.,rangeToEye);
  if(quality<2){
   vec3 leaf=texture(natureAtlas,st).rgb;
   if(quality==1){
    vec2 a=dFdx(st),b=dFdy(st);
    float aspect=abs(a.x*b.y-a.y*b.x)/max(1.e-12,max(dot(a,a),dot(b,b)));
    cutoff+=.69*(1.-smoothstep(.043,.203,aspect));
   }
   if(leaf.b<cutoff)discard;
   vec2 rg=leaf.rg/leaf.b;
   n=normalize(normal+vec3(0.,.26,0.));
   albedo*=vec3(rg,.045+.46*rg.g)*((quality==0?.91:.97)-.14*wet);
   return;
  }
  vec2 du=dFdx(st),dv=dFdy(st);
  float span=max(1.e-12,max(dot(du,du),dot(dv,dv)));
  float area=abs(du.x*dv.y-du.y*dv.x);
  float aspect=area/span;
  // Limit minification to the scale of a shoot rather than blending
  // adjacent cells. Maintain coverage across mildly oblique forks.
  float k=min(.71+.23*smoothstep(.04,.44,aspect),.0117*inversesqrt(span));
  vec3 leaf=textureGrad(natureAtlas,st,du*k,dv*k).rgb;
  float start=st.y<.25?.078:.028;
  float fade=st.y<.25?.314:.168;
  if(leaf.b<cutoff+.74*(1.-smoothstep(start,fade,aspect)))discard;
  vec2 rg=min(leaf.rg/leaf.b,vec2(.91));
  // Cluster normals also supply wrapped light to the undersides of
  // leaves. Stems retain a warmer, less saturated reflected colour.
  float wood=smoothstep(.98,1.14,rg.r/max(.04,rg.g));
  n=normalize(normal+vec3(0.,.26,0.));
  vec3 pigment=vec3(rg.r*1.058,rg.g,.049+.46*rg.g);
  pigment.b+=wood*rg.g*.38;
  albedo*=pigment*(.97-.14*wet);
}
// The blue/green ratio distinguishes warm granite from the cooler forest
// floor, independent of the random per-vertex brightness.
float natureExposure(vec3 tint){
 return 1.-smoothstep(.817,.878,tint.b/max(.1,tint.g));
}
// Low quality uses one projected layer apiece for soil, moss and trail.
void natureLite(int kind,vec2 st,vec3 p,vec3 normal,float rangeToEye,
                inout vec3 n,inout vec3 albedo){
 if(kind==34){
  natureLeaves(st,normal,rangeToEye,n,albedo);
 }else if(kind==35||kind==37){
  albedo*=natureSurface(st,float(kind-35))*(kind==35?.89-.18*wet:1.01-.29*wet);
 }else{
  float rock=natureExposure(albedo);
  albedo=mix(vec3(.823,.843,.774),vec3(.895,.883,.844),rock);
  n=normalize(normal);
  if(rangeToEye>74.&&rock<.5){
   albedo*=natureTile(p.xz/68.,vec2(3.,1.));
   return;
  }
  vec3 moss=natureSurface(p.xz*.28,2.);
  vec3 floorColor=moss*mix(vec3(.536,.412,.303),vec3(.36,.524,.338),smoothstep(.28,.55,moss.g));
  vec3 base=mix(floorColor,mix(moss,vec3(moss.g),.73),rock);
  if(kind==36){
   float rough=.91;
   vec3 path=trailBed(p.xz,abs(st.x),st.y,rangeToEye,n,rough);
   float edge=smoothstep(.43,.88,abs(st.x)+.39*(moss.g-.37));
   base=mix(mix(path*vec3(.875,.829,.746),base,.84*rock),base,edge);
  }
  albedo*=base*(1.-.24*wet);
 }
}
void natureMaterial(int kind,vec2 st,vec3 p,vec3 normal,float rangeToEye,
                    inout vec3 n,inout vec3 albedo,inout float rough){
 if(kind==34){
  natureLeaves(st,normal,rangeToEye,n,albedo);
  rough=.97;
  return;
 }
 vec3 tex;
 rough=.91;
 if(kind==35||kind==37){
  tex=natureSurface(st,float(kind-35));
  if(kind==37){
   // Weathered granite. Retain the darker lichen veins in the diffuse.
   vec3 weights=n*n;
   vec3 ground=natureSurface(p.xz*.39,2.);
   vec3 side=natureSurface(vec2(p.x+p.z*.67,p.y)*.45,2.);
   tex=mix(tex,mix(side,ground,weights.y),.65);
   tex=mix(tex,vec3(dot(tex,vec3(.33,.51,.16))),.68)*vec3(1.02,1.01,.98);
   albedo*=tex*(1.015-.27*wet);
  }else{
   // Mottled lichen and darker pockets within the bark fissures.
   float shade=dot(tex,vec3(.29,.57,.14));
   float blotch=noise(p.xz*1.88+p.y*vec2(.73,1.39));
   tex*=vec3(.94,.986,.96)*(.79+.42*shade);
   tex=mix(tex,tex.g*vec3(.83,.99,.73),smoothstep(.57,.98,blotch)*.73);
   albedo*=tex*(.911-.18*wet);
  }
 }else{
  // Trails and surrounding woodland share continuous world UVs. st.x on
  // path vertices is signed distance to the centreline in half-widths.
  vec2 q=p.xz;
  float exposed=natureExposure(albedo);
  // A clipped path and the DTM must decode to identical pigments at
  // their shared edge. Weathering is evaluated in world coordinates.
  albedo=mix(vec3(.823,.843,.774),vec3(.895,.883,.844),exposed);
  n=normalize(normal);
  // Cross-fade to a canopy-scale pattern where individual understorey
  // plants are culled. Use the same treatment on the coarse ridge grid.
  float farStart=quality>0?68.:38.;
  float farEnd=quality>0?104.:64.;
  vec3 ridge=vec3(0.);
  if(rangeToEye>farStart){
   float clusters=noise(q*.052);
   vec3 crown=natureTile(q/68.,vec2(3.,1.));
   if(quality>=2){
    vec3 smaller=natureTile(mat2(.8,-.6,.6,.8)*q/37.,vec2(3.,1.));
    crown=mix(crown,smaller,.37);
   }
   vec3 foliage=crown*(.78+.46*clusters);
   ridge=mix(foliage,vec3(.39,.36,.29)*(.64+.7*clusters),exposed);
  }
  if(rangeToEye>=farEnd){
   albedo*=ridge;
   return;
  }
  // Mineral aggregate, red-brown leaf mould and lichen occupy different
  // scales. A warped transition lets pockets of soil run up through moss.
  vec3 face=cross(dFdx(p),dFdy(p));
  if(abs(face.y)>.0000001)n=normalize(mix(n,normalize(face)*sign(face.y),.46));
  float slope=1.-n.y;
  float canopy=noise(q*.34);
  float patches=noise(q*1.45);
  float flecks=noise(q*7.7);
  float relief=.61*canopy+.39*patches;
  float shade=.69+.47*smoothstep(.22,.74,relief+flecks*.12);
  vec2 oblique=mat2(.8,-.6,.6,.8)*q;
  vec3 dirt=natureSurface(oblique*.42,3.);
  vec3 moss=natureSurface(q*.263,2.);
  // Reproject on banks where a horizontal projection stretches out.
  float bank=smoothstep(.14,.46,slope);
  if(quality>=2&&bank>.001){
   vec3 rockX=natureSurface(vec2(p.z,-p.y)*.276,2.);
   vec3 rockZ=natureSurface(vec2(p.x,-p.y)*.276,2.);
   moss=mix(moss,mix(rockZ,rockX,smoothstep(.23,.66,abs(n.x))),bank);
  }
  float layer=.53*patches+.26*canopy+.21*flecks+.49*(moss.g-dirt.r-.154);
  float green=smoothstep(.375,.77,layer+.24*slope);
  vec3 soil=dirt*vec3(1.05,1.055,.964);
  vec3 carpet=moss*vec3(.379,.534,.338);
  vec3 floorColor=mix(soil,carpet,green);
  float cliff=smoothstep(.28,.65,slope+.23*(layer-.5));
  vec3 stone=mix(moss,vec3(dot(moss,vec3(.32,.54,.14))),.81)*vec3(1.04,1.04,1.01);
  stone*=.86+.25*patches;
  floorColor=mix(floorColor,stone,max(cliff,exposed));
  if(kind==36){
   float extent=abs(st.x);
   vec3 normalBefore=n;
   vec3 path=trailBed(q,extent,st.y,rangeToEye,n,rough);
   float erosion=.29*(patches-.5)+.18*(flecks-.5)+.27*(dirt.g-.22);
   float edge=smoothstep(.42,.88,extent+erosion);
   float litter=smoothstep(.24,.84,extent+erosion)*.65+.083*relief;
   float shoulder=max(exposed,edge);
   n=normalize(mix(n,normalBefore,shoulder));
   rough=mix(rough,.91,shoulder);
   vec3 tread=mix(path,dirt*1.29,litter);
#ifndef TRAIL_LITE
   trailLitter(q,smoothstep(.24,.76,extent),rangeToEye,tread);
#endif
   tex=mix(mix(tread,stone,.951*exposed),floorColor,edge);
  }else{
   tex=floorColor;
  }
  albedo*=mix(tex*shade*(1.-.24*wet),ridge,smoothstep(farStart,farEnd,rangeToEye));
 }
 if(quality<2)return;
 // Screen-space derivative of the sampled diffuse, projected back onto the
 // actual tangent plane. Works on arbitrary rock faces and tree forks.
 vec3 dx=dFdx(p),dy=dFdy(p);
 float h=dot(tex,vec3(.30,.57,.13));
 vec2 dh=vec2(dFdx(h),dFdy(h));
 if(rangeToEye<25.){
  vec3 r=cross(dy,n),s=cross(n,dx);
  float det=dot(dx,r);
  vec3 slope=sign(det)*(dh.x*r+dh.y*s);
  n=normalize(n-clamp(slope*(kind==35?.026:kind==37?.036:kind==36?.006:.024)/max(abs(det),.000001),
                      vec3(-.39),vec3(.39))*(1.-smoothstep(10.,25.,rangeToEye)));
 }
}
