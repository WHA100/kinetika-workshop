#pragma once
#include "experiments.hpp"
namespace Lab {
inline bool comparisonRig(const fs::path& dir,const Plan& base){
 auto mat=output(dir/"materials.csv");
 mat<<"material,peak_force_N,peak_deflection_m,residual_m\n";
 bool ok=true;
 for(int m=1;m<=4;m++){
  Plan p;p.preset(4);p.zone=0;p.constants=base.constants;
  int id=p.add(Plate,{0,4,0});p.find(id)->material=m;
  Simulation s(p);
  int node=SoftBody::ring(2,2,1);
  V target=s.nodePoint(id,node)+Y*.15f;
  float peak=0,def=0;
  for(int i=0;i<180;i++){
   s.pull={id,node,target};s.step({},dt);
   peak=max(peak,s.pull.force);
   if(s.soft.count(id))def=max(def,s.soft.at(id).deflection);
  }
  s.pull={};for(int i=0;i<120;i++)s.step({},dt);
  float residual=s.permanent(id);
  ok&=isfinite(peak)&&isfinite(def)&&isfinite(residual);
  mat<<m<<","<<peak<<","<<def<<","<<residual<<"\n";
 }
 mat.close();
 auto suspension=output(dir/"suspension.csv");
 suspension<<"stiffness_scale,wheel_id,peak_load_N,peak_travel_m,final_load_N\n";
 for(float scale:{.5f,1.f,2.f}){
  Plan p;p.preset(33);p.zone=0;p.constants=base.constants;p.constants.stiffness=scale;
  V start=spawnPoint(0)+Y*.8f;
  Simulation s(p,false,nullptr,pos(),0,&start);
  map<int,float> loads,travel;
  for(int i=0;i<360;i++){
   s.step({},dt);
   for(auto& [id,w]:s.wheels){loads[id]=max(loads[id],w.load);travel[id]=max(travel[id],abs(w.travel));}
  }
  for(auto& [id,w]:s.wheels){
   ok&=isfinite(loads[id])&&isfinite(travel[id])&&isfinite(w.load);
   suspension<<scale<<","<<id<<","<<loads[id]<<","<<travel[id]<<","<<w.load<<"\n";
  }
 }
 return ok;
}
}
