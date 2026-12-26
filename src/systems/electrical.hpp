#pragma once
#include "assembly.hpp"
#include <functional>
// DC energy model. kW, kWh, seconds. Each connected island balances locally.
struct ElectricalNetwork {
 struct Cell {int id=0;float capacity=0,charge=0,rate=0;};
 struct Source {int id=0;float rating=0;};
 struct Load {int id=0;float rating=0;};
 vector<Cell> cells;
 vector<Source> generators;
 vector<Load> loads;
 vector<ElectricalWire> wires;
 map<int,int> island;
 map<int,float> limits;
 map<int,float> sourceUsed;
 float generatedKW=0,deliveredKW=0,chargedKW=0,dischargedKW=0;
 bool enabled=false;
 void build(const Plan& plan){
  *this=ElectricalNetwork();
  enabled=plan.electrical.enabled;wires=plan.electrical.wires;
  for(auto& p:plan.parts){
   if(p.k==Battery||p.k==PackXL){
    float cap=p.k==Battery?18.f:36.f;
    cells.push_back({p.id,cap,cap,p.k==Battery?180.f:360.f});
   }else if(const Motor* m=motor(p.k)){
    if(m->cylinders)generators.push_back({p.id,m->kw*.25f});
    else loads.push_back({p.id,float(m->kw)});
   }
  }
 }
 void begin(float dt,const std::function<bool(int)>& alive,bool fuel){
  island.clear();limits.clear();sourceUsed.clear();
  generatedKW=deliveredKW=chargedKW=dischargedKW=0;
  if(!enabled)return;
  auto add=[&](int id){if(alive(id))island[id]=id;};
  for(auto& c:cells)add(c.id);
  for(auto& s:generators)add(s.id);
  for(auto& l:loads)add(l.id);
  // Wires may connect arbitrary structural junctions.
  for(auto& w:wires){add(w.from);add(w.to);}
  auto root=[&](int id){while(island[id]!=id)id=island[id];return id;};
  for(auto& w:wires)if(w.closed&&island.count(w.from)&&island.count(w.to)){
   int a=root(w.from),b=root(w.to);if(a!=b)island[max(a,b)]=min(a,b);
  }
  for(auto& entry:island)entry.second=root(entry.first);
  map<int,float> supply,demand;
  for(auto& c:cells)if(island.count(c.id))supply[island[c.id]]+=min(c.rate,c.charge*3600/max(dt,1.e-6f));
  if(fuel)for(auto& s:generators)if(island.count(s.id))supply[island[s.id]]+=s.rating;
  for(auto& l:loads)if(island.count(l.id))demand[island[l.id]]+=l.rating;
  for(auto& l:loads)if(island.count(l.id)){
   int r=island[l.id];limits[l.id]=l.rating*min(1.f,supply[r]/max(1.f,demand[r]));
  }
 }
 float available(int id)const{
  auto it=limits.find(id);return it==limits.end()?0.f:it->second;
 }
 // Demand is actual mechanical electrical load per motor, in kW.
 void finish(float dt,const map<int,float>& demand,bool fuel,const std::function<bool(int)>& alive){
  if(!enabled)return;
  map<int,float> need;
  for(auto& l:loads)if(island.count(l.id)){
   auto it=demand.find(l.id);
   if(it!=demand.end())need[island[l.id]]+=clamp(it->second,0.f,available(l.id));
  }
  map<int,float> gen;
  for(auto& s:generators)if(fuel&&island.count(s.id)&&alive(s.id)){
   int r=island[s.id];float used=min(s.rating,need[r]);
   need[r]-=used;gen[r]+=s.rating-used;generatedKW+=used;sourceUsed[s.id]+=used;
  }
  for(auto& c:cells)if(island.count(c.id)&&alive(c.id)){
   int r=island[c.id];float used=min(min(c.rate,c.charge*3600/max(dt,1.e-6f)),need[r]);
   c.charge=max(0.f,c.charge-used*dt/3600);need[r]-=used;dischargedKW+=used;
   float charge=min(min(c.rate,(c.capacity-c.charge)*3600/max(dt,1.e-6f)),gen[r]);
   c.charge=min(c.capacity,c.charge+charge*dt/3600);gen[r]-=charge;chargedKW+=charge;
   // Attribute charging to generators in deterministic order.
   float left=charge;
   for(auto& s:generators)if(fuel&&alive(s.id)&&island.count(s.id)&&island[s.id]==r){
    float extra=min(left,max(0.f,s.rating-sourceUsed[s.id]));
    sourceUsed[s.id]+=extra;generatedKW+=extra;left-=extra;
   }
  }
  deliveredKW=generatedKW+dischargedKW-chargedKW;
 }
 float totalCharge()const{float q=0;for(auto& c:cells)q+=c.charge;return q;}
};
