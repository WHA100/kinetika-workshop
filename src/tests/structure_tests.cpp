#include "physics.hpp"
#include <iostream>
#include <cstdlib>
static void check(bool b,const char* s){if(!b){std::cerr<<s<<"\n";std::exit(1);}}
int main(){
 Plan p;p.preset(33);p.zone=8;
 Simulation sim(p);
 check(sim.structureJoints.size()>=24,"structural joints");
 Body* top=nullptr;float height=-1;
 for(auto& o:sim.props)if(o.kind==61&&o.t.getOrigin().y()>height){height=o.t.getOrigin().y();top=o.body;}
 check(top!=nullptr,"top slab");
 for(int i=0;i<60;i++)sim.world.stepSimulation(1.f/120,0);
 check(std::abs(top->getWorldTransform().getOrigin().y()-height)<.25f,"stable unloaded structure");
 top->activate(true);
 top->applyCentralImpulse(V(0,-1000000,0));
 for(int i=0;i<8;i++)sim.world.stepSimulation(1.f/120,0);
 int broken=0;for(auto& j:sim.structureJoints)if(!j->isEnabled())++broken;
 check(broken>0,"overload breaks structural joints");
 std::cout<<"Structural stability and failure checks passed\n";
}
