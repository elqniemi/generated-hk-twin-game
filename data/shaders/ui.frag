uniform float nearPlane;
in vec2 uv;
in vec2 screen;
flat in float guideDepth;
in vec4 C;
flat in int M;
uniform sampler2D letters,relief,destinations,depthTex;
out vec4 frag;
void main(){
 frag=C;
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
   float n=max(.075,nearPlane);
   float z=n/(1.-depth*(1.-n/6400.));
   frag.a*=1.-smoothstep(.147,.47,guideDepth-z);
  }
 }
}
