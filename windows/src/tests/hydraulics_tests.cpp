#include "hydraulics.hpp"
#include <cstdlib>
#include <iostream>
#include <unistd.h>
static void check(bool b,const char* s){if(!b){std::cerr<<s<<"\n";std::exit(1);}}
int main(){
 Plan p;p.preset(4);
 int pump=p.add(Electric,{0,1,0}), tank=p.add(Cistern,{1,1,0}), ram=p.add(Ram,{2,1,0});
 p.hydraulics.enabled=true;p.hydraulics.pumpId=pump;p.hydraulics.reservoirId=tank;
 p.fluids.hoses={{pump,tank,2,true},{tank,ram,2,true}};
 char path[]="/private/tmp/kin-hydraulic-XXXXXX";int fd=mkstemp(path);check(fd>=0,"temp");close(fd);
 check(p.save(path),"save");Plan q;check(q.load(path),"load");unlink(path);
 check(q.hydraulics.enabled&&q.hydraulics.pumpId==pump&&q.fluids.hoses.size()==2,"roundtrip");
 HydraulicNetwork h;h.build(q);auto healthy=[](int){return 1.f;};
 h.step(1,10,1,q,healthy);
 check(h.pressure>0&&h.force(ram)>0&&h.velocity(ram,1)>0&&h.usedKW<=10.001f,"powered");
 h.step(1,0,1,q,healthy);check(h.force(ram)==0&&h.flow==0,"no shaft power");
 q.fluids.hoses[1].open=false;h.build(q);h.step(1,10,1,q,healthy);
 check(h.force(ram)==0,"broken hose");
}
