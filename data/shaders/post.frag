in vec2 tc;
out vec4 frag;
uniform sampler2D scene,depthTex;
uniform mat4 vp;
uniform vec2 pixel;
uniform float rain,interior,fade;
uniform int lens;
float linearDepth(float d){return .075/(1.-d*(1.-.075/6400.));}
void main(){
 vec2 original=tc;
 vec2 uv=tc;
 if(lens==1){
  vec2 q=tc-.5;
  float frame=floor(time*25.);
  float row=floor(tc.y*360.);
  float dropout=smoothstep(.952,1.,noise(vec2(frame*.43,row*.021)));
  float tracking=mod(tc.y+time*.167,1.);
  uv+=q*(.15*dot(q,q)-.028);
  uv.x+=(hash(vec2(row,frame))-.5)*.0018+dropout*.011;
  uv.x+=.0045*exp(-abs(tracking-.033)*170.)*sin(row);
  uv.y=(floor(uv.y*480.)+.5)/480.;
  uv=clamp(uv,vec2(.0001),vec2(.9999));
 }
 #define tc uv
 vec4 raw=textureLod(scene,tc,0.);
 vec3 col=raw.rgb;
 float depth=texture(depthTex,tc).x,z=linearDepth(depth);
 if(quality>0&&z<120.){
  float occlusion=0.;
  float rnd=hash(gl_FragCoord.xy);
  vec2 dir=vec2(cos(rnd*6.28),sin(rnd*6.28));
  float radius=clamp(115./z,2.,18.);
  for(int i=0;i<8;i++){
   vec2 s=dir*pixel*radius*(float(i)+1.)*.125;
   float dz=z-linearDepth(texture(depthTex,tc+s).r);
   float dz2=z-linearDepth(texture(depthTex,tc-s).r);
   float a=clamp((abs(dz+dz2)-.009*z)*5.,0.,1.);
   occlusion+=a*step(.002,dz)*max(0.,1.-abs(dz)*.95);
   dir=mat2(-.737,.676,-.676,-.737)*dir;
  }
  col*=1.-.056*occlusion;
 }
 if(raw.a>.935&&z<4600.){
  vec3 p=pointAt(tc,depth);
  vec3 d=normalize(p);
  vec2 q=(p.xz+eye.xz);
  float amp=1.-smoothstep(85.,1600.,z);
  float w1=noise(q*vec2(.27,.98)+time*.35)-.5;
  float w2=noise(q*vec2(.46,2.51)-time*.61)-.5;
  float wave=(w1+w2*.63)*(.32+.68*amp);
  vec3 ray=reflect(d,normalize(vec3(.049*w1,1.,.094*wave)));
  vec4 h=vp*vec4(ray,0.);
  vec2 u=(h.xy/max(.01,h.w)+1.)*.5;
  float coverage=smoothstep(.01,.13,min(min(u.x,1.-u.x),min(u.y,1.-u.y)));
  vec3 spec=textureLod(scene,u,quality>0?1.15+abs(wave)*2.8:0.).rgb;
  float fres=pow(max(0.,1.-abs(d.y)),2.);
  col=mix(col,spec*vec3(.77,.85,.87),coverage*(.13+.48*fres));
  col*=.98+.24*wave;
 }else if(raw.a>.04&&z<320.){
  vec3 p=pointAt(tc,depth),d=normalize(p);
  vec2 q=(p.xz+eye.xz)*1.1;
  float rip=(noise(q*4.)-.5)*.014+(noise(q*1.5)-.5)*.026;
  vec3 r=reflect(d,normalize(vec3(rip,1.,rip*.6)));
  float hit=0.;vec3 ref=vec3(0.);
  if(quality>0){
   float ds=max(.06,z*.03),t=ds*(1.+hash(gl_FragCoord.xy));
   for(int i=0;i<31;i++){
    vec4 h=vp*vec4(p+t*r,1.);
    vec2 u=h.xy/h.w*.5+.5;
    if(min(u.x,u.y)<.001||max(u.x,u.y)>.999)break;
    float dz=h.w-linearDepth(texture(depthTex,u).r);
    if(dz>.015&&dz<max(.32,ds*2.2)){
     ref=textureLod(scene,u,clamp(log2(1.+.32*t),0.,3.2)).rgb;
     hit=smoothstep(.0,.09,min(min(u.x,1.-u.x),min(u.y,1.-u.y)));break;
    }
    t+=ds;ds*=1.14;
   }
  }
  vec2 mir=vec2(tc.x+rip*.15,clamp(1.-tc.y+rip,.0,1.));
  vec3 blur=textureLod(scene,mir,quality>0?3.:0.).rgb;
  ref=mix(blur,ref,hit);
  col=mix(col,ref,raw.a*(.46+.47*pow(1.-abs(d.y),3.)));
 }
 if(quality>0){
  vec3 bloom=max(vec3(0.),textureLod(scene,tc,2.).rgb-.78)*.32;
  bloom+=max(vec3(0.),textureLod(scene,tc,4.).rgb-.71)*.20;
  bloom+=max(vec3(0.),textureLod(scene,tc,6.).rgb-.59)*.153;
  col+=bloom;
 }
 if(rain>.0&&interior<.99){
  vec2 p=tc*vec2(131.,8.);
  p.x+=p.y*.9;p.y+=time*9.;
  float v=hash(floor(p));
  col+=vec3(.11,.14,.17)*smoothstep(.75,1.,v)*smoothstep(.91,1.,fract(p.x))*(1.-fract(p.y))*rain*(1.-interior);
 }
 col=max(col,vec3(.0));
 col=col*(1.07+.19*col)/(1.+.22*col+.14*col*col);
 col=mix(vec3(dot(col,vec3(.25,.68,.07))),col,1.035);
 col=(col-.36)*1.075+.36;
 vec2 v=tc-.5;
 col*=1.-.36*dot(v,v);
 col+=(hash(tc/pixel)-.5)*.013;
 if(lens==1){
  float frame=floor(time*25.);
  vec2 p=floor(original*vec2(728.,486.));
  float snow=hash(p+frame)-.5;
  vec2 offset=vec2(.0028+.00065*snow,0.);
  vec3 c1=texture(scene,tc-offset).rgb,c2=texture(scene,tc+offset).rgb;
  vec3 chroma=vec3(c1.r,col.g,c2.b);
  col=mix(col,chroma,.65);
  float l=dot(col,vec3(.299,.587,.114));
  col=mix(vec3(l),col,.76)*vec3(1.025,1.,.945);
  col=col*.87+vec3(.044,.045,.055);
  col*=.94+.06*sin(original.y*1526.);
  float row=hash(vec2(floor(p.y),frame));
  float tear=step(.992,row)*step(.66,noise(vec2(p.x*.018,frame+row)));
  col+=.081*snow+.026*(row-.5)+tear*(.18+snow);
  float scratch=step(.996,hash(vec2(p.x,floor(frame*.17))))*step(.745,noise(vec2(p.x,p.y*.053+frame)));
  col+=.29*scratch;
  vec2 b=abs((original-.5)*2.);
  col*=1.-smoothstep(.95,1.03,max(b.x,b.y)+.043*pow(b.x*b.y,3.));
 }
 frag=vec4(col*fade,1.);
}
