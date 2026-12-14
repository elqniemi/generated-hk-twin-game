in vec2 tc;
out vec4 frag;
uniform sampler2D source;
uniform int lens;
uniform vec2 size,readout;

float luma(vec3 x){return dot(x,vec3(.2126,.7152,.0722));}
vec3 glass(vec2 p,vec2 shift){
 vec3 c=texture(source,p).rgb;
 c.r=texture(source,p+shift).r;
 c.b=texture(source,p-shift).b;
 return c;
}
vec3 bodyCamera(vec2 q,float radius){
 // A short, fixed-focus action lens. Rectilinear input is resampled
 // radially, with a small readout delay from the top row to the last.
 vec2 p=q*(.787+.2*radius)+.5;
 p+=readout*q.y;
 vec3 c=glass(p,q*radius*2.35/size);
 vec3 mean=(texture(source,p+vec2(1.,0.)/size).rgb+texture(source,p-vec2(1.,0.)/size).rgb
           +texture(source,p+vec2(0.,1.)/size).rgb+texture(source,p-vec2(0.,1.)/size).rgb)*.25;
 c+=clamp((c-mean)*.48,-.043,.043);
 float l=luma(c);
 c=mix(vec3(l),c,.86)*vec3(.972,1.016,1.044);
 c=c*(1.09-.065*c)+vec3(.013,.014,.017);
 float frame=floor(time*30.);
 float grain=hash(floor(tc*size)+frame*1.683)-.5;
 c+=grain*mix(.055,.014,day)*(1.-smoothstep(.15,.83,l));
 return c*(1.-.33*radius*radius);
}
vec3 negative(vec2 q,float radius){
 // Tiny frame-registration errors and density variation belong to a
 // single exposure. No scan lines or video dropouts on film.
 float frame=floor(time*24.);
 vec2 weave=vec2(hash(vec2(frame,17.)),hash(vec2(frame,99.)))-.5;
 vec2 p=.5+q*(.993+.004*radius)+weave*.72/size;
 vec3 c=glass(p,q*radius*.92/size);
 // Red-sensitive layers collect a little light scattered back through
 // the film base around bright edges. Keep this after temporal resolve.
 vec2 px=vec2(1.45*max(1.,size.y/810.))/size;
 vec3 bleed=max(texture(source,p+px).rgb-.71,0.)+max(texture(source,p-px).rgb-.71,0.)
           +max(texture(source,p+vec2(px.x,-px.y)).rgb-.71,0.)
           +max(texture(source,p+vec2(-px.x,px.y)).rgb-.71,0.);
 c+=vec3(.132,.049,.016)*luma(bleed)*(1.-luma(c));
 vec3 dye=mat3(1.034,.012,.008, .041,.976,.027, -.014,.006,.88)*c;
 float l=luma(c);
 // Restrained print toe, warm cream highlights and cooler unlit areas.
 vec3 shade=mix(vec3(.027,.032,.042),vec3(.019,.011,-.008),smoothstep(.1,.84,l));
 c=shade+dye*(.83+.41*dye-.282*dye*dye);
 c=mix(vec3(luma(c)),c,.91);
 c*=1.-.188*radius;
 vec2 grainPos=tc*size/max(1.,size.y/1000.);
 float grain=hash(floor(grainPos)+frame*2.125)+hash(floor(grainPos*.823)+frame*.716)-1.;
 c+=grain*(.019+.026*sin(clamp(l,0.,1.)*3.14159))+.006*weave.x;
 return c;
}
void main(){
 vec2 q=tc-.5;
 float radius=4.*dot(q*size,q*size)/dot(size,size);
 vec3 developed=lens==2?bodyCamera(q,radius):negative(q,radius);
 frag=vec4(onLens(source,tc,size,developed,lens==2?1.:.76),1.);
}
