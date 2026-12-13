// Optional station finish refinement. Existing surface-array layers, UVs
// and emission keep the same meshes usable with the stock shader as well.
float fitoutJoint(float u,float width) {
 float pixel=max(.0004,fwidth(u));
 float a=abs(fract(u+.5)-.5);
 return (1.-smoothstep(width-.53*pixel,width+.53*pixel,a))*(1.-smoothstep(.31,.82,pixel));
}
void fitoutMaterial(int m,vec2 st,vec3 v,vec3 tint,vec3 tex,float emission,
                    inout vec3 n,inout vec3 albedo,inout float rough,inout float shine) {
 if(m==9 && emission>.15){
  // Ceiling slots and tread grooves stay in the local station frame, even
  // on curves. Integrate to the mean colour as their pitch becomes subpixel.
  if(emission<.17){
   float groove=fitoutJoint(st.x*9.,.174);
   albedo=tint*(.874-.422*groove+.077*tex.g);rough=.43;
  }else if(emission<.24){
   float t=st.y*15.;
   float fade=1.-smoothstep(.23,.94,fwidth(t));
   float roll=1.-abs(fract(t)*2.-1.);
   float light=mix(.726,.59+.49*sqrt(roll),fade);
   light*=1.-.88*fitoutJoint(t,.116);
   light*=1.-.79*max(fitoutJoint(st.y,.007),fitoutJoint(st.x*4.,.009));
   albedo=tint*light;rough=.68;
  }else{
   vec2 panel=st*vec2(4.,15.);
   float seam=max(fitoutJoint(panel.x,.009),fitoutJoint(panel.y,.008));
   float reveal=max(fitoutJoint(panel.x,.023),fitoutJoint(panel.y,.018));
   albedo=tint*(1.015+.053*tex.g-.31*seam+.064*reveal);rough=.71;
  }
 }
 if(m==6 && emission>.24){
  vec2 p=st*5.;
  float seam=max(fitoutJoint(p.x,.006),fitoutJoint(p.y,.006));
  // Existing CC0 terrazzo aggregate, with small poured-slab variations.
  float grit=clamp((tex.g-.424)*1.1,-.28,.29);
  float tile=hash(floor(p))-.5;
  albedo=tint*(.906+grit+.053*tile-.147*seam);
  rough=.33+.106*grit+.12*seam;shine=.225;
 }
 if(m==7 && emission>.12){
  vec2 p=st*21.;
  float joint=max(fitoutJoint(p.x,.022),fitoutJoint(p.y,.022));
  vec2 cell=floor(p);
  float fade=1.-smoothstep(.34,1.12,max(fwidth(p.x),fwidth(p.y)));
  vec2 warp=vec2(hash(cell),hash(cell+vec2(.23,1.97)))-.5;
  // Glazed tesserae are set at slightly different angles. A broad return
  // from the overhead strip crosses them as the viewer moves.
  n=normalize(n+vec3(warp.x,warp.y,-warp.x)*.084*fade);
  vec3 ray=reflect(-v,n);
  float bounce=smoothstep(.15,.43,ray.y)*(1.-smoothstep(.43,.64,ray.y));
  float glint=bounce*(.052+.094*max(0.,warp.y+.24)*fade);
  albedo=tint*(.856+.158*warp.x*fade+.12*tex.g-.238*joint)+glint*(1.-joint);
  rough=.294+.15*joint+.052*warp.y*fade;
 }
}
// The fast path does not need the reflection or normal perturbation.
void fitoutLite(int m,vec2 st,vec3 tint,float emission,inout vec3 albedo){
 if(m==9&&emission>.15){
  if(emission<.17)albedo=tint*(.85-.37*fitoutJoint(st.x*9.,.16));
  else if(emission<.24)albedo=tint*(.86-.65*fitoutJoint(st.y*15.,.11)-.18*fitoutJoint(st.x*4.,.01));
  else albedo=tint*(.98-.23*max(fitoutJoint(st.x*4.,.008),fitoutJoint(st.y*15.,.009)));
 }
 if(m==7&&emission>.12)albedo=tint*(.878-.224*max(fitoutJoint(st.x*21.,.03),fitoutJoint(st.y*21.,.03)));
}
