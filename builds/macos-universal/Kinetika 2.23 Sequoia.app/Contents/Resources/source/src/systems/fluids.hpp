#pragma once
#include "assembly.hpp"
#include <functional>
// Volumes in litres. Hoses connect tanks and consumers in independent circuits.
struct FluidNetwork {
 struct TankState {int id=0,kind=0;float litres=0,capacity=0;};
 vector<TankState> tanks;
 vector<FluidHose> hoses;
 map<int,int> fuelIsland,coolIsland;
 bool enabled=false;
 float leaked=0,consumed=0;
 void build(const Plan& plan){
  *this=FluidNetwork();enabled=plan.fluids.enabled;hoses=plan.fluids.hoses;
  for(auto& p:plan.parts){
   float cap=p.k==Tank?35.f:p.k==TankXL?70.f:p.k==Cistern?100.f:0.f;
   if(cap)tanks.push_back({p.id,p.k==Cistern?1:0,cap,cap});
  }
 }
 void begin(float dt,const std::function<float(int)>& health){
  fuelIsland.clear();coolIsland.clear();
  if(!enabled)return;
  auto connect=[&](int kind,map<int,int>& groups){
   for(auto& h:hoses)if(h.kind==kind&&h.open&&health(h.from)>.01f&&health(h.to)>.01f){groups[h.from]=h.from;groups[h.to]=h.to;}
   auto root=[&](int id){while(groups[id]!=id)id=groups[id];return id;};
   for(auto& h:hoses)if(h.kind==kind&&h.open&&groups.count(h.from)&&groups.count(h.to)){
    int a=root(h.from),b=root(h.to);if(a!=b)groups[max(a,b)]=min(a,b);
   }
   for(auto& p:groups)p.second=root(p.first);
  };
  connect(0,fuelIsland);connect(1,coolIsland);
  for(auto& t:tanks){
   float damage=clamp(1-health(t.id),0.f,1.f);
   float loss=min(t.litres,damage*damage*8.f*max(0.f,dt));
   t.litres-=loss;leaked+=loss;
  }
 }
 float available(int consumer,int kind)const{
  const auto& groups=kind?coolIsland:fuelIsland;
  auto it=groups.find(consumer);if(it==groups.end())return 0;
  float total=0;
  for(auto& t:tanks){
   auto p=groups.find(t.id);
   if(t.kind==kind&&p!=groups.end()&&p->second==it->second)total+=t.litres;
  }
  return total;
 }
 // Fraction of connected coolant capacity still present after damage and leaks.
 float coolantFill(int consumer)const{
  auto it=coolIsland.find(consumer);if(it==coolIsland.end())return 0;
  float litres=0,capacity=0;
  for(auto& t:tanks){auto p=coolIsland.find(t.id);
   if(t.kind==1&&p!=coolIsland.end()&&p->second==it->second){litres+=t.litres;capacity+=t.capacity;}
  }
  return capacity>0?clamp(litres/capacity,0.f,1.f):0.f;
 }
 // Only tanks reachable by a requesting engine supply its fuel.
 float takeFuel(int consumer,float amount){
  auto it=fuelIsland.find(consumer);if(it==fuelIsland.end())return 0;
  float taken=0;
  for(auto& t:tanks)if(!t.kind){
   auto p=fuelIsland.find(t.id);
   if(p==fuelIsland.end()||p->second!=it->second)continue;
   float x=min(t.litres,max(0.f,amount-taken));t.litres-=x;taken+=x;
  }
  consumed+=taken;return taken;
 }
 float fuelTotal()const{float total=0;for(auto& t:tanks)if(!t.kind)total+=t.litres;return total;}
};
