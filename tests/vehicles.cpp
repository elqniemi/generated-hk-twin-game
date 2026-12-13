#include "../src/exploration.hpp"
// Inspect the join between every neighbouring pair of modelled carriages
// along all directed branches. Offsets are measured in metres in world space.
int main(){
 Explore g;g.init();auto&rail=g.rail;
 int joins=0,large=0,failures=0;
 float worst=0,height=0,step=0;
 for(auto&line:rail.services){
  float maximum=0,offset=0;
  for(float t=20;t<line.path.back().s-34;t+=3.5f){
   auto p=coaches::Pose(line,t),q=coaches::Pose(line,t+22);
   vec3 delta=(p.p+p.axis*11.f)-(q.p-q.axis*11.f);
   float gap=length(delta);joins++;
   if(!std::isfinite(gap))failures++;
   if(gap>maximum){maximum=gap;offset=t;}
   height=max(height,abs(delta.y));
   if(gap>.009f)large++;
  }
  worst=max(worst,maximum);
  if(maximum>.3f)std::cerr<<line.branch<<" "<<line.direction<<" max seam "<<maximum<<" at "<<offset<<"\n";
  auto tr=line.state(line.offset+6.f,0);g.ride(tr);
  g.sit();
  if(!rail.seated||abs(rail.lateral)<1.f)failures++;
  g.sit();
  if(rail.seated||abs(rail.lateral)>.65f)failures++;
  g.player.yaw=rail.viewYaw;Controls c;c.fwd=1;
  for(int direction:{1,-1}){
   c.fwd=direction;
   for(int i=0;i<line.cars*90;i++){
    auto p=g.player.p;g.coach(c,.1f);
    step=max(step,distance(p,g.player.p));
    if(rail.currentCar<0||rail.currentCar>=line.cars||abs(rail.alongCar)>11.001f)failures++;
   }
   if(rail.currentCar!=(direction>0?line.cars-1:0)){
    std::cerr<<line.branch<<" gangway blocked at "<<rail.currentCar<<" of "<<line.cars<<"\n";failures++;
   }
  }
  g.reset();
 }
 std::cout<<joins<<" sampled carriage joins, over 9 mm "<<large<<", maximum "<<worst<<" m, max height mismatch "<<height<<" m, max walking step "<<step<<" m, "<<failures<<" failures\n";
 return failures>0||large>0||step>.38f;
}
