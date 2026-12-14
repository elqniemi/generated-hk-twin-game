in vec2 tc;
out vec4 frag;
uniform sampler2D scene;
uniform float threshold;
uniform vec2 pixel;
vec3 contribution(vec2 offset){
 vec3 c=textureLod(scene,tc+offset*pixel,0.).rgb;
 vec3 light=c*c;
 float peak=max(light.r,max(light.g,light.b));
 // A soft knee keeps small highlights steady during subpixel motion.
 float knee=clamp(peak-threshold+.2,0.,.4);
 float over=max(knee*knee*1.25,peak-threshold);
 return light*(over/(max(.001,peak)*(1.+.104*peak)));
}
void main(){
 vec2 d=vec2(.5,.5);
 vec3 light=contribution(d)+contribution(-d)+contribution(vec2(d.x,-d.y))+contribution(vec2(-d.x,d.y));
 frag=vec4(.25*light,1.);
}
