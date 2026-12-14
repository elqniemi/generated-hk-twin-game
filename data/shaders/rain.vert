// Fixed world-space drops. Only the volume edges wrap as the lens moves.
// A short strip approximates each trajectory over a finite shutter time.
uniform float rain,day,time,nearFade,seed,alphaScale;
uniform vec3 eye,lightCenter;
uniform vec3 rainFront;
uniform vec2 viewport;
uniform mat4 vp,zenithVP;
uniform sampler2DShadow zenithDepth;
uniform sampler3D probeField;
uniform vec3 volumeOrigin,volumeScale;
out vec2 st;
out vec4 tint;
vec3 particle(float ordinal){
 vec3 v=fract(ordinal*vec3(.10319,.10302,.09737));
 v+=dot(v,v.yzx+33.33);
 return fract((v.xxy+v.yzz)*v.zyx);
}
void main(){
 float id=float(gl_VertexID/6)+seed;
 int k=gl_VertexID%6;
 vec3 q=particle(id+4.23),s=particle(id+.7313);
 float wind=.69+.31*sin(.81*time);
 vec3 speed=vec3((1.78+.61*wind)*rain,-(5.3+4.2*s.y),rain*(-.87-.61*wind));
 vec3 size=vec3(29.,18.,29.);
 vec3 p=mod((q-.5)*size+time*vec3(2.2*rain,speed.y,speed.z)+vec3(.39*sin(time*.81),0.,0.)-eye+size*.5,size)-size*.5;
 float len=length(p);
 float strength=smoothstep(nearFade,nearFade+1.4,len)*(1.-smoothstep(8.7,14.,len));
 strength*=1.-smoothstep(6.7,9.,abs(p.y));
 // A shop window still looks onto the rainy street. Keep both ends of
 // each streak on the public side, even when the wind blows inward.
 float shutter=.014+.023*s.z;
 vec2 tail=p.xz-speed.xz*shutter;
 float outside=min(dot(p.xz,rainFront.xy),dot(tail,rainFront.xy))+rainFront.z;
 strength*=smoothstep(.01,.12,outside);
 vec4 a=vp*vec4(p,1.);
 if(a.w<.14||strength<.001||any(greaterThan(abs(a.xy),vec2(a.w+.87)))){
  gl_Position=vec4(0.,0.,-2.,1.);st=vec2(0.);tint=vec4(0.);return;
 }
 vec3 overhead=(zenithVP*vec4(p+eye-lightCenter,1.)).xyz*.5+.5;
 // Vertex sampling already uses the base level. Explicit LOD on a shadow
 // sampler can lower to an invalid SampleCmp instruction in D3D11 ANGLE.
 strength*=texture(zenithDepth,vec3(overhead.xy,overhead.z-.000071));
 vec4 b=vp*vec4(p-speed*shutter,1.);
 vec2 direction=(b.xy/max(.01,b.w)-a.xy/a.w)*viewport;
 vec2 across=vec2(direction.y,-direction.x)/max(.001,length(direction));
 st=vec2(k==0||k==3||k==5?-1.:1.,k==2||k==4||k==5?1.:0.);
 vec4 pos=mix(a,b,st.y);
 pos.xy+=across*st.x*pos.w*(1.09+.63*s.z)/viewport;
 gl_Position=pos;
 vec3 reflected=mix(vec3(.41,.541,.72),vec3(.793,.862,.974),day);
 // Individual drops scatter the light of nearby windows and lamps.
 // There is no second CPU rain simulation or screen-attached streak map.
 vec3 uvw=(eye+p-volumeOrigin)*volumeScale;
 vec3 edge=min(uvw,1.-uvw);
 if(day<.57&&min(edge.x,min(edge.y,edge.z))>.02){
  float depth=float(textureSize(probeField,0).z);
  uvw.y=min(uvw.y*(depth-1.),depth-1.5)/depth;
  vec4 light=textureLod(probeField,uvw.xzy,0.);
  reflected+=light.rgb*1.41;
 }
 tint=vec4(reflected,strength*alphaScale*(.075+.28*s.x*s.x)*(.42+rain*.58));
}
