out vec2 tc;
void main(){
 tc=vec2((gl_VertexID<<1)&2,gl_VertexID&2);
 gl_Position=vec4(tc*2.-1.,1.,1.);
}
