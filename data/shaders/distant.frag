in vec2 tc;
out vec4 frag;
uniform sampler2D backdrop,rangeMap;
uniform mat4 remote;
uniform vec3 parallax;
uniform float offsetW;
const float eps=.075/6400.;
void main(){
 vec4 ray=remote*vec4(tc*2.-1.,1.,1.);
 vec2 uv=ray.xy/ray.w*.5+.5;
 // First solve for the distance on the current ray, then sample the
 // parallax-corrected colour and range. Project back into camera depth
 // so that ground, water, building and guide-marker tests remain valid.
 float d=texture(rangeMap,uv).r;
 float t=max(.01,(.075/(1.-d*(1.-eps))-offsetW)/ray.w);
 vec2 corrected=(ray.xy*t+parallax.xy)/max(.01,ray.w*t+offsetW)*.5+.5;
 d=texture(rangeMap,corrected).r;
 if(d>=1.){
  frag=vec4(sky(normalize(pointAt(tc,.99))),0.);
  gl_FragDepth=1.;
 }else{
  float z=max(.075,(.075/(1.-d*(1.-eps))-offsetW)/ray.w);
  gl_FragDepth=clamp((1.-.075/z)/(1.-eps),0.,1.);
  frag=vec4(texture(backdrop,corrected).rgb,0.);
 }
}
