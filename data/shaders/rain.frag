in vec2 st;
in vec4 tint;
out vec4 frag;
void main(){
 float peak=1.-abs(st.x);
 float trail=smoothstep(.0,.13,st.y)*(1.-smoothstep(.19,1.,st.y));
 frag=vec4(tint.rgb,tint.a*peak*trail);
}
