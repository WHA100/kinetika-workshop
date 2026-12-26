#pragma once
#include "assembly.hpp"
// Lumped motor temperature. Energy is in joules, temperature in Celsius.
struct MotorHeat {
 static float capacity(float mass){return max(1000.f,mass*500.f);}
 static float derate(float temperature){return clamp((155.f-temperature)/45.f,0.f,1.f);}
 static float advance(float temperature,float ambient,float mass,float wasteKW,float dt,bool combustion,float coolingScale=1){
  float heatCapacity=capacity(mass);
  float cooling=(temperature-ambient)*(combustion?45.f:25.f)*max(0.f,coolingScale);
  return max(ambient,temperature+(max(0.f,wasteKW)*1000.f-cooling)*max(0.f,dt)/heatCapacity);
 }
};

#include "fluids.hpp"
#include <functional>
// Conservative two-body heat exchange. Capacities J/K, conductance W/K.
struct ThermalNetwork {
 bool enabled=false,initialized=false;
 float coolantC=20,radiatorC=20,transferredJ=0,rejectedJ=0;
 static float exchange(float& a,float ca,float& b,float cb,float conductance,float dt){
  if(ca<=0||cb<=0||conductance<=0||dt<=0)return 0;
  float inv=1/ca+1/cb;
  float q=(a-b)*(-expm1f(-conductance*dt*inv))/inv;
  a-=q/ca;b+=q/cb;return q;
 }
 void step(float dt,float ambient,float speed,bool pump,const Plan& plan,const FluidNetwork& fluids,
           map<int,float>& motors,const std::function<float(int)>& health){
  enabled=plan.thermal.enabled;
  if(!enabled)return;
  if(!initialized){coolantC=radiatorC=ambient;initialized=true;}
  transferredJ=rejectedJ=0;
  const auto* rad=plan.find(plan.thermal.radiatorId);
  if(!rad||health(rad->id)<=.01f)return;
  float rc=max(1000.f,rad->mass()*900.f);
  float conductivity=rad->material==5?clamp(rad->custom.thermal/45.f,.01f,4.f):1.f;
  float convection=(12.f+18.f*sqrtf(abs(speed)))*max(.01f,rad->size().x()*rad->size().z())*health(rad->id)*conductivity;
  auto reject=[&](){
   float delta=radiatorC-ambient;
   rejectedJ=delta*rc*(-expm1f(-convection*max(0.f,dt)/rc));
   radiatorC-=rejectedJ/rc;
  };
  auto island=fluids.coolIsland.find(rad->id);
  float litres=fluids.available(rad->id,1);
  if(island==fluids.coolIsland.end()||litres<=.01f){reject();return;}
  float cc=max(1.f,litres*4180.f);
  // Reduced coolant inventory limits effective circulation through the loop.
  float flowG=plan.thermal.flowLmin*4180.f/60.f*fluids.coolantFill(rad->id);
  float g=min(plan.thermal.conductanceKWK*1000.f,flowG);
  if(pump){
   for(auto& [id,temp]:motors){
    const Part* part=plan.find(id);
    auto link=fluids.coolIsland.find(id);
    if(!part||link==fluids.coolIsland.end()||link->second!=island->second||health(id)<=.01f)continue;
    transferredJ+=exchange(temp,MotorHeat::capacity(part->mass()),coolantC,cc,g*health(id),dt);
   }
   transferredJ+=exchange(coolantC,cc,radiatorC,rc,g*health(rad->id),dt);
  }
  reject();
 }
};

// Approximation at the part scale: nearby surface bounds in one rigid section
// represent conductive mounts. Temperatures and softened properties are transient.
struct LocalPartHeat {
 struct Contact { int motorId;float capacity,conductance; };
 struct Node {
  vector<Contact> contacts;
  float capacity,airConductance,softeningStart,softeningSpan;
  float celsius=20,remaining=1;
  bool initialized=false;
 };
 map<int,Node> nodes;

 void build(const Plan& plan){
  nodes.clear();
  if(!plan.thermal.enabled)return;
  for(const Part& part:plan.parts){
   if(part.k==Cushion||motor(part.k))continue;
   // These are game-scale thresholds for softening, in Celsius.
   bool rubber=part.material==3||(!part.material&&originalDensity(part.k)==1100.f);
   bool aluminium=part.material==2||(!part.material&&originalDensity(part.k)==2700.f);
   float specificHeat=rubber?1600.f:aluminium?900.f:500.f;
   V size=part.size();
   float surface=2.f*(size.x()*size.y()+size.y()*size.z()+size.z()*size.x());
   Node node{{},max(250.f,part.mass()*specificHeat),max(1.f,surface*4.f),
             rubber?75.f:aluminium?85.f:125.f,rubber?65.f:aluminium?85.f:115.f};
   for(const Part& source:plan.parts){
    if(source.group()!=part.group()||!motor(source.k))continue;
    V gap=(part.p-source.p).absolute()-part.extent()-source.extent();
    gap.setMax(O);
    float distance=gap.length();
    constexpr float maxGap=.10f;
    if(distance>=maxGap)continue;
    float conductivity=part.material==5?clamp(part.custom.thermal/45.f,0.f,4.f):1.f;
    float conductance=160.f*(1.f-distance/maxGap)*conductivity;
    if(conductance>0)node.contacts.push_back({source.id,MotorHeat::capacity(source.mass()),conductance});
   }
   if(!node.contacts.empty())nodes.emplace(part.id,std::move(node));
  }
 }

 template<class Attached>
 void step(float dt,float ambient,map<int,float>& motors,const Attached& attached){
  for(auto& [id,node]:nodes){
   if(!node.initialized){node.celsius=ambient;node.initialized=true;}
   if(attached(id))for(const auto& contact:node.contacts){
    auto source=motors.find(contact.motorId);
    if(source==motors.end()||!attached(contact.motorId))continue;
    ThermalNetwork::exchange(source->second,contact.capacity,node.celsius,node.capacity,contact.conductance,dt);
   }
   node.celsius+=(ambient-node.celsius)*(-expm1f(-node.airConductance*dt/node.capacity));
   node.remaining=1.f-.65f*clamp((node.celsius-node.softeningStart)/node.softeningSpan,0.f,1.f);
  }
 }
};
