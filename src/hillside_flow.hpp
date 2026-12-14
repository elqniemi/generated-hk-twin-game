#pragma once
namespace hillside {
// Follow the public turns between the machines. Positions are in the
// existing pedestrian survey frame. No street crossing becomes a bridge.
inline void Line::schedule(int sign){
 int previous=0;
 int slot=sign<0;
 double ready=4.37;
 for(int n=slot?last:first;n>=first&&n<=last;n+=sign){
  auto&m=unit(n);
  if(m.hollywood()&&n!=(slot?9:8))continue;
  if(!previous){
   m.board[slot]=m.align(ready,sign);
   previous=n;continue;
  }
  auto&prior=unit(previous);
  auto&walk=transfers[slot].emplace_back();
  auto&from=slot?m:prior;
  auto&to=slot?prior:m;
  // Leave the comb walking straight, even at a ninety-degree turn.
  float x=.277f*sign;
  vector<vec3> path{from.point(from.run,x),from.point(from.run+.62f,x)};
  auto turns=[&](std::initializer_list<vec3> points){path.insert(path.end(),points);};
  auto road=[&](vec3 p){return at(p,db.ground(p)+streets::top(streets::Map::coverage(p)));};
  switch(from.number){
   case 6:turns({{-1094.239f,31.972f,4023.077f},{-1097.973f,31.972f,4025.44f},
                 {-1097.745f,31.972f,4028.664f},{-1097.158f,31.972f,4045.818f}});break;
   case 7:turns({{-1102.072f,42.207f,4088.602f},{-1104.485f,42.207f,4090.665f},
                 {-1109.973f,42.207f,4093.925f},{-1142.90f,42.207f,4080.09f},to.point(-1.9f,x)});break;
   case 8:case 9:turns({road(from.point(from.run+1.47f,x)),road(to.point(-1.58f,x))});break;
   case 11:turns({road(from.point(from.run+1.48f,x)),road({-1184.705f,0,4123.265f}),
                  road({-1187.088f,0,4125.894f}),road(to.point(-1.64f,x))});break;
   case 13:turns({road(from.point(from.run+1.63f,x)),road({-1226.301f,0,4171.234f}),
                  road({-1229.549f,0,4173.728f}),road(to.point(-1.68f,x))});break;
   case 14:turns({{-1247.406f,67,4194.688f},{-1248.774f,67,4193.371f},
                  {-1241.955f,67,4186.196f},{-1243.264f,67,4184.886f}});break;
   case 15:turns({{-1258.274f,73.4f,4201.784f},{-1263.618f,73.7f,4208.292f},
                  {-1264.676f,73.7f,4212.049f},{-1285.208f,75.841f,4233.269f}});break;
   case 18:turns({road(from.point(from.run+1.85f,x)),road({-1350.774f,0,4296.775f}),
                  road({-1351.524f,0,4297.547f}),road({-1354.964f,0,4301.088f}),road(to.point(-1.43f,x))});break;
   case 19:turns({{-1403.955f,108.249f,4308.169f}});break;
   case 21:turns({{-1432.853f,124.178f,4363.213f},{-1419.941f,124.178f,4375.384f},
                  {-1407.662f,124.178f,4382.67f}});break;
  }
  turns({to.point(-.62f,x),to.point(0,x)});
  if(slot)std::reverse(path.begin(),path.end());
  // Bring intermediate heights down onto the local street, retaining
  // the fitted entry ramps. All upper connections already have surveyed
  // heights, including the inclined walk over Caine Road.
  bool ground=from.hollywood()||from.number==11||from.number==13||from.number==18;
  for(size_t j=0;j<path.size();j++){
   auto p=path[j];
   if(ground&&j>=3&&j+2<path.size()){
    auto a=path[j-1];int count=int(ceil(dist(a,p)/.4f));
    for(int k=1;k<count;k++)walk.add(road(mix(a,p,float(k)/count)));
   }
   walk.add(p);
  }
  walk.depart=prior.board[slot]+prior.run/prior.speed;
  m.board[slot]=m.align(walk.depart+walk.length/1.26f,sign);
  walk.duration=m.board[slot]-walk.depart;
  previous=n;
 }
}
}
