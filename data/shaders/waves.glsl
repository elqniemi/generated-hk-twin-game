// A triangular noise cell gives both components of the surface slope
// and its signed height from three corner values. The same field drives
// broad wind patches and the ripples resolved in the compositor.
vec3 windFacet(vec2 p){
 vec2 cell=floor(p+(p.x+p.y)*.3660254);
 vec2 a=p-cell+(cell.x+cell.y)*.2113249;
 vec2 side=a.x>a.y?vec2(1.,0.):vec2(0.,1.);
 vec2 b=a-side+.2113249,c=a-.5773503;
 vec3 w=max(vec3(.0),.5-vec3(dot(a,a),dot(b,b),dot(c,c)));
 vec3 g=w*w*(vec3(hash(cell),hash(cell+side),hash(cell+1.))-.5);
 vec2 gradient=a*g.x+b*g.y+c*g.z;
 return vec3(gradient*3.42,dot(g,w)*11.42);
}

// Deep-water dispersion for a crossing harbour sea. xy is the slope,
// z is signed crest height, w is unresolved surface roughness. The first
// two phases and their amplitudes correspond to the displaced vertex grid.
vec4 harbourChop(vec2 p,float range,float elevation){
 float wind=.71+.438*cloud;
 float footprint=range*.00107/max(.08,abs(elevation));
 float aerial=smoothstep(43.,274.,eye.y);
 float offshore=smoothstep(54.,135.,range);
 if(quality==0){
  // Fast reuses the gradient of one current to bend all four phases.
  vec4 phase=vec4(.117,.337,-.936,2.439)*p.x+vec4(.254,-.126,1.379,1.159)*p.y
            -time*vec4(1.656,1.879,4.044,5.147);
  vec3 current=windFacet(mat2(.067,-.033,.026,.097)*p-time*vec2(.041,.059));
  float shear=.79*current.z;
  phase+=current.yxyx*vec4(7.7,9.3,36.1,-43.2);
  vec4 wave=cos(phase+shear*vec4(1.42,2.14,6.17,9.125));
  wave.zw*=1.-smoothstep(vec2(.73,.38),vec2(4.41,2.78),vec2(footprint));
  vec2 slope=vec2(dot(wave,vec4(.012,.017,-.022,.031)),dot(wave,vec4(.026,-.008,.026,.016)));
  // Once the short waves blur together, keep the slopes of the
  // larger gusts to avoid parallel ripples at the horizon.
  slope+=current.xy*(.863*smoothstep(.094,1.26,footprint));
  float gain=(1.-.77*aerial)*(1.-smoothstep(3.,16.,footprint));
  return vec4(-wind*slope,dot(wave,vec4(.214,.187,.136,.096)),.67*shear+.18*wave.z+.129*wave.w)*gain;
 }
 // The long waves spread into irregular packets as wind and current
 // vary across the harbour. The near mesh uses unwarped swell phases.
 vec2 flow=vec2(noise(p*.031+time*vec2(.052,-.014)),
                noise(p*.044-time*vec2(.024,.068)))-.5;
 vec2 q=p+flow*(8.4*offshore);
 const vec4 kx=vec4(.117,.337,-.536,1.036);
 const vec4 kz=vec4(.254,-.126,.671,.592);
 vec4 phase=kx*q.x+kz*q.y-time*vec4(1.656,1.879,2.902,3.421);
 phase.zw+=flow*5.16;
 vec4 crest=sin(phase);
 vec4 amplitude=vec4(.087,.049,.036,.024)*wind*(.849+flow.xyyx*vec4(.82,-.94,.72,-.65));
 vec4 fade=1.-smoothstep(vec4(3.21,2.89,1.58,.89),vec4(16.,13.,6.15,4.42),vec4(footprint));
 vec4 swell=amplitude*fade*cos(phase)*(1.+.263*crest);
 vec2 slope=-vec2(dot(swell,kx),dot(swell,kz));
 float height=dot(crest,fade*vec4(.29,.181,.227,.162));
 float grain=0.;
 if(footprint<3.12){
  // Shorter waves refract around the larger crests. Their directions
  // are deliberately incommensurate to avoid a regular interference grid.
  q+=vec2(crest.x+.46*crest.y,crest.z-.62*crest.w)*.764;
  const vec4 a=vec4(1.723,-1.537,3.169,1.31);
  const vec4 b=vec4(1.418,2.802,-2.16,6.382);
  vec4 ripple=q.x*a+q.y*b-time*vec4(4.679,5.599,6.133,7.994);
  vec4 chop=cos(ripple);
  vec4 shortFade=1.-smoothstep(vec4(.413,.236,.22,.11),vec4(3.12,2.15,1.42,.72),vec4(footprint));
  vec4 shortWave=vec4(.0131,.0093,.0069,.0038)*wind*shortFade*chop;
  slope-=vec2(dot(shortWave,a),dot(shortWave,b));
  height+=dot(shortFade*chop,vec4(.092,.074,.061,.053));
  if(quality>0&&footprint<.745){
   vec2 drift=time*vec2(.376,.701);
   float small=1.-smoothstep(.085,.745,footprint);
   vec2 detail=vec2(noise(q*3.94-drift),noise(q*5.19+drift.yx))-.5;
   slope+=detail*(.124*wind*small);
   grain=dot(detail,vec2(.507,.61))*small;
  }
 }
 if(quality>0&&offshore>.0){
  // Resolve short crosswind ripples into a broader lobe at low angles.
  // Never leave an isolated pair of periodic waves on the distant sea.
  vec2 drift=vec2(.143,-.081)*time;
  vec2 ripple=vec2(noise(q*.367-drift),noise(q*.491+drift.yx))-.5;
  float strength=offshore*(1.-smoothstep(6.,21.,footprint));
  slope+=ripple*(.097*strength);
  grain+=dot(ripple,vec2(.317,.223))*strength;
 }
 return vec4(slope*(1.-.73*aerial),height*(1.-.63*aerial),grain*(1.-.71*aerial));
}
