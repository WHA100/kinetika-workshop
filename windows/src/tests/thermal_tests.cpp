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
 int far=p.add(Plate,{side+1.4f,1,0});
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
static void passiveHeatChain(){
 Plan p;p.preset(4);
 p.thermal.enabled=true;
 const int engine=p.add(Engine,{0,1,0});
 const V scale(.3f,.1f,.3f);
 const float width=defs[Plate].size.x()*scale.x();
 const float first=p.find(engine)->extent().x()+width*.5f+.02f;
 auto plate=[&](int station){
  int id=p.add(Plate,{first+station*(width+.02f),1,0},0,0,Q::getIdentity(),scale);
  p.find(id)->material=2;
  return id;
 };
 const int near=plate(0),middle=plate(1),far=plate(2),insulator=plate(3),isolated=plate(4);
 p.find(insulator)->material=5;
 p.find(insulator)->custom.thermal=0;

 LocalPartHeat heat;
 heat.build(p);
 check(heat.nodes.size()==3&&heat.nodes.contains(near)&&heat.nodes.contains(middle)
       &&heat.nodes.contains(far)&&!heat.nodes.contains(isolated),"only motor-connected components conduct heat");
 for(auto& [id,node]:heat.nodes)node.airConductance=0;
 constexpr float ambient=20,hot=151;
 map<int,float> motors{{engine,hot}};
 const auto attached=[](int){return true;};
 heat.step(.25f,ambient,motors,attached);
 check(heat.nodes.at(near).celsius>ambient&&heat.nodes.at(middle).celsius==ambient
       &&heat.nodes.at(far).celsius==ambient,"a step uses the same initial temperatures on every contact");
 LocalPartHeat cut=heat;
 map<int,float> cutMotors=motors;
 const auto middleDetached=[middle](int id){return id!=middle;};
 for(int i=0;i<500;++i){
  heat.step(.05f,ambient,motors,attached);
  cut.step(.05f,ambient,cutMotors,middleDetached);
 }
 const float nearC=heat.nodes.at(near).celsius,middleC=heat.nodes.at(middle).celsius,farC=heat.nodes.at(far).celsius;
 check(nearC>middleC&&middleC>farC&&farC>ambient+20,"heat reaches the far end of an intact chain");
 check(cut.nodes.at(middle).celsius==ambient&&cut.nodes.at(far).celsius==ambient
       &&cut.nodes.at(near).celsius>nearC,"a detached bridge opens both heat contacts");
 double initialEnergy=MotorHeat::capacity(p.find(engine)->mass())*(hot-ambient);
 double finalEnergy=MotorHeat::capacity(p.find(engine)->mass())*(motors.at(engine)-ambient);
 for(const auto& [id,node]:heat.nodes)finalEnergy+=node.capacity*(node.celsius-ambient);
 check(std::abs(finalEnergy-initialEnergy)<30,"network conduction conserves energy");
 printf("Aluminium chain after 25.25 s: %.2f / %.2f / %.2f C; far end after detachment: %.2f C\n",
        nearC,middleC,farC,cut.nodes.at(far).celsius);

 std::reverse(p.parts.begin(),p.parts.end());
 LocalPartHeat reversed;
 reversed.build(p);
 for(auto& [id,node]:reversed.nodes)node.airConductance=0;
 map<int,float> reversedMotors{{engine,hot}};
 reversed.step(.25f,ambient,reversedMotors,attached);
 for(int i=0;i<500;++i)reversed.step(.05f,ambient,reversedMotors,attached);
 check(reversedMotors==motors&&reversed.nodes.at(far).celsius==farC,
       "part list order does not change temperatures");
 heat.step(10000.f,ambient,motors,attached);
 for(const auto& [id,node]:heat.nodes)check(node.celsius>=ambient&&node.celsius<=hot,
       "long steps do not overshoot the temperature range");
}

int main(){
 localPartHeat();
 passiveHeatChain();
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
