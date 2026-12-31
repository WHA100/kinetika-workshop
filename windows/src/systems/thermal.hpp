#pragma once
#include "assembly.hpp"
#include "procedural_parts.hpp"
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
 struct Node {
  float capacity,airConductance,softeningStart,softeningSpan;
  float celsius=20,remaining=1;
  bool initialized=false;
 };
 map<int,Node> nodes;

private:
 struct Vertex {
  int id;
  float capacity;
  bool motor;
  bool active=false;
  double celsius=0,rate=0,deltaJ=0;
 };
 struct Contact { size_t a,b;float conductance; };
 vector<Vertex> vertices;
 vector<Contact> contacts;

 static float conductivity(const Part& p){
  if(p.material==5)return clamp(p.custom.thermal/45.f,0.f,4.f);
  if(generatedPart(p.k)){
   constexpr float wattsPerMetreKelvin[]={0,45,160,.16f,1.05f};
   return wattsPerMetreKelvin[p.materialKind()]/45.f;
  }
  return 1.f;
 }

public:
 void build(const Plan& plan){
  nodes.clear();
  vertices.clear();
  contacts.clear();
  if(!plan.thermal.enabled)return;

  struct Candidate { const Part* part;V extent;bool motor;float conductivity; };
  vector<Candidate> candidates;
  for(const Part& part:plan.parts)if(part.k!=Cushion&&!part.detached){
   if(part.forged()&&!part.forge.thermal)continue;
   bool isMotor=motor(part).has_value();
   candidates.push_back({&part,part.extent(),isMotor,isMotor?1.f:conductivity(part)});
  }
  std::sort(candidates.begin(),candidates.end(),[](const auto& a,const auto& b){return a.part->id<b.part->id;});

  vector<Contact> potential;
  vector<vector<size_t>> adjacent(candidates.size());
  for(size_t a=0;a<candidates.size();++a)for(size_t b=a+1;b<candidates.size();++b){
   const auto& from=candidates[a];
   const auto& to=candidates[b];
   if(from.part->group()!=to.part->group()||(from.motor&&to.motor))continue;
   if(from.conductivity<=0||to.conductivity<=0)continue;
   V gap=(from.part->p-to.part->p).absolute()-from.extent-to.extent;
   gap.setMax(O);
   constexpr float maxGap=.10f;
   float distance=gap.length();
   if(distance>=maxGap)continue;
   // Retain the existing motor contact coefficient. Passive contacts use
   // the harmonic mean because the poorer conductor limits heat transfer.
   float factor=from.motor?to.conductivity:to.motor?from.conductivity:
    2.f*from.conductivity*to.conductivity/(from.conductivity+to.conductivity);
   potential.push_back({a,b,160.f*(1.f-distance/maxGap)*factor});
   adjacent[a].push_back(b);
   adjacent[b].push_back(a);
  }

  vector<bool> reachable(candidates.size());
  vector<size_t> frontier;
  for(size_t i=0;i<candidates.size();++i)if(candidates[i].motor&&!adjacent[i].empty()){
   reachable[i]=true;
   frontier.push_back(i);
  }
  for(size_t head=0;head<frontier.size();++head)for(size_t neighbor:adjacent[frontier[head]])if(!reachable[neighbor]){
   reachable[neighbor]=true;
   frontier.push_back(neighbor);
  }

  vector<size_t> index(candidates.size());
  for(size_t i=0;i<candidates.size();++i)if(reachable[i]){
   const auto& candidate=candidates[i];
   const Part& part=*candidate.part;
   index[i]=vertices.size();
   if(candidate.motor){
    vertices.push_back({part.id,MotorHeat::capacity(part.mass()),true});
    continue;
   }
   // Game-scale thresholds for softening, in Celsius.
   bool rubber=part.material==3||(!part.material&&originalDensity(part.k)==1100.f);
   bool aluminium=part.material==2||(!part.material&&originalDensity(part.k)==2700.f);
   float specificHeat=rubber?1600.f:aluminium?900.f:500.f;
   float surface=Procedural::surfaceArea(part);
   Node node{max(250.f,part.mass()*specificHeat),max(1.f,surface*4.f),
             rubber?75.f:aluminium?85.f:125.f,rubber?65.f:aluminium?85.f:115.f};
   nodes.emplace(part.id,node);
   vertices.push_back({part.id,node.capacity,false});
  }
  for(const auto& edge:potential)if(reachable[edge.a])
   contacts.push_back({index[edge.a],index[edge.b],edge.conductance});
 }

 template<class Attached>
 void step(float dt,float ambient,map<int,float>& motors,const Attached& attached){
  if(vertices.empty())return;
  dt=max(0.f,dt);
  for(auto& vertex:vertices){
   vertex.active=attached(vertex.id);
   vertex.rate=vertex.deltaJ=0;
   if(vertex.motor){
    auto motor=motors.find(vertex.id);
    vertex.active=vertex.active&&motor!=motors.end();
    if(vertex.active)vertex.celsius=motor->second;
   }else{
    auto& node=nodes.at(vertex.id);
    if(!node.initialized){node.celsius=ambient;node.initialized=true;}
    vertex.celsius=node.celsius;
   }
  }

  for(const auto& edge:contacts){
   auto& a=vertices[edge.a];
   auto& b=vertices[edge.b];
   if(!a.active||!b.active)continue;
   a.rate+=edge.conductance;
   b.rate+=edge.conductance;
  }
  for(auto& vertex:vertices)vertex.rate/=vertex.capacity;

  // Read every edge from the same temperature snapshot. Opposite energy
  // increments conserve heat, and the per-endpoint rate bound keeps the
  // total temperature change within the neighbors' range even for a long step.
  for(const auto& edge:contacts){
   auto& a=vertices[edge.a];
   auto& b=vertices[edge.b];
   if(!a.active||!b.active)continue;
   double exchangeDt=dt/(1.+dt*(a.rate+b.rate));
   double q=edge.conductance*(a.celsius-b.celsius)*exchangeDt;
   a.deltaJ-=q;
   b.deltaJ+=q;
  }
  for(const auto& vertex:vertices){
   float celsius=vertex.celsius+vertex.deltaJ/vertex.capacity;
   if(vertex.motor){
    if(vertex.active)motors.at(vertex.id)=celsius;
    continue;
   }
   auto& node=nodes.at(vertex.id);
   // Detached parts keep their temperature and continue to cool in air.
   if(celsius!=ambient)celsius+=(ambient-celsius)*(-expm1f(-node.airConductance*dt/node.capacity));
   node.celsius=celsius;
   node.remaining=1.f-.65f*clamp((celsius-node.softeningStart)/node.softeningSpan,0.f,1.f);
  }
 }
};
