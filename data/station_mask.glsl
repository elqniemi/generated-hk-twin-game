// Occupied public floor volumes in the exterior building layer.
uniform sampler2DArray stationMask;
uniform vec3 stationOrigin;
uniform int hasStationMask;
bool inStation(vec3 p){
 vec3 q=p-stationOrigin;
 if(q.y<=0.||q.y>=16.||min(q.x,q.z)<0.||max(q.x,q.z)>=96.)return false;
 vec4 layer=textureLod(stationMask,vec3(q.xz/96.,0.),0.)*(255./16.);
 return (layer.x<=q.y&&q.y<layer.y)||(layer.z<=q.y&&q.y<layer.w);
}
