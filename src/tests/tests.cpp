#include "physics.hpp"
#include <iostream>
namespace fs=std::filesystem;
static void check(bool result,const char* s){if(!result)throw runtime_error(s);}
static Simulation::Bench crash(int kmh,int material){
 Plan p;p.preset(8);
 int id=0;
 for(auto& a:p.parts)if(a.k==Crumple){
  id=a.id;if(material>=0)a.k=material;
 }
 if(material<0)p.remove(id);
 Simulation s(p);
 check(s.startTest(kmh),"test start");
 for(int n=0;n<360&&!s.bench.done;n++)s.step({},1.f/120);
 auto result=s.bench;
 printf("wall %3d km/h   %-10s   %5.2f g   %5.1f kJ   residual %.1f cm\n",
  kmh,material<0?"no core":defs[material].file,result.peak,result.energy,result.residual*100);
 check(result.done&&result.samples==result.count&&abs(result.entry-kmh)<.05f,"bench entry and timing");
 check(result.peak>1&&result.residual>.005f&&result.residual<1.4f,"bench deformation");
 if(material>=0)check(s.permanent(id)>.05f&&s.hulls.count(id),"guard must load core");
 for(auto v:result.trace)check(isfinite(v)&&v>=0,"finite acceleration");
 return result;
}
static void crashSuite(){
 for(int v:{40,64,100,140}){
  auto bare=crash(v,-1),boxed=crash(v,Crumple),cell=crash(v,Honeycomb);
  check(boxed.peak<bare.peak&&cell.peak<bare.peak,"absorber response");
  if(v==64){
   auto repeat=crash(v,Crumple);
   check(abs(repeat.residual-boxed.residual)<.001f&&abs(repeat.peak-boxed.peak)<.01f,"repeatability");
   check(cell.residual>boxed.residual,"material response");
  }
 }
}
static void lapSuite(){
 Plan p;p.preset(9);Simulation s(p);
 float progress=0;
 for(int i=0;i<120*90&&!s.race.laps;i++){
  V here=s.base().getOrigin();
  while(progress<Circuit::length&&(here-Circuit::sample(progress+1)).length2()<(here-Circuit::sample(progress)).length2())progress+=1;
  V aim=s.base().inverse()*Circuit::sample(progress+16);
  Controls c;c.gas=s.speed<19.5f;
  c.turn=clamp(-aim.x()*.235f,-1.f,1.f);
  s.step(c,1.f/120);
 }
 printf("lap %i, time %.2f s, max dent %.2f m\n",s.race.laps,s.race.best,s.maxDent);
 check(s.race.laps==1&&s.race.next==1&&s.race.best>40&&s.maxDent==0,"timed lap");
}
static void components(){
 for(bool powered:{false,true}){
  Plan p;p.preset(1);p.zone=1;
  for(auto& a:p.parts)if(a.k==Electric)a.k=Block;
  if(!powered)for(auto& a:p.parts)if(a.k==Battery)a.k=Block;
  int motor=p.mount(Pusher);
  Simulation s(p);Controls c;c.gas=1;
  for(int n=0;n<360;n++)s.step(c,1.f/120);
  check(powered?(s.speed>8&&s.energy<18&&s.output[motor]>.9f):abs(s.speed)<.1f,"battery propeller");
 }
 Plan p;p.preset(5);p.mount(Pusher);p.mount(Jet);
 for(auto& a:p.parts)for(auto& b:p.parts)if(a.id<b.id&&rearMotor(a.k)&&rearMotor(b.k))
  check(abs(a.p.x()-b.p.x())>a.extent().x()+b.extent().x(),"rear mounting positions");
 for(int kind:{Tire,Slick,Trail})for(int zone:{1,4}){
  Plan q;q.preset(0);q.zone=zone;
  for(auto& a:q.parts)if(isWheel(a.k))a.k=kind;
  Simulation s(q);Controls c;c.gas=1;
  for(int n=0;n<300;n++)s.step(c,1.f/120);
  check(s.wheels.size()==4&&s.speed>3&&isfinite(s.speed),"tyre contact");
 }
}
static fs::path logicTmp(const char* tag){
 return fs::temp_directory_path()/("kinetika-logic-"+Str(tag)+"-"+
  to_string(chrono::steady_clock::now().time_since_epoch().count())+".kin");
}
static vector<int> partIdsOf(const Plan& p){
 vector<int> ids;
 for(auto& pa:p.parts)ids.push_back(pa.id);
 return ids;
}
static bool sameBlock(const Logic::LogicBlock& a,const Logic::LogicBlock& b){
 auto q=[](float x,float y){return abs(x-y)<1e-6f;};
 return a.id==b.id&&a.kind==b.kind&&a.part==b.part&&q(a.x,b.x)&&q(a.y,b.y)&&
  q(a.a,b.a)&&q(a.b,b.b)&&q(a.c,b.c)&&q(a.e,b.e)&&q(a.f,b.f);
}
static bool hasErr(const Logic::Prepared& pr,int block,int kind){
 for(auto& e:pr.errors)if(e.block==block&&e.kind==kind)return true;
 return false;
}
static void logicGraphSuite(){
 using namespace Logic;
 Plan p;p.preset(0);
 check(p.speedLimiterTemplate(),"speed limiter template on preset 0");
 check(p.logic.ownerId&&p.find(p.logic.ownerId)&&p.find(p.logic.ownerId)->k==Dash,"limiter owner is Dash");
 check(p.logic.blocks.size()==4&&p.logic.wires.size()==3,"limiter shape");
 const LogicBlock* sp=p.logic.block(p.logic.blocks[0].id);
 check(sp&&sp->kind==SpeedSensor&&sp->a==0,"speed longitudinal default");
 const LogicBlock* thr=nullptr;const LogicBlock* lim=nullptr;
 for(auto& b:p.logic.blocks){
  if(b.kind==ThrAbove)thr=&b;
  if(b.kind==ThrustLimit)lim=&b;
 }
 check(thr&&thr->e==(float)Speed&&abs(thr->a-60.f/3.6f)<1e-5f&&abs(thr->b-55.f/3.6f)<1e-5f,"limiter thresholds");
 check(lim&&abs(lim->a-.15f)<1e-6f&&abs(lim->b-.25f)<1e-6f&&lim->c==0,"limiter ramps");
 int fanout=0;
 for(auto& w:p.logic.wires)if(w.from==thr->id)fanout++;
 check(fanout==2,"thr fan-out to limit and indicator");
 check(p.logic.blocks[3].kind==Indicator&&p.logic.blocks[3].y==140,"indicator position");
 vector<int> ids=partIdsOf(p);
 auto pr=prepare(p.logic,&ids);
 check(pr.errors.empty()&&pr.order.size()==4,"limiter prepares clean");
 check(pr.index[0]<pr.index[1]&&pr.index[1]<pr.index[2]&&pr.index[1]<pr.index[3],"limiter topo order");
 Plan pf;pf.preset(0);
 check(pf.faultSignalTemplate(),"fault template on preset 0");
 check(pf.logic.blocks.size()==6&&pf.logic.wires.size()==5,"fault shape");
 const LogicBlock* hea=nullptr;const LogicBlock* del=nullptr;
 for(auto& b:pf.logic.blocks){
  if(b.kind==Health)hea=&b;
  if(b.kind==Delay)del=&b;
 }
 check(hea&&hea->part&&pf.find(hea->part)&&motor(pf.find(hea->part)->k),"fault observes motor");
 check(del&&abs(del->a-.5f)<1e-6f,"delay 0.5 s");
 vector<int> fids=partIdsOf(pf);
 auto fpr=prepare(pf.logic,&fids);
 check(fpr.errors.empty()&&fpr.order.size()==6,"fault prepares clean");
 Plan bare;bare.preset(4);
 check(!bare.speedLimiterTemplate()&&bare.logic.empty(),"no Dash -> limiter refused");
 check(!bare.faultSignalTemplate()&&bare.logic.empty(),"no parts -> fault refused");
 // Catalog: kinds, ports, defaults.
 for(int k=0;k<KindCount;k++)check(info(k).nin<=2&&info(k).nout<=2,"catalog ports bounded");
 check(info(And).in[1].required==false&&info(And).in[1].def==1,"And B default true");
 check(info(Or).in[1].def==0,"Or B default false");
 check(info(ThrustLimit).in[1].def==1&&info(ThrustLimit).out[1].type==Bool,"limit defaults");
 check(info(ThrAbove).in[0].unit==Any&&info(MemoryN).in[0].unit==Any,"wildcard inputs");
 LogicGraph g;
 auto add=[&](int kind){int id=g.allocId();g.blocks.push_back(makeBlock(kind,id));return id;};
 int c1=add(BoolConst),not1=add(Not);
 g.wires.push_back({c1,0,not1,0});
 check(prepare(g).errors.empty(),"simple graph ok");
 g.blocks.push_back(makeBlock(Not,g.allocId()));
 {auto q=prepare(g);check(hasErr(q,g.blocks.back().id,ErrMissingInput),"unconnected required input");check(q.order.size()==3,"other branches prepare");}
 g.blocks.back().a=NAN;
 {auto q=prepare(g);check(hasErr(q,g.blocks.back().id,ErrParam),"non-finite param");}
 g.blocks.back().a=0;
 LogicBlock bad=makeBlock(ThrAbove,g.allocId());bad.a=1;bad.b=2;
 g.blocks.push_back(bad);
 {auto q=prepare(g);check(hasErr(q,bad.id,ErrParam),"hi<=lo rejected");}
 check(!checkLogicFile(g),"hi<=lo is damaged file");
 int dupId=c1;
 g.blocks.push_back(makeBlock(BoolConst,dupId));
 check(!checkLogicFile(g),"duplicate id is damaged file");
 g.blocks.pop_back();
 g.wires.push_back({9999,0,not1,0});
 {auto q=prepare(g);check(hasErr(q,not1,ErrBadRef),"unknown source block");}
 g.wires.pop_back();
 g.wires.push_back({c1,7,not1,0});
 {auto q=prepare(g);check(hasErr(q,not1,ErrBadRef),"port out of range");}
 g.wires.pop_back();
 LogicGraph lim2;
 lim2.blocks.push_back(makeBlock(ThrustLimit,1));
 lim2.blocks.push_back(makeBlock(ThrustLimit,2));
 {auto q=prepare(lim2);check(hasErr(q,1,ErrConflict)&&hasErr(q,2,ErrConflict),"two limits conflict");}
 LogicGraph cyc;
 int n1=cyc.allocId(),n2=cyc.allocId();
 cyc.blocks.push_back(makeBlock(Not,n1));
 cyc.blocks.push_back(makeBlock(Not,n2));
 cyc.wires.push_back({n1,0,n2,0});
 cyc.wires.push_back({n2,0,n1,0});
 {auto q=prepare(cyc);check(hasErr(q,n1,ErrCycle)&&hasErr(q,n2,ErrCycle)&&q.order.empty(),"cycle without memory");}
 LogicGraph fb;
 int m1=fb.allocId(),nn=fb.allocId();
 fb.blocks.push_back(makeBlock(MemoryB,m1));
 fb.blocks.push_back(makeBlock(Not,nn));
 fb.wires.push_back({nn,0,m1,0});
 fb.wires.push_back({m1,0,nn,0});
 {auto q=prepare(fb);check(q.errors.empty()&&q.order.size()==2,"memory feedback valid");}
 {LogicGraph rev=p.logic;reverse(rev.blocks.begin(),rev.blocks.end());reverse(rev.wires.begin(),rev.wires.end());auto rp=prepare(rev,&ids);check(rp.order==pr.order,"disk order does not change prepare");}
 printf("LogicGraph ok\n");
}

static void logicPersistenceSuite(){
 using namespace Logic;
 fs::path file=logicTmp("persist");
 Plan p;p.preset(0);
 check(p.speedLimiterTemplate(),"limiter for save");
 p.logic.enabled=false;
 check(p.save(file.string()),"save KINETIKA4");
 {ifstream f(file.string());Str magic;f>>magic;check(magic=="KINETIKA4","magic 4");}
 Plan q;
 check(q.load(file.string()),"load KINETIKA4");
 check(q.logic.ownerId==p.logic.ownerId&&q.logic.nextBlockId==p.logic.nextBlockId,"owner/nextBlockId kept");
 check(!q.logic.enabled,"disabled flag kept");
 check(q.logic.blocks.size()==p.logic.blocks.size()&&q.logic.wires.size()==p.logic.wires.size(),"counts kept");
 for(size_t i=0;i<p.logic.blocks.size();i++)
  check(sameBlock(q.logic.blocks[i],p.logic.blocks[i]),"block kept");
 for(size_t i=0;i<p.logic.wires.size();i++){
  auto&a=q.logic.wires[i];auto&b=p.logic.wires[i];
  check(a.from==b.from&&a.fromPort==b.fromPort&&a.to==b.to&&a.toPort==b.toPort,"wire kept");
 }
 check(prepare(q.logic).errors.empty(),"reloaded prepares");
 // Empty graph is written as KINETIKA3 and loads as empty logic.
 Plan e;e.preset(0);
 check(e.save(file.string()),"save empty");
 {ifstream f(file.string());Str magic;f>>magic;check(magic=="KINETIKA3","empty magic 3");}
 Plan e2;check(e2.load(file.string())&&e2.logic.empty()&&e2.logic.enabled&&!e2.logic.ownerId&&e2.logic.nextBlockId==1,"empty logic defaults");
 // Legacy inputs: synthetic KINETIKA2 and a saved KINETIKA3.
 {ofstream f(file);f<<"KINETIKA2 0 1\n1 0 0 0 0 0 0.6 0 0 0 0 1 1 1 1\n";}
 Plan old;check(old.load(file.string())&&old.parts.size()==1&&old.logic.empty(),"KINETIKA2 loads empty logic");
 {ofstream f(file);f<<"KINETIKA3 0 1 0\n1 0 0 0 0 0 0.6 0 0 0 0 1 1 1 1\n";}
 check(old.load(file.string())&&old.parts.size()==1&&old.logic.empty(),"KINETIKA3 loads empty logic");
 // Damaged / truncated K4 must leave the current plan untouched.
 Plan cur;cur.preset(1);
 int keepId=cur.parts[0].id;size_t keepN=cur.parts.size();
 check(cur.speedLimiterTemplate(),"current template");
 Str keepMagic;
 {ofstream f(file);
  f<<"KINETIKA4 0 1 0 1 1 "<<keepId<<" 999 1 1\n";
  f<<"1 0 0 0 0 0 0.6 0 0 0 0 1 1 1 1\n";
  f<<"B 1 3 0 0 1\n";}
 check(!cur.load(file.string()),"truncated rejected");
 check(cur.parts.size()==keepN&&cur.parts[0].id==keepId&&cur.logic.blocks.size()==4,"plan untouched on error");
 check(!cur.loadError.empty(),"loadError set");
 {ofstream f(file);
  f<<"KINETIKA4 0 1 0 1 1 "<<keepId<<" 999 257 0\n";
  f<<"1 0 0 0 0 0 0.6 0 0 0 0 1 1 1 1\n";}
 check(!cur.load(file.string()),"nblocks>256 rejected before read");
 check(cur.parts.size()==keepN&&cur.logic.blocks.size()==4,"plan untouched on big header");
 {ofstream f(file);
  f<<"KINETIKA4 0 1 0 1 1 "<<keepId<<" 999 1 0\n";
  f<<"1 0 0 0 0 0 0.6 0 0 0 0 1 1 1 1\n";
  f<<"B 1 15 0 0 0 0 0 0 0 0\n";}
 check(!cur.load(file.string()),"kind>=15 damaged");
 fs::remove(file);
 printf("LogicPersistence ok\n");
}
static int logicBlockByKind(const Plan& p,int kind){
 for(auto& b:p.logic.blocks)if(b.kind==kind)return b.id;
 return 0;
}
static bool logicOutBool(const Simulation& s,int id,int port=0){
 auto* b=s.logic.blockSnapshot(id);
 return b&&b->out[port].valid&&b->out[port].b;
}
static void writeLimiterFixture(const char* path){
 // Early in-game check fixture: Aster RS (preset 33) with limiter 60/55,
 // saved through the same Plan::save/Plan::load path the workshop uses.
 Plan p;p.preset(33);
 check(p.speedLimiterTemplate(),"fixture limiter template");
 check(p.save(path),"fixture save");
 Plan q;check(q.load(path),"fixture reloads via Plan::load");
 check(!q.logic.empty()&&q.logic.ownerId&&q.find(q.logic.ownerId)&&q.find(q.logic.ownerId)->k==Dash,"fixture owner Dash");
 // Prove the loaded file drives a real Simulation and limits positive gas.
 Simulation s(q);
 s.links[0].body->setLinearVelocity(-Z*(70.f/3.6f));
 Controls w;w.gas=1;
 for(int i=0;i<30;i++)s.step(w,1.f/120);
 check(s.logic.positiveGasScale()<.5f,"fixture limits gas at 70 km/h");
 printf("fixture %s ok (scale %.3f)\n",path,s.logic.positiveGasScale());
}
static void logicHysteresis(Simulation& s,int ind){
 const float kmh[]={0,59,60,58,55,56,61};
 const bool want[]={false,false,true,true,false,false,true};
 for(int i=0;i<7;i++){
  float v=kmh[i]/3.6f;
  s.links[0].body->setLinearVelocity(-Z*v);
  s.step({},1.f/120);
  check(logicOutBool(s,ind)==want[i],"hysteresis 0 59 60 58 55 56 61");
 }
}
static void logicDriveSuite(){
 using namespace Logic;
 Plan pa;pa.preset(33);
 check(pa.speedLimiterTemplate(),"aster limiter template");
 check(pa.find(pa.logic.ownerId)&&pa.find(pa.logic.ownerId)->k==Dash,"owner Dash");
 int indA=logicBlockByKind(pa,Indicator),limA=logicBlockByKind(pa,ThrustLimit);
 check(indA&&limA,"limiter blocks");
 Simulation sa(pa);
 logicHysteresis(sa,indA);
 {
  Simulation s(pa);
  s.links[0].body->setLinearVelocity(-Z*(70.f/3.6f));
  s.step({},1.f/120);
  auto* b=s.logic.blockSnapshot(limA);
  check(b&&b->coeff<1&&b->coeff>.8f,"ramp down starts");
  for(int i=0;i<17;i++)s.step({},1.f/120);
  b=s.logic.blockSnapshot(limA);
  check(b&&b->coeff<.02f,"1->0 in 18 ticks");
  s.links[0].body->setLinearVelocity(-Z*(50.f/3.6f));
  for(int i=0;i<29;i++)s.step({},1.f/120);
  b=s.logic.blockSnapshot(limA);
  check(b&&b->coeff>.95f,"0->1 in 30 ticks");
  s.step({},1.f/120);
  b=s.logic.blockSnapshot(limA);
  check(b&&b->coeff>.999f&&!b->active,"fully restored");
 }
 {
  Plan pf;pf.preset(33);
  check(pf.faultSignalTemplate(),"fault template");
  int indF=logicBlockByKind(pf,Indicator),delF=logicBlockByKind(pf,Delay);
  Simulation s(pf);
  const Part* obs=nullptr;
  for(auto& q:pf.parts)if(q.id==pf.logic.block(logicBlockByKind(pf,Health))->part)obs=&q;
  check(obs&&motor(obs->k),"observed motor");
  s.wear[obs->id]=.6f;
  for(int i=1;i<=59;i++){s.step({},1.f/120);check(!logicOutBool(s,indF),"delay false 1..59");}
  s.step({},1.f/120);
  check(logicOutBool(s,indF),"delay true on step 60");
  Simulation s2(pf);
  s2.wear[obs->id]=.6f;
  for(int i=1;i<=30;i++){s2.step({},1.f/120);check(!logicOutBool(s2,indF),"pulse never lights");}
  auto* d2=s2.logic.blockSnapshot(delF);
  check(d2&&d2->delayTicks==30,"counter accumulated during pulse");
  s2.wear[obs->id]=0;
  s2.step({},1.f/120);
  d2=s2.logic.blockSnapshot(delF);
  check(d2&&d2->delayTicks==0,"counter reset on false input");
 }
 {
  Plan pm;pm.preset(33);
  int own=0;for(auto& q:pm.parts)if(q.k==Dash){own=q.id;break;}
  pm.logic.ownerId=own;pm.logic.enabled=true;
  int mem=pm.logic.allocId(),nt=pm.logic.allocId(),indm=pm.logic.allocId();
  pm.logic.blocks.push_back(makeBlock(MemoryB,mem));
  pm.logic.blocks.push_back(makeBlock(Not,nt));
  pm.logic.blocks.push_back(makeBlock(Indicator,indm,own));
  pm.logic.wires.push_back({nt,0,mem,0});
  pm.logic.wires.push_back({mem,0,nt,0});
  pm.logic.wires.push_back({nt,0,indm,0});
  Simulation s(pm);
  const bool want[]={true,false,true,false};   // MemoryB inits false -> NOT oscillates 1,0,1,0
  for(int i=0;i<4;i++){s.step({},1.f/120);printf("mem step %d ind %d memfault %d\n",i,int(logicOutBool(s,indm)),int(s.logic.snapshot().blocks[0].fault));check(logicOutBool(s,indm)==want[i],"memory oscillation");}
 }
 {
  Plan pl;pl.preset(33);pl.zone=1;
  check(pl.speedLimiterTemplate(),"pair limiter");
  Plan pn=pl;pn.logic=LogicGraph();
  Simulation sl(pl),sn(pn);
  Controls w;w.gas=1;
  for(int i=0;i<1200;i++){sl.step(w,1.f/120);sn.step(w,1.f/120);}
  printf("paired speed limited %.1f km/h (scale %.3f) vs plain %.1f km/h (scale %.3f)\n",
   sl.speed*3.6,sl.logic.positiveGasScale(),sn.speed*3.6,sn.logic.positiveGasScale());
  check(sn.logic.positiveGasScale()==1.f,"plain run unscaled");
  check(sl.logic.positiveGasScale()>=0.f&&sl.logic.positiveGasScale()<.5f,"limiter scale reduced at speed");
  check(sn.speed>sl.speed+2.f&&sl.speed*3.6>50.f,"limited car slower but moving");
  V before=sl.links[0].body->getLinearVelocity();
  for(int i=0;i<30;i++)sl.step({},1.f/120);
  check(sl.logic.sentGas==0.f,"no gas from controller at zero request");
  check(sl.links[0].body->getLinearVelocity().length()<=before.length()+.05f,"no self-acceleration");
  Controls rev;rev.gas=-1;
  for(int i=0;i<240;i++)sl.step(rev,1.f/120);
  check(sl.speed<0,"reverse works (limited car backs up)");
  check(sl.logic.sentGas==0.f,"reverse request never creates positive gas");
  // Steering still works with the limiter fitted.
  for(int i=0;i<240;i++)sl.step(w,1.f/120);
  float yaw0=sl.links[0].body->getAngularVelocity().y();
  Controls left;left.turn=1;
  for(int i=0;i<60;i++)sl.step(left,1.f/120);
  check(abs(sl.links[0].body->getAngularVelocity().y()-yaw0)>.01f||abs(sl.steer)>.01f,"steer works with limiter");
  Controls br;br.brake=1;
  float v0=abs(sl.speed);
  for(int i=0;i<120;i++)sl.step(br,1.f/120);
  check(abs(sl.speed)<v0,"brake works");
 }
 {
  Plan pd=pa;pd.logic.enabled=false;
   Simulation s(pd);
   s.links[0].body->setLinearVelocity(-Z*(70.f/3.6f));
   Controls w;w.gas=1;
   for(int i=0;i<60;i++)s.step(w,1.f/120);
   check(s.logic.positiveGasScale()==1.f,"disabled logic scale 1");
   check(!s.logic.awake(),"disabled logic does not wake");
   // Disabled graph must behave exactly like the empty graph (== 2.11).
   Plan pe=pa;pe.logic=LogicGraph();
   Simulation se(pe);
   se.links[0].body->setLinearVelocity(-Z*(70.f/3.6f));
   for(int i=0;i<60;i++)se.step(w,1.f/120);
   check(abs(s.speed-se.speed)<.05f&&abs(s.origin().x()-se.origin().x())<.05f&&abs(s.origin().z()-se.origin().z())<.05f,"disabled logic == empty logic == 2.11");
   check(s.logic.positiveGasScale()==1.f&&se.logic.positiveGasScale()==1.f,"both scales 1");
  }
 printf("LogicDrive ok\n");
}
static void logicIsolationSuite(){
 using namespace Logic;
 Plan base;base.preset(33);check(base.speedLimiterTemplate(),"isolation template");
 Plan p60=base,p40=base;
 for(auto& b:p40.logic.blocks)if(b.kind==ThrAbove){b.a=40.f/3.6f;b.b=35.f/3.6f;}
 int ind40=logicBlockByKind(p40,Indicator),ind60=logicBlockByKind(p60,Indicator);
 int lim60=logicBlockByKind(p60,ThrustLimit),lim40=logicBlockByKind(p40,ThrustLimit);
 Simulation* home=new Simulation(p60);
 Simulation* guest=new Simulation(p40,false,home,pos(home->start+X*8));
 check(guest->ground==home->ground&&home->world.residents.size()==2,"one world two copies");
 home->links[0].body->setLinearVelocity(-Z*(50.f/3.6f));
 guest->links[0].body->setLinearVelocity(-Z*(50.f/3.6f));
 guest->step({},1.f/120);home->step({},1.f/120);
 check(logicOutBool(*home,ind60)==false&&logicOutBool(*guest,ind40)==true,"independent thresholds");
 for(int i=0;i<60;i++){
  home->links[0].body->setLinearVelocity(-Z*(50.f/3.6f));
  guest->links[0].body->setLinearVelocity(-Z*(50.f/3.6f));
  guest->step({},1.f/120);home->step({},1.f/120);
 }
 float ch=1,cg=1;
 {auto* t=home->logic.blockSnapshot(lim60);ch=t?t->coeff:1;}
 {auto* t=guest->logic.blockSnapshot(lim40);cg=t?t->coeff:1;}
 check(ch>.99f&&cg<.01f,"independent coefficients");
 int dash40=p40.logic.ownerId;
 check(dash40&&guest->plan.find(dash40)->k==Dash,"guest owner is Dash");
 guest->wear[dash40]=1;guest->broken[dash40]=guest->links[0].body;
 for(int i=0;i<40;i++)guest->step({},1.f/120);
 auto snapG=guest->logic.snapshot();
 check(snapG.fault==LogicInstance::Fault::OwnerLost,"guest OwnerLost");
 check(guest->logic.positiveGasScale()>.97f,"thrust smoothly restored");
 check(!logicOutBool(*guest,ind40),"guest indicator dark");
 auto snapH=home->logic.snapshot();
 check(snapH.fault==LogicInstance::Fault::None,"home unaffected");
 check(logicOutBool(*home,ind60)==false,"home state kept");
 {
  Plan ph;ph.preset(33);check(ph.faultSignalTemplate(),"health template");
  int hea=logicBlockByKind(ph,Health);
  const Part* obs=nullptr;
  for(auto& q:ph.parts)if(q.id==ph.logic.block(hea)->part)obs=&q;
  Simulation s(ph);
  s.broken[obs->id]=s.links[0].body;
  s.step({},1.f/120);
  auto* hb=s.logic.blockSnapshot(hea);
  check(hb&&hb->out[0].valid&&hb->out[0].n==0.f,"broken observed part health 0 valid");
  check(hb->fault==LogicInstance::Fault::None,"no fault for broken observed");
  Plan pu;pu.preset(33);check(pu.speedLimiterTemplate(),"unrelated template");
  int indu=logicBlockByKind(pu,Indicator);
  int hood=0;for(auto& q:pu.parts)if(q.k==Hood){hood=q.id;break;}
  Simulation s2(pu);
  if(hood)s2.wear[hood]=1;
  s2.links[0].body->setLinearVelocity(-Z*(70.f/3.6f));
  s2.step({},1.f/120);
  check(logicOutBool(s2,indu),"scheme alive after unrelated damage");
  check(s2.logic.snapshot().fault==LogicInstance::Fault::None,"no OwnerLost from unrelated part");
 }
 {
  unsigned long t0=home->logic.stepCount;
  Controls w;w.gas=1;
  for(int i=0;i<30;i++)guest->step(w,1.f/120);
  // One world step advances every awake resident once (not twice).
  check(home->logic.stepCount==t0+30,"one advance per world step");
  Simulation fresh(p40);
  auto fs=fresh.logic.snapshot();
  check(fs.tick==0&&fs.positiveScale==1.f,"fresh run fresh state");
 }
 {
  Plan pe=base;Simulation on(pe);
  check(on.logic.awake(),"enabled scheme awake");
  for(int i=0;i<200;i++)on.step({},1.f/120);
  check(!on.asleep,"enabled scheme car does not sleep");
  Plan pd=base;pd.logic.enabled=false;Simulation off(pd);
  check(!off.logic.awake(),"disabled not awake");
 }
 delete guest;delete home;
 printf("LogicIsolation ok\n");
}
#include "fragment_contact_tests.inl"
#include "forge_tests.inl"
#include "forge_water_tests.inl"
int main(int argc,char** argv){
 if(argc>1){
  Str suite=argv[1];
  if(suite=="bench")crashSuite();
  else if(suite=="FragmentContacts")fragmentContacts();
  else if(suite=="ForgePhysics")forgePhysics();
  else if(suite=="ForgeWater")forgeWater();
  else if(suite=="lap")lapSuite();
  else if(suite=="components")components();
   else if(suite=="LogicGraph")logicGraphSuite();
   else if(suite=="LogicPersistence")logicPersistenceSuite();
   else if(suite=="LogicDrive")logicDriveSuite();
   else if(suite=="LogicIsolation")logicIsolationSuite();
   else if(suite=="LogicFixture"&&argc>2)writeLimiterFixture(argv[2]);
  else return 2;
  return 0;
 }
 fs::path file=fs::temp_directory_path()/("kinetika-test-"+to_string(chrono::steady_clock::now().time_since_epoch().count())+".kin");
 Plan p;p.preset(0);
 ofstream(file)<<"KINETIKA2 0 1\n1 0 0 0 0 0 0.6 0 0 0 0 1 1 1 1\n";
 check(p.load(file.string())&&p.parts.size()==1,"old format");
 for(int k=0;k<size(titles);++k){
  Plan p;p.preset(k);
  check(p.save(file.string()),"save");
  Plan q;check(q.load(file.string())&&p.parts.size()==q.parts.size()&&q.design==k&&q.zone==p.zone,"load");
  if(k==4)continue;
  Simulation s(q);s.hover=k==7;
  for(int i=0;i<1200;i++){
   Controls c;
   if(i>60){
    c.gas=(k!=2&&k!=3&&(k!=7||i>340));c.boost=k==5;c.fly=k==7&&i<360;
    c.tilt=k==2&&i<180;c.slew=k==2;c.lift=k==3;
    if(k==6&&i>560&&i<680)c.pitch=.2;
   }
   s.step(c,1.f/120);
   check(isfinite(s.origin().length()),"finite position");
  }
  printf("preset %i   speed %.2f km/h   Y %.2f m   max dent %.3f m   gates %d\n",k,3.6*s.speed,s.origin().y(),s.maxDent,s.gatesHit);
  if(k==5)check(s.speed>50&&s.burn<s.reserve,"boost");
  if(k==6)check(s.origin().y()>10&&s.aeroLift>3000,"takeoff");
  if(k==7)check(s.origin().y()>9&&abs(s.links[0].body->getLinearVelocity().y())<1,"hover");
  if(k==8){
   check(s.soft.size()>1&&s.maxDent>.08&&s.hulls.size()>1,"damage");
   float residual=0;for(auto& [id,body]:s.soft)for(auto& n:body.nodes)residual=max(residual,(n.x-n.start).length());
   printf("  deformed parts %zu, permanent displacement %.3f m\n",s.soft.size(),residual);
   check(residual>.035f,"plasticity");
  }
  if(k==2)check(s.pose(q.parts.back()).getOrigin().y()>2.2,"hinge");
  if(k==3)for(auto& a:q.parts)if(a.k==Fork)check(s.pose(a).getOrigin().y()>1.4,"ram");
 }
 fs::remove(file);
 for(int m=0;m<2;m++){
  Plan a;a.preset(0);a.zone=1;if(m)a.mount(Rocket);
  Simulation s(a);Controls c;c.boost=1;
  for(int i=0;i<360;i++)s.step(c,1.f/120);
  check(m?s.speed>15:abs(s.speed)<.5,"rocket-only launch");
  printf("retrofit %s   speed %.2f km/h\n",m?"on":"off",s.speed*3.6);
 }
}
