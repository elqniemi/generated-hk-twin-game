uniform vec3 eye;
uniform float nearPlane;
float cameraNear(){return max(.075,nearPlane);}
float viewDistance(float d){
 float n=cameraNear();
 return n/(1.-d*(1.-n/6400.));
}
uniform float time,day,wet,cloud,seed;
uniform mat4 invVP;
uniform int quality;
float hash(vec2 v){
 vec3 p=fract(vec3(v.xyx)*vec3(.1031,.1030,.0973));
 p+=dot(p,p.yzx+33.33);
 return fract((p.x+p.y)*p.z);
}
float noise(vec2 p){
 vec2 i=floor(p),f=fract(p);f=f*f*(3.-2.*f);
 return mix(mix(hash(i),hash(i+vec2(1,0)),f.x),mix(hash(i+vec2(0,1)),hash(i+1.),f.x),f.y);
}
uniform sampler2D dome;
uniform int weather;
vec3 airColor(){
 if(weather==0)return vec3(.234,.322,.456);
 if(weather==1)return vec3(.609,.710,.813);
 if(weather==2)return vec3(.082,.107,.177);
 if(weather==3)return vec3(.603,.647,.667);
 return vec3(.879,.661,.495);
}
vec3 sky(vec3 d){
 float facing=weather==4?.871:.224;
 float u=atan(d.x,-d.z)*.15915494+facing+sin(time*.012)*.019;
 float v=acos(clamp(d.y,0.,1.))*.63661977;
 vec3 photo=textureLod(dome,vec2(u,clamp(v,.001,.992)),0.).rgb;
 if(weather==0)photo=photo*vec3(.29,.443,.624)+vec3(.012,.026,.076);
 if(weather==1)photo=photo*vec3(.93,.989,1.03)+vec3(.025);
 if(weather==2)photo=photo*vec3(.13,.21,.36)+vec3(.008,.018,.062);
 if(weather==3)photo*=vec3(.71,.783,.824);
 if(weather==4)photo=photo*vec3(1.,.844,.763)+vec3(.044,.018,.012);
 return mix(airColor(),photo,smoothstep(-.044,.125,d.y));
}
vec3 pointAt(vec2 tc,float depth){
 vec4 p=invVP*vec4(tc*2.-1.,depth*2.-1.,1.);
 return p.xyz/p.w;
}

// The central 15 x 21 km use LandsD 2025 orthophotos on a fixed world grid.
// Keep explicit gradients independent of the page slot and apron. The
// derivatives of fract(tile) alone would create very coarse seams at joins.
uniform sampler2DArray district;
uniform int hasDistrict;
uniform vec2 region;
vec3 mapDetail(vec2 p,vec3 fallback){
 if(hasDistrict==0)return fallback;
 vec2 grid=(p+vec2(5000.,13000.))/vec2(3750.,3000.);
 vec2 cell=floor(grid);
 vec2 delta=abs(region-cell);
 vec2 pixel=grid*vec2(1500.,1200.)/vec2(1536.,1236.);
 vec2 dx=dFdx(pixel),dy=dFdy(pixel);
 if(max(delta.x,delta.y)>1.||any(lessThan(cell,vec2(0)))||any(greaterThan(cell,vec2(3,6))))return fallback;
 vec2 limit=min(grid,vec2(4,7)-grid)*vec2(3750,3000);
 float fade=smoothstep(0.,148.,min(limit.x,limit.y))*(1.-smoothstep(2200.,2920.,length(p-eye.xz)));
 if(fade<.0001)return fallback;
 float slot=dot(mod(cell,3.),vec2(1,3));
 vec2 uv=(fract(grid)*vec2(1500,1200)+18.)/vec2(1536.,1236.);
 vec3 observed=textureGrad(district,vec3(uv,slot),dx,dy).rgb;
 // Match luminance and chromaticity to the outer 20 m ortho mosaic.
 return mix(fallback,observed*vec3(1.16,1.19,1.204)+vec3(.056,.069,.045),fade);
}

// True orthophotos carry the roof colour and the large-scale pattern of
// rooftop plant. Use a restrained contribution so shadows, vegetation and
// adjoining façades in coarse imagery don't turn the whole roof dark.
vec3 roofOrtho(vec2 p,vec3 finish,sampler2D source){
 vec2 loc=(p+vec2(35000.,28000.))/vec2(64000.,48000.);
 vec3 photo=mapDetail(p,texture(source,loc).rgb);
 vec3 neutral=clamp(photo*vec3(1.12,1.01,1.)-vec3(.06,.099,.125),.09,.86);
 return mix(finish,neutral,.56);
}
