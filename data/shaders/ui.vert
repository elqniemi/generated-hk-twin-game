layout(location=0) in vec3 position;
layout(location=1) in vec2 uv0;
layout(location=3) in vec4 color;
layout(location=4) in float opacity;
uniform vec2 extent;
out vec2 uv;
out vec2 screen;
flat out float guideDepth;
out vec4 C;
flat out int M;
void main(){
 vec2 p=position.xy/extent;
 screen=vec2(p.x,1.-p.y);
 guideDepth=position.z;
 gl_Position=vec4(p.x*2.-1.,1.-p.y*2.,0.,1.);
 uv=uv0;C=vec4(color.rgb,opacity);M=int(color.a*255.+.5);
}
