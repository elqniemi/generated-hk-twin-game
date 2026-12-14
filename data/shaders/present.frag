in vec2 tc;
out vec4 frag;
uniform sampler2D imageColour,depthTex;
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
 frag=vec4(c+grain,1.);
}
