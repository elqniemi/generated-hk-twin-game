#include "navigation.hpp"
#include <iomanip>

// Validate the published bytes and the same triangle interpolation used by
// walking and rendering. Mesh tests exercise the normal renderer path on CPU.
static void require(bool test,const string&what){
 if(!test)throw std::runtime_error(what);
}
int main(){
 db.init();
 int nameplates=0,markers=0,gaps=0,segments=0,decks=0,samples=0,signs=0,joins=0,miss=0,painted=0;
 float worst=0,deckGrade=0;
 bool bilingual=false,walked=false,passedBelow=false;
 map<array<int,3>,float> levels;
 for(auto&[k,dir]:db.streets.index){
  auto tile=db.streets.load(k);
  for(auto&f:tile){
   require(!f.p.empty(),"empty street record");
   if(f.k==4&&f.sub==11){
    nameplates++;
    auto t=split(f.name,'|');
    require(t.size()==1||t.size()==2,"street label has an extra line");
    require(t.size()==1||t[0]!=t[1],"repeated language line");
    require(f.p.size()==2&&abs(dist(f.p.front(),f.p.back())-1)<.01f,"street sign orientation");
    if(f.name=="西洋菜南街|Sai Yeung Choi Street South")bilingual=true;
    for(auto c:utf8(f.name))if(!db.glyphs.count(c))miss++;
    if(nameplates%101==0){
     Mesh m;auto q=db.floorPoint(f.p.front());
     roadSign(m,q,unit(f.p.back()-f.p.front()),f.name);
     for(auto&v:m.v)if((v.color>>24)==LABEL){
      signs++;
      require(v.pos.y>q.y+2.18f&&v.pos.y<q.y+2.92f&&dist(v.pos,q)<1.36f,"glyph escaped its panel");
     }
    }
   }else if(f.k==4&&(f.sub==1||f.sub==2||f.sub==12)){
    require(f.p.size()==2&&f.a>=.69f,"crossing detached from its carriageway");
    markers++;
   }
   if(f.k!=2||f.sub>6||(f.flags&64)||f.p.size()<2)continue;
   if(f.flags&256)gaps++;
   bool bridge=f.flags&32;
   if(bridge){
    decks++;
    require(f.flags&2048,"bridge segment missing deck elevations");
    for(auto p:{f.p.front(),f.p.back()}){
     array<int,3> key0={int(f.id),int(round(p.x*100)),int(round(p.z*100))};
     auto result=levels.emplace(key0,p.y);
     if(!result.second){
      joins++;
      require(abs(result.first->second-p.y)<.045f,"deck endpoint discontinuity");
     }
    }
   }
   if(!bridge&&!(f.flags&256)&&f.sub<=4&&painted<75){
    Mesh m;Surface::road(m,f,1);
    require(m.idx.size()%3==0,"invalid road triangles");
    for(auto idx:m.idx)require(idx<m.v.size(),"bad surface index");
    for(auto&v:m.v){
     require(std::isfinite(v.pos.x+v.pos.y+v.pos.z),"nonfinite road vertex");
     if((v.color>>24)==ASPHALT)
      require(abs(v.pos.y-db.ground(v.pos)-.064f)<.004f,"lifted asphalt");
    }
    painted++;
   }
   for(size_t j=1;j<f.p.size();j++){
    auto a=f.p[j-1],b=f.p[j];float length=dist(a,b);if(length<.025f)continue;
    if(bridge){
     float dy=abs(b.y-a.y);
     require(dy<=.09f+.301f*length,"excessive deck grade");
     deckGrade=max(deckGrade,dy/length);
     if((!walked||!passedBelow)&&length>3.1f){
      auto q=mix(a,b,.5f);if(q.y-db.ground(q)<3.15f)continue;
      auto dir=unit(horiz(b-a));City city;auto t=std::make_unique<Tile>();t->roads.push_back(f);t->lod=2;
      city.tiles[key(q)]=std::move(t);
      Walker w;w.place(q,yawOf(dir),-4);
      if(w.move(city,dir*.14f)&&w.mode==-4&&abs(w.p.y-foot(w.p,a,b).y)<.003f)walked=true;
      w.place(db.floorPoint(q),yawOf(dir));
      if(w.move(city,dir*.14f)&&w.mode==-1&&abs(w.p.y-db.ground(w.p))<.003f)passedBelow=true;
     }
    }else{
     segments++;
     int n=max(1,int(ceil(length/2.5f)));
     float h=db.ground(a);
     for(int s=1;s<=n;s++){
      float r=db.ground(mix(a,b,float(s)/n));
      float dy=abs(r-h);samples++;
      worst=max(worst,dy*n/length);
      require(dy<.025f+.30f*length/n,"road elevation spike");
      h=r;
     }
    }
   }
  }
 }
 std::cout<<std::fixed<<std::setprecision(3)<<nameplates<<" street signs, "<<markers<<" controls, "<<gaps
  <<" marking gaps, "<<miss<<" missing glyphs, "<<decks<<" decks, "<<joins<<" joins, "<<segments<<" surface segments, "
  <<samples<<" samples, peak grades "<<worst<<" ground, "<<deckGrade<<" deck.\n";
 require(segments>300000&&samples>1500000&&gaps>25000&&decks>3000&&joins>500,"incomplete street coverage");
 require(nameplates>7500&&signs>400&&bilingual&&miss==0,"street label coverage");
 require(walked&&passedBelow,"bridge walking support or underpass failed");
}
