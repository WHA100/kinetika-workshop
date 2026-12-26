#include "physics.hpp"
#include <iostream>
#include <cstdlib>
#include <unistd.h>
static void check(bool b,const char* s){if(!b){std::cerr<<s<<"\n";std::exit(1);}}
int main(){
 FatigueCycle constant,small,large;
 for(int i=0;i<10000;i++){
  constant.observe(.2f,.05f);
  small.observe(.02f*sinf(i*.1f),.05f);
  large.observe(.2f*sinf(i*.1f),.05f);
 }
 check(constant.damage==0,"constant load must not accumulate cycles");
 check(small.damage==0,"below endurance");
 check(large.damage>=1&&large.halfCycles>0,"cyclic failure");
 Plan p;p.preset(33);p.fatigue=true;
 char path[]="/private/tmp/kin-fatigue-XXXXXX";int fd=mkstemp(path);check(fd>=0,"temp");close(fd);
 check(p.save(path),"save");Plan q;check(q.load(path),"load");unlink(path);
 check(q.fatigue,"fatigue persisted");
 Simulation sim(q);
 bool enabled=false;for(auto& [id,body]:sim.soft)if(!body.fatigue.empty())enabled=true;
 check(enabled,"fatigue enabled in deformable bodies");
}
