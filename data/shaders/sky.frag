in vec2 tc;out vec4 frag;
void main(){frag=vec4(sky(normalize(pointAt(tc,.99))),0.);}
