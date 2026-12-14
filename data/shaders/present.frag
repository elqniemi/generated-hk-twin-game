in vec2 tc;
out vec4 frag;
uniform sampler2D imageColour,depthTex;
uniform mat4 previousVP;
uniform vec3 deltaEye;
uniform float shutter;
// An optional camera shutter for recorded fast walks and tracking shots.
// Integrate along the shutter interval in linear light. Reject samples
// across a depth discontinuity so close railings do not smear the skyline.
vec3 exposure(vec3 center,vec2 span){
 float d=textureLod(depthTex,tc,0.).x;
 float z=viewDistance(d);
 vec4 before=previousVP*vec4(pointAt(tc,d)+deltaEye,1.);
 if(before.w<=0.)return center;
 vec2 move=(before.xy/before.w*.5+.5-tc)*shutter;
 float pixels=length(move*span);
 if(pixels<.63)return center;
 move*=min(1.,16./pixels);
 vec3 sum=center*center*1.5;
 float count=1.5;
 for(int i=-5;i<=5;i++){
  if(i==0)continue;
  float phase=float(i)/10.5;
  vec2 q=tc+move*phase;
  float z2=viewDistance(textureLod(depthTex,q,0.).x);
  float same=1.-smoothstep(.032,.19,abs(z-z2)/max(z,.21));
  float weight=same*(1.-phase*phase*1.13);
  vec3 c=textureLod(imageColour,q,0.).rgb;
  sum+=c*c*weight;
  count+=weight;
 }
 return mix(center,sqrt(max(sum/count,vec3(0.))),smoothstep(.63,1.9,pixels));
}
void main(){
 ivec2 p=ivec2(gl_FragCoord.xy),s=textureSize(imageColour,0)-1;
 vec3 c=texelFetch(imageColour,p,0).rgb;
 vec3 l=texelFetch(imageColour,max(ivec2(0),p-ivec2(1,0)),0).rgb;
 vec3 r=texelFetch(imageColour,min(s,p+ivec2(1,0)),0).rgb;
 vec3 b=texelFetch(imageColour,max(ivec2(0),p-ivec2(0,1)),0).rgb;
 vec3 t=texelFetch(imageColour,min(s,p+ivec2(0,1)),0).rgb;
 vec3 residual=c-(l+r+b+t)*.25;
 float edge=dot(abs(residual),vec3(.2,.7,.1));
 // Increase fine-detail recovery with the actual scale ratio. Keep
 // high contrast outlines and flat skies free of sharpening halos.
 float inputScale=float(textureSize(depthTex,0).y)/float(s.y+1);
 float gain=(quality==1?.39:.318)+.27*(1.-smoothstep(.48,1.,inputScale));
 float strength=gain*(1.-.76*smoothstep(.052,.185,edge));
 vec3 grain=vec3(hash(gl_FragCoord.xy)-.5)*.009;
 c+=clamp(residual*strength,vec3(-.028),vec3(.028));
 if(shutter>0.)c=exposure(c,vec2(s+1));
 frag=vec4(c+grain,1.);
}
