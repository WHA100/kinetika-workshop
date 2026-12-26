#include "physics.hpp"
#include <iostream>
#include <cstdlib>
#include <chrono>
#include <filesystem>
static void check(bool b,const char* s){if(!b){std::cerr<<s<<"\n";std::exit(1);}}
static void localPartHeat(){
 Plan p;p.preset(4);
 int engine=p.add(Engine,{0,1,0});
 float side=p.find(engine)->extent().x()+defs[Plate].size.x()*.5f;
 int near=p.add(Plate,{side+.02f,1,0},0,0,Q::getIdentity(),V(1,.1f,1));
 int far=p.add(Plate,{side+.7f,1,0});
 int otherSection=p.add(Plate,{side+.02f,1,0},0,100);
 p.find(near)->material=2;
 LocalPartHeat heat;
 heat.build(p);
 check(heat.nodes.empty(),"thermal effects are opt-in");
 p.thermal.enabled=true;
 heat.build(p);
 check(heat.nodes.size()==1&&heat.nodes.contains(near)&&!heat.nodes.contains(far)
       &&!heat.nodes.contains(otherSection),"only nearby parts in the same section get heat");
 map<int,float> motorTemperatures{{engine,151}};
 auto attached=[](int){return true;};
 auto& node=heat.nodes.at(near);
 float sourceCapacity=MotorHeat::capacity(p.find(engine)->mass());
 heat.step(0,20,motorTemperatures,attached);
 check(node.celsius==20&&node.remaining==1,"ambient initial conditions");
 float airConductance=node.airConductance;
 node.airConductance=0;
 heat.step(15,20,motorTemperatures,attached);
 float lost=(151-motorTemperatures.at(engine))*sourceCapacity;
 float gained=(node.celsius-20)*node.capacity;
 check(lost>0&&std::abs(lost-gained)<2.f,"conservation between the motor and its mount");
 check(node.remaining<1&&node.remaining>=.35f,"hot aluminium softens within bounds");
 printf("Local aluminium mount: %.2f C, %.1f%% stiffness; motor transferred %.0f J\n",
        node.celsius,node.remaining*100.f,lost);
 node.airConductance=airConductance;
 float hot=node.celsius;
 float motorBefore=motorTemperatures.at(engine);
 heat.step(1000,20,motorTemperatures,[near](int id){return id!=near;});
 check(node.celsius<hot&&node.remaining==1&&motorTemperatures.at(engine)==motorBefore,
       "detached part cools and stiffness recovers without conducting to its mount");

 // Exercise the runtime path and its connection to physical material properties.
 p.parts.pop_back();
 Simulation run(p);
 float baseStiffness=run.soft.at(near).stiffness;
 run.motorTemperature[engine]=151;
 for(int i=0;i<15*120;i++)run.step({},1.f/120.f);
 check(run.localHeat.nodes.at(near).remaining<1.f&&run.soft.at(near).effectiveStiffness()<baseStiffness
       &&run.soft.at(near).stiffness==baseStiffness&&run.soft.at(far).thermalResponse==1.f,
       "runtime applies heat to the local lattice without changing its base material");
}
int main(){
 localPartHeat();
 float a=100,b=20;
 float q=ThermalNetwork::exchange(a,2000,b,3000,100,10);
 check(q>0 && a<100 && b>20,"heat flows downhill");
 check(std::abs((100-a)*2000-(b-20)*3000)<.05f,"energy conservation");
 check(ThermalNetwork::exchange(a,2000,b,3000,0,10)==0,"insulation");
 Plan p;p.preset(4);
 int motorId=p.add(Electric,{0,1,0}),rad=p.add(Plate,{1,1,0}),tank=p.add(Cistern,{2,1,0});
 p.thermal.enabled=true;p.thermal.radiatorId=rad;p.fluids.enabled=true;
 p.fluids.hoses={{motorId,rad,1,true},{rad,tank,1,true}};
 auto stamp=std::chrono::steady_clock::now().time_since_epoch().count();
 auto path=std::filesystem::temp_directory_path()/("kin-thermal-"+std::to_string(stamp)+".kin");
 check(p.save(path.string()),"save");
 Plan r;check(r.load(path.string()),"load");std::filesystem::remove(path);
 check(r.thermal.enabled&&r.thermal.radiatorId==rad,"roundtrip");
 FluidNetwork f;f.build(r);auto healthy=[](int){return 1.f;};f.begin(1,healthy);
 ThermalNetwork net;map<int,float> motors{{motorId,100}};
 net.step(1,20,0,true,r,f,motors,healthy);check(motors[motorId]<100 && net.transferredJ>0,"pump cooling");
 ThermalNetwork stationary=net,moving=net;
 stationary.radiatorC=moving.radiatorC=100;
 stationary.step(1,20,0,false,r,f,motors,healthy);
 moving.step(1,20,25,false,r,f,motors,healthy);
 check(moving.rejectedJ>stationary.rejectedJ,"airflow cooling");
 float previous=motors[motorId];net.step(1,20,0,false,r,f,motors,healthy);
 check(motors[motorId]==previous,"pump off");
 f.hoses[0].open=false;f.begin(1,healthy);
 net.step(1,20,0,true,r,f,motors,healthy);check(motors[motorId]==previous,"disconnected motor");
 f.hoses[0].open=true; f.begin(1,healthy);
 check(f.coolantFill(rad)>.99f,"full coolant");
 FluidNetwork low=f,empty=f;
 for(auto& t:low.tanks)if(t.kind==1)t.litres*=.25f;
 for(auto& t:empty.tanks)if(t.kind==1)t.litres=0;
 check(low.coolantFill(rad)>.24f && low.coolantFill(rad)<.26f,"partial coolant");
 check(empty.coolantFill(rad)==0,"empty coolant");
 ThermalNetwork fullNet,lowNet,emptyNet;
 map<int,float> fullMotor{{motorId,100}},lowMotor=fullMotor,emptyMotor=fullMotor;
 fullNet.step(1,20,0,true,r,f,fullMotor,healthy);
 lowNet.step(1,20,0,true,r,low,lowMotor,healthy);
 emptyNet.step(1,20,0,true,r,empty,emptyMotor,healthy);
 check(fullMotor[motorId]<lowMotor[motorId] && lowMotor[motorId]<100,"reduced coolant cooling");
 check(emptyMotor[motorId]==100,"empty coolant cooling");

}
