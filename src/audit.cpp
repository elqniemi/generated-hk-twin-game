#include "navigation.hpp"
int main(){
 db.init();int good=0,on=0,access=0;
 for(int i=0;i<int(db.stations.size());i++){
  Metro m;m.load(i,false);
  auto p=m.s.platform;auto h=floorAt(m,p);
  WalkGraph graph(m);auto path=graph.exit(m,p);
  int fail=0,total=0;
  for(int j=1;j<int(path.points.size());j++){
   vec3 a=path.points[j-1],b=path.points[j];int n=1+int(length(b-a)/.45f);
   for(int k=0;k<=n;k++){if(floorAt(m,mix(a,b,float(k)/n)).mode<0)fail++;total++;}
  }
  bool floor=false;for(auto f:m.floors)if(abs(f->p.front().y-p.y)<.2f&&contains(*f,p))floor=true;
  if(floor)on++;if(path.length>0)access++;if(h.mode>=0)good++;
  std::cout<<m.s.code<<" "<<floor<<" "<<(h.mode>=0)<<" "<<int(path.length)<<" "<<path.lifts<<" "<<fail<<"/"<<total<<" "<<path.goal<<std::endl;
 }
 std::cout<<"supported "<<good<<" floor "<<on<<" routes "<<access<<std::endl;
 return good!=98;
}
