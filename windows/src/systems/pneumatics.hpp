#pragma once
#include "assembly.hpp"
#include <functional>
// Isothermal compressed air. airLitres is equivalent free air at ambient
// pressure, not the physical volume of the receiver.
struct PneumaticNetwork {
 bool enabled=false;
 int compressor=0,receiver=0;
 float pressure=0,airLitres=0,usedKW=0,flow=0,area=0,volume=50,maxPressure=.8f,maxFlow=120;
 vector<FluidHose> hoses;
 set<int> poweredRams;
 static constexpr float ambient=.101325f;
 void build(const Plan& p){
  *this=PneumaticNetwork();auto& n=p.pneumatics;
  enabled=n.enabled;compressor=n.compressorId;receiver=n.receiverId;
  maxPressure=n.maxMPa;maxFlow=n.flowLmin;volume=n.volumeL;
  float r=n.boreMm*.0005f;area=PI*r*r;airLitres=volume;hoses=p.fluids.hoses;
 }
 void step(float dt,float shaftKW,int activeRams,const Plan& plan,const std::function<float(int)>& health){
  poweredRams.clear();usedKW=flow=0;
  if(!enabled)return;
  auto* tank=plan.find(receiver);auto* motorPart=plan.find(compressor);
  if(!tank||tank->k!=Cistern){pressure=0;return;}
  if(health(receiver)<=.01f){pressure=0;airLitres=volume;return;}
  float tick=max(0.f,dt);
  float leak=(1-clamp(health(receiver),0.f,1.f))*maxFlow*.25f;
  airLitres=max(volume,airLitres-leak*tick/60.f);
  pressure=clamp((airLitres/volume-1)*ambient,0.f,maxPressure);
  map<int,int> group;
  for(auto& h:hoses)if(h.kind==3&&h.open&&health(h.from)>.01f&&health(h.to)>.01f)
   {group[h.from]=h.from;group[h.to]=h.to;}
  auto root=[&](int id){while(group[id]!=id)id=group[id];return id;};
  for(auto& h:hoses)if(h.kind==3&&h.open&&health(h.from)>.01f&&health(h.to)>.01f&&group.count(h.from)&&group.count(h.to)){
   int a=root(h.from),b=root(h.to);if(a!=b)group[max(a,b)]=min(a,b);
  }
  if(group.count(receiver)){
   int r=root(receiver);
   for(auto& p:plan.parts)if(p.k==Ram&&health(p.id)>.01f&&group.count(p.id)&&root(p.id)==r)poweredRams.insert(p.id);
   if(motorPart&&motor(motorPart->k)&&health(compressor)>.01f&&group.count(compressor)&&root(compressor)==r&&shaftKW>0){
    // Isothermal compression work per litre of free air, with 70% efficiency.
    float work=ambient*max(.01f,logf(1+max(.001f,pressure)/ambient))/.70f;
    float rate=min(maxFlow*clamp(health(compressor),0.f,1.f),shaftKW*60.f/work);
    float capacity=volume*(1+maxPressure/ambient);
    float added=min(max(0.f,capacity-airLitres),rate*tick/60.f);
    airLitres+=added;usedKW=tick>0?added*work/tick:0;
   }
  }
  pressure=clamp((airLitres/volume-1)*ambient,0.f,maxPressure);
  if(activeRams>0&&!poweredRams.empty()&&pressure>.02f){
   flow=min(maxFlow,max(0.f,(airLitres-volume)*60.f/max(tick,.000001f)));
   airLitres=max(volume,airLitres-flow*tick/60.f);
   pressure=clamp((airLitres/volume-1)*ambient,0.f,maxPressure);
  }
 }
 float force(int id)const{return poweredRams.count(id)?pressure*1.e6f*area:0.f;}
 float velocity(int id,int activeRams)const{
  return poweredRams.count(id)?flow*.001f/60.f/max(area,.000001f)/max(1,activeRams)/(1+pressure/ambient):0.f;
 }
};
