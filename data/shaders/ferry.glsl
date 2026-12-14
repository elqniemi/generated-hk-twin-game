// The paint coordinates follow each ship, independently of its route,
// speed and direction. Keep subpixel lap joints stable in the wake view.
float ferrySeam(float x,float pitch,float pixel){
 float d=abs(mod(x+.5*pitch,pitch)-.5*pitch);
 return (1.-smoothstep(.007,.017+pixel*.66,d))*min(1.,.034/pixel);
}
void ferrySurface(int material,vec2 st,vec3 view,inout vec3 n,inout vec3 colour,
                  inout float rough,inout float emit){
 vec2 pixel=max(fwidth(st),vec2(.0001));
 float span=max(pixel.x,pixel.y);
 float grazing=1.-clamp(dot(view,n),0.,1.);
 float nearWork=1.-smoothstep(.038,.175,span);
 float grain=noise(st*vec2(1.317,1.693));
 if(material==148){
  // Green topside plate. A rubbed top edge, reflected band from the
  // water and occasional fine runs below the fenders break up the field.
  bool rail=emit>.18;
  float y=st.y;
  float seam=ferrySeam(st.x,2.095,pixel.x);
  float drip=noise(st*vec2(6.361,.915)+grain*.214);
  float returnLight=1.-smoothstep(.039,.517,abs(y-.713+.086*grain));
  float tide=rail?0.:1.-smoothstep(.217,.444,y+.082*(drip-.5));
  float foot=rail?1.-smoothstep(.089,.187,y):smoothstep(1.037,1.31,y);
  float runoff=smoothstep(.51,.89,drip)*(.18+.82*foot);
  float roll=.958+.105*grain+.076*(drip-.5)-.179*runoff;
  colour*=roll-.124*seam-.247*tide-.231*foot;
  colour+=vec3(.029,.053,.054)*returnLight*(.42+.85*grazing);
  colour+=vec3(.012,.017,.025)*(.34+.68*day)*tide;
  rough=.319+.183*grain-.123*tide-.061*wet;
  emit=rail?.116:.137;
  if(quality>0){
   // Plate distortion and the broken reflected return above the waterline.
   vec3 tangent=vec3(n.z,0.,-n.x);
   float lift=noise(st*vec2(.81,3.98));
   n=normalize(n+tangent*(grain-.5)*.064+vec3(0.,(lift-.5)*.061,0.));
   colour+=vec3(.029,.067,.082)*smoothstep(.58,.9,lift)*grazing;
  }
 }else if(material==149){
  // Drainage follows the curved roof. The stack, paired banks of vents,
  // and mast step touch the very same coordinates in ferry_topside.hpp.
  vec2 q=abs(st);
  float pipe=1.-smoothstep(1.119,1.91,length(q));
  float collar=1.-smoothstep(.183,.672,length(q-vec2(0.,8.371)));
  float vents=(1.-smoothstep(.396,.775,abs(q.x-2.942)))*(1.-smoothstep(6.939,7.239,q.y));
  float lip=smoothstep(3.802,4.217,q.x);
  float joint=ferrySeam(st.y,1.414,pixel.y);
  float lap=ferrySeam(st.x+.467,.934,pixel.x);
  float plate=hash(floor(st*vec2(1.07066,.70721)+vec2(1.,.5)));
  float streak=noise(st*vec2(.619,5.384)+vec2(0.,grain*.241));
  float soiling=.441*pipe+.376*collar+.333*vents+.174*lip;
  float wash=.855+.095*grain+.066*streak+.048*plate;
  colour*=wash*(1.-soiling)-.182*joint-.109*lap;
  colour-=vec3(.016,.017,.005)*pipe;
  rough=.471+.158*grain+.047*joint-wet*.168;
  if(quality>0){
   // Rolled metal picks up a broad low-contrast glint across the crown.
   float skyLine=reflect(-view,n).y;
   float gloss=1.-smoothstep(.02,.191,abs(skyLine-.284+.034*streak));
   colour+=vec3(.061,.084,.093)*gloss*(1.-soiling)*(.36+.67*wet);
   colour*=1.+nearWork*.044*(noise(st*28.64)-.5);
  }
 }else{
  // Registration is relative to each cradle. Keep the shadow on the
  // cream apron, including when its flotation ring is seen edge on.
  float rim=abs(length(st+vec2(.012,.037))-.282);
  float shade=1.-smoothstep(.031,.153+pixel.x*.18,rim);
  float sill=smoothstep(.363,.489,st.y);
  float skirt=1.-smoothstep(-.602,-.493,st.y);
  colour*=(.961+.062*grain)*(1.-.531*shade-.205*sill-.089*skirt);
  rough=.389+.104*grain;
 }
}
