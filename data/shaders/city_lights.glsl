// Once a cluster spans less than a pixel, its mean energy is stable as
// the eye moves past a grazing wall or the tower crosses the horizon.
float clusterLight(vec2 st,vec2 span,vec2 key){
 vec2 scale=vec2(.132,.34);
 float weight=1.-smoothstep(.59,1.48,max(span.x*scale.x,span.y*scale.y));
 if(day>.996||weight<.002)return .5;
 return mix(.5,noise(st*scale+key),weight);
}

// Radiance from rooms several hundred metres away. Office suites share a
// ceiling circuit, flats share a colour temperature. Fade individual bays
// first, floor bands next and finally the silhouette into a mean luminance.
vec3 occupiedFloors(vec2 grid,float key,float commercial){
 vec2 cell=floor(grid),q=fract(grid);
 vec2 span=max(fwidth(grid),vec2(.0001));
 vec2 resolution=1.-smoothstep(vec2(.26,.26),vec2(1.45,1.18),span);
 vec2 fw=min(span*.57,vec2(.49));
 float structure=hash(vec2(key,17.625));
 float storey=hash(vec2(key+seed,cell.y));
 float run=1.+floor((1.71+commercial*4.4)*structure+storey*1.72);
 vec2 circuit=vec2(floor((cell.x+storey*7.7)/run)+key,cell.y+seed);
 float suite=hash(circuit);
 float desk=hash(cell+vec2(key,seed));
 float service=1.-step(.96,hash(vec2(cell.y+.64,key+2.815)));
 float occupied=smoothstep(.57,.74,mix(suite,storey,commercial*.35)+.094*(structure-.5));
 float shade=hash(vec2(cell.x,key+.49));
 float tau=clamp(hash(circuit+19.36)*.59+.49*commercial+.128*(storey-.5),0.,1.);
 vec3 tungsten=vec3(1.,.51,.19),fluorescent=vec3(.62,.854,1.);
 vec3 tint=mix(tungsten,vec3(1.,.868,.619),smoothstep(.115,.47,tau));
 tint=mix(tint,fluorescent,smoothstep(.57,.858,tau));
 // Opaque spandrels, drawn blinds and the brighter suspended light panels.
 vec2 width=vec2(.56+.355*commercial,.472+.181*commercial);
 vec2 margin=abs(q-vec2(.5,.53))-width*.5;
 vec2 opening=mix(width,1.-smoothstep(-fw,fw,margin),resolution);
 float blind=1.-smoothstep(.52,.9,shade*.57+desk*.43);
 float source=(.53+.47*blind)*(.23+.75*desk+.18*storey);
 float lamp=(1.-smoothstep(.026,.08+fw.y,abs(q.y-.724)))*resolution.y;
 float peak=source*(.52+.71*lamp+.12*commercial);
 float dim=.116+.069*structure+.081*commercial;
 // A suite remains visible after a single pane disappears. Uniform
 // floor averages used to turn every tower into a stack of glowing lines.
 float groupResolution=1.-smoothstep(.33,1.21,span.x/run);
 float block=clusterLight(grid,span,vec2(key));
 float band=mix(.026+.233*block,occupied*peak,groupResolution);
 float power=mix(dim*(.272+.638*block),service*band,resolution.y);
 return mix(mix(vec3(1.,.61,.326),vec3(.582,.877,1.),commercial*structure),tint,min(groupResolution,resolution.y))*opening.x*opening.y*power;
}

// The distant cache and foreground colour pass use the same surveyed
// pitch, cornice and power circuits. This also keeps building identity
// stable between the lightweight and full material programs.
vec3 surveyLights(vec3 P,vec3 n,vec3 C,float E,vec3 photo){
 // RGB of this material stores the survey ID, pitch, and base height.
 float building=floor(C.r*255.+.5);
 float key=building*7.713;
 float column=dot(P.xz,normalize(n.zx*vec2(1.,-1.)+vec2(.0001)));
 float pitch=2.6+floor(C.g*255.+.5)*.01;
 float grade=C.b*127.5;
 float h=P.y-grade;
 float style=hash(vec2(key,.081));
 float office=smoothstep(3.13,3.8,pitch);
 vec2 pane=vec2(column/mix(2.84,1.61,office)+key,h/pitch);
 float interior=smoothstep(1.,4.7,h)*(1.-smoothstep(E-1.6,E+.19,P.y));
 float timeOfDay=pow(1.-day,2.);
 float detail=dot(photo,vec3(.31,.57,.12));
 float exposure=.495+.536*style;
 // Variance in the photographic survey breaks up repeated lights, in
 // particular where a heavy pier or a stair tower interrupts glazing.
 float structure=mix(.38,1.18,smoothstep(.124,.65,detail));
 vec3 suites=occupiedFloors(pane,key,office)*exposure*structure*interior;
 float glow=exp(-max(0.,h)*.12);
 vec3 baseWash=vec3(1.,.588,.283)*glow*.145*(.24+detail);
 vec3 accent=mix(vec3(.44,.8,1.),vec3(1.,.488,.197),step(.46,style));
 float parapet=exp(-abs(P.y-E+.62)*1.89)*smoothstep(41.,95.,E-grade)*step(.26,style);
 return (suites+accent*parapet*1.04+baseWash)*timeOfDay;
}

// Integrate a repeated frame or light as its period drops below a pixel.
// Dimensions are in metres on the host surface.
float civicLine(float x,float pitch,float width,float pixel){
 float t=abs(fract(x/pitch+.5)-.5)*pitch;
 float coverage=clamp((.5*(width+pixel)-t)/pixel,0.,min(1.,width/pixel));
 return mix(coverage,width/pitch,smoothstep(.35*pitch,1.08*pitch,pixel));
}

// Wan Chai. Local X runs along the harbour front and local Z goes
// inland. Coordinates follow the survey axis and the atrium centre.
vec3 conventionHall(vec3 P,vec3 n,vec3 view,vec3 photo){
 vec2 v=P.xz-vec2(858.07,3820.235);
 float x=dot(v,vec2(.99687,-.07906)),z=dot(v,vec2(.07906,.99687));
 float a=abs(x),h=P.y;
 vec3 dp=max(fwidth(vec3(x,h,z)),vec3(.035));
 // At low resolution facet reduction tilts some lower windows by 30
 // degrees. Keep these lit while rejecting the horizontal spandrels.
 float tilt=smoothstep(27.5,33.5,h);
 float wall=1.-smoothstep(mix(.565,.085,tilt),mix(.88,.51,tilt),abs(n.y));
 float hall=(1.-smoothstep(31.3,34.4,a))*(1.-smoothstep(24.,30.,z));
 // Reception lights show through the lower drum. The three
 // spandrels fall at 12.2, 19.7 and 27.2 metres.
 float canopy=civicLine(h-13.29,7.5,2.14,dp.y);
 float bays=x+clamp(x,-1.,1.)*.63*z;
 float pitch=dp.x+dp.z*.62;
 float split=civicLine(bays+3.01,6.12,.42,pitch);
 float mullion=civicLine(bays,1.53,.126,pitch);
 float column=floor((bays+3.01)/6.12);
 float circuit=hash(vec2(column,floor((h-6.92)/7.5)));
 // A shallow second layer shifts behind the mullions on a crossing.
 vec2 back=vec2(bays,h)-vec2(dot(view.xz,vec2(.99687,-.07906)),view.y)*3.81;
 float strip=civicLine(back.y-11.04,7.5,.51,dp.y);
 float spot=civicLine(back.x,2.945,.61,pitch);
 float desk=civicLine(back.x+2.03,9.35,4.92,pitch);
 float floorSlab=civicLine(back.y-5.73,7.5,1.25,dp.y);
 float railings=civicLine(back.y-7.02,7.5,.117,dp.y);
 float shade=1.-.84*floorSlab-.69*railings;
 float service=smoothstep(.23,.553,circuit*.7+.46*desk);
 float lamp=(.034+.276*circuit*service)*shade+strip*(.128+spot*3.88)*(.19+.81*service);
 float room=(1.-.94*canopy)*(1.-.86*split)*(1.-.69*mullion)*lamp;
 float glass=smoothstep(.085,.176,photo.b-photo.r);
 vec3 cyan=mix(vec3(.051,.27,.54),vec3(.361,.97,.972),circuit);
 float entry=1.-smoothstep(9.,31.,a);
 vec3 front=mix(cyan*.68,vec3(1.,.352,.08)*(1.12+.56*desk),entry)*room*(.051+.949*glass);
 float upper=smoothstep(29.1,29.8,h)*hall;
 // Dark trusswork crosses a brighter set of suspended decks just
 // inside the arch. The strongest light falls on the curved soffit.
 float rib=civicLine(a,6.91,.944,dp.x)*smoothstep(3.,4.,a);
 float transom=civicLine(h-30.19,7.60,.91,dp.y);
 float brace=civicLine(h+abs(fract(x/6.91+.5)-.5)*5.9,7.60,.16,dp.y+.86*dp.x);
 float steel=smoothstep(.206,.402,photo.r);
 float frame=(1.-.91*rib)*(1.-.91*transom)*(1.-.79*steel)*(1.-.68*brace);
 float ceiling=smoothstep(48.,66.,h+.0089*x*x);
 float rail=civicLine(back.y-35.28,7.6,.68,dp.y);
 float spread=1.-smoothstep(3.,31.,a);
 float source=((.046+.36*spread)*shade+rail*(.34+2.85*spot))*(.65+.55*circuit);
 vec3 amber=mix(vec3(1.,.28,.054),vec3(1.,.727,.385),ceiling);
 vec3 lobby=amber*(source+.97*ceiling*ceiling)*(.015+.985*frame);
 front=mix(front,lobby,upper);
 float wing=smoothstep(28.,45.,a)*(1.-smoothstep(112.,157.,z));
 float blue=smoothstep(34.,50.,h);
 float roof=(.018+.52*wing)*blue*(1.-wall)*(.23+.77*abs(n.x));
 vec3 flood=vec3(.036,.168,1.)*roof;
 float lower=(1.-smoothstep(38.,50.,h))*(1.-smoothstep(75.,143.,z));
 return front*wall*max(lower,upper)*smoothstep(5.3,6.6,h)+flood;
}

// HKMoA. The survey has a recessed central glazed gallery between a
// straight stone wall on the west and a splayed east block.
vec3 artMuseum(vec3 P,vec3 n){
 float x=P.x;
 float u=x<798.9?(x-720.625)*1.002:dot(P.xz-vec2(798.94,2840.19),vec2(.8589,-.5121));
 float y=P.y;
 vec2 pixel=max(fwidth(vec2(u,y)),vec2(.03));
 float cove=smoothstep(752.76,753.11,x)*(1.-smoothstep(796.3,797.1,x));
 float hall=cove*max(1.-smoothstep(758.,758.7,x),civicLine(y-16.5,5.,2.11,pixel.y));
 float glass=max(hall,max(1.-smoothstep(12.12,12.41,y),smoothstep(31.28,31.67,y)));
 float frame=(1.-.88*civicLine(u,1.8,.18,pixel.x))*(1.-.79*civicLine(y-12.31,1.48,.13,pixel.y));
 float panel=floor(y/.938);
 float relief=fract(y/.938);
 float cut=fract(u/3.67+.5*mod(panel,2.));
 float bounce=mix(max(0.,2.*relief-.5*cut),.794,smoothstep(.18,.93,pixel.y));
 float light=.036+.229*bounce*bounce*(1.-smoothstep(14.,33.,y));
 float suite=hash(vec2(floor(u/4.),floor(y/5.)));
 vec3 box=mix(vec3(1.,.582,.237),vec3(.534,.756,1.),smoothstep(20.,34.,y));
 vec3 windows=box*(.087+.58*suite)*(.11+.89*frame);
 return mix(vec3(1.,.771,.54)*light,windows,glass)*smoothstep(.34,.88,n.z);
}

vec3 civicLights(vec3 P,vec3 n,vec3 view,float code,inout vec3 albedo,inout float emit){
 int layer=int(code*255.+.5)-1;
 if(day>=.71||(layer!=10&&layer!=37&&layer!=38&&layer!=9))return vec3(0.);
 float night=1.-smoothstep(.09,.71,day);
 vec3 light;
 if(layer==9){
  // At close range the live four-face clock covers these backlights.
  vec2 q=P.xz-vec2(512.,2813.67);
  float r=length(vec2(dot(q,n.zx*vec2(1.,-1.)),P.y-25.71));
  float dial=1.-smoothstep(1.05,1.38,r);
  float shaft=smoothstep(19.,33.,P.y)+exp(-abs(P.y-6.4)*.26);
  float cornice=exp(-abs(P.y-30.62)*1.12)+exp(-abs(P.y-42.16));
  light=vec3(1.,.409,.088)*(.011+.093*shaft+.22*cornice)+vec3(1.,.86,.52)*dial*1.58;
  emit=mix(emit,.282,night);
 }else{
  light=layer==10?conventionHall(P,n,view,albedo):artMuseum(P,n);
  if(layer==38)light*=smoothstep(719.,723.,P.x)*smoothstep(5.56,8.52,P.y)*.71;
  emit=mix(emit,.026,night);
  albedo*=mix(vec3(1.),layer==10?vec3(.31,.433,.639):vec3(.55,.614,.82),night);
 }
 return light*(night*night);
}

// Pier 7. Fit the overlapping beams of the glass canopy floods and the
// cornice downlights on the shell itself. No additional per-frame lights.
void arcadeFinish(vec3 P,vec3 n,float dist,inout vec3 colour,inout float energy){
 vec2 p=P.xz-vec2(-327.31,3617.25);
 vec2 axis=vec2(.92388,.3826834),street=vec2(-axis.y,axis.x);
 float x=dot(p,axis),z=dot(p,street),w=abs(x),h=P.y;
 float gable=(1.-smoothstep(6.52,6.8,w))*(1.-smoothstep(10.27,10.64,abs(z)));
 float cornice=17.42+2.55*gable;
 float dy=cornice-h;
 if(dist<85.){
  vec2 st=abs(n.y)>.65?vec2(x,z):vec2(dot(p,n.zx*vec2(1.,-1.)),h);
  float pores=noise(st*19.)-.5;
  float runoff=noise(st*vec2(5.,.66));
  float drip=exp(-abs(dy)*.69);
  colour*=1.+pores*.084*(1.-smoothstep(9.,44.,dist))-.083*runoff*drip;
 }
 float gain=energy*(1.-smoothstep(.06,.68,day));
 energy=.017;
 if(gain<=0.)return;
 // Warm light comes up from the street canopy. Downlights on the
 // harbour face are cooler and a little brighter at the parapet.
 float front=smoothstep(8.47,9.42,abs(z))*(1.-smoothstep(14.55,14.89,w));
 float dx=mod(x+1.77,3.54)-1.77;
 float u=max(.0,h-9.);
 float cone=exp(-dx*dx/(1.03+.132*u*u));
 float up=(.27+.77*cone)/(1.+.017*u*u);
 float b=mod(x+1.21,2.42)-1.21;
 float down=(.39+.74*exp(-b*b/(.56+.087*dy*dy)))/(1.+.128*dy*dy);
 float face=z>0.?.427*up+.377*down:.41*up+.833*down;
 float wall=front*smoothstep(8.9,10.36,h)*(1.-smoothstep(cornice,cornice+.4,h));
 float pillar=front*(1.-smoothstep(7.7,10.,h))*(.15+.37*exp(-abs(h-6.32)));
 float tower=smoothstep(19.9,20.86,h)*(1.-smoothstep(2.65,3.2,max(w,abs(z))));
 float gallery=.063+.104*exp(-abs(h-15.73))+.061*exp(-abs(h-11.42));
 float wash=gallery+face*wall+pillar+tower*(.49+.39*exp(-abs(h-22.58)));
 wash+=.171*front*exp(-max(.0,h-cornice)*1.02)*smoothstep(cornice-.14,cornice+.25,h);
 vec3 lamp=mix(vec3(1.,.945,.862),vec3(.891,.979,1.),z>0.?tower*.8:.69);
 colour*=mix(vec3(1.),lamp,min(1.,gain));
 energy+=gain*wash*(.71+.29*abs(dot(n.xz,street))+.16*max(.0,-n.y));
}

// Highways Department H3156B channel modules and H3118C triangular
// gullies. S and T are metres across and along the cover respectively.
// Integrate the narrow slots over the pixel, including oblique views.
void drainFinish(vec3 point,vec2 st,float shape,float dist,inout vec3 n,
                 inout vec3 colour,inout float rough,inout float shine){
 vec2 span=max(fwidth(st),vec2(.0003)),q=abs(st);
 float fw=.55*max(span.x,span.y);
 float cut=.0,lip=.0,edge=.0,outer=.0;
 float t=dot(st,vec2(.707107,.707107));
 float stepT=max(.0004,fwidth(t));
 float wear=noise(point.xz*3.13);
 if(shape< -3.5){
  // Where a surveyed lamp touches a channel, the slots stop at a
  // mortared socket with a retaining ring and four galvanised heads.
  float r=length(st),bolt=length(q-vec2(.124));
  edge=1.-smoothstep(.004-fw,.004+fw,min(abs(r-.148),abs(r-.196)));
  edge=max(edge,1.-smoothstep(.003-fw,.003+fw,abs(bolt-.014)));
  outer=smoothstep(.196-fw,.196+fw,r);
  lip=1.-smoothstep(.005-fw,.005+fw,abs(r-.188));
  lip+=1.-smoothstep(.012-fw,.012+fw,bolt);
 }else if(shape< -2.5){
  // Circular inspection cover. Raised lozenges, bedding ring and keys.
  float r=length(st);
  float joint=abs(r-.291);
  edge=1.-smoothstep(.004-fw,.004+fw,joint);
  lip=1.-smoothstep(.003-fw,.003+fw,min(abs(r-.278),abs(r-.311)));
  float bars=max(facadeStrip(t,.051,.011,stepT),facadeStrip((st.x-st.y)*.707107,.051,.011,stepT));
  lip+=.68*bars*(1.-smoothstep(.25-fw,.25+fw,r));
  vec2 key=abs(q-vec2(.174,0.))-vec2(.019,.046);
  cut=1.-smoothstep(-fw,fw,max(key.x,key.y));
  outer=smoothstep(.327-fw,.327+fw,r);
 }else{
  bool gully=shape< -.5&&shape> -1.5;
  float period=gully?.047:.026,slot=gully?.024:.013;
  vec2 gap;
  if(gully){
   gap=q-vec2(.179,.235);
   float split=abs(dot(st,vec2(.76746,-.64110)));
   gap.x=max(gap.x,.011-split);
   edge=1.-smoothstep(.002-fw,.002+fw,split);
   float notch=max(q.x-.219,q.y-.263);
   edge=max(edge,1.-smoothstep(.003-fw,.003+fw,abs(notch)));
   lip=1.-smoothstep(.004-fw,.004+fw,abs(notch+.009));
   cut=1.-smoothstep(-fw,fw,max(abs(q.x-.216)-.014,q.y-.03));
   outer=smoothstep(.0,.019,notch);
  }else{
   // A narrow galvanized angle, 15 mm end webs at each joint and
   // weathered mortar between the frame and the old walking surface.
   gap=vec2(q.x-.15,abs(fract(st.y*2.)-.5)*.5-.235);
   edge=max(1.-smoothstep(.004-fw,.004+fw,abs(q.x-.19)),facadeStrip(st.y,.50,.006,span.y));
   outer=smoothstep(.191-fw,.191+fw,q.x);
   lip=1.-smoothstep(.004-fw,.004+fw,abs(q.x-.181));
   // Each module weathers separately. Stop varying individual
   // castings once the half-metre repeat becomes hard to resolve.
   float casting=hash(vec2(floor(2.*st.y),17.));
   colour*=1.+.26*(casting-.5)*(1.-smoothstep(.04,.31,span.y));
  }
  float panel=1.-smoothstep(-fw,fw,max(gap.x,gap.y));
  if(shape< -1.5){
   // Cycle tracks use square apertures in place of oblique slots.
   cut+=panel*facadeStrip(st.x,.036,.020,span.x)*facadeStrip(st.y,.036,.020,span.y);
  }else{
   cut+=panel*facadeStrip(t,period,slot,stepT);
   if(dist<8.){
    float bevel=facadeStrip(t-slot*.54,period,.003,stepT)-facadeStrip(t+slot*.54,period,.003,stepT);
    vec3 u=cross(dFdy(point),n)*dFdx(t)+cross(n,dFdx(point))*dFdy(t);
    n=normalize(n-u*inversesqrt(max(1.e-14,dot(u,u)))*(.284*panel*bevel));
    lip+=.7*abs(bevel)*panel;
   }
  }
 }
 float dark=clamp(max(cut,edge*.77),.0,1.);
 float oxide=dist<17.?noise(point.xz*24.3):.5;
 float grit=dist<6.?noise(point.xz*111.):.5;
 float rust=smoothstep(.53,.81,.56*wear+.32*oxide+.12*grit)*(1.-lip*.63);
 colour*=vec3(1.,.972,.941)*(.68+.254*wear+.21*oxide+.157*grit+.334*lip);
 colour*=mix(vec3(1.),vec3(1.09,.72,.56),rust);
 colour=mix(colour,vec3(.397,.386,.362)*(.61+.312*wear+.334*oxide+.222*grit),outer);
 colour*=1.-.84*dark;
 rough=mix(.462-.181*wet+.221*rust,.879,max(dark,outer));
 shine=(.104+.425*wet)*(1.-dark)*(1.-.72*outer)*(1.-.62*rust);
}

// Rigid-paving survey. Longitudinal UVs follow the lane, including on
// a grade. Keep saw cuts straight and leave worn edges on either side.
void concreteLane(vec2 uv,vec3 p,float dist,inout vec3 normal,
                  inout vec3 colour,inout float rough,inout float shine){
 vec2 m=uv/.22;
 float pitch=3.65;
 float panel=floor(m.x/pitch);
 float seam=(fract(m.x/pitch+.5)-.5)*pitch;
 float detail=1.-smoothstep(12.,38.,dist);
 float pixel=max(.0004,.56*fwidth(m.x));
 float joint=(1.-smoothstep(.006-pixel,.006+pixel,abs(seam)))*min(1.,.012/pixel);
 float pour=hash(vec2(panel,seed*.45));
 float grime=texture(surfaces,vec3(uv*1.74,12.)).r;
 float pigment=1.003+.115*(pour-.5)+.57*(grime-.44);
 colour*=vec3(1.055,1.027,1.)*pigment;
 colour*=1.-joint*.581;
 shine*=.74-.65*joint;
 rough=mix(rough,.817,joint);
 if(quality<1||detail<=0.)return;
 // A broom is drawn across the panel before the pour cures. Mips
 // filter the shallow ribs when seen edge-on rather than shimmering.
 vec2 brush=m*vec2(2.07,.041)+pour*5.7;
 brush.x+=.014*sin(m.y*5.4+panel);
 float ridge=texture(surfaces,vec3(brush,12.)).g-.43;
 float chip=texture(surfaces,vec3(m*.89,15.)).g;
 float width=.021+.065*smoothstep(.57,.81,chip);
 float shoulder=1.-smoothstep(width-pixel,width+pixel,abs(seam));
 float edge=detail*max(0.,shoulder-joint);
 colour*=1.+ridge*detail*.289+edge*(.23*grime-.194);
 rough=clamp(rough+.056*edge+.41*ridge*detail,.237,.96);
 vec3 u=cross(dFdy(p),normal)*dFdx(m.x)+cross(normal,dFdx(p))*dFdy(m.x);
 vec3 tangent=u*inversesqrt(max(1.e-14,dot(u,u)));
 normal=normalize(normal+tangent*(ridge*.23*detail-sign(seam)*edge*.103));
}
