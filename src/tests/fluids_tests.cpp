#include "fluids.hpp"
#include "thermal.hpp"
#include <iostream>
#include <cstdlib>
static void check(bool ok,const char* why){if(!ok){std::cerr<<why<<"\n";std::exit(1);}}
int main(){
 FluidNetwork f; f.enabled=true;
 f.tanks={{1,0,35,35},{4,1,100,100}};
 f.hoses={{1,2,0,true},{2,3,0,true},{4,3,1,true}};
 auto healthy=[](int){return 1.f;};
 f.begin(1,healthy);
 check(f.available(3,0)==35 && f.available(3,1)==100,"isolated circuits");
 check(f.takeFuel(3,5)==5 && f.fuelTotal()==30,"fuel consumption");
 f.hoses[1].open=false;f.begin(1,healthy);
 check(f.available(3,0)==0 && f.available(3,1)==100,"open hose");
 f.hoses[1].open=true;f.begin(1,[](int id){return id==2?0.f:1.f;});
 check(f.available(3,0)==0,"broken junction");
 f.begin(1,[](int id){return id==1?.5f:1.f;});
 check(f.leaked>0 && f.fuelTotal()<30,"damaged tank leakage");
 float hot=MotorHeat::advance(20,20,100,20,1,true);
 check(hot>20,"heating");
 check(MotorHeat::advance(hot,20,100,0,1,true)<hot,"cooling");
 check(MotorHeat::derate(100)==1 && MotorHeat::derate(155)==0 && MotorHeat::derate(130)<1,"thermal derating");
 std::cout<<"Fluid and thermal checks passed\n";
}
