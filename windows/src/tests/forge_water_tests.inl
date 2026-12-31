#include "kpl_lessons.hpp"
static void forgeWater(){
 Str error;int line=0;
 auto parse=[&](const Str& text){
  ForgeSpec s;
  if(!Forge::decode(text,s,error,&line))throw runtime_error(num(line)+" "+error);
  check(line==0&&Forge::encode(s)==text,"KPL must preserve source");
  return s;
 };
 auto profile=parse(KplLessons::examples[0]);
 auto motor=parse(KplLessons::examples[1]);
 auto hull=parse(KplLessons::examples[2]);
 auto tank=parse(R"(part "Балласт 1750 л" {
  module ballast
  litres 1750
  material aluminum
  geometry {
    block(width: 920, height: 650, length: 2950,
          wall: 5, hollow: true)
  }
})");
 check(tank.module==6&&tank.tune==1750&&parse(Forge::compact(tank))==tank,"ballast capacity");
 auto profile2=profile;profile2.wall=8;
 auto motor2=motor;motor2.boost=220;
 auto hull2=hull;hull2.length=5600;
 auto x=Forge::make(profile),y=Forge::make(profile2);
 auto a=Forge::engine(motor),b=Forge::engine(motor2);
 auto p=Forge::make(hull),q=Forge::make(hull2);
 check(parse(Forge::encode(profile2))==profile2&&y.mass()>x.mass(),"parameter edits invalidate old source");
 check(a.kw>0&&b.kw>a.kw&&b.nm>a.nm&&parse(Forge::compact(motor))==motor,"engine lesson");
 float capacity=Forge::displacement(p);
 check(abs(capacity-24.f*.5f*.75f*.75f*sinf(2*PI/24.f)*5.4f)<.001f&&capacity<Forge::displacement(q),"sealed cylinder displacement");
 auto half=Simulation::submergedHull(p,pos(),0);
 check(abs(half.volume-capacity*.5f)<.001f&&half.moment.y()<0,"cylinder half waterline");
 check(Simulation::submergedHull(p,pos(Y),0).volume==0&&Simulation::submergedHull(p,pos(-Y),0).volume==capacity,"dry and wet endpoints");
 printf("KPL profile %.4f -> %.4f kg @ %.2f mm, engine %.2f l %.1f -> %.1f kW %.1f -> %.1f Nm, hull %.2f -> %.2f kg %.3f -> %.3f m3\n",x.mass(),y.mass(),Forge::resolution(x),a.liters,a.kw,b.kw,a.nm,b.nm,p.mass(),q.mass(),capacity,Forge::displacement(q));
 Str text="// Мой чертёж 50% %0A\r\npart \"Лодка\" {\r\n geometry { block(length: 200, height: 50, width: 100) }\r\n material polymer # 1\r\n physics {strength 115 thermal false resolution 5mm}\r\n}\r\n";
 auto spec=parse(text);
 check(!spec.thermal&&spec.strength==115&&spec.grid==5,"physical fields");
 auto temp=fs::temp_directory_path()/("kinetika-water-"+to_string(chrono::steady_clock::now().time_since_epoch().count()));
 fs::create_directories(temp);ForgeSpec restored;
 check(Forge::write(temp/"part.kpart",spec,error)&&Forge::read(temp/"part.kpart",restored,error)&&restored.source==text,"author .kpart");
 Plan plan;plan.preset(4);plan.zone=8;auto item=Forge::make(restored);item.id=plan.next++;plan.parts.push_back(item);
 Plan loaded;auto file=(temp/"plan.kin").string();
 check(plan.save(file)&&loaded.load(file)&&loaded.parts.at(0).forge.source==text,"author .kin");
 fs::remove_all(temp);
 Str bad=text;bad.replace(bad.find("width: 100"),10,"width: 0");
 check(!Forge::decode(bad,restored,error,&line)&&line==3&&restored.source==text,"KPL error line and atomic load");
 check(!Forge::decode(text+Str(16385,' '),restored,error,&line)&&restored.source==text,"size limit");
 auto velocity=[&](float where){
  V at(where,3,-345);Simulation s(plan,false,nullptr,pos(),0,&at);
  auto body=s.links.at(0).body;body->setLinearVelocity(X*3);
  s.step({},1.f/120);return body->getLinearVelocity();
 };
 auto wet=velocity(570),dry=velocity(600);
 printf("Generic wet (%.4f, %.4f) dry (%.4f, %.4f) m/s\n",wet.x(),wet.y(),dry.x(),dry.y());
 check(wet.x()<dry.x()&&wet.y()>dry.y()&&dry.y()<0,"ordinary parts receive drag and buoyancy only in water");
}
