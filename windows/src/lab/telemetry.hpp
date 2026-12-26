#pragma once
#include "experiments.hpp"
#include <zlib.h>
#include <utility>
namespace Lab {
struct Stream {
 gzFile handle=nullptr;
 explicit Stream(fs::path p,const char* columns){
#ifdef _WIN32
  handle=gzopen_w(p.c_str(),"wb1");
#else
  handle=gzopen(p.c_str(),"wb1");
#endif
  if(!handle)throw runtime_error("Cannot open "+p.string());
  gzbuffer(handle,256*1024);gzputs(handle,columns);
 }
 template<class... A>void row(const char* fmt,A... values){
  if(gzprintf(handle,fmt,values...)<=0)throw runtime_error("Telemetry write failed");
 }
 void close(){auto f=exchange(handle,nullptr);if(f&&gzclose(f)!=Z_OK)throw runtime_error("Incomplete telemetry file");}
 ~Stream(){if(handle)gzclose(handle);}
};
struct Telemetry {
 fs::path dir;
 Stream nodes{dir/"nodes.csv.gz","frame,kind,id,index,x_m,y_m,z_m,vx_mps,vy_mps,vz_mps\n"};
 Stream bonds{dir/"bonds.csv.gz","frame,kind,id,index,a,b,initial_m,rest_m,strain,force_N,stress_proxy_Pa,broken\n"};
 ofstream timeline=output(dir/"timeline.csv"),loads=output(dir/"loads.csv"),contacts=output(dir/"contacts.csv"),wheels=output(dir/"wheels.csv");
 vector<V> previous;
 int tick=0,ordinal=0,first=-1,deepTick=0,fastTick=0,stressTick=0,stressId=0,maxGTick=0;
 double mass0=0,peakError=0;
 float deep=0,fast=0,stress=0,maxG=0,depth=0,normal=0,maxStep=0;
 bool finite=true;
 explicit Telemetry(const fs::path& path,Simulation& s):dir(path){
  timeline<<"frame,sim_s,video_s,contact,dynamic_mass_kg,com_x_m,com_y_m,com_z_m,px_Ns,py_Ns,pz_Ns,kinetic_J,rotational_J,speed_mps,smoothed_g,max_dent_m,beam_failures,pieces,max_depth_m,normal_impulse_sum_Ns,max_node_speed_mps,physics_ms,render_ms,rss_MiB\n";
  loads<<"frame,kind,id,group,material,mass_kg,stiffness_scale,max_abs_strain,peak_abs_N,peak_stress_proxy_Pa,broken_bonds,detached,mount_dose\n";
  wheels<<"frame,id,load_N,travel_m,slip,turn_rad,camber_rad,detached\n";
  contacts<<"frame,type,group,x_m,y_m,z_m,nx,ny,nz,normal_Ns,mean_N,depth_m,object_a,object_b\n";
  previous.resize(s.nodesCount());mass0=Measurements(s).weight;
 }
 void node(char kind,int id,int i,V p,V initial){
  auto& prior=previous.at(ordinal++);V v=tick?(p-prior)/dt:initial;prior=p;
  nodes.row("%d,%c,%d,%d,%.9g,%.9g,%.9g,%.7g,%.7g,%.7g\n",tick,kind,id,i,p.x(),p.y(),p.z(),v.x(),v.y(),v.z());
  finite&=good(p)&&good(v);maxStep=max(maxStep,v.length());
  if(maxStep>fast){fast=maxStep;fastTick=tick;}
 }
 struct Peak{float strain=0,force=0,pressure=0;};
 void edge(Peak& peak,char kind,int id,int index,int a,int b,float length,float initial,float rest,float force,bool broken,float area){
  float strain=(length-initial)/max(.000001f,initial);
  if(broken)force=0;
  float pressure=force/max(.0000001f,area);
  finite&=isfinite(strain)&&isfinite(force)&&isfinite(pressure)&&isfinite(rest);
  peak.strain=max(peak.strain,abs(strain));peak.force=max(peak.force,abs(force));peak.pressure=max(peak.pressure,abs(pressure));
  if(abs(pressure)>stress){stress=abs(pressure);stressTick=tick;stressId=id;}
  // Store every bond on every tick; no thinning near impact.
  bonds.row("%d,%c,%d,%d,%d,%d,%.6g,%.6g,%.6g,%.6g,%.6g,%d\n",tick,kind,id,index,a,b,initial,rest,strain,force,pressure,int(broken));
 }
 void load(char kind,int id,int group,Str name,float mass,float k,Peak p,int failures,bool lost,float dose){
  loads<<tick<<","<<kind<<","<<id<<","<<group<<","<<name<<","<<mass<<","<<k<<","<<p.strain<<","<<p.force<<","<<p.pressure<<","<<failures<<","<<lost<<","<<dose<<"\n";
 }
 void sample(Simulation& s,int frame){
  tick=frame;ordinal=0;maxStep=0;depth=normal=0;
  if(s.bench.samples&&first<0)first=frame;
  if(s.accG>maxG){maxG=s.accG;maxGTick=frame;}
  auto hit=[&](const char* type,int group,V p,V n,float j,float penetration,Str a,Str b){
   contacts<<frame<<","<<type<<","<<group<<","<<p.x()<<","<<p.y()<<","<<p.z()<<","<<n.x()<<","<<n.y()<<","<<n.z()<<","<<j<<","<<j/dt<<","<<penetration<<","<<a<<","<<b<<"\n";
   normal+=abs(j);depth=max(depth,penetration);
   finite&=good(p)&&good(n)&&isfinite(j)&&isfinite(penetration);
  };
  auto name=[&](const btCollisionObject* body,int slot)->Str{
   if(auto i=s.looseContacts.find(body);i!=s.looseContacts.end())return "part_"+num(i->second.first)+"_"+num(i->second.second);
   if(body==s.ground)return "ground";
   if(body->getUserIndex()==5)return "wall";
   if(body==s.sled)return "sled";
   for(auto& [key,link]:s.links)if(link.body==body){
    if(slot>=0&&slot<link.shape->getNumChildShapes())return "mounted_"+num(link.shape->getChildShape(slot)->getUserIndex());
    return "group_"+num(key);
   }
   for(auto& [key,l]:s.pads)for(int j=0;j<l.N;j++)if(l.nodes[j]==body)return "pad_"+num(key)+"_"+num(j);
   return "prop";
  };
  for(int m=0;m<s.dispatcher.getNumManifolds();m++){
   auto* pair=s.dispatcher.getManifoldByIndexInternal(m);
   auto vehicle=[](auto* b){auto* h=b->getBroadphaseHandle();return h&&(h->m_collisionFilterGroup&(2|8|16|64));};
   if(!vehicle(pair->getBody0())&&!vehicle(pair->getBody1()))continue;
   for(int i=0;i<pair->getNumContacts();i++){
    auto& p=pair->getContactPoint(i);
    if(p.getDistance()<=0||p.getAppliedImpulse()>0)
     hit("bullet",-1,p.getPositionWorldOnB(),p.m_normalWorldOnB,p.getAppliedImpulse(),max(0.f,-p.getDistance()),name(pair->getBody0(),p.m_index0),name(pair->getBody1(),p.m_index1));
   }
  }
  if(depth>deep){deep=depth;deepTick=tick;}
  for(auto& [id,w]:s.wheels){
   bool loose=s.broken.count(id);
   wheels<<frame<<","<<id<<","<<(loose?0:w.load)<<","<<w.travel<<","<<w.slip<<","<<w.turn<<","<<w.camber<<","<<loose<<"\n";
  }
  for(auto& [id,f]:s.frames)if(f.enabled){
   auto& g=s.links.at(id);auto t=s.base(id);auto& h=g.hit;
   if(h.impulse>0)hit("frame",id,h.at,h.j.length2()>1.e-10f?h.j.normalized():O,h.impulse*g.mass,0,"group_"+num(id),h.wall?"wall":"obstacle");
   int i=0;for(auto& n:f.nodes)node('F',id,i++,t*n.x,g.body->getVelocityInLocalPoint(t*n.x-g.body->getCenterOfMassPosition()));
   float sum=0;for(auto& b:f.bonds)sum+=b.length;
   V dims=f.hi-f.lo;float area=dims.x()*dims.y()*dims.z()/max(.0001f,sum);
   Peak peak;i=0;
   for(auto& b:f.bonds){
    float len=(f.nodes[b.a].x-f.nodes[b.b].x).length();
    float force=f.active&&!g.retired?-b.lambda*g.mass*16/(Chassis::N*dt*dt):0;
    edge(peak,'F',id,i++,b.a,b.b,len,b.length,b.rest,force,b.snapped,area);
   }
   load('F',id,id,"frame",g.mass,1,peak,f.fractured,g.retired,0);
  }
  for(auto& [id,b]:s.soft){
   auto& p=*s.plan.find(id);int i=0;
   auto* body=s.broken.count(id)?s.broken.at(id):s.links.at(p.group()).body;
   for(;i<b.N;i++){
    auto pt=s.nodePoint(id,i);node('S',id,i,pt,body->getVelocityInLocalPoint(pt-body->getCenterOfMassPosition()));
   }
   float sum=0;for(auto& e:b.beams)sum+=e.initial;
   float area=b.dim.x()*b.dim.y()*b.dim.z()/max(.0001f,sum);
   Peak peak;i=0;
   for(auto& e:b.beams){
    float len=(b.nodes[e.a].x-b.nodes[e.b].x).length();
    edge(peak,'S',id,i++,e.a,e.b,len,e.initial,e.rest,-e.lambda*b.mass/(dt*dt),e.snapped,area);
   }
   load('S',id,p.group(),defs[p.k].file,p.mass(),b.stiffness,peak,b.fractures,s.broken.count(id),s.loadDose.count(id)?s.loadDose.at(id):0);
  }
  for(auto& [id,l]:s.pads){
   auto pts=l.positions();int i=0;
   for(;i<l.N;i++)node('P',id,i,pts[i],l.nodes[i]->getLinearVelocity());
   float sum=0;for(auto& b:l.edges)sum+=b.rest;
   auto& p=*s.plan.find(id);V d=p.size();float area=d.x()*d.y()*d.z()/max(.0001f,sum);
   Peak peak;i=0;
   for(auto& b:l.edges)edge(peak,'P',id,i++,b.i,b.j,(pts[b.i]-pts[b.j]).length(),b.rest,b.rest,-b.lambda*l.mass/(dt*dt),l.torn&&b.crosses(),area);
   load('P',id,p.group(),defs[p.k].file,p.mass(),1,peak,l.fractures,l.torn,l.work);
  }
  if(ordinal!=int(previous.size()))throw runtime_error("Node topology changed");
 }
 void log(Simulation& s,double physics,double render){
  Measurements m(s);peakError=max(peakError,abs(m.weight-mass0));
  finite&=m.valid&&isfinite(s.accG)&&isfinite(s.maxDent);
  auto vec3=[&](V v){timeline<<v.x()<<","<<v.y()<<","<<v.z()<<",";};
  timeline<<tick<<","<<tick/120.<<","<<tick/30.<<","<<(tick==first)<<","<<m.weight<<",";
  vec3(m.center);vec3(m.momentum);
  timeline<<m.energy<<","<<m.spin<<","<<s.links.at(0).body->getLinearVelocity().dot(s.base().getBasis()*-Z)<<","<<s.accG<<","<<s.maxDent<<","<<s.ruptures<<","<<s.pieceCount()<<","<<depth<<","<<normal<<","<<maxStep<<","<<physics<<","<<render<<","<<rss()<<"\n";
 }
 void close(){nodes.close();bonds.close();timeline.close();contacts.close();loads.close();wheels.close();}
};
}
