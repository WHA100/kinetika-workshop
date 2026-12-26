#pragma once
// Programmable logic graph of a Plan: plain data, the block catalog,
// structural/semantic validation and templates. This header is the model
// stage only (no execution, no physics tick arithmetic); it depends on the
// base types and is included by assembly.hpp before struct Plan.
//
// Signals have two types (Bool, Number) and numbers carry a unit. The file
// format stores SI values only (m/s, s, fraction 0..1); the UI converts.
#include "base.hpp"
#include <set>
#include <utility>
namespace Logic{

enum Unit{Unitless=0,Speed=1,Time=2,Fraction=3,Any=4};
enum Sig{Bool=0,Number=1};
// Stable kind numbers written to KINETIKA4 files. Never reorder.
enum Kind{BoolConst=0,NumConst=1,Switch=2,SpeedSensor=3,Health=4,ThrAbove=5,ThrBelow=6,
 And=7,Or=8,Not=9,Delay=10,MemoryB=11,MemoryN=12,ThrustLimit=13,Indicator=14,
 KindCount=15};
inline constexpr int MaxBlocks=256,MaxWires=512,LogicVersion=1;
inline constexpr float SpeedMax=120.f;    // 432 km/h in m/s
inline constexpr float TimeMax=3600.f;    // seconds

inline bool unitRange(int u,float& lo,float& hi){
 switch(u){
  case Unitless:lo=-1000;hi=1000;return true;
  case Speed:lo=0;hi=SpeedMax;return true;
  case Time:lo=0;hi=TimeMax;return true;
  case Fraction:lo=0;hi=1;return true;
 }
 return false;
}
inline bool unitValueOk(int u,float v){
 float lo,hi;return unitRange(u,lo,hi)&&isfinite(v)&&v>=lo&&v<=hi;
}
inline bool intSlot(float v,int lo,int hi){
 return isfinite(v)&&v==floorf(v)&&v>=lo&&v<=hi;
}
inline bool isMemory(int kind){return kind==MemoryB||kind==MemoryN;}

struct Port{
 int type=Bool;       // Sig
 int unit=Unitless;   // Unit, Any only on threshold/memory number inputs
 const char* name="";
 bool required=false;
 float def=0;         // unconnected optional input value (bool as 0/1)
};
struct KindInfo{
 const char* name="";
 const char* tip="";
 int nin=0,nout=0;
 Port in[2],out[2];
};
inline const KindInfo& info(int kind){
 // Ports per kind: inputs -> outputs (see the contract catalog).
 static const KindInfo table[KindCount]={
  {"Постоянный флаг","",0,1,{},
   {{Bool,Unitless,"Значение",false,0},{}}},
  {"Постоянная","",0,1,{},
   {{Number,Unitless,"Значение",false,0},{}}},
  {"Выключатель","Разрешение ветки; runtime override — этап физики",0,1,{},
   {{Bool,Unitless,"Разрешено",false,0},{}}},
  {"Скорость","mode 0 — продольная, 1 — полная",0,1,{},
   {{Number,Speed,"Скорость",false,0},{}}},
  {"Исправность детали","part 0 — деталь не выбрана",0,1,{},
   {{Number,Fraction,"Исправность",false,0},{}}},
  {"Порог выше (гистерезис)","x>=hi → истина, x<=lo → ложь",1,1,
   {{Number,Any,"Вход",true,0},{}},
   {{Bool,Unitless,"Выход",false,0},{}}},
  {"Порог ниже","x<=thr → истина, без памяти",1,1,
   {{Number,Any,"Вход",true,0},{}},
   {{Bool,Unitless,"Выход",false,0},{}}},
  {"И","",2,1,
   {{Bool,Unitless,"A",true,0},{Bool,Unitless,"B",false,1}},
   {{Bool,Unitless,"Выход",false,0},{}}},
  {"ИЛИ","",2,1,
   {{Bool,Unitless,"A",true,0},{Bool,Unitless,"B",false,0}},
   {{Bool,Unitless,"Выход",false,0},{}}},
  {"НЕ","",1,1,
   {{Bool,Unitless,"Вход",true,0},{}},
   {{Bool,Unitless,"Выход",false,0},{}}},
  {"Задержка","Секунды; тики считает этап физики",1,1,
   {{Bool,Unitless,"Вход",true,0},{}},
   {{Bool,Unitless,"Выход",false,0},{}}},
  {"Память (флаг)","Значение прошлого шага",1,1,
   {{Bool,Unitless,"Вход",true,0},{}},
   {{Bool,Unitless,"Выход",false,0},{}}},
  {"Память (число)","Единицу задаёт источник",1,1,
   {{Number,Any,"Вход",true,0},{}},
   {{Number,Unitless,"Выход",false,0},{}}},
  {"Ограничение тяги","Плавный коэффициент PositiveGas",2,2,
   {{Bool,Unitless,"Ограничение",true,0},{Number,Fraction,"Коэффициент",false,1}},
   {{Number,Fraction,"Коэфф. тяги",false,0},{Bool,Unitless,"Активно",false,0}}},
  {"Индикатор","",2,1,
   {{Bool,Unitless,"Сигнал",true,0},{Number,Fraction,"Яркость",false,1}},
   {{Bool,Unitless,"Горит",false,0},{}}},
 };
 return table[kind];
}

// Compact parameter slots, meaning per kind (unused slots stay 0):
//  BoolConst: e=value(0/1)            NumConst: a=value, e=unit
//  Switch:    e=on(0/1)               Speed: a=mode(0 longitudinal,1 total)
//  Health:    part=observed part id   ThrAbove: a=hi, b=lo, e=unit
//  ThrBelow:  a=thr, e=unit           Delay: a=seconds
//  MemoryB:   e=init(0/1)             MemoryN: a=init, e=unit
//  ThrustLimit: a=rampDown s, b=rampUp s, c=minRatio(0..1)
//  part binds SpeedSensor/Health/ThrustLimit/Indicator to a Plan part id.
struct LogicBlock{
 int id=0,kind=0;
 float x=0,y=0;
 int part=0;
 float a=0,b=0,c=0,e=0,f=0;
};
struct LogicWire{int from=0,fromPort=0,to=0,toPort=0;};

inline LogicBlock makeBlock(int kind,int id,int part=0,float x=0,float y=0){
 LogicBlock bl;bl.id=id;bl.kind=kind;bl.part=part;bl.x=x;bl.y=y;
 switch(kind){
  case Switch:bl.e=1;break;
  case ThrAbove:bl.a=1;bl.e=Unitless;break;
  case ThrBelow:bl.a=.5f;bl.e=Fraction;break;
  case Delay:bl.a=.5f;break;
  case MemoryN:bl.e=Unitless;break;
  case ThrustLimit:bl.a=.15f;bl.b=.25f;break;
 }
 return bl;
}

// Range/finiteness check of one block's parameters (structural in files,
// ErrParam in memory validation). ThrAbove requires strictly hi>lo.
inline bool blockParamsOk(const LogicBlock& bl){
 if(!isfinite(bl.a)||!isfinite(bl.b)||!isfinite(bl.c)||!isfinite(bl.e)||
    !isfinite(bl.f)||!isfinite(bl.x)||!isfinite(bl.y))return false;
 switch(bl.kind){
  case BoolConst:return bl.e==0||bl.e==1;
  case NumConst:return intSlot(bl.e,0,3)&&unitValueOk((int)bl.e,bl.a);
  case Switch:return bl.e==0||bl.e==1;
  case SpeedSensor:return intSlot(bl.a,0,1);
  case Health:return bl.part>=0;
  case ThrAbove:{
   if(!intSlot(bl.e,0,3))return false;
   int u=(int)bl.e;
   return unitValueOk(u,bl.a)&&unitValueOk(u,bl.b)&&bl.a>bl.b;
  }
  case ThrBelow:return intSlot(bl.e,0,3)&&unitValueOk((int)bl.e,bl.a);
  case Delay:return bl.a>=0&&bl.a<=TimeMax;
  case MemoryB:return bl.e==0||bl.e==1;
  case MemoryN:return intSlot(bl.e,0,3)&&unitValueOk((int)bl.e,bl.a);
  case ThrustLimit:return bl.a>=.01f&&bl.a<=5&&bl.b>=.01f&&bl.b<=5&&bl.c>=0&&bl.c<=1;
 }
 return true;
}

struct LogicGraph{
 int version=LogicVersion;
 bool enabled=true;
 int ownerId=0;       // Plan part the controller is mounted on, 0 = none
 int nextBlockId=1;
 vector<LogicBlock> blocks;
 vector<LogicWire> wires;
 bool empty()const{return blocks.empty();}
 int allocId(){
  if(nextBlockId<1)nextBlockId=1;
  return nextBlockId++;
 }
 const LogicBlock* block(int id)const{
  for(auto& b:blocks)if(b.id==id)return &b;
  return nullptr;
 }
 LogicBlock* block(int id){
  for(auto& b:blocks)if(b.id==id)return &b;
  return nullptr;
 }
 // Deleted ids are never reused: next stays past the largest live id and
 // past any larger value already stored.
 void normalizeIds(){
  int mx=0;
  for(auto& b:blocks)mx=max(mx,b.id);
  nextBlockId=max(nextBlockId,mx+1);
  if(nextBlockId<1)nextBlockId=1;
 }
};

// Structural integrity of a graph loaded from a file. Returns false for a
// damaged file (load aborted, current Plan untouched). Semantic problems
// (unknown owner/part, cycles, conflicts, type/unit mismatch) are NOT
// structural: prepare() reports them and the affected branches stay invalid.
inline bool checkLogicFile(const LogicGraph& g){
 if(g.version!=LogicVersion)return false;
 if((int)g.blocks.size()>MaxBlocks||(int)g.wires.size()>MaxWires)return false;
 set<int> ids;
 for(auto& b:g.blocks){
  if(b.id<1||b.id>1000000||!ids.insert(b.id).second)return false;
  if(b.kind<0||b.kind>=KindCount||b.part<0)return false;
  if(!blockParamsOk(b))return false;
 }
 set<pair<int,int>> targets;
 for(auto& w:g.wires){
  const LogicBlock* src=g.block(w.from);
  const LogicBlock* dst=g.block(w.to);
  if(!src||!dst)return false;
  if(w.fromPort<0||w.fromPort>=info(src->kind).nout)return false;
  if(w.toPort<0||w.toPort>=info(dst->kind).nin)return false;
  if(!targets.insert({w.to,w.toPort}).second)return false;
 }
 return true;
}

enum ErrKind{ErrNone=0,ErrMissingInput=1,ErrBadRef=2,ErrType=3,ErrUnit=4,
 ErrCycle=5,ErrConflict=6,ErrParam=7,ErrOwner=8,ErrPart=9};
struct LogicError{int block=0;int kind=0;int wire=-1;}; // block id, 0 = graph

struct Prepared{
 vector<int> order;     // block ids in execution order (memory edges cut)
 vector<int> index;     // per graph.blocks: position in order, -1 if none
 vector<int> wireFrom;  // per graph.wires: source block index, -1 if bad
 vector<LogicError> errors;
 bool ok()const{return errors.empty();}
 bool valid(int blockId)const{
  for(auto& e:errors)if(e.block==blockId)return false;
  return true;
 }
};

inline int resolveOutUnit(const LogicGraph& g,const vector<int>& wireFrom,
                          int b,int depth){
 if(b<0||depth>64)return -1;
 const LogicBlock& bl=g.blocks[b];
 switch(bl.kind){
  case SpeedSensor:return Speed;
  case Health:return Fraction;
  case ThrustLimit:return Fraction;
  case NumConst:return intSlot(bl.e,0,3)?(int)bl.e:-1;
  case MemoryN:{
   for(size_t w=0;w<g.wires.size();w++)
    if(g.wires[w].to==bl.id&&g.wires[w].toPort==0&&wireFrom[w]>=0)
     return resolveOutUnit(g,wireFrom,wireFrom[w],depth+1);
   return -1;
  }
 }
 return Unitless;
}

// One-time preparation at instance creation and after every edit: catalog
// and range checks plus a Kahn topological sort, stable by ascending block
// id. Edges into Memory blocks are cut (memory is a source reading the
// previous step snapshot). Blocks with errors (except cycle members)
// stay in order; the executor gates them via the error list. partIds
// existence checks; nullptr skips them. Blocks in a memory-less cycle and
// blocks with errors are excluded from order; other branches still prepare.
inline Prepared prepare(const LogicGraph& g,const vector<int>* partIds=nullptr){
 Prepared pr;
 int n=(int)g.blocks.size(),m=(int)g.wires.size();
 pr.index.assign(n,-1);
 pr.wireFrom.assign(m,-1);
 map<int,int> at;
 for(int i=0;i<n;i++)at[g.blocks[i].id]=i;
 set<int> parts;
 if(partIds)parts.insert(partIds->begin(),partIds->end());
 auto err=[&](int block,int kind,int wire=-1){
  pr.errors.push_back({block,kind,wire});
 };
 if(partIds&&n&&(!g.ownerId||!parts.count(g.ownerId)))err(0,ErrOwner);
 for(int i=0;i<n;i++){
  const LogicBlock& b=g.blocks[i];
  if(b.kind<0||b.kind>=KindCount||!blockParamsOk(b))err(b.id,ErrParam);
  if(partIds&&(b.kind==SpeedSensor||b.kind==Health||b.kind==ThrustLimit||b.kind==Indicator)&&
     (!b.part||!parts.count(b.part)))err(b.id,ErrPart);
 }
 // Resolve wires, then check duplicates, required inputs, types and units.
 set<pair<int,int>> targets;
 vector<char> dup(m,0);
 for(int w=0;w<m;w++){
  const LogicWire& q=g.wires[w];
  auto src=at.find(q.from),dst=at.find(q.to);
  if(src==at.end()||dst==at.end()){err(dst==at.end()?0:q.to,ErrBadRef,w);continue;}
  const LogicBlock& sb=g.blocks[src->second];
  const LogicBlock& db=g.blocks[dst->second];
  if(sb.kind<0||sb.kind>=KindCount||db.kind<0||db.kind>=KindCount||
     q.fromPort<0||q.fromPort>=info(sb.kind).nout||
     q.toPort<0||q.toPort>=info(db.kind).nin){err(q.to,ErrBadRef,w);continue;}
  pr.wireFrom[w]=src->second;
  if(!targets.insert({q.to,q.toPort}).second){dup[w]=1;err(q.to,ErrBadRef,w);}
 }
 for(int i=0;i<n;i++){
  const LogicBlock& b=g.blocks[i];
  if(b.kind<0||b.kind>=KindCount)continue;
  for(int p=0;p<info(b.kind).nin;p++){
   if(!info(b.kind).in[p].required)continue;
   bool linked=false;
   for(int w=0;w<m;w++)if(pr.wireFrom[w]>=0&&g.wires[w].to==b.id&&g.wires[w].toPort==p)linked=true;
   if(!linked)err(b.id,ErrMissingInput);
  }
 }
 for(int w=0;w<m;w++){
  if(pr.wireFrom[w]<0||dup[w])continue;
  const LogicWire& q=g.wires[w];
  const LogicBlock& sb=g.blocks[pr.wireFrom[w]];
  const LogicBlock& db=g.blocks[at[q.to]];
  const Port& sp=info(sb.kind).out[q.fromPort];
  const Port& dp=info(db.kind).in[q.toPort];
  if(sp.type!=dp.type){err(q.to,ErrType,w);continue;}
  if(sp.type!=Number)continue;
  int du=dp.unit;
  if(db.kind==ThrAbove||db.kind==ThrBelow)
   du=intSlot(db.e,0,3)?(int)db.e:-1;
  if(du<0||du==Any)continue;
  int su=resolveOutUnit(g,pr.wireFrom,pr.wireFrom[w],0);
  if(su>=0&&su!=du)err(q.to,ErrUnit,w);
 }
 // PositiveGas conflict: more than one ThrustLimit drives the one channel.
 int limits=0;
 for(auto& b:g.blocks)if(b.kind==ThrustLimit)limits++;
 if(limits>1)for(auto& b:g.blocks)if(b.kind==ThrustLimit)err(b.id,ErrConflict);
 // Kahn with a ready set ordered by block id; memory inputs are sources.
 vector<int> indeg(n,0);
 vector<vector<int>> next(n);
 for(int w=0;w<m;w++){
  if(pr.wireFrom[w]<0||dup[w])continue;
  int dst=at[g.wires[w].to];
  if(isMemory(g.blocks[dst].kind))continue;
  next[pr.wireFrom[w]].push_back(dst);
  indeg[dst]++;
 }
 set<pair<int,int>> ready;
 for(int i=0;i<n;i++)if(!indeg[i])ready.insert({g.blocks[i].id,i});
 while(!ready.empty()){
  int i=ready.begin()->second;
  ready.erase(ready.begin());
  pr.index[i]=(int)pr.order.size();
  pr.order.push_back(g.blocks[i].id);
  for(int d:next[i])if(--indeg[d]==0)ready.insert({g.blocks[d].id,d});
 }
 for(int i=0;i<n;i++)if(pr.index[i]<0)err(g.blocks[i].id,ErrCycle);
 return pr;
}

// Templates append blocks/wires through allocId and set the owner. Finding
// the Dash/motor parts in a Plan is the caller's job (see Plan wrappers).

inline bool buildSpeedLimiter(LogicGraph& g,int ownerId){
 if(ownerId<=0)return false;
 int sp=g.allocId(),thr=g.allocId(),lim=g.allocId(),ind=g.allocId();
 LogicBlock a=makeBlock(SpeedSensor,sp,ownerId,0,0);
 LogicBlock b=makeBlock(ThrAbove,thr,0,220,0);
 b.a=60.f/3.6f;b.b=55.f/3.6f;b.e=Speed;
 LogicBlock c=makeBlock(ThrustLimit,lim,ownerId,440,0);
 LogicBlock d=makeBlock(Indicator,ind,ownerId,440,140);
 g.blocks.push_back(a);g.blocks.push_back(b);g.blocks.push_back(c);g.blocks.push_back(d);
 g.wires.push_back({sp,0,thr,0});
 g.wires.push_back({thr,0,lim,0});
 g.wires.push_back({thr,0,ind,0});
 g.ownerId=ownerId;
 g.enabled=true;
 return true;
}

inline bool buildFaultSignal(LogicGraph& g,int ownerId,int observedId){
 if(ownerId<=0&&observedId<=0)return false;
 int hea=g.allocId(),thr=g.allocId(),del=g.allocId(),and_=g.allocId(),
     sw=g.allocId(),ind=g.allocId();
 g.blocks.push_back(makeBlock(Health,hea,observedId,0,0));
 LogicBlock t=makeBlock(ThrBelow,thr,0,220,0);
 g.blocks.push_back(t);
 g.blocks.push_back(makeBlock(Delay,del,0,440,0));
 g.blocks.push_back(makeBlock(And,and_,0,660,0));
 g.blocks.push_back(makeBlock(Switch,sw,0,660,140));
 g.blocks.push_back(makeBlock(Indicator,ind,ownerId,880,0));
 g.wires.push_back({hea,0,thr,0});
 g.wires.push_back({thr,0,del,0});
 g.wires.push_back({del,0,and_,0});
 g.wires.push_back({sw,0,and_,1});
 g.wires.push_back({and_,0,ind,0});
 if(ownerId>0)g.ownerId=ownerId;
 g.enabled=true;
 return true;
}

} // namespace Logic