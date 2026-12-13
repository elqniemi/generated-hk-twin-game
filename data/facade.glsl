// Insert after common.glsl, before world.frag. See docs/facade.md.
// Inputs are the existing windows atlas, M=21 (photographic insets) or
// M=23 (unit UV per curtain wall module), and the usual world shader values.
void facadeGlass(sampler2D atlas, int mat, vec2 st, vec3 position, vec3 n, vec3 v,
                 float dist, inout vec3 albedo, inout float emit, inout float rough){
 vec3 tint=albedo;
 if(mat==21){
  albedo*=texture(atlas,st).rgb;
  float lamp=max(0.,albedo.r-albedo.b);
  // Zero-emission insets also serve AC fronts, plaster and distant blocks.
  if(emit<.001){
   emit=.083+(.74-.61*day)*lamp;
   return;
  }
  emit=(emit+lamp*.58)*(1.-day*.78)+.07;
 }
 float incidence=clamp(dot(n,v),.001,1.);
 vec3 view=reflect(-v,n);
 float rim=1.-incidence;
 float fres=rim*rim*rim;
 vec3 environment=mix(vec3(.053,.102,.164),vec3(.55,.676,.78),day);
 if(quality>0&&dist<295.&&abs(n.y)<.85){
  // Reflection proxy on a plane across the street. Its projection follows
  // the camera in world metres and stays continuous across the glazing.
  vec3 right=vec3(n.z,0.,-n.x);
  float separation=18.+mod(abs(dot(position.xz,n.xz)),11.);
  vec3 hit=position+view*(separation/max(.19,incidence));
  vec2 q=vec2(dot(hit,right),-hit.y);
  float cornice=27.+54.*hash(vec2(floor(q.x/19.),floor(separation)));
  float towers=smoothstep(-3.,3.,cornice-hit.y);
  vec3 opposite=texture(atlas,q*vec2(.084,.079)).rgb;
  vec3 skyLight=quality>1&&towers<.995?sky(view):environment;
  vec3 city=mix(skyLight,opposite*mix(vec3(.46,.59,.78),vec3(1.,1.16,1.31),day),towers);
  environment=mix(city,environment,smoothstep(208.,295.,dist));
 }
 rough=.19;
 if(mat==21){
  albedo=mix(albedo,environment,.121+.38*fres);
  return;
 }
 // Adjacent glazing panels frequently share an office, blind and light state.
 vec2 cell=floor(st),p=fract(st);
 float roll=hash(cell+seed);
 float suite=hash(floor(cell*vec2(.313,1.))+seed);
 float lit=smoothstep(.72,.84,suite*.84+roll*.16);
 vec2 fw=clamp(fwidth(st),vec2(.0001),vec2(.45));
 vec2 edge=smoothstep(vec2(.016,.012)-fw,vec2(.042,.027)+fw,min(p,1.-p));
 float pane=edge.x*edge.y;
 float blind=1.-smoothstep(.006,.006+fw.y,p.y-suite*.42*step(.42,roll));
 float slat=.88+.093*cos(235.*st.y)*(1.-smoothstep(.002,.024,fw.y));
 float lamp=1.-smoothstep(.025,.079+fw.y,abs(p.y-.177-.041*roll));
 float sill=smoothstep(.785,.88+fw.y,p.y);
 vec3 light=mix(vec3(.99,.708,.435),vec3(.667,.827,.909),step(.88,suite));
 vec3 base=mix(tint*(.451+.22*roll),environment,.37+.39*fres);
 vec3 office=light*(.482+.37*lamp+.12*p.y+.083*roll);
 base=mix(base,office,lit*(.948-.79*day)*(1.-fres*.75));
 base=mix(base,mix(tint,light,.59*lit)*slat,blind*.61);
 base*=1.-sill*.38;
 albedo=mix(tint*.382,base,pane);
 emit+=.102+lit*(.88+.23*lamp)*(1.-.94*day)*pane*(1.-sill*.82);
}
