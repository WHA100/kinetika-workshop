#include "pneumatics.hpp"
#include <cstdlib>
#include <iostream>
#include <unistd.h>
static void check(bool b,const char* s){if(!b){std::cerr<<s<<"\n";std::exit(1);}}
int main(){
 Plan p;p.preset(4);
 int compressor=p.add(Electric,{0,1,0}),receiver=p.add(Cistern,{1,1,0}),ram=p.add(Ram,{2,1,0});
 p.pneumatics.enabled=true;p.pneumatics.compressorId=compressor;p.pneumatics.receiverId=receiver;
 p.fluids.hoses={{compressor,receiver,3,true},{receiver,ram,3,true}};
 char path[]="/private/tmp/kin-pneumatic-XXXXXX";int fd=mkstemp(path);check(fd>=0,"temp");close(fd);
 check(p.save(path),"save");Plan q;check(q.load(path),"load");unlink(path);
 check(q.pneumatics.enabled&&q.pneumatics.compressorId==compressor&&q.fluids.hoses[0].kind==3,"roundtrip");
 PneumaticNetwork n;n.build(q);auto healthy=[](int){return 1.f;};
 n.step(30,2,0,q,healthy);
 check(n.pressure>0&&n.pressure<=q.pneumatics.maxMPa&&n.usedKW<=2.001f,"compression");
 float air=n.airLitres;
 n.step(.1f,0,1,q,healthy);
 check(n.force(ram)>0&&n.velocity(ram,1)>0&&n.airLitres<air,"stored air drives ram");
 n.hoses[1].open=false;n.step(.1f,0,1,q,healthy);check(n.force(ram)==0,"broken hose");
 n.hoses[1].open=true;n.step(.1f,2,1,q,[&](int id){return id==receiver?0.f:1.f;});
 check(n.force(ram)==0&&n.pressure==0,"broken receiver");
}
