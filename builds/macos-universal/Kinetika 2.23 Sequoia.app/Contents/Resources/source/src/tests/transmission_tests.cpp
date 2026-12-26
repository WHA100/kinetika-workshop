#include "physics.hpp"
#include <iostream>
#include <cstdlib>
#include <unistd.h>
static void check(bool b,const char* s){if(!b){std::cerr<<s<<"\n";std::exit(1);}}
int main(){
 Plan stock;stock.preset(33);
 Plan efficient=stock,lossy=stock;
 lossy.transmission.efficiency=.5f;
 Simulation a(efficient),b(lossy);
 float t=a.transmission(0,1,.01f),u=b.transmission(0,1,.01f);
 check(t>0 && std::abs(u/t-.5f)<.001f,"efficiency changes torque");
 Plan geared=stock;geared.transmission.ratio=2;
 Simulation c(geared);
 check(c.transmission(0,1,.01f)>t,"gear ratio changes torque");
 stock.transmission={1.6f,.87f,1};stock.fluids.enabled=true;
 stock.fluids.hoses={{stock.parts[0].id,stock.parts[1].id,0,true}};
 char path[]="/private/tmp/kin-transmission-test-XXXXXX";
 int fd=mkstemp(path);check(fd>=0,"temp");close(fd);
 check(stock.save(path),"save");
 Plan restored;check(restored.load(path),"load");
 check(std::abs(restored.transmission.ratio-1.6f)<.0001f &&
       std::abs(restored.transmission.efficiency-.87f)<.0001f &&
       restored.transmission.differential==1 && restored.fluids.enabled &&
       restored.fluids.hoses.size()==1,"transmission and hoses roundtrip");
 unlink(path);
 std::cout<<"Transmission checks passed\n";
}
