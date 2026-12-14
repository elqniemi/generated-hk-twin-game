#pragma once
// Some floor polygons place the outside address point on the concourse
// datum. Use a route directly on that opening to recover the actual level,
// but only at surveyed outliers with no nearby path on the recorded level.
namespace arrival {
inline void level(Feature&marker,const vector<const Feature*>&paths){
 auto p=marker.p.front();float h=p.y,best=.56f,original=1e6f;
 for(auto path:paths)for(auto q:path->p){
  float d=dist(q,p);
  original=min(original,distance(q,p));
  if(d<best){best=d;h=q.y;}
 }
 if(original<=1.35f||abs(h-p.y)<1.36f)return;
 for(auto&q:marker.p)q.y+=h-p.y;
 if(marker.k==17)marker.sub=h-db.ground(p)<-2.9f?4:1;
}
inline void join(const Station&s,vector<Feature>&seams,vector<const Feature*>&paths,
                 const vector<Threshold>&doors,const vector<const Feature*>&floors){
 if(paths.empty())return;
 auto append=[&](vec3 a,vec3 b){
  auto&c=seams.emplace_back(*paths.front());
  c.k=12;c.sub=1;c.name="Concourse";c.flags=2;c.p={a,b};
 };
 // The two independently surveyed sides of these ticket halls stop
 // short of one another. Keep the existing vertices and add only the
 // missing same-height segment, verifying the intervening floor.
 auto seam=[&](vec3 a,vec3 b){
  bool fa=false,fb=false;
  for(auto f:paths)for(auto p:f->p){
   if(distance(a,p)<.01f)a=p,fa=true;
   if(distance(b,p)<.01f)b=p,fb=true;
  }
  if(!fa||!fb)return;
  for(int j=0;j<=32;j++){
   auto pt=mix(a,b,j/32.f);bool supported=false;
   for(auto f:floors)if(abs(f->p[0].y-a.y)<.2f&&contains(*f,pt)){supported=true;break;}
   if(!supported)return;
  }
  append(a,b);
 };
 // Exit E at Kwai Hing opens on LandsD footbridge 120020780.
 // The next pedestrian vertex on the station side is 25.8 m away.
 if(s.code=="KWH")for(auto&t:doors)if(t.label=="E")
  append(t.p,{-3412.918f,15.565f,-4849.256f});
 if(s.code=="CEN")seam({-711.614f,-1.32f,4051.422f},{-711.149f,-1.32f,4051.080f});
 if(s.code=="JOR")seam({732.673f,1.1f,1507.975f},{731.404f,1.1f,1508.063f});
 for(auto&t:doors){
  vec3 q{};float least=1e6f;
  for(auto f:paths)for(auto p:f->p){
   float d=distance(t.p,p)+abs(t.p.y-p.y)*2;
   if(d<least)q=p,least=d;
  }
  if(least<2.1f||least>11.f||abs(q.y-t.p.y)>.2f)continue;
  if(s.code=="WAC"&&t.label=="B1")append(t.p,q);
 }
 for(auto&c:seams)paths.push_back(&c);
}

// Resolve each outside opening once for the concourse, façade cut-outs
// and walker reservations. Link fitting consults the walkway network, so
// its own construction requests the unfinished threshold geometry.
inline vector<Threshold> openings(int station,vector<Feature>&plan,
 const vector<const Feature*>&entries,const vector<const Feature*>&floors,
 const vector<const Feature*>&links,const vector<const Feature*>&ramps,
 size_t* preferred=nullptr){
 for(auto&f:plan)if(f.k==10&&f.sub==1)level(f,links);
 auto doors=publicThresholds(entries,floors,links,ramps);
 // These normals point back into the measured concourse. Position the
 // apron on the opposite side of the same surveyed opening.
 const auto&code=db.stations.at(station).code;
 for(auto&t:doors)if((code=="NAC"&&t.label=="A1"&&t.n.x<0)||
   (code=="JOR"&&t.label=="C2")||(code=="POA"&&t.label=="C")||
   (code=="SHW"&&t.label=="E5")||(code=="WCH"&&t.label=="A1")){
  t.n=-t.n;t.r=-t.r;t.ground=db.ground(t.p+t.n*t.run)+.065f;
 }
 // At Central J3 the mapped shell extends past the surveyed head of
 // the stairs. Carry the walkable apron across that edge and its kerb
 // so a straight approach from the tactile paving reaches the opening.
 if(code=="CEN")for(auto&t:doors)if(t.label=="J3"){
  t.run=max(t.run,2.26f);
  t.ground=db.ground(t.p+t.n*t.run)+.065f;
 }
 // The front marker is only one channel across the full, shared
 // Bonham Road stair. Multiple parallel runs in the survey define its width.
 if(code=="SYP"){
  for(auto f:entries)if(exitCode(f->name)=="C"&&dist(f->p.front(),{-2188.044f,0,3823.741f})<.12f){
   auto t=measureEntry(*f,floors,links,ramps);
   doors.erase(std::remove_if(doors.begin(),doors.end(),[&](const auto&u){return dist(u.p,t.p)<.81f;}),doors.end());
   if(t.n.z<0){t.n=-t.n;t.r=-t.r;}
   t.p=f->p[0];t.width=16.48f;t.run=4.63f;
   t.ground=db.ground(t.p+t.n*t.run)+.092f;
   t.depth=0;t.flight=nullptr;t.shaftWidth=0;
   auto place=std::find_if(doors.begin(),doors.end(),[](auto&u){return u.label=="C";});
   doors.insert(place,t);break;
  }
 }
 if(preferred)*preferred=doors.size();
 for(auto&f:db.access.load({station,0})){
  auto label=exitCode(f.name);bool extra=f.flags&0x8000;
  if(extra){
   if(!(f.flags&255))level(f,links);
   if(label=="MTR"||label=="EXIT"||std::any_of(doors.begin(),doors.end(),[&](const auto&u){
    return u.label==label||distance(u.p,f.p[0])<.82f;
   }))continue;
  }
  doors.erase(std::remove_if(doors.begin(),doors.end(),[&](const auto&u){
   return distance(u.p,f.p[0])<.8f;
  }),doors.end());
  if(db.stations.at(station).code=="KWH"&&label=="E"){
   f.p[1]={-3382.72f,15.565f,-4847.56f};f.p[2]=f.p[1];
  }
  // A few inferred vestibules run back into the measured concourse.
  // Turn only unanchored extensions to keep the travelling direction unambiguous.
  if(!(f.flags&255)&&(code=="ETS"||code=="LET"||code=="LOP"||code=="NOP"||code=="SHS"||code=="SHW"||code=="SIH"||code=="TSW"||code=="TKW"||code=="HUH")){
   vec3 d=horiz(f.p[1]-f.p[0]);
   f.p[1]=at(f.p[0]+d*cos(.55f)+out(d)*sin(.55f),f.p[1].y);f.p[2]=f.p[1];
  }
  auto t=preferred?Threshold::link(f,links):Threshold::linkBase(f,links);
  // A named exit onto a second surveyed concourse already has a floor,
  // walls and a direction. A synthetic vestibule would bisect that hall.
  for(auto&join:interchange::joins(station))if(!join.stairs&&distance(t.p,join.p)<.42f){
   t.transfer=join.other;t.n=join.axis;t.r=rightOf(t.n);
   t.run=min(t.run,3.8f);t.ground=t.p.y;t.width=2*join.half();t.anchored=true;
  }
  t.label=label;doors.push_back(std::move(t));
  if(!extra&&preferred)*preferred=doors.size();
 }
 return doors;
}
}
