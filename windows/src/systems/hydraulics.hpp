#pragma once
#include "assembly.hpp"
#include <functional>
// Lumped closed-loop hydraulics. Pressure MPa, flow L/min, force N, speed m/s.
struct HydraulicNetwork {
 bool enabled=false;
 float pressure=0,flow=0,fluidLitres=0,usedKW=0,area=0;
 int pump=0,reservoir=0;
 float maxPressure=16,maxFlow=30;
 vector<FluidHose> hoses;
 set<int> poweredRams;
 void build(const Plan& p){
  *this=HydraulicNetwork();
  const auto& h=p.hydraulics;
  enabled=h.enabled;pump=h.pumpId;reservoir=h.reservoirId;
  maxPressure=h.pressureMPa;maxFlow=h.flowLmin;
  float radius=h.boreMm*.0005f;area=PI*radius*radius;
  hoses=p.fluids.hoses;
  fluidLitres=100;
 }
 void step(float dt,float shaftKW,int activeRams,const Plan& plan,const std::function<float(int)>& health){
  poweredRams.clear();flow=usedKW=0;
  if(!enabled)return;
  auto* tank=plan.find(reservoir);
  auto* motorPart=plan.find(pump);
  if(!tank||tank->k!=Cistern||!motorPart||!motor(motorPart->k)||health(reservoir)<=.01f||health(pump)<=.01f){
   pressure=max(0.f,pressure-max(0.f,dt)*maxPressure*5);return;
  }
  fluidLitres=max(0.f,fluidLitres-max(0.f,dt)*(1-health(reservoir))*5.f);
  map<int,int> group;
  for(auto& h:hoses)if(h.kind==2&&h.open&&health(h.from)>.01f&&health(h.to)>.01f){
   group[h.from]=h.from;group[h.to]=h.to;
  }
  auto root=[&](int id){while(group[id]!=id)id=group[id];return id;};
  for(auto& h:hoses)if(h.kind==2&&h.open&&health(h.from)>.01f&&health(h.to)>.01f&&group.count(h.from)&&group.count(h.to)){
   int a=root(h.from),b=root(h.to);if(a!=b)group[max(a,b)]=min(a,b);
  }
  if(!group.count(pump)||!group.count(reservoir)||root(pump)!=root(reservoir)||fluidLitres<=.01f){
   pressure=max(0.f,pressure-max(0.f,dt)*maxPressure*5);return;
  }
  for(auto& p:plan.parts)if(p.k==Ram&&health(p.id)>.01f&&group.count(p.id)&&root(p.id)==root(pump))poweredRams.insert(p.id);
  if(poweredRams.empty()||shaftKW<=0){
   pressure=max(0.f,pressure-max(0.f,dt)*maxPressure*5);return;
  }
  float leak=(1-clamp(health(reservoir),0.f,1.f))*maxFlow*.2f;
  fluidLitres=max(0.f,fluidLitres-leak*max(0.f,dt)/60.f);
  float limit=maxFlow*clamp(fluidLitres/10.f,0.f,1.f)*clamp(health(pump),0.f,1.f);
  float target=min(maxPressure,max(0.f,shaftKW)*60.f/max(.1f,limit));
  pressure=approach(pressure,target,max(0.f,dt)*maxPressure*5.f);
  flow=min(limit,max(0.f,shaftKW)*60.f/max(.1f,pressure));
  usedKW=min(max(0.f,shaftKW),pressure*flow/60.f)*(activeRams>0?1.f:0.f);
 }
 float force(int id)const{return poweredRams.count(id)?pressure*1.e6f*area:0.f;}
 float velocity(int id,int activeRams)const{
  return poweredRams.count(id)?flow*.001f/60.f/max(area,.000001f)/max(1,activeRams):0.f;
 }
};
