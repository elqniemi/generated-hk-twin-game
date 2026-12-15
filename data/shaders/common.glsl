uniform vec3 eye;
uniform float nearPlane;
float cameraNear(){return nearPlane>0.?nearPlane:.075;}
float viewDistance(float d){
 float n=cameraNear();
 return n/((1.-d)+d*(n/cameraFar));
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

vec3 pointAt(vec2 tc,float depth){
 vec4 p=invVP*vec4(tc*2.-1.,depth*2.-1.,1.);
 return p.xyz/p.w;
}
