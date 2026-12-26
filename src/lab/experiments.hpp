#pragma once
#include "physics.hpp"
#include "instrumentation.hpp"
#include <iomanip>
#include <iostream>
namespace Lab {
namespace fs=std::filesystem;
constexpr float dt=1.f/120;
using KinetikaCore::Clock;
using KinetikaCore::elapsed;
using KinetikaCore::rss;
bool good(V p){return isfinite(p.x())&&isfinite(p.y())&&isfinite(p.z());}
ofstream output(fs::path file){
 ofstream out;out.exceptions(ios::failbit|ios::badbit);out.open(file);out<<setprecision(9);return out;
}
void status(fs::path dir,Str line){
 output(dir/"progress.tmp")<<line<<"\n";
 fs::rename(dir/"progress.tmp",dir/"progress.txt");
}
struct Measurements{
 double weight=0,energy=0,spin=0;
 V momentum=O,center=O;
 bool valid=true;
 void add(Body* b){
  if(!b->getInvMass()||!b->isInWorld())return;
  float mass=1/b->getInvMass();
  V p=b->getCenterOfMassPosition(),v=b->getLinearVelocity(),w=b->getAngularVelocity();
  valid&=good(p)&&good(v)&&good(w)&&isfinite(mass)&&isfinite(b->getOrientation().length2());
  weight+=mass;center+=p*mass;momentum+=v*mass;energy+=.5*mass*v.length2();
  auto inv=b->getInvInertiaDiagLocal();auto local=b->getWorldTransform().getBasis().transpose()*w;
  for(int j=0;j<3;j++)if(inv[j]>0)spin+=.5*local[j]*local[j]/inv[j];
 }
 explicit Measurements(Simulation& s){
  for(auto& [id,g]:s.links)if(!g.retired)add(g.body);
  for(auto& [id,b]:s.broken)if(!s.fragments.count(id))add(b);
  for(auto& [id,set]:s.fragments)for(auto& part:set)add(part.body);
  for(auto& [id,l]:s.pads)for(auto* node:l.nodes)add(node);
  if(weight>0)center/=weight;
  valid&=good(center)&&good(momentum)&&isfinite(energy+spin);
 }
};
bool references(const fs::path& dir){
 fs::create_directories(dir);
 auto f=output(dir/"reference.csv");
 f<<"experiment,measured,expected,absolute_tolerance,pass\n";
 bool ok=true;
 auto compare=[&](Str name,double value,double target,double tolerance){
  bool pass=isfinite(value)&&abs(value-target)<=tolerance;ok&=pass;
  f<<name<<","<<value<<","<<target<<","<<tolerance<<","<<pass<<"\n";
 };
 Plan p;p.preset(33);
 // Isolated probes are outside the range. Integrate with the world's
 // production Bullet solver. Disable damping and all external impulses.
 {
  Simulation s(p);
  auto probe=[&](float x,float kg,float vx){
   auto* b=s.create(s.make<btSphereShape>(.5),kg,pos({x,120,0}),1);
   b->setGravity(O);b->setFriction(0);b->setRestitution(1);b->setDamping(0,0);
   b->setLinearVelocity(X*vx);return b;
  };
  auto* a=probe(-2,2,4);auto* b=probe(2,1,-2);
  auto* c=probe(110,1,0);c->setGravity(-Y*9.81f);
  for(int t=0;t<120;t++)s.world.stepSimulation(dt,0);
  V va=a->getLinearVelocity(),vb=b->getLinearVelocity();
  compare("elastic_velocity_a_mps",va.x(),0,.01);
  compare("elastic_velocity_b_mps",vb.x(),6,.01);
  compare("momentum_error_kg_mps",(va*2+vb-X*6).length(),0,.002);
  compare("kinetic_J",va.length2()+.5*vb.length2(),18,.06);
  compare("freefall_vy_mps",c->getLinearVelocity().y(),-9.81,.001);
  compare("freefall_y_m",c->getCenterOfMassPosition().y(),120-4.905,.045);
 }
 {
  Simulation s(p);float total=0;
  for(int i=0;i<360;i++)s.step({},dt);
  for(auto& [id,w]:s.wheels)total+=w.load;
  compare("suspension_load_over_weight",total/(s.totalMass*9.81),1,.06);
  compare("unforced_parts_lost",s.pieceCount(),0,0);
 }
 for(int speed:{64,140,200}){
  p.preset(24);p.zone=2;Simulation s(p);
  auto initial=Measurements(s);s.startTest(speed);
  double minMass=initial.weight,maxMass=minMass;float wheelDepth=0;bool wheelHit=false;
  for(int j=0;j<250&&s.bench.running;j++){
   s.step({},dt);auto m=Measurements(s);
   if(speed==140)for(int i=0;i<s.dispatcher.getNumManifolds();i++){
    auto* pair=s.dispatcher.getManifoldByIndexInternal(i);
    auto* a=pair->getBody0();auto* b=pair->getBody1();
    if(b->getUserIndex()==5)swap(a,b);
    auto it=s.looseContacts.find(b);
    if(a->getUserIndex()!=5||it==s.looseContacts.end()||s.tick-s.released.at(b)>1)continue;
    if(!isWheel(s.plan.find(it->second.first)->k)||it->second.second>=0)continue;
    for(int k=0;k<pair->getNumContacts();k++){
     wheelHit|=pair->getContactPoint(k).getAppliedImpulse()>0;
     wheelDepth=max(wheelDepth,-pair->getContactPoint(k).getDistance());
    }
   }
   minMass=min(minMass,m.weight);maxMass=max(maxMass,m.weight);
   if(!m.valid){compare("finite",0,1,0);break;}
  }
  if(speed==140){
   compare("released_wheel_registered",wheelHit,1,0);
   compare("released_wheel_first_step_depth_m",wheelDepth,0,.01);
  }
  auto tag="crash_"+num(speed);
  compare(tag+"_complete",s.bench.done,1,0);
  compare(tag+"_entry_kmh",s.bench.entry,speed,1.5);
  compare(tag+"_mass_range_kg",maxMass-minMass,0,.025);
  compare(tag+"_deformed",s.maxDent>.01f,1,0);
 }
 f.close();return ok;
}
}
