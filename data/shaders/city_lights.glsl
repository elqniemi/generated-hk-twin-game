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
