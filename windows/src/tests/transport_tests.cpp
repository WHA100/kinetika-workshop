#include "physics.hpp"
#include <iostream>
#include <cstdlib>
#include <chrono>
#include <filesystem>
static void check(bool b,const char* s){if(!b){std::cerr<<s<<"\n";std::exit(1);}}
int main(){
 float soft=suspensionLoad(10000,.04f,0,100,18,.5f,1);
 float stiff=suspensionLoad(10000,.04f,0,100,18,2,1);
 check(std::abs(stiff-4*soft)<.01f,"spring stiffness scaling");
 check(suspensionLoad(10000,.04f,.1f,100,18,1,2)<suspensionLoad(10000,.04f,.1f,100,18,1,.5f),"damping scaling");
 for(int kind=1;kind<=5;kind++){
  Plan p;p.transportPreset(kind);p.constants={3.71f,1.5f,.8f};
  check(!p.parts.empty()&&p.mass()>0,"preset");
  auto stamp=std::chrono::steady_clock::now().time_since_epoch().count();
  auto path=std::filesystem::temp_directory_path()/("kin-transport-"+std::to_string(stamp)+".kin");
  check(p.save(path.string()),"save");
  Plan q;check(q.load(path.string()),"load");std::filesystem::remove(path);
  check(std::abs(q.constants.gravity-3.71f)<.001f && std::abs(q.constants.stiffness-1.5f)<.001f && std::abs(q.constants.damping-.8f)<.001f,"constants roundtrip");
  check(q.watercraft.mode==p.watercraft.mode && q.maglev==p.maglev && q.walker==p.walker &&
        std::abs(q.airshipVolume-p.airshipVolume)<.01f,"transport roundtrip");
  V start=kind<=2?V(530,0,-310):V(820,2,-160);
  Simulation sim(q,false,nullptr,pos(),0,&start);
  Controls c;c.down=1;c.gas=1;
  for(int n=0;n<12;n++)sim.step(c,1.f/120);
  check(isfinite(sim.origin().x())&&isfinite(sim.origin().y()),"finite state");
  if(kind==2)check(sim.ballastLitres>0&&sim.ballastLitres<=q.watercraft.ballast,"ballast fills underwater");
 }
 std::cout<<"Transport presets and physics checks passed\n";
}
