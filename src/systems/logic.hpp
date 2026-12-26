#pragma once
// Runtime executor for the logic graph of one Simulation (stage B).
//
// The executor is built once from an immutable Plan (Simulation owns the
// Plan and it never changes during a run) and advanced exactly once per
// physical step that needs this construction (see Simulation::beginStep).
// It is never tied to Play/input, the display or the monitor rate:
// direct Simulation::step tests see the same chain as the game.
//
// Step order (contract): 1) every Memory reads its previous-step snapshot;
// 2) blocks run in the prepared topological order; 3) the next memory
// values commit simultaneously for all Memory blocks. A NOT(Memory)
// feedback therefore oscillates 0,1,0,1 step by step.
//
// Frozen API (also serves the stage-D HUD panel and stage-E logic.csv):
//   build(graph, plan)     callbacks of the sensors once at construction
//   evaluate(dt)           one physical step; dt is always 1/120 in game
//   positiveGasScale()     coefficient for the positive gas channel
//   awake()                enabled non-empty graph never sleeps
//   snapshot()             block outputs by id, driver request actually
//                          sent, coefficient and fault reasons (data only)
#include "assembly.hpp"
#include <functional>

struct LogicInstance {
 enum class Fault{
  None,MissingInput,InvalidInput,TypeMismatch,OwnerLost,ObservedMissing,
  Conflict,BadParam,Cycle,Disabled};
 struct SigVal{bool b=false;float n=0;bool valid=false;};
 struct NodeOut{SigVal out[2];Fault fault=Fault::None;};
 struct BlockSnapshot{
  int id=0,kind=0;
  SigVal out[2];
  float coeff=1;       // ThrustLimit coefficient (1 for other blocks)
  bool active=false;   // ThrustLimit "active" (coeff<0.999)
  int delayTicks=0;    // Delay counter, in physical ticks
  Fault fault=Fault::None;
 };
 struct Snapshot{
  bool hasRecord=false;             // false for old recordings (stage D)
  bool enabled=false,awake=false;
  int ownerId=0;
  unsigned long tick=0;             // physical steps evaluated so far
  float speedLong=0,speedFull=0;    // sensor snapshots of this step (m/s)
  float driverGas=0,sentGas=0;      // request/sent positive gas channel
  float positiveScale=1;
  Fault fault=Fault::None;          // graph-level reason
  vector<BlockSnapshot> blocks;     // in graph.blocks order
 };

 // Sensor callbacks are bound once in build()/Simulation wiring (plan.find
 // / plan parts are immutable for the run). Evaluation only reads
 // Simulation state through them; bodies freed after a break are never
 // touched: condition(), broken.count() and connected(group) are the
 // existing safe helpers. Speeds are set by Simulation before evaluate()
 // (speedLong/speedFull); the legacy speed callback is kept for tests
 // that drive LogicInstance directly (null -> use the snapshot fields).
 std::function<bool(int)> partExists;
 std::function<float(int)> partCondition;   // valid value (0 if broken)
 std::function<bool(int)> partBroken;
 std::function<bool(int)> sectionConnected; // group of the part
 std::function<float(bool)> speed;          // false=longitudinal, true=full (optional)
 std::function<float(int,bool)> partSpeed;  // speed of the sensor's mounted section

 Logic::LogicGraph graph;
 Logic::Prepared prepared;
 bool enabledGraph=false;
 int ownerId=0;
 float speedLong=0,speedFull=0;      // snapshots set before evaluate()
 float driverGas=0,sentGas=0;        // set by Simulation around evaluate()
 unsigned long stepCount=0;

private:
 struct Node{
  const Logic::LogicBlock* block=nullptr;
  int index=-1;                       // position in graph.blocks, -1 cycle
  SigVal out[2];
  SigVal prev;                        // Memory previous-step value
  SigVal next;                        // Memory value committed this step
  bool thrState=false;                // ThrAbove hysteresis state
  int delayTicks=0;                   // Delay counter, physical ticks
  float coeff=1;                      // ThrustLimit coefficient
  float activeTarget=1;               // ThrustLimit last valid target
  bool overrideOn=false;              // Switch runtime override (false)
  bool switchSet=false;               // Switch override was ever set
  Fault fault=Fault::None;
  bool graphFault=false;              // fault came from the lost owner
 };
 vector<Node> nodes;                 // graph.blocks order
 vector<int> orderNodes;             // node indices in prepared order
 struct SourcePort {int node=-1,port=0;};
 vector<std::array<SourcePort,2>> inputs;
 vector<std::array<bool,2>> linked;
 Fault graphFault=Fault::None;       // OwnerLost while the owner is lost
 bool limitConflict=false;
 const Logic::LogicBlock* limitBlock=nullptr;
 Node* limitNode=nullptr;
 float scale=1;                      // published positiveGasScale()

 static Fault graphErr(const LogicInstance& li,int blockId){
  if(!li.enabledGraph)return Fault::Disabled;
  if(li.graphFault==Fault::OwnerLost)return Fault::OwnerLost;
  for(auto& e:li.prepared.errors){
   if(e.block!=blockId)continue;
   switch(e.kind){
    case Logic::ErrMissingInput:return Fault::MissingInput;
    case Logic::ErrBadRef:return Fault::InvalidInput;
    case Logic::ErrType:return Fault::TypeMismatch;
    case Logic::ErrUnit:return Fault::TypeMismatch;
    case Logic::ErrCycle:return Fault::Cycle;
    case Logic::ErrConflict:return Fault::Conflict;
    case Logic::ErrParam:return Fault::BadParam;
    case Logic::ErrOwner:return Fault::OwnerLost;
    case Logic::ErrPart:return Fault::ObservedMissing;
    default:return Fault::BadParam;
   }
  }
  return Fault::None;
 }
 static bool preparedBad(const LogicInstance& li,int blockId){
  return !li.prepared.valid(blockId);
 }
 // One input of a block: a connected input reads the source output of this
 // step (or the previous snapshot for Memory sources, whose outputs were
 // frozen by the memory read in phase 1); an unconnected optional input
 // takes its catalog default; an unconnected required input is missing.
 SigVal input(const Node& self,int port)const{
  const Logic::LogicBlock& bl=*self.block;
  const Logic::Port& p=Logic::info(bl.kind).in[port];
  const SourcePort& src=inputs[self.index][port];
  if(linked[self.index][port]){
   if(src.node<0)return SigVal{p.type==Logic::Bool,p.def,false};
   const Node& s=nodes[src.node];
   int sp=src.port;
   if(s.block->kind==Logic::ThrustLimit&&sp==0&&limitConflict)
    return SigVal{false,0,false};
   return s.out[sp];
  }
  if(p.required)return SigVal{p.type==Logic::Bool,p.def,false};
  return SigVal{p.def!=0,p.def,true};
 }
 static bool inval(const SigVal& v){return !v.valid;}
 static SigVal inv(bool b=false){return SigVal{b,0,false};}

 void rampLimit(Node& nd,float target,float dt){
  const Logic::LogicBlock& bl=*nd.block;
  const float minRatio=clamp(bl.c,0.f,1.f);
  // Constant rates: down (1-minRatio)/rampDown (template 1->0 in 18 ticks
  // at 0.15 s), up over the same span (0->1 in 30 ticks at 0.25 s).
  float span=max(1.f-minRatio,0.f);
  if(target<nd.coeff)nd.coeff=approach(nd.coeff,target,dt*span/max(bl.a,.01f));
  else if(target>nd.coeff)nd.coeff=approach(nd.coeff,target,dt*span/max(bl.b,.01f));
  nd.coeff=clamp(nd.coeff,0.f,1.f);
 }

public:
 void build(const Logic::LogicGraph& g,const Plan& plan){
  graph=g;
  enabledGraph=g.enabled&&!g.empty();
  ownerId=g.ownerId;
  vector<int> ids;
  for(auto& pa:plan.parts)ids.push_back(pa.id);
  prepared=Logic::prepare(g,&ids);
  nodes.clear();orderNodes.clear();
  limitBlock=nullptr;limitNode=nullptr;limitConflict=false;
  graphFault=Fault::None;scale=1;speedLong=speedFull=0;
  driverGas=sentGas=0;stepCount=0;
  map<int,int> at;
  for(size_t i=0;i<graph.blocks.size();i++){
   at[graph.blocks[i].id]=(int)i;
   Node nd;nd.block=&graph.blocks[i];nd.index=(int)i;
   nodes.push_back(nd);
  }
  inputs.assign(nodes.size(),{});
  linked.assign(nodes.size(),{});
  for(size_t w=0;w<graph.wires.size();w++){
   const auto& q=graph.wires[w];
   auto dst=at.find(q.to);
   if(dst==at.end()||q.toPort<0||q.toPort>=2)continue;
   linked[dst->second][q.toPort]=true;
   inputs[dst->second][q.toPort]={prepared.wireFrom[w],q.fromPort};
  }
  for(int id:prepared.order){
   auto it=at.find(id);
   if(it!=at.end())orderNodes.push_back(it->second);
  }
  int limits=0;
  for(auto& b:graph.blocks)if(b.kind==Logic::ThrustLimit)limits++;
  limitConflict=limits>1;
  for(auto& nd:nodes)if(nd.block->kind==Logic::ThrustLimit){
   limitBlock=nd.block;limitNode=&nd;break;
  }
  for(auto& nd:nodes){
   const Logic::LogicBlock& bl=*nd.block;
   if(bl.kind==Logic::MemoryB){nd.prev=SigVal{bl.e!=0,bl.e,true};nd.next=nd.prev;}
   else if(bl.kind==Logic::MemoryN){nd.prev=SigVal{bl.a!=0,bl.a,true};nd.next=nd.prev;}
  }
  // Sensor callbacks: Simulation::Simulation re-wires the live helpers
  // after build(). The plan is immutable for the run, so part
  // existence/groups stay valid; condition/broken/connected are queried
  // live through Simulation helpers (see physics.hpp). The defaults below
  // make a bare LogicInstance (direct tests) safe: plan parts exist, health
  // is 0-until-set via partCondition, nothing is broken or disconnected.
  partExists=[&plan](int id){return plan.find(id)!=nullptr;};
  partCondition=[](int){return 1.f;};
  partBroken=[](int){return false;};
  sectionConnected=[](int){return true;};
  speed=nullptr;partSpeed=nullptr;
 }
 // Runtime override of a Switch block (stage D API; default = plan value).
 void setSwitch(int id,bool on){
  for(auto& nd:nodes)if(nd.block->id==id&&nd.block->kind==Logic::Switch){
   nd.overrideOn=on;nd.switchSet=true;
  }
 }
 bool awake()const{return enabledGraph&&(int)nodes.size()>0;}
 bool empty()const{return graph.empty();}
 float positiveGasScale()const{return scale;}

 void evaluate(float dt){
  ++stepCount;
  if(!enabledGraph||nodes.empty()){scale=1;graphFault=Fault::Disabled;return;}
  // Owner check (safe helpers only, never freed bodies): owner part must
  // exist, not be broken and its section must still be connected.
  bool ownerLost=false;
  if(!ownerId||!partExists||!partExists(ownerId))ownerLost=true;
  else if(partBroken(ownerId))ownerLost=true;
  else if(sectionConnected&&!sectionConnected(ownerId))ownerLost=true;
  graphFault=ownerLost?Fault::OwnerLost:Fault::None;
  // Prepare-time owner errors (owner id unknown in the plan) lose the graph.
  if(!ownerLost)for(auto& e:prepared.errors)if(e.kind==Logic::ErrOwner)ownerLost=true;
  if(ownerLost)graphFault=Fault::OwnerLost;
  // Phase 1: every Memory reads the previous step snapshot. Its input is
  // sampled only at the commit in phase 3, after every other block ran, so
  // a feedback loop through a Memory sees this step's fresh upstream value
  // while downstream blocks still read the frozen previous value.
  for(auto& nd:nodes)if(Logic::isMemory(nd.block->kind)){
   nd.out[0]=nd.prev;
   nd.next=nd.prev;
  }
  // Phase 2: blocks in prepared topological order.
  for(int ni:orderNodes){
   Node& nd=nodes[ni];
   const Logic::LogicBlock& bl=*nd.block;
   nd.fault=Fault::None;nd.graphFault=false;
   if(ownerLost){
    nd.fault=Fault::OwnerLost;nd.graphFault=true;nd.out[0]=inv();nd.out[1]=inv();
    if(Logic::isMemory(bl.kind))nd.next=inv();
    if(bl.kind==Logic::ThrustLimit){rampLimit(nd,1.f,dt);nd.activeTarget=1.f;}
    continue;
   }
   const bool bad=preparedBad(*this,bl.id);
   switch(bl.kind){
    case Logic::BoolConst:{
     nd.out[0]=SigVal{bl.e!=0,bl.e,!bad};
     if(bad)nd.fault=graphErr(*this,bl.id);
     break;}
    case Logic::NumConst:{
     nd.out[0]=SigVal{bl.a!=0,bl.a,!bad};
     if(bad)nd.fault=graphErr(*this,bl.id);
     break;}
    case Logic::Switch:{
     bool on=nd.switchSet?nd.overrideOn:(bl.e!=0);
     nd.out[0]=SigVal{on,on?1.f:0.f,!bad};
     if(bad)nd.fault=graphErr(*this,bl.id);
     break;}
    case Logic::SpeedSensor:{
     // Speed is the prepare-time snapshot of the owner's section (Simulation
     // sets speedLong/speedFull before evaluate; an optional override
     // callback may replace it in direct LogicInstance tests). A sensor
     // bound to a part outside the plan is invalid (ObservedMissing).
     bool missing=!bl.part||!partExists||!partExists(bl.part);
     bool lost=!missing&&(partBroken(bl.part)||(sectionConnected&&!sectionConnected(bl.part)));
     float v=partSpeed?partSpeed(bl.part,bl.a!=0):speed?speed(bl.a!=0):(bl.a!=0?speedFull:speedLong);
     if(missing||lost){nd.out[0]=inv();nd.fault=Fault::ObservedMissing;}
     else if(bad){nd.out[0]=inv();nd.fault=graphErr(*this,bl.id);}
     else nd.out[0]=SigVal{v!=0,v,true};
     break;}
    case Logic::Health:{
     if(bl.part<=0||!partExists||!partExists(bl.part)){
      nd.out[0]=inv();nd.fault=Fault::ObservedMissing;
     }else if(partBroken(bl.part)||(sectionConnected&&!sectionConnected(bl.part))){
      if(bad){nd.out[0]=inv();nd.fault=graphErr(*this,bl.id);}
      else nd.out[0]=SigVal{false,0,true};   // broken part: valid zero
     }else{
      float v=partCondition?clamp(partCondition(bl.part),0.f,1.f):0.f;
      nd.out[0]=SigVal{v!=0,v,!bad};
      if(bad)nd.fault=graphErr(*this,bl.id);
     }
     break;}
    case Logic::ThrAbove:{
     if(bad){nd.out[0]=inv();nd.fault=graphErr(*this,bl.id);break;}
     SigVal x=input(nd,0);
     if(inval(x)){nd.out[0]=inv();nd.fault=Fault::InvalidInput;break;}
     if(x.n>=bl.a)nd.thrState=true;
     else if(x.n<=bl.b)nd.thrState=false;
     nd.out[0]=SigVal{nd.thrState,nd.thrState?1.f:0.f,true};
     break;}
    case Logic::ThrBelow:{
     if(bad){nd.out[0]=inv();nd.fault=graphErr(*this,bl.id);break;}
     SigVal x=input(nd,0);
     if(inval(x)){nd.out[0]=inv();nd.fault=Fault::InvalidInput;break;}
     bool on=x.n<=bl.a;
     nd.out[0]=SigVal{on,on?1.f:0.f,true};
     break;}
    case Logic::And:{
     if(bad){nd.out[0]=inv();nd.fault=graphErr(*this,bl.id);break;}
     SigVal a=input(nd,0),b=input(nd,1);
     if(inval(a)||inval(b)){nd.out[0]=inv();nd.fault=Fault::InvalidInput;break;}
     bool on=a.b&&b.b;
     nd.out[0]=SigVal{on,on?1.f:0.f,true};
     break;}
    case Logic::Or:{
     if(bad){nd.out[0]=inv();nd.fault=graphErr(*this,bl.id);break;}
     SigVal a=input(nd,0),b=input(nd,1);
     if(inval(a)||inval(b)){nd.out[0]=inv();nd.fault=Fault::InvalidInput;break;}
     bool on=a.b||b.b;
     nd.out[0]=SigVal{on,on?1.f:0.f,true};
     break;}
    case Logic::Not:{
     if(bad){nd.out[0]=inv();nd.fault=graphErr(*this,bl.id);break;}
     SigVal a=input(nd,0);
     if(inval(a)){nd.out[0]=inv();nd.fault=Fault::InvalidInput;break;}
     nd.out[0]=SigVal{!a.b,!a.b?1.f:0.f,true};
     break;}
    case Logic::Delay:{
     if(bad){nd.out[0]=inv();nd.fault=graphErr(*this,bl.id);nd.delayTicks=0;break;}
     SigVal a=input(nd,0);
     if(inval(a)){nd.out[0]=inv();nd.fault=Fault::InvalidInput;nd.delayTicks=0;break;}
     if(!a.b){nd.delayTicks=0;nd.out[0]=SigVal{false,0,true};}
     else{
      long need=llround((double)bl.a*120.0);
      if(need<0)need=0;
      if(nd.delayTicks<need)++nd.delayTicks;
      bool on=nd.delayTicks>=need;
      nd.out[0]=SigVal{on,on?1.f:0.f,true};
     }
     break;}
    case Logic::MemoryB:case Logic::MemoryN:{
     // Output stays the frozen previous-step value (phase 1). The input is
     // sampled at the phase-3 commit, once every other block has run.
     SigVal cur=nd.out[0];
     nd.out[0]=cur;
     break;}
    case Logic::ThrustLimit:{
     const float minRatio=clamp(bl.c,0.f,1.f);
     if(limitConflict){
      nd.out[0]=inv();nd.out[1]=inv();
      nd.fault=Fault::Conflict;
      rampLimit(nd,nd.activeTarget,dt);
      break;
     }
     if(ownerLost){
      nd.out[0]=inv();nd.out[1]=inv();nd.fault=Fault::OwnerLost;
      rampLimit(nd,1.f,dt);
      nd.activeTarget=1.f;
      break;
     }
     if(bad){
      nd.out[0]=inv();nd.out[1]=inv();
      nd.fault=graphErr(*this,bl.id);
      rampLimit(nd,1.f,dt);
      nd.activeTarget=1.f;
      break;
     }
     SigVal en=input(nd,0);
     SigVal ratioIn=input(nd,1);
     // Contract: an unconnected ratio input means the minimum ratio, not
     // the catalog default 1 (only a connected input overrides it).
     bool ratioLinked=linked[nd.index][1];
     if(!ratioLinked)ratioIn=SigVal{false,minRatio,true};
     if(inval(en)||inval(ratioIn)){
      nd.out[0]=inv();nd.out[1]=inv();
      nd.fault=Fault::InvalidInput;
      rampLimit(nd,1.f,dt);
      nd.activeTarget=1.f;
      break;
     }
     float tgt=en.b?clamp(ratioIn.n,minRatio,1.f):1.f;
     nd.activeTarget=tgt;
     rampLimit(nd,tgt,dt);
     nd.out[0]=SigVal{nd.coeff!=0,nd.coeff,true};
     bool act=nd.coeff<.999f;
     nd.out[1]=SigVal{act,act?1.f:0.f,true};
     break;}
    case Logic::Indicator:{
     if(bad){nd.out[0]=inv();nd.fault=graphErr(*this,bl.id);break;}
     SigVal a=input(nd,0);
     SigVal br=input(nd,1);
     if(inval(a)){nd.out[0]=inv();nd.fault=Fault::InvalidInput;break;}
     bool on=a.b&&a.valid;
     nd.out[0]=SigVal{on,on?1.f:0.f,true};
     (void)br;
     break;}
    default:{
     nd.out[0]=inv();nd.out[1]=inv();
     nd.fault=Fault::BadParam;
     break;}
   }
  }
  // Cycle members (no memory) are not in order: never executed.
  for(auto& nd:nodes)if(nd.index>=0&&prepared.index[nd.index]<0){
   nd.out[0]=inv();nd.out[1]=inv();
   nd.fault=Fault::Cycle;
  }
  // Phase 3: sample every Memory input now (all other blocks have run)
  // and commit all stored values simultaneously.
  for(auto& nd:nodes)if(Logic::isMemory(nd.block->kind)){
   const Logic::LogicBlock& bl=*nd.block;
   if(ownerLost){nd.next=inv();nd.fault=Fault::OwnerLost;}
   else if(preparedBad(*this,bl.id)){nd.next=inv();nd.fault=graphErr(*this,bl.id);}
   else{
    SigVal x=input(nd,0);
    nd.next=x;   // invalid input -> next value invalid
    if(inval(x))nd.fault=Fault::InvalidInput;
   }
  }
  for(auto& nd:nodes)if(Logic::isMemory(nd.block->kind))nd.prev=nd.next;
  // Published positive-gas scale: the single non-conflicting ThrustLimit
  // drives it; no valid limit -> 1 (no scaling). OwnerLost ramps back to 1
  // (the block branch above already moved coeff toward 1).
  if(limitNode&&!limitConflict)scale=clamp(limitNode->coeff,0.f,1.f);
  else scale=1;
 }

 Snapshot snapshot()const{
  Snapshot s;
  s.hasRecord=!nodes.empty();
  s.enabled=enabledGraph;s.awake=awake();
  s.ownerId=ownerId;s.tick=stepCount;
  s.speedLong=speedLong;s.speedFull=speedFull;
  s.driverGas=driverGas;s.sentGas=sentGas;
  s.positiveScale=scale;
  s.fault=graphFault;
  for(auto& nd:nodes){
   BlockSnapshot bs;
   bs.id=nd.block->id;bs.kind=nd.block->kind;
   bs.out[0]=nd.out[0];bs.out[1]=nd.out[1];
   bs.coeff=nd.coeff;
   bs.active=nd.block->kind==Logic::ThrustLimit&&nd.coeff<.999f;
   bs.delayTicks=nd.delayTicks;
   bs.fault=nd.fault;
   s.blocks.push_back(bs);
  }
  return s;
 }
 const BlockSnapshot* blockSnapshot(int id)const{
  for(auto& nd:nodes)if(nd.block->id==id){
   // answered from live state without allocation in tests/HUD
   thread_local BlockSnapshot one;
   one.id=nd.block->id;one.kind=nd.block->kind;
   one.out[0]=nd.out[0];one.out[1]=nd.out[1];
   one.coeff=nd.coeff;
   one.active=nd.block->kind==Logic::ThrustLimit&&nd.coeff<.999f;
   one.delayTicks=nd.delayTicks;
   one.fault=nd.fault;
   return &one;
  }
  return nullptr;
 }
};
