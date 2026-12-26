#pragma once
#include "physics.hpp"

// Record only display data. During review Bullet's live state stays untouched.
// Positions are saved at the same frequency as the solver, including the
// approach. The recording ends automatically with the timed crash test.
struct ReplayFrame {
 struct LinkState {T transform;V velocity,com;bool torn;};
 using Grid=array<V,SoftBody::NX*SoftBody::NY*SoftBody::NZ>;
 map<int,LinkState> link;
 map<int,T> loose;
 map<int,vector<pair<V,T>>> pieces;
 map<int,Grid> grids;
 map<int,Grid> bending;
 struct Section {
  vector<V> positions;
  vector<int> failed;
  float shortening=0,displacement=0;
 };
 map<int,Section> sections;
 struct State{float plastic,deflection,strain;vector<int> broken;};
 map<int,State> states;
 float flapAngle;bool braking;int gear,limit,cylinders,primary;
 struct PadFrame{Lattice::Points points;float strain,peak;bool torn;};
 map<int,PadFrame> pads;
 map<int,Wheel> wheels;
 map<int,float> wear,rotors;
 vector<T> props;
 float clock,speed,rpm,peakG,accG,maxDent,litres,energy,burn;
 int samples;
 // Stage B: optional observation snapshot at record time (outputs +
 // coefficient + faults). Replay show/seek restores it for display only;
 // the executor is never re-run during scrubbing. Old recordings without
 // it report hasRecord=false ("Нет записи сигнала", stage D HUD).
 bool hasLogicSnapshot=false;
 LogicInstance::Snapshot logicSnapshot{};
 float logicApplyScale=1;   // view-time display scale for the HUD
 explicit ReplayFrame(const Simulation& s):wheels(s.wheels),wear(s.wear),rotors(s.rotorPhase),
  clock(s.clock),speed(s.speed),rpm(s.rpm),peakG(s.peakG),accG(s.accG),maxDent(s.maxDent),
  litres(s.litres),energy(s.energy),burn(s.burn),samples(s.bench.samples){
   // Observation only; never re-executed. Absent for old recordings.
   hasLogicSnapshot=s.logic.awake()||!s.logic.empty();
   if(hasLogicSnapshot){logicSnapshot=s.logic.snapshot();logicApplyScale=logicSnapshot.positiveScale;}
  for(const auto& [id,g]:s.links)link[id]={g.body->getWorldTransform(),g.body->getLinearVelocity(),g.com,g.torn};
  for(const auto& [id,b]:s.broken)loose[id]=b->getWorldTransform();
  for(auto& [id,set]:s.fragments)for(auto& piece:set)pieces[id].push_back({piece.center,piece.body->getWorldTransform()});
  for(const auto& p:s.props)if(p.mass)props.push_back(p.body->getWorldTransform());
  for(auto& [id,l]:s.pads)pads[id]={l.positions(),l.strain,l.peak,l.torn};
  for(auto& [id,f]:s.frames)if(f.active){
   auto& section=sections[id];
   section.positions.reserve(Chassis::N);
   for(auto& n:f.nodes)section.positions.push_back(n.x);
   for(int j=0;j<f.bonds.size();j++)if(f.bonds[j].snapped)section.failed.push_back(j);
   section.shortening=f.shortening;section.displacement=f.displacement;
  }
  gear=s.gear;limit=s.limit;cylinders=s.cylinders;primary=s.primary;flapAngle=s.flapAngle;braking=s.braking;
  // Snapshot body already stored above; nothing else to capture.
  for(const auto& [id,body]:s.soft){
   auto& state=states[id];state={body.plastic,body.deflection,body.strain,{}};
   if(body.fractures)for(int j=0;j<body.beams.size();j++)if(body.beams[j].snapped)state.broken.push_back(j);
   if(s.frames.at(s.plan.find(id)->group()).active){
    auto& offsets=bending[id];
    for(int i=0;i<SoftBody::N;i++)offsets[i]=body.nodes[i].bend;
   }
   auto& grid=grids[id];
   for(size_t i=0;i<grid.size();i++)grid[i]=body.nodes[i].x;
  }
 }
 void show(Simulation& view,int frame,map<int,Body*>& debris)const{
  view.clock=clock;view.speed=speed;view.rpm=rpm;view.peakG=peakG;
  view.accG=accG;view.maxDent=maxDent;view.litres=litres;view.energy=energy;view.burn=burn;
  view.wheels=wheels;view.wear=wear;view.rotorPhase=rotors;
  for(auto& [id,state]:link){
   auto& g=view.links.at(id);g.com=state.com;g.torn=state.torn;
   Body* b=g.body;
   b->setWorldTransform(state.transform);b->setLinearVelocity(state.velocity);
  }
  size_t i=0;
  for(auto& p:view.props)if(p.mass)p.body->setWorldTransform(props.at(i++));
  view.broken.clear();view.fragments.clear();
  for(auto& [id,transform]:loose){
   auto& b=debris[id];
   if(!b)b=view.create(view.make<btEmptyShape>(),0,transform,4);
   b->setWorldTransform(transform);view.broken[id]=b;
  }
  for(auto& [id,set]:pieces){
   int i=0;
   for(auto& [center,t]:set){
    auto& b=debris[-(id*32+(++i))];
    if(!b)b=view.create(view.make<btEmptyShape>(),0,t,64);
    b->setWorldTransform(t);view.fragments[id].push_back({center,b});
   }
  }
  for(auto& [id,record]:pads){
   auto& l=view.pads.at(id);
   for(int j=0;j<Lattice::N;j++)l.nodes[j]->setWorldTransform(pos(record.points[j]));
   l.split(record.torn);l.previous=record.points;l.strain=record.strain;l.peak=record.peak;++l.revision;
  }
  view.gear=gear;view.limit=limit;view.cylinders=cylinders;view.primary=primary;view.flapAngle=flapAngle;view.braking=braking;
   // Logic observation for display only: deliberately do NOT copy executor
   // state into the live view and do NOT re-run evaluate() on seek.
  view.ruptures=view.jointsLost();
  for(auto& [id,l]:view.pads)view.ruptures+=l.fractures;
  for(auto& [id,f]:view.frames)if(f.enabled){
   auto it=sections.find(id);f.active=it!=sections.end();
   if(f.fractured)for(auto& b:f.bonds)b.snapped=false;
   f.shortening=f.displacement=0;f.fractured=0;
   if(!f.active){for(auto& n:f.nodes)n.x=n.ref;continue;}
   auto& section=it->second;
   f.fractured=section.failed.size();view.ruptures+=f.fractured;
   f.shortening=section.shortening;f.displacement=section.displacement;
   for(int i=0;i<Chassis::N;i++)f.nodes[i].x=section.positions[i];
   for(int j:section.failed)f.bonds[j].snapped=true;
  }
  for(auto& [id,grid]:grids){
   auto& skin=view.soft.at(id);
   auto& state=states.at(id);
   skin.plastic=state.plastic;skin.deflection=state.deflection;skin.strain=state.strain;
   if(skin.fractures)for(auto& b:skin.beams)b.snapped=false;
   for(int j:state.broken)skin.beams[j].snapped=true;
   skin.fractures=state.broken.size();view.ruptures+=skin.fractures;
   for(size_t j=0;j<grid.size();j++){skin.nodes[j].x=grid[j];skin.nodes[j].bend=bending.count(id)?bending.at(id)[j]:O;}
   skin.revision=frame+1;
  }
 }
};
struct CrashReview {
 vector<ReplayFrame> frames;
 unique_ptr<Simulation> live;
 map<int,Body*> debris;
 int cursor=0;
 bool playing=false;
 float partial=0;
 void record(const Simulation& s){
  frames.emplace_back(s);cursor=int(frames.size())-1;
 }
 void seek(unique_ptr<Simulation>& sim,int index){
  if(frames.empty())return;
  if(!live){
   live=std::move(sim);
   sim=make_unique<Simulation>(live->plan);
   sim->barrier(live->bench.pattern);sim->bench=live->bench;sim->stress=live->stress;sim->inspect=live->inspect;sim->assist=live->assist;
  }
  cursor=clamp(index,0,int(frames.size())-1);
  frames[cursor].show(*sim,cursor,debris);
 }
 void step(unique_ptr<Simulation>& sim,float dt){
  if(!playing)return;
  partial+=dt*30.f;
  if(partial<1)return;
  int advance=int(partial);partial-=advance;
  seek(sim,cursor+advance);
  if(cursor+1==int(frames.size()))playing=false;
 }
 void finish(unique_ptr<Simulation>& sim){
  if(live){live->stress=sim->stress;live->inspect=sim->inspect;sim=std::move(live);}
  *this=CrashReview{};
 }
};
