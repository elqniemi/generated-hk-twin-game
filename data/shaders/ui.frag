uniform float nearPlane;
in vec2 uv;
in vec2 screen;
flat in float guideDepth;
in vec4 C;
flat in int M;
uniform vec2 extent;
uniform sampler2D atlasMap,letters,relief,destinations,depthTex;
out vec4 frag;
void main(){
 frag=C;
 if(guideDepth<-.5){
  // The moving compass uses the same vector mesh as the full map.
  vec2 delta=screen*extent-vec2(128.,guideDepth<-1.5?extent.y-128.:132.);
  if(dot(delta,delta)>97.*97.)discard;
 }
 if(M==70){frag=vec4(texture(atlasMap,uv).rgb,1.);return;}
 if(M==69){
  vec3 base=texture(atlasMap,uv).rgb;
  vec2 metres=uv*vec2(64000.,48000.);
  vec2 pitch=max(fwidth(metres),vec2(.0001));
  float scale=exp2(floor(log2(max(.01,pitch.x)*245.)));
  vec2 d=abs(fract(metres/scale-.5)-.5)*scale/pitch;
  float grid=1.-smoothstep(.15,.83,min(d.x,d.y));
  float tick=1.-smoothstep(.2,4.1,max(d.x,d.y));
  float near=1.-smoothstep(2.,6.,pitch.x);
  float water=smoothstep(.03,.065,base.b-base.g)*(1.-smoothstep(.029,.105,base.r));
  vec3 neutral=mix(vec3(.067,.126,.177),vec3(.044,.144,.158),clamp((base.g-base.r-.067)*12.,0.,1.));
  neutral=mix(neutral,vec3(.027,.096,.155),water);
  base=mix(base,neutral,near*.86);
  frag.rgb=base*(1.-.19*dot(screen-.5,screen-.5))+(grid*.029+tick*.072)*vec3(.54,.86,1.);
 }

 if(M==68)frag.rgb=texture(destinations,uv).rgb;
 if(M==67)frag.rgb=texture(relief,uv).rgb;
 if(M==65){
  float d=texture(letters,uv).r;
  float width=clamp(fwidth(d)*.59,.039,.293);
  frag.a*=smoothstep(.475-width,.475+width,d);
 }
 if(M==66){
  float r=length(uv*2.-1.);frag.a*=1.-smoothstep(1.-fwidth(r),1.,r);
  if(guideDepth>0.){
   // A transfer can double back beneath the player's feet. Hide the
   // markers behind a wall or on a different storey, including at stairs.
   float depth=textureLod(depthTex,screen,0.).x;
   float n=nearPlane>0.?nearPlane:.075;
   float z=n/((1.-depth)+depth*(n/cameraFar));
   frag.a*=1.-smoothstep(.147,.47,guideDepth-z);
  }
 }
}
