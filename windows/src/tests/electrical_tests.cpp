#include "electrical.hpp"
#include <iostream>
#include <cstdlib>
#include <unistd.h>
static void check(bool ok,const char* s){if(!ok){std::cerr<<s<<"\n";std::exit(1);}}
int main(){
 ElectricalNetwork net;
 net.enabled=true;
 net.cells={{1,10,10,100}};
 net.generators={{2,50}};
 net.loads={{3,120}};
 net.wires={{1,2,true},{2,3,true}};
 auto alive=[](int){return true;};
 net.begin(1,alive,true);
 check(std::abs(net.available(3)-120)<.001f,"connected supply");
 float start=net.totalCharge();
 net.finish(1,{{3,120}},true,alive);
 check(std::abs(net.generatedKW-50)<.001f && std::abs(net.dischargedKW-70)<.001f,"power sharing");
 check(std::abs((start-net.totalCharge())*3600-70)<.01f,"energy conservation");
 net.wires[1].closed=false;
 net.begin(1,alive,true);
 check(net.available(3)==0,"open circuit");
 net.wires[1].closed=true;
 net.begin(1,[](int id){return id!=2;},true);
 check(net.available(3)==0,"broken junction");
 net.cells[0].charge=0;
 net.begin(1,alive,false);
 check(net.available(3)==0,"empty battery and no fuel");
 net.begin(1,alive,true);
 check(std::abs(net.available(3)-50)<.001f,"generator only");
 net.finish(1,{},true,alive);
 check(net.chargedKW>0 && net.totalCharge()>0,"charging");
 Plan p;p.preset(33);
 p.electrical.enabled=true;
 p.electrical.wires={{p.parts[0].id,p.parts[1].id,true},{p.parts[1].id,p.parts[2].id,false}};
 char path[]="/private/tmp/kin-electric-test-XXXXXX";
 int fd=mkstemp(path);check(fd>=0,"temp");close(fd);
 check(p.save(path),"save wiring");
 Plan q;check(q.load(path),"load wiring");
 check(q.electrical.enabled && q.electrical.wires.size()==2 && !q.electrical.wires[1].closed,"wire roundtrip");
 net.build(q);check(net.enabled,"network build");
 unlink(path);
 std::cout<<"Electrical network checks passed\n";
}
