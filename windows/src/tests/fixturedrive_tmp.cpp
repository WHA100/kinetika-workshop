// TEMPORARY stage-B early-check driver (not part of CMake; delete after use).
// Loads the fixture blueprint through the same Plan::load path, starts a
// Simulation and drives it like the game (Keyboard slew + advance 1/120).
#include "play.hpp"
#include <fstream>
#include <iostream>
int main(int argc,char** argv){
 if(argc<2)return 2;
 Plan p;
 if(!p.load(argv[1])){std::cerr<<"load failed\n";return 1;}
 p.zone=1; // runway start, as in LogicDrive pair test
 if(p.logic.empty()||!p.find(p.logic.ownerId)){std::cerr<<"no logic/owner\n";return 1;}
 Play play;play.geometry=nullptr;
 play.start(p);
 std::printf("DIAG start: capacity=%.1f energy=%.1f fullTank=%.1f litres=%.1f parts=%zu design=%d zone=%d\n",
  play.sim->capacity,play.sim->energy,play.sim->fullTank,play.sim->litres,p.parts.size(),p.design,p.zone);
 Keyboard& kb=play.keyboard;
 std::ofstream out("fixturedrive.csv");
 out<<"t,speed_kmh,gas_raw,scale,zone,power,energy,litres,ox,oy,oz,v3d\n";
 float t=0;
 auto run=[&](int steps,float rawGas,const char* zone){
  for(int i=0;i<steps;i++){
   Controls c;c.gas=rawGas;
   c=kb.sample(c,1.f/120,false,false);
   play.sim->step(c,1.f/120);t+=1.f/120;
   if(i%12==11)out<<t<<","<<play.sim->speed*3.6<<","<<c.gas<<","<<play.sim->logic.positiveGasScale()<<","<<zone<<","<<play.sim->power()<<","<<play.sim->energy<<","<<play.sim->litres<<","<<play.sim->origin().x()<<","<<play.sim->origin().y()<<","<<play.sim->origin().z()<<","<<play.sim->links[0].body->getLinearVelocity().length()<<"\n";
  }};
 run(600,1.f,"buildup");
 float v1=play.sim->speed*3.6;
 run(2400,1.f,"hold");
 float v2=play.sim->speed*3.6;
 run(2400,0.f,"coast");
 run(1200,1.f,"rebuild");
 float v3=play.sim->speed*3.6;
 std::printf("FIXTUREDRIVE v_after_buildup=%.1f v_after_hold=%.1f v_after_rebuild=%.1f scale=%.3f parts=%zu logic=%zu fuel=%.2f energy=%.2f\n",
  v1,v2,v3,play.sim->logic.positiveGasScale(),p.parts.size(),p.logic.blocks.size(),play.sim->litres,play.sim->energy);
 return 0;
}
