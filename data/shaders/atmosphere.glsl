// Maritime haze scatters the lamps around the harbour. Keep darker skies
// high on the hills and away from the core of the two urban shores.
float airDensity(float range,float elevation){
 // The moist layer over the harbour is shallow. Preserve detail through
 // the foreground and accumulate a denser blue veil on the back hills.
 float high=smoothstep(26.,395.,(elevation+eye.y)*.5);
 float back=smoothstep(2100.,6750.,range);
#ifdef FILM_MASTER
 // Reserve a small amount of contrast in the far foothills for the grade.
 // Near-street haze and all weather dynamics stay unchanged.
 float lens=1.-.31*smoothstep(1650.,7640.,range);
#else
 float lens=1.;
#endif
 if(weather==0)return mix(.00033,.000454,back)*(1.-.313*high)*lens;
 float k=weather==1?.000194:weather==2?.000368:weather==3?.000948:weather==5?.000477:.000335;
 return k*(1.-.236*high)*lens;
}
float harbourSky(){
 float range=length((eye.xz-vec2(1024.,2075.))*vec2(.72,1.));
 return (1.-smoothstep(2100.,12800.,range))*(1.-smoothstep(180.,1280.,eye.y));
}
vec3 airColor(){
 if(weather==0)return vec3(.234,.322,.456);
 if(weather==1)return vec3(.609,.710,.813);
 if(weather==2)return vec3(.082,.107,.177)+vec3(.124,.093,.069)*harbourSky();
 if(weather==3)return vec3(.603,.647,.667);
 if(weather==5)return vec3(.055,.078,.134)+vec3(.143,.118,.123)*harbourSky();
 return vec3(.879,.661,.495);
}

// Cool cloud tops and the last reflected daylight beneath the western
// cloud deck. Integrate the same low-angle tint into the city haze.
vec3 duskHorizon(vec3 d){
 float west=clamp(dot(d,vec3(-.92,0.,.39)),0.,1.);
 float halo=.348+.652*west*west;
 float angle=d.y+.006-.046*smoothstep(16.,472.,eye.y);
 return vec3(.175,.074,.029)*halo*exp(-abs(angle)*6.37);
}
vec3 sky(vec3 d){
 float facing=weather==4?.871:.224;
 float u=atan(d.x,-d.z)*.15915494+facing+sin(time*.012)*.019;
 float v=acos(clamp(d.y,0.,1.))*.63661977;
 vec3 photo=textureLod(dome,vec2(u,clamp(v,.001,.992)),0.).rgb;
 if(weather==0){
  float luminance=dot(photo,vec3(.26,.64,.1));
  float breaks=smoothstep(.355,.852,luminance);
  vec3 clouds=photo*vec3(.265,.393,.592)+vec3(.009,.025,.077);
  float veil=exp(-abs(d.y-.074)*4.37);
  clouds+=vec3(.111,.04,.034)*veil*breaks;
  return mix(airColor(),clouds,smoothstep(-.044,.151,d.y))+duskHorizon(d)*(.84+.67*breaks);
 }
 if(weather==1)photo=photo*vec3(.93,.989,1.03)+vec3(.025);
 if(weather==2){
  float city=harbourSky();
  photo=photo*vec3(.13,.21,.36)+vec3(.008,.018,.062);
  float veil=exp(-max(0.,d.y)*4.66)*city;
  photo=mix(photo,vec3(.074,.093,.142),.36*city)+vec3(.143,.108,.107)*veil;
  return mix(airColor(),photo,smoothstep(-.02,.244,d.y));
 }
 if(weather==5){
  // Low stratus catches a warmer, localized glow above the two shores.
  float city=harbourSky();
  vec3 clouds=photo*vec3(.105,.146,.209)+vec3(.005,.007,.025);
  clouds+=vec3(.126,.071,.065)*city*exp(-max(0.,d.y)*2.34);
  return mix(airColor(),clouds,smoothstep(.0,.32,d.y));
 }
 if(weather==3)photo*=vec3(.71,.783,.824);
 if(weather==4)photo=photo*vec3(1.,.844,.763)+vec3(.044,.018,.012);
 return mix(airColor(),photo,smoothstep(-.044,.125,d.y));
}
