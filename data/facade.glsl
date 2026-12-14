// Included between common.glsl and world.frag. See docs/facade.md.
// A residential shell has one quarter of an atlas repeat per measured bay.
// Its offset (>=64) distinguishes it from individual atlas inserts.
// Explicit gradients keep neighbouring rooms out of each other's mip choice.
void facadeFlats(sampler2D atlas, vec2 st, vec3 n, vec3 v, inout vec3 albedo, inout float emit, inout float rough){
 // Integer atlas repeats carry the same treatment on the flat wall and
 // its projected bays. Decode with eight repeats of slack at the low edge.
 int skin=int(floor((st.x-56.)/128.));
 st.x-=128.*float(skin);
 vec2 grid=st*4.,cell=floor(grid),p=fract(grid);
 float code=floor(emit*1000.+.5)-1.;
 float old=step(16.,code);
 vec2 span=vec2(.72+.055*mod(code,4.),.72-.046*mod(floor(code*.25),4.));
 float roll=hash(cell+seed);
 float stack=hash(vec2(cell.x,seed+7.13));
 float suite=hash(floor(cell*vec2(.5,1.))+seed+2.7);
 // Different opening ratios for broad balconies, ribbons and the narrow
 // windows of a stair core. The piers stay aligned from floor to floor.
 float service=step(.788,stack);
 if(skin==2)span=vec2(.91,.814);
 if(skin==3)span.x=.948;
 if(skin==4||skin==5)span.x*=1.-.44*service;
 float choice=floor(roll*16.);
 vec2 crop=vec2(mod(choice,4.),floor(choice*.25));
 vec2 fw=clamp(fwidth(grid),vec2(.002),vec2(.37));
 vec2 border=abs(p-.5)-span*.5;
 vec2 mask=1.-smoothstep(-fw,fw,border);
 float aperture=mask.x*mask.y;
 // Project through the opening to a recessed pane. The narrow visible
 // side and top reveals swap naturally at the end of a street.
 vec2 slope=vec2(-dot(v,vec3(n.z,0.,-n.x)),v.y)/max(.26,dot(n,v));
 vec2 shift=slope*(.052+.045*stack)*(1.-smoothstep(.064,.31,max(fw.x,fw.y)));
 vec2 back=p-.5+shift;
 vec2 reveal=smoothstep(-fw,fw,abs(back)-span*.5);
 float glass=aperture*(1.-max(reveal.x,reveal.y));
 vec2 scale=vec2(.864,.78)/span;
 vec2 q=mix(p-.5,back,aperture)*scale+.5;
 if(stack<.46)q.x=1.-q.x;
 vec2 uv=(crop+clamp(q,vec2(.018),vec2(.982)))*.25;
 vec2 dx=dFdx(st),dy=dFdy(st);
 vec3 photo=textureGrad(atlas,uv,dx*scale,dy*scale).rgb;
 float lit=smoothstep(.57,.76,suite*.7+roll*.3);
 float warm=max(0.,photo.r-photo.b);
 vec3 tint=albedo;
 vec3 wall=mix(vec3(dot(photo,vec3(.29,.57,.14))),vec3(.72),.48-.21*old)*tint*1.27;
 // Deep shadow under the sill, a lighter header and rainy streaks at piers.
 float shade=smoothstep(-.02,.08+fw.y,border.y);
 float under=step(.5,p.y)*mask.x*(1.-shade);
 wall*=.914+.156*stack-.39*under-.09*(1.-mask.x)*(1.-shade);
 wall=mix(wall,tint*(.32+.075*stack),aperture);
 // Repainted stacks and an occasional darker tiled service pier.
 float pier=(1.-mask.x)*smoothstep(.74,.85,stack);
 wall=mix(wall,wall*vec3(.69,.78,.79),pier);
 vec3 pane=photo*mix(vec3(.86,.95,1.09),vec3(1.),old);
 pane*=.741+.261*stack;
 vec3 lamp=mix(vec3(1.,.684,.386),vec3(.711,.838,1.),step(.82,suite));
 pane=mix(pane,lamp*(.224+.78*photo),lit*(1.-day)*.724);
 // Large-scale cladding survives at flying height. Fold the smaller rails
 // and window shades out before they become subpixel during a drive.
 float resolved=1.-smoothstep(.105,.32,max(fw.x,fw.y));
 float sill=1.-smoothstep(.032,.086+fw.y,abs(p.y-.881));
 // Suites share a fabric colour, but the roller position differs per room.
 float lowered=.254+.413*roll;
 float blind=(1.-smoothstep(lowered-fw.y,lowered+fw.y,p.y))*step(.682,suite)*resolved;
 vec3 linen=mix(vec3(.792,.735,.596),vec3(.503,.624,.665),stack);
 pane=mix(pane,linen*(.6+.17*stack+.14*lit),blind*.64);
 if(skin==1){
  // Faded striped canvas. Vary the fall of the separate apartment shades.
  float drop=.21+.116*suite;
  float joins=mask.x*step(.61,roll)*resolved;
  float cover=(1.-smoothstep(drop-fw.y,drop+fw.y,p.y))*joins;
  float stripe=.5+.5*clamp(4.*cos(p.x*31.416),-1.,1.)*(1.-smoothstep(.038,.142,fw.x));
  vec3 cotton=mix(vec3(.75,.214,.114),vec3(.053,.44,.412),step(.46,stack));
  cotton=mix(cotton,vec3(.904,.829,.667),stripe*.76);
  float hem=smoothstep(drop-.04-fw.y,drop-.04+fw.y,p.y);
  pane*=1.-.52*joins*(1.-smoothstep(drop,drop+.17+fw.y,p.y));
  wall=mix(wall,cotton*(1.05-.53*p.y-.27*hem),cover);
  glass*=1.-cover;
 }else if(skin==2){
  // Recessed loggias have a shaded ceiling, blue-green guard and solid toe.
  float guard=smoothstep(.57-fw.y,.57+fw.y,p.y)*mask.x;
  float handrail=(1.-smoothstep(.013,.031+fw.y,abs(p.y-.58)))*resolved;
  pane*=.57+.43*smoothstep(.13,.5,p.y);
  vec3 panel=mix(vec3(.148,.31,.324),tint,.29);
  pane=mix(pane,panel*(1.28-.49*smoothstep(.59,.82,p.y)),guard*.88);
  wall=mix(wall,tint*.72,guard*.63);
  wall*=.61+.39*smoothstep(.08,.27+fw.y,p.y);
  wall=mix(wall,vec3(.73,.79,.78),handrail);
  glass*=1.-handrail;
 }else if(skin==3){
  // Continuous factory spandrels and closely divided ribbon windows.
  float apron=smoothstep(.826-fw.y,.826+fw.y,p.y);
  float posts=1.-smoothstep(.042,.083+3.*fw.x,abs(fract(p.x*3.+.5)-.5));
  wall=mix(wall,tint*(.61+.56*sill),apron);
  pane=mix(pane,tint*.43,posts*resolved*.83);
 }else if(skin==4){
  // Re-tiled strips run in aligned pairs on the service side of a stack.
  float strip=step(3.,mod(cell.x,5.));
  vec3 tile=mix(tint,vec3(.965,.925,.821),.71);
  wall=mix(wall,tile*(.956-.26*under),.88*strip*(1.-aperture));
  wall*=1.-.36*sill;
  wall*=1.-.36*step(5.,mod(cell.y,6.))*smoothstep(.82-fw.y,.82+fw.y,p.y);
 }else if(skin==5){
  // Pale, full-height piers catch the light between dark inset panel pairs.
  float shaft=smoothstep(.29-fw.x,.35+fw.x,abs(p.x-.5))*(1.-aperture);
  wall*=.54+.21*stack;
  wall=mix(wall,mix(tint,vec3(.97,.94,.892),.59),shaft*.98);
 }
 if((skin==4||skin==5)&&service>.5){
  float post=smoothstep(.15-fw.x,.19+fw.x,abs(p.x-.5));
  wall=mix(wall,tint*(.61+.43*post),.63*(1.-aperture));
  pane=mix(pane,vec3(.225,.285,.308),.34);
 }
 albedo=mix(wall,pane,glass);
 emit=.034+glass*(.055+(1.-day)*(.79*lit+.56*warm));
 rough=mix(.82,.48,glass);
 // Use the physical casement's grille crop on upper-storey window units.
 if(skin!=2&&skin!=3&&hash(cell+seed+8.27)<.235+.18*old&&resolved>.01){
  vec2 size=vec2(.255,.171)*(.852+.25*stack);
  vec2 offset=p-vec2(stack>.43?.69:.31,.842);
  vec2 front=offset-clamp(shift*.57,vec2(-.057),vec2(.057));
  vec2 box=1.-smoothstep(-fw,fw,abs(front)-size*.5);
  vec2 shadow=1.-smoothstep(-fw,fw,abs(offset-vec2(.012,.036))-size*.537);
  float cover=box.x*box.y*resolved;
  albedo*=1.-.39*shadow.x*shadow.y*resolved;
  if(cover>.004){
   vec2 scaleAC=vec2(64.,49.)/1254.;
   vec2 grille=vec2(220.,37.)/1254.+clamp(front/size+.5,.012,.988)*scaleAC;
   vec3 unit=textureGrad(atlas,grille,dx*4.*scaleAC/size,dy*4.*scaleAC/size).rgb;
   vec2 vent=1.-smoothstep(-fw,fw,abs(front)-size*.408);
   unit=mix(vec3(.623,.659,.638),unit,vent.x*vent.y);
   albedo=mix(albedo,unit*(.864+.146*suite),cover);
   emit*=1.-cover;
  }
 }
}

void facadeGlass(sampler2D atlas, int mat, vec2 st, vec3 position, vec3 n, vec3 v,
                 float dist, inout vec3 albedo, inout float emit, inout float rough){
 vec3 tint=albedo;
 if(mat==21){
  if(st.x>=64.&&emit>.0005){
   facadeFlats(atlas,st,n,v,albedo,emit,rough);
   return;
  }
  albedo*=texture(atlas,st).rgb;
  float lamp=max(0.,albedo.r-albedo.b);
  // Zero-emission insets also serve AC fronts, plaster and indoor shells.
  if(emit<.001){
   emit=.043+(.74-.61*day)*lamp;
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
  float block=floor(q.x/19.);
  float type=hash(vec2(block,floor(separation)));
  float cornice=27.+54.*type;
  float towers=smoothstep(-3.,3.,cornice-hit.y);
  if(mat==23){
   // Slightly different bedding angles at successive panels. The reflected
   // street breaks at the mullions, without sliding on the facade.
   q+=vec2(.41,.19)*(hash(floor(st)+17.)-.5);
  }
  vec3 opposite=texture(atlas,q*vec2(.084,.079)).rgb;
  if(mat==23){
   vec2 bays=q*vec2((6.+floor(type*6.))/19.,.26+.041*type);
   vec2 gap=abs(fract(bays)-.5);
   vec2 fw=min(vec2(.36),fwidth(bays));
   vec2 concrete=smoothstep(vec2(.402,.312)-fw,vec2(.462,.398)+fw,gap);
   float mass=max(concrete.x,concrete.y);
   float shade=hash(floor(bays)+seed);
   vec3 tintCity=mix(vec3(.2,.272,.316),vec3(.442,.53,.564),shade);
   vec3 reflectWall=mix(tintCity,mix(vec3(.61,.589,.527),vec3(.42,.49,.51),type),mass);
   opposite=mix(reflectWall,opposite,.19+.187*type);
  }
  vec3 skyLight=quality>1&&towers<.995?sky(view):environment;
  vec3 city=mix(skyLight,opposite*mix(vec3(.46,.59,.78),vec3(1.,1.16,1.31),day),towers);
  environment=mix(city,environment,smoothstep(208.,295.,dist));
 }
 rough=.19;
 if(mat==21){
  albedo=mix(albedo,environment,.121+.38*fres);
  return;
 }
 // Curtain walls share blinds and ceiling luminaires by suite. Spandrel
 // depth follows the physical floor band. Zero is used by standalone panes.
 float spandrel=emit;
 vec2 cell=floor(st),p=fract(st);
 float roll=hash(cell+seed);
 float suite=hash(floor(cell*vec2(.313,1.))+seed);
 float lit=smoothstep(.68,.81,suite*.84+roll*.16);
 vec2 fw=clamp(fwidth(st),vec2(.0001),vec2(.45));
 vec2 edge=smoothstep(vec2(.012,.008)-fw,vec2(.028,.019)+fw,min(p,1.-p));
 float pane=edge.x*edge.y;
 float blind=1.-smoothstep(-fw.y,fw.y,p.y-suite*.59*step(.38,roll));
 float slat=.88+.093*cos(235.*st.y)*(1.-smoothstep(.002,.024,fw.y));
 float sill=smoothstep(1.-spandrel-fw.y,1.-spandrel+fw.y,p.y);
 // Project the eye ray to a suspended ceiling. Receding light panels and
 // office partitions shift inside the mullions as the player walks past.
 float ceiling=p.y*incidence/max(.06,-v.y);
 float lateral=dot(v,vec3(n.z,0.,-n.x))/incidence;
 float roomX=st.x-lateral*min(ceiling,1.)*1.81;
 float grid=abs(fract(ceiling*2.7+.072)-.5);
 float lamp=(1.-smoothstep(.07,.16+fw.y,grid))*(1.-smoothstep(.4,.51+fw.x,abs(fract(roomX*.5)-.5)));
 lamp*=smoothstep(.06,.27,-v.y)*(1.-smoothstep(.41,1.02,ceiling))*(1.-smoothstep(.027,.11,fw.y));
 float post=smoothstep(.39,.5+fw.x,abs(fract(roomX*.32)-.5));
 vec3 light=mix(vec3(1.,.74,.458),vec3(.735,.861,.946),step(.846,suite));
 vec3 base=mix(tint*(.48+.163*roll),environment,.41+.38*fres);
 float reveal=smoothstep(.032,.21+fw.y,p.y)*(1.-smoothstep(.68,.918+fw.y,p.y));
 vec3 office=light*(.261+.49*lamp+.217*reveal+.114*roll-.177*post);
 base=mix(base,office,lit*(.948-.79*day)*(1.-fres*.75));
 base+=light*lamp*lit*.22*day;
 base=mix(base,mix(tint,light,.59*lit)*slat,blind*.61);
 base=mix(base,mix(tint*.55,environment,.17+.18*fres),sill);
 albedo=mix(tint*.365,base,pane);
 emit=.077+lit*(.73+.54*lamp)*(1.-.94*day)*pane*(1.-sill);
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
 float band=mix(.28*smoothstep(.08,.9,storey)+.085,occupied*peak,resolution.x);
 float power=mix(dim*.62,service*band,resolution.y);
 return mix(mix(vec3(1.,.61,.326),vec3(.582,.877,1.),commercial*structure),tint,min(resolution.x,resolution.y))*opening.x*opening.y*power;
}
