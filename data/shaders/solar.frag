flat in int surface;
in vec2 st;
uniform sampler2D crown;
void main(){
 if(surface==59||surface==19||surface==27||surface==32)discard;
 // The neon drum has two circular covers on a real shell. Rectangular
 // lettering and tubing sit on independent, solid sign trays.
 if(surface==107&&dot(st-.5,st-.5)>.25)discard;
 if(surface==34&&texture(crown,st).b<.35)discard;
}
