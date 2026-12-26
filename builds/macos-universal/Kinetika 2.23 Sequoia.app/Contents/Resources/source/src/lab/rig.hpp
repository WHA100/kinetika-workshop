#pragma once
#include "experiments.hpp"
namespace Lab {
// A production Bullet free-fall rig, isolated from the vehicle and its supports.
inline bool dropRig(const fs::path& dir,float height,float mass){
 if(!isfinite(height)||height<.1f||height>500||!isfinite(mass)||mass<.1f||mass>10000)
  throw runtime_error("Недопустимые параметры стенда");
 Plan p;p.preset(33);Simulation s(p);
 auto* probe=s.create(s.make<btSphereShape>(.5f),mass,pos(V(10000,height+.5f,0)),1);
 probe->setGravity(-Y*9.81f);probe->setDamping(0,0);probe->setRestitution(0);
 auto f=output(dir/"rig.csv");
 f<<"step,time_s,height_m,velocity_mps,kinetic_J,potential_J\n";
 bool contact=false;float when=0;
 int steps=(int)ceilf((sqrtf(2*height/9.81f)+1)*120);
 for(int i=0;i<=steps;i++){
  V p=probe->getCenterOfMassPosition(),v=probe->getLinearVelocity();
  f<<i<<","<<i/120.f<<","<<p.y()-.5f<<","<<v.y()<<","<<.5f*mass*v.length2()<<","<<mass*9.81f*max(0.f,p.y()-.5f)<<"\n";
  if(p.y()<=.501f&&i>0){contact=true;when=i/120.f;break;}
  s.world.stepSimulation(dt,0);
 }
 f.close();
 float ideal=sqrtf(2*height/9.81f),error=abs(when-ideal);
 output(dir/"rig-result.csv")<<"height_m,mass_kg,impact_s,ideal_s,error_s,pass\n"<<height<<","<<mass<<","<<when<<","<<ideal<<","<<error<<","<<int(contact&&error<.025f)<<"\n";
 return contact&&error<.025f;
}
}
