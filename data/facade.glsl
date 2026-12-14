// Included between common.glsl and world.frag. See docs/facade.md.
// A residential shell has one quarter of an atlas repeat per measured bay.
// Its offset (>=64) distinguishes it from individual atlas inserts.
// Explicit gradients keep neighbouring rooms out of each other's mip choice.
float trimBox(vec2 delta,vec2 size,float blur){
 vec2 edge=1.-smoothstep(size-blur,size+blur,abs(delta));
 return edge.x*edge.y;
}

// A measured distance and cornice anchor the opposite elevation in the
// street. Reconstruct finer features in metres, so the reflection slides
// over the mullions with the viewpoint, independent of the window crop.
vec3 reflectedStreet(sampler2D atlas,vec3 p,vec3 n,vec3 v,vec4 survey,vec2 tilt,float dist){
 float cosine=max(.055,dot(n,v));
 vec3 r=reflect(-v,n);
 vec3 air=airColor();
 vec3 farField=air*(.49+.43*smoothstep(-.4,.31,r.y));
 if(dist>=285.)return farField;
 float d=survey.x;
 bool inferred=d<0.;
 if(inferred)d=17.+mod(abs(dot(p.xz,n.xz)),14.);
 vec3 hit=p+r*(d/cosine);
 vec2 q=vec2(dot(hit,vec3(n.z,0.,-n.x)),-hit.y);
 vec2 dx=dFdx(q),dy=dFdy(q);
 q+=tilt*min(d,.5*d+11.);
 float block=floor(q.x/23.);
 float type=hash(vec2(block,floor(d)+seed));
 float roof=inferred?21.+61.*type:survey.y;
 float grade=survey.z;
 float cornice=roof+(type-.52)*min(roof*.26,17.);
 float soft=clamp(dot(abs(dx)+abs(dy),vec2(.36)),.26,16.);
 float wall=(1.-smoothstep(cornice-soft,cornice+soft,hit.y))*step(.5,d);
 float road=1.-smoothstep(grade-soft,grade+soft,hit.y);
 vec3 background=sky(r)*(.64+.36*day);
 vec3 street=mix(vec3(.107,.143,.179),vec3(.308,.343,.355),day);
 if(d<.5)road=1.-smoothstep(-.18,.03,r.y);
 vec3 outside=mix(background,street,road);
 if(wall>.001&&road<.999){
  float office=survey.w<0.?step(.73,type):survey.w;
  vec2 pitch=mix(vec2(.343,.318),vec2(.603,.269),office);
  vec2 grid=q*pitch;
  vec2 fw=clamp((abs(dx)+abs(dy))*pitch,vec2(.001),vec2(.55));
  float resolve=1.-smoothstep(.17,.61,max(fw.x,fw.y));
  vec2 pane=fract(grid);
  vec2 gap=abs(pane-.5)-mix(vec2(.346,.283),vec2(.472,.382),office);
  vec2 frame=smoothstep(-fw,fw,gap);
  float cover=mix(.47-.21*office,max(frame.x,frame.y),resolve);
  float light=hash(floor(grid*vec2(.48,1.))+seed);
  vec3 photo=textureGrad(atlas,grid*.25,dx*pitch*.25,dy*pitch*.25).rgb;
  vec3 glass=mix(vec3(.091,.146,.204),vec3(.185,.276,.346),day);
  vec3 lit=mix(vec3(1.,.58,.286),vec3(.635,.834,1.),step(.78,type));
  glass+=lit*smoothstep(.71,.876,light)*(.62-.51*day)*resolve;
  vec3 concrete=mix(vec3(.413,.51,.547),vec3(.798,.724,.603),type);
  concrete*=mix(vec3(.237,.274,.358),vec3(.91,.929,.937),day);
  vec3 city=mix(glass,concrete,cover);
  city*=.55+photo*1.14;
  // A low strip of coloured sign reflections breaks up the dark shop row.
  float shop=1.-smoothstep(3.,7.,hit.y-grade);
  float panel=hash(vec2(floor(q.x*.19),floor(d)));
  city+=mix(vec3(.28,.65,.859),vec3(.98,.277,.106),panel)*panel*shop*(1.-day);
  outside=mix(outside,city,wall*(1.-road));
 }
 return mix(outside,farField,smoothstep(172.,285.,dist));
}

// A wall is in its own local frame. Continue the joinery around one
// corner, so the end of a room is still dressed on a walk past the pane.
void roomWall(vec2 p,float room,float design,float roll,float aa,
              inout vec3 surface,inout float lamp){
 vec3 wood=mix(vec3(.172,.092,.057),vec3(.503,.42,.287),roll);
 if(design<.302){
  // Cupboards, splashback, worktop and a warm under-cabinet strip.
  float panel=trimBox(p-vec2(.51,.246),vec2(.429,.173),aa);
  panel=max(panel,trimBox(p-vec2(.5,.835),vec2(.499,.163),aa));
  float seam=abs(fract(p.x*6.)-.5);
  vec3 oak=wood*(.79+.18*step(.5,p.y)+.11*room);
  oak*=1.-.44*smoothstep(.439-aa,.49+aa,seam);
  surface=mix(surface,oak,panel);
  surface*=1.-.79*trimBox(p-vec2(.5,.684),vec2(.5,.019),aa);
  float strip=trimBox(p-vec2(.51,.425),vec2(.406,.008),aa);
  lamp=max(lamp,strip*.48);
  surface+=vec3(.16,.135,.091)*exp(-abs(p.y-.449)*11.);
 }else if(design<.692){
  // A glazed door with a transom and the dark edge of a hanging rail.
  float x=.218+.41*room;
  vec2 door=p-vec2(x,.581);
  float frame=trimBox(door,vec2(.184,.451),aa);
  float leaf=trimBox(door,vec2(.157,.426),aa);
  float fan=trimBox(door+vec2(0.,.354),vec2(.148,.061),aa);
  float knob=trimBox(door-vec2(.109,.041),vec2(.034,.009),aa);
  surface=mix(surface,wood*.38,frame);
  surface=mix(surface,wood*(.67+.224*room),leaf);
  surface+=vec3(.225,.247,.249)*fan+vec3(.497,.41,.247)*knob;
  surface*=1.-.54*trimBox(p-vec2(.5,.094),vec2(.5,.009),aa);
 }else{
  vec2 art=p-vec2(.31+.147*room,.414);
  float mat=trimBox(art,vec2(.155,.109),aa);
  float printArea=trimBox(art,vec2(.136,.09),aa);
  surface*=1.-.784*mat;
  surface+=mix(vec3(.327,.142,.069),vec3(.065,.195,.211),roll)*printArea;
  float cabinet=trimBox(p-vec2(.783,.58),vec2(.134,.406),aa);
  vec2 books=fract(p*vec2(33.,7.));
  float shelf=step(.16,books.y)*(.105+.17*hash(floor(p*vec2(33.,7.))));
  surface=mix(surface,wood*.28+shelf*.62,cabinet);
 }
}

// Intersect the ray through the opening with the walls, ceiling and rear
// of one room. Furnishings, pendant lamps and the gathered sheers occupy
// separate planes in metres, all masked by the first wall along that ray.
vec3 roomRadiance(sampler2D atlas,vec2 st,vec2 ray,vec2 span,float old,vec3 reflected,float grazing){
 vec2 cell=floor(st),p=fract(st);
 float roll,suite;
 float lit=flatCircuit(cell,roll,suite);
 float room=facadeCircuit(cell,181u),design=facadeCircuit(cell,219u);
 vec3 kelvin=flatLamp(suite,roll);
 vec2 fw=clamp(fwidth(st),vec2(.0001),vec2(.07));
 float aa=max(fw.x,fw.y);
 vec2 dir=ray/span;
 float w=.094+.17*room;
 vec2 lower=vec2(-w,-.103),upper=vec2(1.+w,1.24);
 float depth=2.76+1.57*suite;
 vec2 planes=abs(mix(lower,upper,step(vec2(0.),dir))-p)/max(abs(dir),vec2(.0001));
 float t=min(depth,min(planes.x,planes.y));
 vec2 hit=(p+dir*t-lower)/(upper-lower);
 float across=t/depth;
 bool side=planes.x<min(planes.y,depth);
 bool horizontal=planes.y<min(planes.x,depth);
 vec2 dims=horizontal?vec2(hit.x,across):vec2(side?across:hit.x,hit.y);
 vec2 corners=min(dims,1.-dims);
 float contact=.39+.61*smoothstep(.0,.118,min(corners.x,corners.y));
 vec3 plaster=mix(vec3(.52,.437,.327),vec3(.632,.685,.654),room);
 vec3 interior=plaster*(.17+.54*contact)*(.99-.46*across);
 float lamp=0.;
 bool pendant=design>.46&&room<.74;
 if(horizontal){
  if(dir.y<0.){
   vec2 local=dims-vec2(.49,.39+.184*room);
   float roundLamp=1.-smoothstep(.046-aa,.061+aa,length(local));
   float linear=trimBox(vec2(local.x,abs(local.y)-.041),vec2(.193,.011),aa);
   if(!pendant)lamp=mix(roundLamp,linear,step(.49,room));
   // Recessed perimeter tray and a pair of tubular fittings.
   float cove=smoothstep(.062-aa,.078+aa,min(corners.x,corners.y));
   interior*=.66+.34*cove;
   interior+=vec3(.043+.287*exp(-dot(local,local)*15.));
   if(design<.31)lamp=max(lamp,.41*trimBox(vec2(abs(local.x)-.278,local.y),vec2(.013,.192),aa));
  }else interior*=.25+.09*cos(dims.y*49.);
 }else roomWall(dims,room,design,roll,aa,interior,lamp);

 // The ceiling plane hides every fitting beyond the actual room.
 float z=1.09+room*.76;
 vec2 mid=p+dir*z;
 float console=trimBox(mid-vec2(.378+.21*room,1.036),vec2(.417,.239),aa);
 float before=step(z,t);
 float screen=0.;
 if(design>.302&&design<.738&&roll>.382){
  // A television rests on a stand over the console. Keep both in the
  // same room plane and tint the wall behind an active screen.
  vec2 q=mid-vec2(.282+.407*room,.642);
  float frame=trimBox(q,vec2(.219,.123),aa);
  float leg=trimBox(q-vec2(0.,.137),vec2(.027,.033),aa);
  screen=trimBox(q,vec2(.208,.112),aa)*(.22+.58*roll);
  screen*=.71+.28*smoothstep(-.075,.035,q.y-.03*cos(22.*q.x));
  console=max(console,max(frame,leg));
  interior+=vec3(.017,.041,.087)*exp(-dot(q,q)*8.)*before;
 }else if(design>.74){
  // A floor lamp beside the bookcase. Its tapered shade projects over
  // the rear wall, except when the side wall intercepts the ray first.
  vec2 q=mid-vec2(.192+.538*room,.407);
  float post=trimBox(q-vec2(0.,.371),vec2(.009,.345),aa);
  float shade=trimBox(q,vec2(max(.013,.109+.417*q.y),.094),aa);
  float bulb=trimBox(q-vec2(0.,.088),vec2(.121,.014),aa);
  interior*=1.-post*before*.84;
  lamp=max(lamp,(shade*.38+bulb*.723)*before);
 }
 interior*=1.-console*before*.912;
 lamp*=1.-console*before;
 if(pendant){
  float depthLamp=.698+.476*room;
  vec2 q=p+dir*depthLamp-vec2(.356+.343*roll,.116+.163*room);
  float wire=trimBox(q+vec2(0.,.171),vec2(.0038,.168),aa);
  float drop=trimBox(q,vec2(.096+.398*q.y,.073),aa);
  float rim=trimBox(q-vec2(0.,.072),vec2(.124,.014),aa);
  float visible=step(depthLamp,t);
  float shade=max(wire,drop)*visible;
  interior=mix(interior,vec3(.17,.145,.116),shade);
  lamp=lamp*(1.-shade)+(.17*drop+.897*rim)*visible;
 }
 // Some residents draw the curtains fully. Others use a tieback, a
 // single side curtain or a translucent shade across just the upper sash.
 vec2 q=p+dir*.122;
 float part=.021+.413*room;
 float tie=1.-.713*exp(-((q.y-.65)*(q.y-.65))*8.)*step(.47,roll);
 float a=part*tie*(design<.32?.128:.98),b=part*tie;
 float mask=max(a-q.x,q.x-1.+b);
 float fabric=smoothstep(-aa,aa,mask)*step(.135,t);
 float pleat=cos(68.*q.x+1.7*sin(17.*q.x+roll)+.58*q.y);
 vec2 crop=vec2(32.,1028.)/1254.+clamp(q,0.,1.)*vec2(63.,137.)/1254.;
 vec3 lace=textureGrad(atlas,crop,dFdx(st)*vec2(.05,.109),dFdy(st)*vec2(.05,.109)).rgb;
 vec3 cloth=mix(vec3(.58,.65,.66),vec3(.709,.518,.388),old*roll);
 cloth*=(.42+.32*lace)*(.89+.274*pleat);
 float head=trimBox(q-vec2(.5,-.029),vec2(.55,.049+.094*roll),aa);
 cloth*=1.-.28*head;
 fabric=max(fabric,head);
 interior=mix(interior,cloth,fabric*.854);
 float border=min(min(p.x,p.y),min(1.-p.x,1.-p.y));
 vec3 light=vec3(.004,.008,.015)+vec3(.114,.129,.143)*day;
 light+=kelvin*lit*(.69+.33*roll)*(.98-.69*day);
 vec3 source=interior*light;
 source+=kelvin*lamp*lit*(1.-fabric*.88)*(2.68-1.42*day);
 source+=vec3(.037,.124,.197)*screen*before*(1.-fabric)*(.41+.59*lit)*(1.-day);
 // Fresnel return and a dark gasket in contact with the frame.
 float fres=.089+.474*grazing+.094*day;
 return mix(source,reflected*reflected,fres)*(.57+.43*smoothstep(.0,.043,border));
}

// Once a cluster spans less than a pixel, its mean energy is stable as
// the eye moves past a grazing wall or the tower crosses the horizon.
float clusterLight(vec2 st,vec2 span,vec2 key){
 vec2 scale=vec2(.132,.34);
 float weight=1.-smoothstep(.59,1.48,max(span.x*scale.x,span.y*scale.y));
 if(day>.996||weight<.002)return .5;
 return mix(.5,noise(st*scale+key),weight);
}

void facadeFlats(sampler2D atlas,vec2 st,vec3 position,vec3 n,vec3 v,float dist,
                 inout vec3 albedo,inout float emit,inout float rough,inout vec3 radiance){
 // Integer atlas repeats carry the same treatment on the flat wall and
 // its projected bays. Decode with eight repeats of slack at the low edge.
 int skin=int(floor((st.x-56.)/128.));
 st.x-=128.*float(skin);
 vec2 grid=st*4.,cell=floor(grid),p=fract(grid);
 float code=floor(emit*1000.+.5)-1.;
 float old=step(16.,code);
 vec2 span=vec2(.72+.055*mod(code,4.),.72-.046*mod(floor(code*.25),4.));
 float roll,suite;
 float lit=flatCircuit(cell,roll,suite);
 float stack=hash(vec2(cell.x,seed+7.13));
 // Different opening ratios for broad balconies, ribbons and the narrow
 // windows of a stair core. The piers stay aligned from floor to floor.
 float service=step(.788,stack);
 if(skin==2)span=vec2(.91,.814);
 if(skin==3)span.x=.948;
 if(skin==4||skin==5)span.x*=1.-.44*service;
 float choice=floor(roll*16.);
 vec2 crop=vec2(mod(choice,4.),floor(choice*.25));
 vec2 pixel=max(fwidth(grid),vec2(.0001));
 vec2 fw=clamp(pixel*.632,vec2(.001),vec2(.38));
 vec2 resolution=1.-smoothstep(vec2(.209),vec2(.891),pixel);
 float resolved=1.-smoothstep(.082,.364,max(pixel.x,pixel.y));
 vec2 border=abs(p-.5)-span*.5;
 vec2 mask=mix(span,1.-smoothstep(-fw,fw,border),resolution);
 float aperture=mask.x*mask.y;
 // Project through the opening to a recessed pane. The shaded jambs
 // trade places as the observer crosses a balcony. Deeper loggias see
 // more of the ceiling and the back of their side partitions.
 float cosine=clamp(dot(n,v),.001,1.);
 vec2 slope=vec2(-dot(v,vec3(n.z,0.,-n.x)),v.y)/max(.26,cosine);
 float depth=skin==2?.193+.071*stack:skin==5?.108:.038+.057*stack;
 vec2 shift=slope*depth*resolved;
 vec2 back=p-.5+shift;
 vec2 reveal=smoothstep(-fw,fw,abs(back)-span*.5);
 float glass=aperture*(1.-max(reveal.x,reveal.y)*resolved);
 vec2 scale=vec2(.864,.78)/span;
 vec2 q=mix(p-.5,back,aperture)*scale+.5;
 if(stack<.46)q.x=1.-q.x;
 vec2 uv=(crop+clamp(q,vec2(.018),vec2(.982)))*.25;
 vec2 dx=dFdx(st),dy=dFdy(st);
 vec3 photo=textureGrad(atlas,uv,dx*scale,dy*scale).rgb;

 vec3 tint=albedo;
 float luma=dot(photo,vec3(.29,.57,.14));
 vec3 wall=tint*(.94+(luma-.47)*(.34+.451*old));
 // Dark jambs, the shadow under the sill and vertical streaks on the
 // weather side accumulate on aligned parts of the whole elevation.
 float shade=smoothstep(-.02,.08+fw.y,border.y);
 float under=step(.5,p.y)*mask.x*(1.-shade);
 float drip=facadeStrip(abs(p.x-.5)-span.x*.5,1.,.049,pixel.x);
 wall*=.911+.156*stack-.261*under-.112*(1.-mask.x)*(1.-shade);
 wall*=1.-drip*shade*(.081+.186*old)*step(.5,p.y)*resolved;
 vec3 jamb=tint*(.352+.107*stack+.178*step(0.,back.y)*reveal.y);
 jamb*=1.-.39*reveal.x*reveal.y;
 wall=mix(wall,jamb,aperture);
 float pier=(1.-mask.x)*smoothstep(.74,.85,stack);
 wall=mix(wall,wall*vec3(.69,.78,.79),pier);
 float aged=clamp(.237+.627*old+.147*roll,0.,1.);
 vec3 lamp=flatLamp(suite,roll);
 float sill=1.-smoothstep(.032,.086+fw.y,abs(p.y-.881));
 vec2 panePos=back/span+.5;
 // Daylight returns on modern glazing follow the sky and view. On the
 // older openings the original fanlights and grille photos predominate.
 vec3 air=airColor();
 float rim=1.-cosine;
 float fresnel=.136+.445*rim*rim*rim;
 float skyCover=.42+.41*smoothstep(-.3,.45,reflect(-v,n).y);
 vec3 outside=air*skyCover*(.81+.22*stack);
 if(quality>=2&&dist<191.&&old<.5){
  vec2 tilt=vec2(roll-.5,stack-.5)*vec2(.093,.054);
  vec3 reflected=reflectedStreet(atlas,position,n,v,vec4(-1.,0.,4.,-1.),tilt,dist);
  outside=mix(outside,reflected,(1.-smoothstep(102.,191.,dist))*.853);
 }
 vec3 coat=mix(vec3(.129,.207,.243),vec3(.321,.344,.384),stack);
 vec3 pane=mix(coat*(.56+.668*roll),photo,aged*.909+.047);
 pane=mix(pane,outside,fresnel*(1.-.56*aged));
 // Suites share a fabric colour, but the roller position differs per room.
 float lowered=.254+.413*roll;
 float blind=(1.-smoothstep(lowered-fw.y,lowered+fw.y,panePos.y))*step(.682,suite)*resolved;
 float ripple=facadeStrip(panePos.y,.052,.019,pixel.y/span.y);
 vec3 linen=mix(vec3(.747,.719,.633),vec3(.503,.624,.665),stack);
 pane=mix(pane,linen*(.6+.17*stack+.14*lit-.073*ripple),blind*.791);
 // Casements and a transom. Reduce to the actual covered fraction as
 // their projected width falls below a pixel. Tiled piers and humidity
 // stains continue past the edge of the individual photograph crops.
 float repeatX=stack>.538?.333333:.5;
 float sash=facadeStrip(panePos.x,repeatX,.018,pixel.x/span.x);
 float crossbar=facadeStrip(panePos.y-(stack>.76?.726:.247),1.,.023,pixel.y/span.y);
 float frame=max(sash,crossbar)*(.942-.54*aged)*resolved;
 vec3 steel=mix(tint*.283,vec3(.682,.718,.741),step(.471,stack));
 pane=mix(pane,steel,frame);
 float transmission=(1.-blind*.612)*(1.-frame*.913);
 vec3 guardColour=tint;
 float screen=0.;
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
  // Shallow glass rails, some open balustrades, and a solid toe run
  // in front of the opening. The thin handrail catches the sky.
  float panel=smoothstep(.57-fw.y,.57+fw.y,p.y)*mask.x;
  float bar=facadeStrip(p.y-.579,1.,.021,pixel.y);
  float rod=facadeStrip(p.x-.5,stack>.684?.105:.333333,.012,pixel.x);
  float apron=smoothstep(.826-fw.y,.826+fw.y,p.y);
  float steelwork=max(bar,rod*panel)*resolved;
  float glazed=step(stack,.684);
  vec3 shield=mix(vec3(.118,.244,.261),outside,.293+.372*rim);
  shield*=1.24-.42*smoothstep(.58,.813,p.y);
  guardColour=mix(shield,steel,steelwork);
  guardColour=mix(guardColour,tint*(.792+.172*sill),apron);
  screen=max(max(steelwork,panel*(.189+glazed*.467)),apron);
  pane*=.599+.401*smoothstep(.12,.406,p.y);
  wall*=.65+.35*smoothstep(.08,.27+fw.y,p.y);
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
 albedo=mix(mix(wall,pane,glass),guardColour,screen);
 // Warmth, brightness and the lower portion of the drawn curtains vary
 // per room. A nearer lamp moves behind the registration of the frame.
 float luminous=.097+.139*roll+.164*stack;
 float bulb=0.;
 if(resolved>.03&&lit>.03){
  vec2 spot=panePos+slope*(.151+.135*suite)-vec2(.211+.569*suite,.269+.071*roll);
  float glow=exp(-dot(spot,spot)*16.);
  bulb=trimBox(spot,vec2(.046+.092*step(.5,roll),.024),max(fw.x,fw.y));
  luminous+=.202*glow*resolved;
  float curtain=facadeStrip(panePos.x,.5,.136+.302*roll,pixel.x);
  luminous*=1.-curtain*.308*step(.417,stack)*resolved;
 }
 vec3 interior=mix(vec3(luminous),vec3(.067+.088*roll)+.628*photo*photo,aged*.864);
 interior+=vec3(bulb*1.082*resolved*(1.-.778*aged));
 vec3 fixture=lamp*lit*interior*transmission;
 float suites=1.-smoothstep(.314,1.076,max(pixel.x*.5,pixel.y));
 if(suites<.999){
  float block=clusterLight(grid,pixel,floor(tint.xy*255.+.5));
  fixture=mix(vec3(1.,.723,.433)*(.017+.135*block),fixture,suites);
 }
 vec3 mirror=outside*outside*fresnel*(.654-.406*aged);
 radiance+=(fixture*(1.-day)+mirror)*glass*(1.-screen);
 emit=.026+glass*.034;
 rough=mix(.82,.307+.179*aged,glass);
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
   radiance*=1.-cover;
  }
 }
}

vec3 towerAccent(float pattern){
 if(pattern<.5)return vec3(1.,.796,.553);
 if(pattern<1.5)return vec3(.533,.812,.945);
 if(pattern<2.5)return vec3(.6,.859,.827);
 if(pattern<3.5)return vec3(1.,.851,.73);
 if(pattern<4.5)return vec3(.718,.788,.973);
 if(pattern<5.5)return vec3(.965,.639,.498);
 if(pattern<6.5)return vec3(.604,.769,1.);
 return vec3(.984,.937,.882);
}
// Shared by the street shell and the distant survey ring. Each floor has
// a roof-relative address, while each bay's address encodes its fin phase.
void towerScreen(vec2 st,vec2 fw,vec3 glass,float band,inout vec3 surface,inout vec3 light){
 if(st.y<256.)return;
 float row=floor((st.y-256.)/128.),style=mod(row,5.);
 float pattern=floor(st.x/256.),floors=st.y-256.-row*128.;
 bool fluted=style==1.,visor=style==2.,frame=style==3.,lantern=style==4.;
 float stride=fluted?2.:frame?4.:lantern?5.:6.;
 float width=frame?.183:lantern?.157:fluted?.116:.072;
 float rib=facadeStrip(st.x-width*.5,stride,width,fw.x);
 float shade=facadeStrip(st.x-.14-width*.5,stride,width+.134,fw.x);
 float rail=facadeStrip(floors+band,frame?4.:1.,frame?.083:visor?.042:.014,fw.y);
 float fascia=facadeStrip(floors+band*.5,1.,band,fw.y);
 vec3 metal=mix(glass,vec3(.817,.855,.844),frame?.691:fluted?.73:.29);
 vec3 panel=mix(glass,metal,visor?.64:.23)*(lantern?.48:.76);
 vec3 accent=towerAccent(pattern);
 // Deep perimeter frames, alternate curtain stacks and sheltered sunscreen
 // edges create different silhouettes even before individual lites resolve.
 surface*=1.-.19*shade-.17*rail;
 surface=mix(surface,panel,fascia*.77);
 surface=mix(surface,metal,max(rib,rail*.9));
 light*=1.-.86*max(rib,rail);
 if(lantern){
  float glow=facadeStrip(st.x-width*.5,stride*2.,width*.24,fw.x);
  light+=accent*glow*(.42-.38*day);
 }
 // A covered refuge and plant floor every 13–23 levels. Grilles, inset
 // machinery and a warm maintenance strip occupy the whole open bay.
 float first=10.+mod(pattern,6.);
 float period=13.+style+2.*mod(pattern,4.);
 float refuge=facadeStrip(floors-first-.5,period,1.,fw.y);
 if(refuge>.0001){
  float grille=facadeStrip(floors,.083333,.028,fw.y);
  float support=facadeStrip(st.x,3.,.319,fw.x);
  float shelf=facadeStrip(floors,1.,.21,fw.y);
  vec3 plant=mix(glass*.18,metal*.58,grille);
  plant=mix(plant,metal,max(shelf,support));
  surface=mix(surface,plant,refuge);
  float lamp=facadeStrip(floors-.21,1.,.045,fw.y);
  light=mix(light,accent*lamp*(1.-support)*(.37-.34*day),refuge);
 }
 float cap=lantern?.431:frame?.225:fluted?.151:.083;
 float crown=1.-smoothstep(cap-fw.y*.5,cap+fw.y*.5,floors);
 surface=mix(surface,lantern?glass*.46:metal,crown);
 light*=1.-crown;
 if(lantern||frame||mod(pattern,2.)>.5){
  float stripe=clamp((cap*.12+fw.y)*.5-abs(floors-cap*.82),0.,min(cap*.12,fw.y))/fw.y;
  light+=accent*stripe*(lantern?.91:.31)*(1.-day);
 }
}

// Ray in storey units behind a curtain wall. The near workplane, storage
// wall and light grid stay put as the viewer crosses a window mullion.
// Clip every silhouette at the first floor slab or suspended ceiling.
void officeInterior(vec2 st,vec2 ray,vec2 px,float floorKey,float band,
                    inout float wall,inout float lamp,inout vec3 signal){
 float y=fract(st.y),bottom=1.-.33*band;
 vec2 front=vec2(st.x,y);
 float stop=abs((ray.y>0.?bottom:0.)-y)/max(.001,abs(ray.y));
 float depth=min(1.34,stop);
 vec2 hit=front+ray*depth;
 float aa=clamp(.004+.67*max(px.x,px.y),.004,.073);
 float slab=1.-smoothstep(1.31-aa,1.31+aa,stop);
 if(slab>.002){
  if(ray.y<0.){
   // Grazing rays cover many more ceiling tiles than panes. Integrate
   // the projected pixel along the ray before drawing a narrow LED.
   float dz=px.y/max(.002,abs(ray.y));
   vec2 footprint=vec2(px.x+abs(ray.x)*dz,dz)*vec2(1.27,3.19);
   vec2 panel=vec2(hit.x*1.27,depth*3.19);
   float grid=max(facadeStrip(panel.x,1.,.017,footprint.x),
                  facadeStrip(panel.y,1.,.023,footprint.y));
   float slot=facadeStrip(panel.x-.5,1.,.734,footprint.x)*facadeStrip(panel.y-.5,1.,.302,footprint.y);
   float led=facadeStrip(panel.x-.5,1.,.696,footprint.x)*facadeStrip(panel.y-.5,1.,.238,footprint.y);
   float run=facadeStrip(panel.x+floor(floorKey*4.)-2.,3.,2.,footprint.x);
   float off=smoothstep(.031,.094,depth);
   lamp=led*run*off*(1.38-.473*depth)*slab;
   wall=mix(wall,.61-.198*depth-.196*grid-.263*slot*run*off,slab);
  }else wall=mix(wall,.117+.027*floorKey,slab);
 }else{
  // Closed doors, glass partitions and a soft wash from the ceiling.
  vec2 door=vec2(fract(hit.x*.29+floorKey)-.5,hit.y-.612);
  float frame=trimBox(door,vec2(.126,.355),aa);
  float leaf=trimBox(door,vec2(.111,.337),aa);
  float handle=trimBox(door-vec2(.078,.029),vec2(.009,.051),aa);
  float inset=trimBox(door+vec2(.0,.143),vec2(.083,.159),aa);
  float rail=facadeStrip(hit.x,.789,.021,px.x);
  wall*=.817+.39*(1.-hit.y)-.691*frame+.367*leaf-.208*rail+.151*inset-.417*handle;
  wall+=.071*exp(-abs(hit.y-.171)*4.);
 }
 float dz=.43+.19*floorKey;
 if(stop<dz||y>bottom)return;
 vec2 point=front+ray*dz;
 float desk=bottom-.222;
 float x=point.x*.724+floorKey;
 vec2 q=vec2(fract(x)-.5,point.y-desk);
 float plan=facadeCircuit(vec2(floor(x*.333),floor(st.y)),713u);
 float member=facadeCircuit(vec2(floor(x),floor(st.y)),733u);
 float silhouette=0.;
 if(plan<.589){
  // Paired workstations with end panels, chair backs and desk-mounted
  // displays. A cool patch behind the bezel marks an active screen.
  float left=step(.5,member);
  vec2 screen=q-vec2(mix(-.178,.138,left),-.139);
  float monitor=trimBox(screen,vec2(.161,.071),aa);
  float neck=trimBox(screen-vec2(0.,.103),vec2(.017,.046),aa);
  float top=trimBox(q,vec2(.412,.016),aa);
  float legs=trimBox(vec2(abs(q.x)-.383,q.y-.116),vec2(.016,.111),aa);
  vec2 chair=q-vec2(mix(.213,-.181,left),-.039);
  float back=trimBox(chair,vec2(.094,.117),aa);
  float spine=trimBox(chair-vec2(0.,.179),vec2(.02,.079),aa);
  float endPanel=trimBox(q-vec2(-.443,.019),vec2(.031,.236),aa);
  float furniture=max(max(top,legs),max(max(neck,monitor),max(back,spine)));
  silhouette=max(furniture*.813,endPanel*.61);
  float activeScreen=trimBox(screen,vec2(.149,.061),aa)*step(.733,member);
  signal=vec3(.021,.068,.129)*activeScreen*(.68+.21*step(.024,screen.y));
 }else if(plan<.823){
  // A meeting room has a continuous table, inset plinth and chairs.
  float top=1.-smoothstep(.012-aa,.012+aa,abs(q.y));
  float base=trimBox(q-vec2(.0,.118),vec2(.052,.126),aa);
  vec2 chair=vec2(abs(q.x)-.254,q.y+.013);
  float back=trimBox(chair,vec2(.097,.154),aa);
  float neck=trimBox(chair-vec2(.0,.196),vec2(.021,.071),aa);
  silhouette=max(max(top*.801,base*.579),max(neck,back)*.661);
 }else{
  // Vary the height of lockable files. Bronze handles, dark reveals
  // and a recessed foot distinguish these from the windows in front.
  float height=.314+.27*floor(member*2.);
  vec2 locker=vec2(q.x,point.y-bottom+.5*height);
  float casework=trimBox(locker,vec2(.475,height*.5),aa);
  float joint=facadeStrip(q.x,.237,.013,px.x);
  float pulls=facadeStrip(q.x+.059,.237,.027,px.x);
  pulls*=1.-smoothstep(.041-aa,.041+aa,abs(locker.y));
  silhouette=casework*(.514+.19*member+.163*joint+.143*pulls);
 }
 wall*=1.-silhouette;
 lamp*=1.-silhouette;
}

void facadeGlass(sampler2D atlas, int mat, vec2 st, vec3 position, vec3 n, vec3 v,
                 float dist, inout vec3 albedo, inout float emit, inout float rough,
                 inout vec3 radiance){
 vec3 tint=albedo;
 bool room=mat==21&&emit<-.5;
 if(mat==21&&!room){
  if(st.x>=64.&&emit>.0005){
   facadeFlats(atlas,st,position,n,v,dist,albedo,emit,rough,radiance);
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
 float rim=1.-incidence;
 float fres=rim*rim*rim;
 vec4 across=vec4(-1.,0.,4.,-1.);
 int tag=int(floor(-emit+.5));
 if(room){
  ivec3 hint=ivec3(floor(tint*255.+.5));
  across=vec4(float(hint.x>>1),float(hint.y)*2.,float(hint.z),float(hint.x&1));
 }else if(mat==23&&emit<-.5){
  across.xy=vec2(float((tag>>5)&63)*2.,float(tag>>11)*4.);
  emit=float(tag&31)/64.;
 }
 vec2 tilt=mat==23?vec2(.14,.059)*(hash(floor(st)+17.)-.5):vec2(0.);
 vec3 environment=reflectedStreet(atlas,position,n,v,across,tilt,dist);
 rough=.19;
 if(mat==21){
  if(room){
   vec2 ray=vec2(-dot(v,vec3(n.z,0.,-n.x)),v.y)/max(.055,incidence);
   vec2 span=vec2(float(tag&63),float((tag>>6)&63))*.1;
   radiance+=roomRadiance(atlas,st,ray,max(vec2(.1),span),float(tag>>12),environment,fres);
   emit=0.;
   albedo=vec3(.055,.078,.092);
  }else albedo=mix(albedo,environment,.121+.38*fres);
  return;
 }
 // Curtain walls share blinds and ceiling luminaires by suite. Spandrel
 // depth follows the physical floor band. Zero is used by standalone panes.
 float spandrel=emit;
 vec2 cell=floor(st),p=fract(st);
 float roll,suite,floorKey;vec3 light;
 float lit=officeCircuit(cell,floor(tint.g*255.+.5),roll,suite,floorKey,light);
 vec2 fw=clamp(fwidth(st),vec2(.0001),vec2(.45));
 vec2 edge=smoothstep(vec2(.012,.008)-fw,vec2(.028,.019)+fw,min(p,1.-p));
 float pane=edge.x*edge.y;
 float blind=1.-smoothstep(-fw.y,fw.y,p.y-suite*.59*step(.38,roll));
 float slat=.88+.093*cos(235.*st.y)*(1.-smoothstep(.002,.024,fw.y));
 float sill=smoothstep(1.-spandrel-fw.y,1.-spandrel+fw.y,p.y);
 float post=facadeStrip(st.x+.46,3.,.147,fw.x);
 float lamp=0.;
 float reveal=smoothstep(.018,.19+fw.y,p.y)*(1.-smoothstep(.68,.918+fw.y,p.y));
 // Keep reflected daylight independent of which side of a tower is in sun.
 vec3 coating=mix(tint,vec3(.435,.513,.539),.25);
 vec3 mirror=environment*environment*(.134+.225*day+.491*fres);
 mirror*=.713+coating*.693;
 float transom=smoothstep(.31,.43+fw.y,abs(p.x-.5))*.14;
 float wall=max(.043,.21+.38*reveal-.19*post-.21*transom+.17*roll);
 vec3 signal=vec3(0.);
 float resolve=1.-smoothstep(.059,.201,max(fw.x,fw.y));
 if(resolve>.002&&st.y>=256.){
  float ambient=wall;
  vec2 ray=vec2(-2.16*dot(v,vec3(n.z,0.,-n.x)),v.y)/max(.047,incidence);
  officeInterior(st,ray,fw,floorKey,spandrel,wall,lamp,signal);
  wall=mix(ambient,wall,resolve);
 }
 vec3 insideRoom=light*lit*(wall*(.35+.339*floorKey)+lamp*resolve)*(.94-.83*day);
 insideRoom+=signal*resolve*(.117+.883*lit)*(1.-day);
 insideRoom*=mix(1.,slat*.46,blind)*(1.-fres*.69);
 vec3 base=coating*(.421+.174*roll);
 base=mix(base,mix(tint,light,.59*lit)*slat,blind*.41);
 base=mix(base,tint*.55,sill);
 albedo=mix(tint*.365,base,pane);
 vec3 glazing=pane*(insideRoom*(1.-sill)+mirror*(1.-sill*.65)*(1.-.286*blind));
 if(st.y>=256.)towerScreen(st,max(fwidth(st),vec2(.0001)),tint,spandrel,albedo,glazing);
 radiance+=glazing;
 emit=.036;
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

// The skyline vertex format costs no additional bytes. Flats carry their
// finish above the grid. Offices reuse the exact cell and screen address.
void skylineSurface(vec2 st,vec3 p,vec3 n,vec3 v,vec3 tint,float tag,
                    out vec3 surface,out vec3 light){
 vec2 fw=max(fwidth(st),vec2(.0001));
 vec2 bytes=floor(tint.xy*255.+.5);
 float variant=hash(bytes+seed);
 bool office=tag>.5;
 float clarity=1.-smoothstep(.24,1.12,max(fw.x,fw.y));
 float coarse=1.-smoothstep(1.3,3.8,max(fw.x,fw.y));
 // Resolve several adjacent panes as a suite before merging a whole
 // facade. Even a narrow building reads as groups of rooms after the
 // individual panes are smaller than a pixel.
 float groupWidth=office?3.:2.;
 float suites=1.-smoothstep(.31,1.17,max(fw.x/groupWidth,fw.y));
 float block=clusterLight(st,fw,bytes);
 float night=(1.-day)*(1.-day);
 vec3 r=reflect(-v,n);
 float edge=1.-max(0.,dot(n,v));
 vec3 skyLight=sky(r)*(.12+.37*max(r.y+.5,.0)+.34*edge*edge);
 if(st.y<255.){
  // Rooftop plant housings and utility decks have no occupied rooms.
  surface=mix(tint*.78,tint*.47,facadeStrip(st.y,.083333,.035,fw.y));
  light=vec3(0.);
  return;
 }
 if(office){
  float roll,suite,floorKey;vec3 lamp;
  float lit=officeCircuit(floor(st),bytes.y,roll,suite,floorKey,lamp);
  float style=mod(floor((st.y-256.)/128.),5.);
  float band=style==1.?.174:style==2.?.296:.233;
  float wall=facadeStrip(st.y+band*.5,1.,band,fw.y);
  float frame=facadeStrip(st.x,1.,.067,fw.x);
  surface=mix(tint*.44+skyLight*.59,tint*.41,max(wall,frame));
  surface*=1.+clarity*(roll-.5)*.28;
  float occupancy=mix(.019+.194*block,lit*(.34+.16*roll),suites);
  light=mix(vec3(.75,.843,.973),lamp,clarity)*occupancy*(1.-max(wall,frame))*night;
  towerScreen(st,fw,tint,band,surface,light);
 }else{
  float encoded=floor(st.y/512.);
  float skin=encoded-1.;
  vec2 grid=st-vec2(0.,encoded*512.);
  float roll,suite;
  float lit=flatCircuit(floor(grid),roll,suite);
  float width=skin==5.?.644:skin==2.?.881:.745;
  float bay=1.-facadeStrip(grid.x,1.,1.-width,fw.x);
  float glazing=1.-facadeStrip(grid.y,1.,skin==2.?.214:.38,fw.y);
  float aperture=bay*glazing;
  float shaft=facadeStrip(grid.x,skin==4.?5.:3.,skin==5.?.341:.117,fw.x);
  float apron=facadeStrip(grid.y-.89,1.,skin==3.?.213:.09,fw.y);
  float stack=hash(vec2(floor(grid.x),seed+7.13));
  vec3 wall=tint*(.96+coarse*(stack-.5)*.202);
  vec3 glass=tint*.176+skyLight*.39;
  glass*=1.+clarity*(roll-.5)*.331;
  surface=mix(wall,glass,aperture);
  surface=mix(surface,mix(tint,vec3(.92,.9,.817),.36),max(shaft,apron)*.85);
  surface*=1.-.24*facadeStrip(grid.y-.12,1.,.243,fw.y);
  float occupancy=mix(.017+.135*block,lit*(.22+.27*roll),suites);
  light=mix(vec3(1.,.723,.433),flatLamp(suite,roll),clarity)*occupancy*aperture*night;
 }
 float street=1.-smoothstep(4.,94.+variant*58.,p.y);
 surface*=mix(vec3(.59,.679,.785),vec3(1.),day)*(.948+.099*variant)*(1.-.41*street);
}

// Local metres from the low eave. The roof survey supplies a hard height
// datum. Show the sub-centimetre pitch, laps and drain fall in the shading
// normal so joints follow the structure without changing that height.
void roofDeck(sampler2DArray surfaces,sampler2DArray details,vec3 p,vec2 coord,
              vec3 tint,float span,float weight,inout vec3 n,inout vec3 coat,
              inout float rough,inout float shine){
 vec2 dx=dFdx(coord),dy=dFdy(coord);
 vec2 px=max(abs(dx)+abs(dy),vec2(.0001));
 float det=dx.x*dy.y-dx.y*dy.x;
 vec3 dp=dFdx(p),dq=dFdy(p);
 float factor=sign(det)/max(abs(det),.0000001);
 vec3 u=(dp*dy.y-dq*dx.y)*factor,v=(dq*dx.x-dp*dy.x)*factor;
 vec2 key=floor(tint.xy*255.+.5);
 float style=hash(key+seed);
 // Stagger the short laps of a waterproof membrane. Other decks use
 // precast pavers or large bays joined by dark elastic sealant.
 bool roll=style<.41;
 vec2 pitch=roll?vec2(1.09,7.88):style<.623?vec2(.574,.574):vec2(2.951,2.351);
 float width=roll?.038:style<.623?.011:.022;
 vec2 uv=coord+key*.037;
 if(roll)uv.y+=mod(floor(uv.x/pitch.x),2.)*(pitch.y*.5);
 float seamX=facadeStrip(uv.x,pitch.x,width,px.x);
 float seamY=facadeStrip(uv.y,pitch.y,width,px.y);
 float line=max(seamX,seamY);
 float rim=facadeStrip(uv.x-width,pitch.x,.016,px.x);
 float stamp=(hash(floor(uv/pitch))-.5)*(1.-smoothstep(.187,.6,max(px.x,px.y)));
 vec3 tex=textureGrad(details,vec3(coord*.411,3.),dx*.411,dy*.411).rgb;
 float patina=textureGrad(surfaces,vec3(coord*.193+key,13.),dx*.193,dy*.193).g;
 float grit=textureGrad(surfaces,vec3(coord*.698,12.),dx*.611,dy*.611).g;
 float low=textureGrad(surfaces,vec3(coord*.698,12.),dx*3.48,dy*3.48).g;
 float sand=clamp(2.46*(grit-low),-.243,.231);
 vec3 colour=coat*(.851+.216*patina+stamp*.122+rim*.166+line*(roll?-.203:-.371)+sand);
 if(roll)colour*=vec3(.817,.879,.906);
 float edge=0.,drain=0.;
 if(span>=4.2){
  float ends=smoothstep(.13,.41,min(coord.x,span-coord.x));
  edge=ends*(1.-smoothstep(.0,.963,abs(coord.y-.258)));
  float channel=ends*(1.-smoothstep(.079-px.y,.106+px.y,abs(coord.y-.254)));
  float run=span/clamp(floor(span/9.+.5),1.,10.);
  // Each fall line ends at an actual mouth set into the inner parapet.
  vec2 at=vec2(mod(coord.x,run)-.5*run,coord.y-.235);
  float aa=max(px.x,px.y);
  float plate=trimBox(at,vec2(.212,.157),aa);
  drain=trimBox(at,vec2(.179,.124),aa);
  float grille=facadeStrip(at.x,.041,.016,px.x);
  colour*=1.+channel*(.089-.513*patina)-edge*(.132+.086*patina);
  colour=mix(colour,vec3(.218,.247,.256),plate);
  colour=mix(colour,vec3(.087,.113,.12)+.351*grille,drain);
 }
 // Low spots collect rain. Keep the grate open and the lap ridges proud.
 float level=.347*patina+.316*noise(coord*.686)+.287*noise(coord*.197+key)+.261*edge;
 float pond=smoothstep(.495,.714,level)*wet*wet*(1.-drain)*(1.-.52*line);
 vec2 bump=(tex.xy-.5)*.394+vec2(.273,-.24)*sand+vec2(.063*(rim-seamX),-.021-.071*seamY);
 n=normalize(n+(u*bump.x+v*bump.y)*(1.-.92*pond)*weight);
 float gloss=mix(.73-.21*wet,.149,pond);
 rough=mix(.74-.32*wet,gloss,weight);
 shine=.23*wet+.51*pond*weight;
 coat=mix(coat,colour*(1.-.132*wet-.163*pond),weight);
}

// Magnification of a wall photograph cannot supply new material detail.
// Preserve the image at its native scale, then restore local contrast and
// add metric cast-stone grain where the original is neutral and low-contrast.
void surveyRelief(sampler2D imageMap,sampler2DArray materials,vec3 p,vec2 st,
                  vec3 tag,vec3 photo,float dist,inout vec3 normal,
                  inout vec3 albedo,inout float rough){
 vec2 pixel=fwidth(st)*vec2(textureSize(imageMap,0));
 float sharp=(1.-smoothstep(.17,1.43,max(pixel.x,pixel.y)))*(1.-smoothstep(43.,92.,dist));
 vec3 side=normalize(vec3(normal.z,0.,-normal.x));
 vec2 metric=vec2(dot(p,side),p.y-floor(tag.b*255.+.5)*.5);
 vec2 dx=dFdx(metric),dy=dFdy(metric);
 if(sharp<.003)return;
 vec3 low=textureLod(imageMap,st,1.46).rgb;
 vec3 high=clamp(photo-low,vec3(-.119),vec3(.119));
 albedo=max(albedo+.641*sharp*high,vec3(.009));
 float neutral=1.-smoothstep(.078,.209,max(abs(photo.r-photo.b),abs(photo.g-photo.b)));
 float stone=neutral*smoothstep(.204,.579,photo.g)*(1.-smoothstep(.058,.116,length(high)));
 float layer=floor(tag.r*255.+.5);
 float pitch=2.6+floor(tag.g*255.+.5)*.01;
 vec2 coord=metric*vec2(.73,.82)+layer*.712;
 float detail=textureGrad(materials,vec3(coord,12.),dx*.76,dy*.76).g;
 float mean=textureGrad(materials,vec3(coord,12.),dx*4.8,dy*4.8).g;
 float grain=clamp(2.42*(detail-mean),-.24,.224);
 float width=1.27+.54*hash(vec2(layer,347.));
 vec2 footprint=max(abs(dx)+abs(dy),vec2(.0001));
 float joint=facadeStrip(metric.x,width,.011,footprint.x);
 joint=max(joint,facadeStrip(metric.y,pitch*.25,.012,footprint.y));
 float lip=facadeStrip(metric.y-.012,pitch*.25,.011,footprint.y);
 float factor=sharp*stone;
 albedo*=1.+grain*sharp*(.23+.72*stone)+factor*(lip*.21-joint*.39);
 rough=mix(rough,.694-grain*.3,factor);
 normal=normalize(normal+factor*(side*grain*.33+vec3(0.,.11*(lip-joint),0.)));
}
