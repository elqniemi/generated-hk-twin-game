// The Star Ferry's timber and enamel are addressed in metres on the
// moving hull. Filter the grain, countersinks and perforations in object
// space so a distant row does not crawl through the aisle shot.
float starFastener(vec2 p,float radius,float pixel,float seed){
 vec2 q=p/radius;
 float r=length(q),aa=pixel/radius;
 if(r>1.3+aa)return 0.;
 float t=seed*19.17;
 float slot=abs(dot(q,vec2(cos(t),sin(t))));
 float edge=1.-smoothstep(.88-aa*.29,1.+aa*.51,r);
 float rim=smoothstep(.57,.84,r);
 float turn=dot(q,vec2(.437,-.71));
 float relief=.294+.113*turn+rim*(.17+.54*turn);
 float cut=1.-smoothstep(.057,.104+aa*.39,slot);
 relief*=1.-.91*cut*(1.-smoothstep(.51,.81,r));
 return edge*(relief-.093-.27*smoothstep(.853,.97,r));
}
float starPerforations(vec2 p,float radius,float count,float pixel){
 float turn=mod(atan(p.x,p.y+.0000001)+.6283185,1.256637)-.6283185;
 vec2 wedge=length(p)*vec2(abs(sin(turn)),cos(turn));
 vec2 a=vec2(0.,radius),edge=vec2(.2591,-.6434)*radius;
 float t=clamp(dot(wedge-a,edge)/dot(edge,edge),0.,1.);
 vec2 q=wedge-(a+edge*floor(t*count+.5)/count);
 return 1.-smoothstep(.00129-pixel*.47,.00193+pixel*.58,length(q));
}
// Project the reflected direction onto the two real banks of fluorescent
// tubes. This keeps the long glances of a narrow source on glossy planks
// when the tube itself is outside the camera frustum.
vec3 starLights(vec3 p,vec3 ray,float rough,float cosine){
 bool upper=p.y>4.33;
 float height=upper?6.983:4.083;
 float t=clamp((height-p.y)/max(.001,ray.y),0.,15.);
 vec3 hit=p+t*ray;
 vec2 lamp=vec2(abs(abs(hit.x)-(upper?1.813:2.431)),abs(mod(hit.z+11.31,2.8275)-1.41375));
 float blur=.036+(.034+.41*rough)*rough*t;
 float band=1.-smoothstep(.656-blur,.706+blur,lamp.y);
 float strip=1.-smoothstep(.016,.052+blur,lamp.x);
 strip*=band*smoothstep(.04,.29,ray.y)*(1.-smoothstep(10.47,11.43,abs(hit.z)));
 vec3 light=upper?vec3(.887,.949,1.):vec3(1.,.809,.519);
 vec3 returnLight=light*(strip*6.747/(1.+6.68*blur)+.137*smoothstep(.02,.64,ray.y));
 float x=upper?4.12:4.215;
 float side=max(.0,(x-sign(ray.x)*p.x)/max(.001,abs(ray.x)));
 vec3 window=p+ray*side;
 float h=window.y-(upper?4.42:1.65);
 float opening=smoothstep(.749,1.06,h)*(1.-smoothstep(1.86,2.258,h));
 opening*=1.-smoothstep(10.051,11.36,abs(window.z));
 returnLight+=mix(vec3(.157,.261,.421),vec3(.74,.874,.91),day)*opening;
 float grazing=pow(max(0.,1.-cosine),3.);
 return returnLight*(.036+.391*grazing)*(1.-rough);
}
vec3 starFinish(int material,vec2 st,float code,vec3 p,mat3 axes,vec3 view,
                inout vec3 n,inout vec3 colour,inout float rough,inout float emit){
 vec2 pixel=max(fwidth(st),vec2(.000024));
 float span=max(pixel.x,pixel.y);
 float micro=1.-smoothstep(.00087,.0043,span);
 float nearWork=1.-smoothstep(.009,.051,span);
 vec3 extra=vec3(0.);
 emit=.047;
 if(material==137){
  bool floorBoard=code<-.5;
  float blank=fract(code),wear=0.;
  vec2 q=code>4.?st.yx:st;
  if(floorBoard){
   // Planks run for several metres. A soft caulk line replaces open
   // subpixel gaps. The two sides of the stairway use the same origin.
   bool top=code< -1.5;
   float pitch=top?.108:.137;
   float plank=top?1.536:3.366;
   float row=floor(st.x/pitch);
   float offset=hash(vec2(row,94.82));
   vec2 len=vec2(plank,pitch);
   vec2 address=st.yx/len+vec2(offset,0.);
   blank=hash(floor(address)+vec2(43.,97.));
   vec2 edge=min(fract(address),1.-fract(address))*len;
   vec2 cut=vec2(.00164,.00193);
   vec2 contact=1.-smoothstep(-pixel.yx*.421,cut+pixel.yx*.514,edge);
   contact*=cut/(cut+pixel.yx*.601);
   float seam=max(contact.x,contact.y);
   wear=1.-smoothstep(.61,1.91,abs(st.x));
   colour*=.812+.278*blank+.064*wear;
   colour*=1.-.776*seam;
   // A narrow weathered stripe directly under the scupper and a
   // quieter rub mark following the central line of foot traffic.
   float side=smoothstep(3.683,4.102,abs(st.x));
   colour*=1.-side*.264;
   float path=noise(st*vec2(4.23,1.08));
   wear*=smoothstep(.096,.867,path);
   if(micro>.0){
    vec2 pin=edge-vec2(.021,.0172);
    extra+=vec3(.094,.082,.062)*micro*starFastener(pin,.0036,span,blank);
   }
   q=st.yx;
  }else if(code<1.&&micro>.0&&abs(n.y)>.73){
   // Countersunk slotted heads at each bearer. Their marks stay fixed
   // as the slats pass from the water side into the camera's foreground.
   vec2 pin=vec2(abs(st.x)-.623,st.y);
   extra+=vec3(.353,.253,.122)*micro*starFastener(pin,.0053,span,blank+st.x*.077);
  }
  // The cut of the board bends gently around small knots. Keep the
  // annual rings and the darker pores in this same warped coordinate.
  float bend=0.,knot=0.;
  if(quality>0&&nearWork>.0){
   vec2 knotUV=q*vec2(.814,4.76)+blank*vec2(101.,57.);
   vec2 centre=vec2(.19,.21)+.61*vec2(hash(floor(knotUV)+12.),
                                        hash(floor(knotUV)+76.));
   vec2 delta=(fract(knotUV)-centre)*vec2(10.24,7.39);
   float hollow=dot(delta,delta);
   float curl=1.-smoothstep(.0,1.42,hollow);
   bend=delta.y*curl*.022;
   knot=(1.-smoothstep(.013,.18,hollow))*(.476-.151*cos(91.*hollow));
  }
  q+=vec2(7.86,2.19)*blank;
  float flow=noise(q*vec2(1.417,8.35));
  float w=q.y+bend+.0164*flow+.0049*noise(q*vec2(3.43,19.71));
  float fibre=noise(vec2(q.x*4.116,w*77.39));
  float grain=0.,pores=.5,scratch=0.;
  if(quality>0&&nearWork>.0){
   float band=w*87.04+flow*.67+fibre*.418;
   float ring=sin(band*6.283185);
   grain=(ring+.34*sin(band*12.56637))*(1.-smoothstep(.0018,.0091,floorBoard?pixel.x:pixel.y));
   float warp=w+.00167*noise(vec2(q.x*11.3,w*213.))+.000487*ring;
   pores=noise(vec2(q.x*21.31,warp*412.+q.x*3.991));
   if(micro>.0){
    float fleck=noise(vec2(q.x*104.67+warp*33.81,warp*1015.+q.x*12.61));
    pores=mix(pores,fleck,.337);
    float nick=noise(q*vec2(29.3,804.4)+vec2(-q.y*3.1,q.x*35.2+ring*.196));
    scratch=smoothstep(.821,.977,nick)*micro;
    pores-=.347*smoothstep(.721,.888,fleck);
   }
  }
  float variation=.268*(flow-.5)+.252*(fibre-.5)*nearWork+.103*grain+.459*(pores-.5)*micro;
  colour*=1.+variation-knot*nearWork;
  colour+=vec3(.127,.083,.045)*scratch;
  rough=(floorBoard?.343:.222)+.076*(flow-.44)+.116*(pores-.518)*micro-.04*wear+.247*scratch;
  if(quality>0){
   // A sealed finish has relief in the varnish, much less than raw wood.
   vec3 tangent=floorBoard?axes[0]:code>=2.&&code<3.?axes[1]:axes[2];
   float ridge=(grain*.009+.023*micro*(pores-.5)+.014*(fibre-.5))*nearWork;
   n=normalize(n+(tangent-n*dot(n,tangent))*ridge);
  }
 }else if(material==138){
  vec2 edge=vec2(.2175,.204)-abs(st);
  float inset=min(edge.x,edge.y);
  float pattern=0.;
  if(quality>0&&micro>.0&&dot(st,st)<.0144)
   pattern=max(starPerforations(st,.103,9.,span),starPerforations(st,.079,7.,span));
  float age=noise(st*19.+code*13.);
  colour*=.931+.096*age-.228*(1.-smoothstep(.0,.004,inset))-.841*pattern*micro;
  if(micro>.0){
   vec2 pin=abs(st)-vec2(.199,.185);
   extra+=vec3(.353,.286,.182)*micro*starFastener(pin,.0048,span,code);
  }
  rough=.305+.106*age+.373*pattern;
 }else if(code<-.5){
  // The rolled handrail picks up a narrow dark return from the sill
  // with a broader, cooler band above the horizon.
  vec3 ray=transpose(axes)*reflect(-view,n);
  float wear=noise(st*vec2(208.,1.35));
  vec3 horizon=mix(vec3(.214,.196,.146),vec3(.649,.691,.747),smoothstep(-.156,.116,ray.y));
  float strip=1.-smoothstep(.022,.151,abs(ray.y-.546));
  colour*=.25+.68*horizon+.073*wear;
  extra+=horizon*(.092+.274*strip);
  rough=.174+.117*wear;
  emit=.069;
 }else{
  float wear=noise(st*6.126);
  colour*=.955+.079*wear;
  if(quality>0&&nearWork>.0){
   float paint=noise(st*244.);
   colour*=1.+.081*micro*(paint-.5);
  }
  rough=.316+.162*wear;
  emit=code;
 }
 if(quality>0&&nearWork>.0){
  vec3 ray=transpose(axes)*reflect(-view,n);
  extra+=starLights(p,ray,rough,max(0.,dot(n,view)))*nearWork;
 }
 return extra;
}

// Metric UVs are attached to a moving vessel. Grain, fabric and diamond
// tread stay registered to the fittings even while a crossing accelerates.
void marineFinish(int material,vec2 st,vec3 normal,vec3 view,
                  inout vec3 colour,inout float roughness){
 vec2 pixel=fwidth(st);
 float span=max(pixel.x,pixel.y);
 float detail=1.-smoothstep(.012,.065,span);
 if(material==132){
  float fibre=noise(st*vec2(8.7,.98));
  float line=noise(st*vec2(48.,2.34)+vec2(3.21*fibre,0.));
  float grain=sin(st.x*199.+7.41*fibre+line*4.68);
  float pores=1.-smoothstep(.005,.022,pixel.x);
  float variation=(line-.5)*.136+(fibre-.5)*.208;
  colour*=1.+variation+grain*pores*.054;
  roughness=.387+fibre*.141+.068*line;
 }else if(material==133){
  float clouded=noise(st*18.77);
  float weave=0.;
  if(quality>0&&span<.013){
   vec2 thread=vec2(st.x+st.y*.413,st.y-st.x*.377);
   vec2 yarn=sin(thread*1247.);
   weave=yarn.x*yarn.y*(1.-smoothstep(.0016,.008,span));
  }
  float rim=1.-clamp(dot(view,normal),.0,1.);
  colour*=.931+.124*clouded+.11*weave+.18*rim;
  colour+=vec3(.034,.041,.046)*rim*rim;
  roughness=.829+.098*clouded;
 }else{
  // Raised lozenges in alternating rows of rolled aluminium treadplate.
  vec2 pitch=st*vec2(14.8,28.6);
  float alternate=mod(floor(pitch.y),2.);
  vec2 q=fract(pitch+vec2(.5*alternate,0.))-.5;
  float facet=q.y+q.x*.63*(alternate*2.-1.);
  float r=abs(facet)+abs(q.x)*.333;
  float ridge=1.-smoothstep(.119,.186,r);
  colour*=.89+detail*ridge*(.247-.281*sign(facet))+.159*noise(st*28.);
  roughness=.548-detail*ridge*.27;
 }
}
vec4 saloonPane(vec3 tint,vec3 normal,vec3 view,vec3 beads){
 float angle=dot(normal,view);
 float edge=pow(max(0.,1.-abs(angle)),3.);
 vec3 ray=reflect(-view,normal);
 ray.xz+=beads.xy*.08;
 vec3 glint=mix(tint,airColor(),.38+edge*.46);
 if(quality>0)glint=mix(glint,sky(normalize(ray)),.32*max(.0,ray.y));
 float alpha=.242+.304*day+.224*edge;
 if(angle<.0){
  // Passengers look through the clear face of the tint. A faint
  // overhead strip glances off the pane at grazing angles.
  float strip=smoothstep(.957,.994,sin(ray.y*25.+ray.z))*smoothstep(.12,.53,ray.y);
  glint=tint+vec3(.75,.843,.862)*strip;
  alpha=.047+.198*edge+.056*strip;
 }
 return vec4(glint+vec3(.344,.517,.59)*beads.z,min(.794,alpha+beads.z*.341));
}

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
