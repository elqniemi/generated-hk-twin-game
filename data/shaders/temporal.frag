in vec2 tc;
out vec4 frag;
uniform sampler2D nowColour,previous,depthTex;
uniform mat4 previousVP;
uniform vec3 deltaEye;
uniform int reuse,stillSample;
vec3 encode(vec3 c){
 return vec3(.25*c.r+.5*c.g+.25*c.b,.5*(c.r-c.b),.5*c.g-.25*(c.r+c.b));
}
vec3 decode(vec3 c){return vec3(c.x+c.y-c.z,c.x+c.z,c.x-c.y-c.z);}
void main(){
 ivec2 pixel=ivec2(gl_FragCoord.xy),limit=textureSize(nowColour,0)-1;
 vec3 centre=texelFetch(nowColour,pixel,0).rgb;
 float d=textureLod(depthTex,tc,0.).x;
 vec3 ray=pointAt(tc,d);
 float viewZ=.075/(1.-d*(1.-.075/6400.));
 // Store log depth alongside the presentation colour, even on WebGL
 // implementations without floating point colour attachments.
 float packedZ=log2(1.+viewZ)/13.;
 frag=vec4(centre,packedZ);
 if(reuse==0)return;
 if(stillSample>0){
  vec3 history=texelFetch(previous,pixel,0).rgb;
  frag.rgb=mix(history,centre,1./float(stillSample));
  return;
 }
 vec4 q=previousVP*vec4(ray+deltaEye,1.);
 if(q.w<.075)return;
 vec2 old=.5+.5*q.xy/q.w;
 if(min(old.x,old.y)<.001||max(old.x,old.y)>.999)return;
 vec4 before=textureLod(previous,old,0.);
 float error=abs(log2(1.+q.w)-before.a*13.);
 float hold=1.-smoothstep(.067,.212,error);
 if(hold<=0.)return;
 // Clip reprojected colour to the luminance and chroma neighbourhood.
 // This limits trails from passengers, train doors and animated water
 // which are not part of the static-world camera transform.
 vec3 c=encode(centre),lo=c,hi=c,sum=c,second=c*c;
 for(int y=-1;y<=1;y++)for(int x=-1;x<=1;x++){
  if(x==0&&y==0)continue;
  vec3 v=encode(texelFetch(nowColour,clamp(pixel+ivec2(x,y),ivec2(0),limit),0).rgb);
  lo=min(lo,v);hi=max(hi,v);sum+=v;second+=v*v;
 }
 vec3 mean=sum/9.,sigma=sqrt(max(vec3(.0),second/9.-mean*mean));
 vec3 radius=sigma*1.52+vec3(.009,.005,.005);
 lo=max(lo-.006,mean-radius);hi=min(hi+.006,mean+radius);
 vec3 h=encode(before.rgb);
 float difference=abs(h.x-c.x);
 float speed=length((old-tc)*vec2(limit+1));
 float weight=mix(.861,.65,smoothstep(.22,26.,speed));
 weight*=1.-.69*smoothstep(.08,.31,difference-.98*sigma.x);
 vec3 clipped=clamp(h,min(lo,c),max(hi,c));
 frag.rgb=mix(centre,decode(clipped),weight*hold);
}
