flat in int surface;
in vec2 st;
uniform sampler2D crown;
void main(){
 if(surface==59||surface==19||surface==27||surface==32)discard;
 if(surface==34&&texture(crown,st).b<.35)discard;
}
