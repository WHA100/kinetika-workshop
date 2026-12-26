#include "world_materials.hpp"
#include "climate.hpp"
#include <iostream>
#include <cstdlib>
static void check(bool b,const char* s){if(!b){std::cerr<<s<<"\n";std::exit(1);}}
int main(){
 check(WorldPhysics::pool(V(530,0,-310))&&!WorldPhysics::pool(V(500,0,-310)),"pool boundaries");
 float a=WorldPhysics::waterHeight(V(530,0,-310),0);
 float b=WorldPhysics::waterHeight(V(530,0,-310),1);
 check(std::abs(a-b)>.0001f,"waves evolve");
 check(WorldPhysics::submerged(0,2,1)==.5f && WorldPhysics::submerged(2,3,1)==0 &&
       WorldPhysics::submerged(0,1,2)==1,"submergence bounds");
 float rut=WorldPhysics::soilRut(0,1000,10,1.f/120);
 check(rut>0 && WorldPhysics::soilRut(rut,0,10,1)==rut,"soil accumulation");
 check(WorldPhysics::soilRut(.239f,100000,100,1)==.24f,"soil clamp");
 Climate c;
 float sea=c.airDensity(0);
 check(sea>1.22f && sea<1.23f && c.airDensity(3000)<sea,"altitude density");
 c.pressurePa=50662.5f;check(std::abs(c.airDensity(0)-sea*.5f)<.001f,"pressure density");
 c.temperatureC=50;check(c.airDensity(0)<sea*.5f,"temperature density");
 std::cout<<"World mechanics checks passed\n";
}
