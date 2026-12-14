out vec4 frag;
uniform sampler2D scene,history;
uniform float elapsed,lod;
void main(){
 // A wide, slightly low metering pattern follows the street ahead.
 // Average in log space and limit the influence of a single neon sign.
 float total=0.,weight=0.;
 for(int y=0;y<5;y++)for(int x=0;x<7;x++){
  vec2 offset=vec2(float(x)-3.,float(y)-2.)*vec2(.132,.169);
  float w=1.17-2.37*dot(offset,offset);
  vec3 c=textureLod(scene,vec2(.5,.464)+offset,lod).rgb;
  float l=clamp(dot(c,vec3(.243,.682,.075)),.036,.67);
  total+=w*log2(l);weight+=w;
 }
 float mean=exp2(total/weight);
 float target=1.-smoothstep(.096,.287,mean);
 // Two byte fixed point prevents adaptation getting stuck a visible
 // fraction of a stop short of the target at high refresh rates.
 float old=dot(texelFetch(history,ivec2(0),0).rg,vec2(256.,1.))/257.;
 float rate=target>old?1.84:5.72;
 float a=elapsed<0.?target:mix(old,target,1.-exp(-rate*elapsed));
 float code=floor(a*65535.+.5);
 frag=vec4(floor(code/256.),mod(code,256.),0.,255.)/255.;
}
