#pragma once
#include "experiments.hpp"
namespace Lab {
// Articulated instrumented dummy in the production Bullet world.
inline bool dummyRig(const fs::path& dir,float height){
 if(!isfinite(height)||height<.1f||height>50)throw runtime_error("Недопустимая высота");
 Plan p;p.preset(33);Simulation s(p);
 V origin(10000,height+1.6f,0);
 auto limb=[&](V off,float radius,float length,float kg){
  auto* b=s.create(s.make<btCapsuleShape>(radius,length),kg,pos(origin+off),1);
  b->setDamping(.01f,.03f);return b;
 };
 auto* torso=limb(O,.19f,.46f,32);
 auto* head=limb(Y*.60f,.135f,.04f,5);
 auto* left=limb(V(-.105f,-.64f,0),.09f,.48f,11);
 auto* right=limb(V(.105f,-.64f,0),.09f,.48f,11);
 auto* la=limb(V(-.31f,-.13f,0),.065f,.43f,4);
 auto* ra=limb(V(.31f,-.13f,0),.065f,.43f,4);
 vector<btTypedConstraint*> joints;
 auto joint=[&](Body* a,Body* b,V anchor){
  auto* j=new btPoint2PointConstraint(*a,*b,a->getWorldTransform().inverse()*anchor,b->getWorldTransform().inverse()*anchor);
  s.world.addConstraint(j,true);joints.push_back(j);
 };
 joint(torso,head,origin+Y*.42f);joint(torso,left,origin+V(-.1f,-.32f,0));
 joint(torso,right,origin+V(.1f,-.32f,0));joint(torso,la,origin+V(-.2f,.15f,0));joint(torso,ra,origin+V(.2f,.15f,0));
 auto out=output(dir/"dummy.csv");out<<"step,time_s,head_y_m,head_speed_mps,head_accel_mps2,head_accel_g\n";
 V prev=head->getLinearVelocity();float peak=0;bool ok=true;
 for(int i=0;i<600;i++){
  s.world.stepSimulation(dt,0);
  V v=head->getLinearVelocity();float accel=(v-prev).length()/dt;prev=v;peak=max(peak,accel);
  ok&=isfinite(accel)&&good(head->getCenterOfMassPosition());
  out<<i<<","<<(i+1)*dt<<","<<head->getCenterOfMassPosition().y()<<","<<v.length()<<","<<accel<<","<<accel/9.81f<<"\n";
 }
 out.close();
 for(auto* j:joints){s.world.removeConstraint(j);delete j;}
 output(dir/"dummy-result.csv")<<"height_m,peak_head_accel_mps2,pass\n"<<height<<","<<peak<<","<<int(ok)<<"\n";
 return ok;
}
// A simply supported segmented beam with breakable hinge constraints.
inline bool bridgeRig(const fs::path& dir,float load){
 if(!isfinite(load)||load<1||load>100000)throw runtime_error("Недопустимая нагрузка");
 Plan p;p.preset(33);Simulation s(p);
 vector<Body*> beams;vector<btTypedConstraint*> joints;
 float x=10000;
 auto* anchor=s.create(s.make<btSphereShape>(.01f),0,pos(V(x,4,0)),1);
 for(int i=0;i<8;i++){
  auto* b=s.create(s.make<btBoxShape>(V(.49f,.12f,.45f)),100,pos(V(x+i+.5f,4,0)),1);
  beams.push_back(b);
 }
 auto join=[&](Body* a,Body* b,V pt){
  auto* j=new btHingeConstraint(*a,*b,a->getWorldTransform().inverse()*pt,b->getWorldTransform().inverse()*pt,Z,Z);
  j->setLimit(-.025f,.025f);j->setBreakingImpulseThreshold(8000*dt);s.world.addConstraint(j,true);joints.push_back(j);
 };
 join(anchor,beams[0],V(x,4,0));
 for(int i=1;i<8;i++)join(beams[i-1],beams[i],V(x+i,4,0));
 auto* end=s.create(s.make<btSphereShape>(.01f),0,pos(V(x+8,4,0)),1);
 join(beams.back(),end,V(x+8,4,0));
 auto out=output(dir/"bridge.csv");out<<"step,time_s,mid_y_m,deflection_m,active_joints\n";
 float peak=0;bool ok=true;
 for(int i=0;i<480;i++){
  beams[3]->applyCentralForce(-Y*load);beams[4]->applyCentralForce(-Y*load);
  s.world.stepSimulation(dt,0);
  float y=(beams[3]->getCenterOfMassPosition().y()+beams[4]->getCenterOfMassPosition().y())*.5f;
  int active=0;for(auto* j:joints)active+=j->isEnabled();
  peak=max(peak,4-y);ok&=isfinite(y);
  out<<i<<","<<(i+1)*dt<<","<<y<<","<<4-y<<","<<active<<"\n";
 }
 out.close();for(auto* j:joints){s.world.removeConstraint(j);delete j;}
 output(dir/"bridge-result.csv")<<"load_each_N,peak_deflection_m,pass\n"<<load<<","<<peak<<","<<int(ok)<<"\n";return ok;
}
}
