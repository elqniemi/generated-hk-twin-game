in vec2 uv;
in vec4 C;
flat in int M;
uniform sampler2D letters,relief,destinations;
out vec4 frag;
void main(){
 frag=C;
 if(M==68)frag.rgb=texture(destinations,uv).rgb;
 if(M==67)frag.rgb=texture(relief,uv).rgb;
 if(M==65)frag.a*=texture(letters,uv).r;
 if(M==66){float r=length(uv*2.-1.);frag.a*=1.-smoothstep(1.-fwidth(r),1.,r);}
}
