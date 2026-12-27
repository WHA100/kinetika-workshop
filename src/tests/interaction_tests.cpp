#include "play.hpp"
#include <iostream>
namespace fs=std::filesystem;
static void check(bool result,const char* msg){if(!result)throw runtime_error(msg);}

static void sprintSuite(){
 Play game;Plan plan;plan.preset(5);
 for(int boost:{1,0}){
  game.start(plan);auto& race=game.sim->sprint;
  for(int i=0;i<120;i++)game.advance({});
  check(!race.moving,"timer must ignore stationary settling");
  Controls c;c.gas=1;c.boost=boost;
  for(int i=0;i<120*35&&!race.done;i++)game.advance(c);
  printf("Rocket %d   split %.3f s   finish %.3f s   %.2f km/h   best %.3f s\n",
         boost,race.split,race.elapsed,race.trap,game.bestSprint);
  check(race.done&&race.elapsed>race.split&&race.split>0&&race.trap>100,"sprint finish");
  check(boost?game.bestSprint==race.elapsed:game.bestSprint<race.elapsed,"best time survives reset");
  auto time=race.elapsed;
  game.advance(c);check(race.elapsed==time,"finish should freeze");
 }
 Sprint invalid;invalid.tick({130,0,160},{144,0,159},2,3,1.f/120);
 check(invalid.outside&&!invalid.done,"runway limits");
}
static void replaySuite(){
 Play game;Plan p;p.preset(8);
 for(int i=0;i<4;i++){
  game.speedIndex=i;game.crashTest(p);
  for(int n=0;n<360&&!game.paused;n++)game.advance({});
  auto& r=game.review;auto& sim=game.sim;
  check(game.paused&&sim->bench.done&&r.frames.size()>96,"complete replay");
  auto live=sim.get();float dent=sim->maxDent;auto end=sim->origin();
  const auto& finalFrame=r.frames.back();
  r.seek(sim,0);
  check(sim->soft.size()==p.parts.size()&&sim->dentCount()==0&&sim->maxDent==0&&sim->broken.empty()&&(sim->origin()-end).length()>1,"rewind approach");
  r.playing=true;
  for(int n=0;n<500&&r.playing;n++)r.step(sim,1.f/60);
  check(!r.playing&&(sim->origin()-end).length()<1e-5&&sim->maxDent==dent,"replay to end");
  for(auto& [id,grid]:finalFrame.grids)
   for(int j=0;j<grid.size();j++)check(grid[j]==sim->soft.at(id).nodes[j].x,"node match");
  r.seek(sim,int(r.frames.size())-94);
  check(r.frames.at(r.cursor).samples==3,"scrub to contact");
  auto n=r.frames.size();r.finish(sim);
  check(sim.get()==live&&sim->origin()==end&&sim->maxDent==dent,"live state restored");
  game.advance({});
  printf("%d km/h   %zu frames   %.1f cm\n",game.speeds[i],n,dent*100);
 }
}
static void editorSuite(){
 auto dir=fs::temp_directory_path()/("kinetika-check-"+to_string(chrono::steady_clock::now().time_since_epoch().count()));
 fs::create_directory(dir);
 Editor ed;ed.init(dir.string());ed.plan.preset(5);ed.writeDraft();
 check(!fs::exists(ed.draftPath()),"default template does not overwrite draft");
 ed.save();
 ed.checkpoint();ed.plan.mount(Pusher);ed.writeDraft();
 Plan draft,slot;check(draft.load(ed.draftPath())&&draft.count(Pusher)==1,"automatic draft");
 ed.save();
 check(ed.replaceSlot==1&&slot.load(ed.path(1))&&slot.count(Pusher)==0,"protect occupied slot");
 ed.save();check(slot.load(ed.path(1))&&slot.count(Pusher)==1,"confirmed overwrite");
 ed.undo(false);ed.writeDraft();
 check(draft.load(ed.draftPath())&&draft.count(Pusher)==0,"undo and autosave");
 ed.undo(true);Plan other;other.preset(7);ed.switchPlan(other);ed.writeDraft();
 check(draft.load(ed.draftPath())&&draft.count(Pusher)==1&&ed.plan.design==7,"switch keeps last edit");
 ed.load();check(ed.plan.count(Pusher)==1,"manual load");
 fs::remove_all(dir);
}
static void playerSuite(){
 Plan p;p.preset(5);Play game;game.start(p);int seat=game.seat;
 check(seat&&!game.player,"seated");
 game.walk();for(int i=0;i<45;i++)game.advance({});game.scan();
 check(!game.seat&&game.nearby==seat,"exit and find seat");
 game.enter(seat);game.camera(.016);
 check(game.inside&&game.seat==seat&&game.player==nullptr,"enter cabin");
 game.advance({});
}
static void padSuite(){
 UI u;u.w=1280;u.h=760;u.mx=619;u.my=330;
 Editor ed;ed.init(".");auto initial=ed.plan.parts.size();
 float dist=ed.dist,yaw=ed.yaw,pitch=ed.pitch;
 ed.pad={60,18,0,0,true};ed.gestures(u,false);
 check(yaw!=ed.yaw&&pitch!=ed.pitch&&ed.dist==dist,"trackpad orbit");
 yaw=ed.yaw;
 ed.pad={0,0,.2f};ed.gestures(u,false);
 check(ed.dist<dist&&ed.yaw==yaw,"pinch");
 auto p=ed.target;
 ed.pad={22,-34};ed.gestures(u,true);
 check(p!=ed.target&&ed.yaw==yaw,"shift pan");
 p=ed.target;ed.panTool=true;ed.gestures(u,false);
 check(p!=ed.target&&ed.yaw==yaw,"keyboard-free pan");
 p=ed.target;ed.pad.momentum=true;ed.gestures(u,false);
 check(p==ed.target,"no inertial drift");
 u.mx=130;ed.pad={0,-15,0,0,true};ed.gestures(u,false);
 check(ed.catalogDelta==-15&&ed.installedDelta==0&&p==ed.target,"catalog scroll");
 u.mx=1190;u.my=446;ed.gestures(u,false);
 check(ed.catalogDelta==0&&ed.installedDelta<0&&p==ed.target,"assembly list scroll");
 check(ed.plan.parts.size()==initial&&!ed.pending&&ed.past.empty(),"camera cannot mutate the project");
}
static void extraSuite(){
 Plan p;p.preset(10);Simulation v8(p);
 check(v8.power()==460&&v8.wheels.size()==4,"V8");
 Controls c;c.gas=1;for(int i=0;i<450;i++)v8.step(c,1.f/120);
 check(v8.speed>20&&v8.litres<35,"track acceleration");
 printf("V8 at 3.75 seconds %.1f km/h\n",v8.speed*3.6f);
 p.preset(11);Play drone;drone.start(p);c={};c.fly=1;
 for(int i=0;i<720;i++){if(i==360)c.fly=0;drone.advance(c);}
 auto& d=*drone.sim;
 printf("cargo height %.1f m, vertical speed %.2f m/s\n",d.origin().y(),d.links[0].body->getLinearVelocity().y());
 check(d.power()==380&&d.capacity==36&&d.energy<36&&d.origin().y()>10&&abs(d.links[0].body->getLinearVelocity().y())<.7,"cargo hover");
 for(int k:{MicroJet,Duct}){
  Plan test;test.preset(0);test.zone=1;
  for(auto& a:test.parts){
   if(a.k==Engine)a.k=Block;
   if(a.k==Tank)a.k=k==MicroJet?TankXL:PackXL;
  }
  int id=test.mount(k);Simulation s(test);c={};c.gas=1;
  for(int n=0;n<240;n++)s.step(c,1.f/120);
  check(s.output[id]>.95&&s.speed>4,"auxiliary thrust");
  check(k==MicroJet?s.litres<70&&s.litres>69:s.energy<36&&s.energy>35,"auxiliary power draw");
 }
 p.preset(6);p.add(Flaps,{0,1.52,1.01});
 for(auto& a:p.parts)if(a.k==Wing)a.k=LongWing;
 Simulation winged(p);winged.flaps=true;
 for(int i=0;i<720;i++)winged.step(c,1.f/120);
 check(winged.flapAngle>.47&&winged.origin().y()>1&&winged.aeroLift>2000,"flap and wing lift");
}
static void flightSuite(){
 Plan p;p.preset(6);Simulation s(p);
 Controls c;c.gas=1;
 float peak=0;
 for(int i=0;i<8100;i++){
  V prev=s.base().getOrigin();s.step(c,1.f/120);
  peak=max(peak,s.origin().y());
  V now=s.base().getOrigin();
  s.interpolate(.5f);
  check((s.visualBase().getOrigin()-prev.lerp(now,.5f)).length()<.001f&&s.base().getOrigin()==now,"camera interpolation cannot change physics");
 }
 check(peak>400&&s.origin().z()<-3000&&s.origin().y()>200,"extended flight");
 printf("peak %.2fm distance %.2fm\n",peak,160-s.origin().z());
}
static void proceduralWorkshop(){
 Editor editor;
 editor.plan.preset(4);
 Part beam=Procedural::make(GeneratedBeam,{10,10,100},1);
 check(abs(beam.mass()-78.5f)<.001f&&Procedural::validRow(beam,3,10),"steel mass comes from the chosen volume");
 check(!Procedural::validRow(beam,Procedural::maxCopies+1,0)&&!Procedural::validRow(beam,12,100),
       "the number and dimensions of all samples are bounded");
 editor.place(beam,true,3,10);
 check(editor.plan.parts.size()==3&&editor.past.size()==1,"a batch is placed in one undoable edit");
 for(int i=0;i<3;i++){
  const auto& part=editor.plan.parts[i];
  check(part.id==i+1&&abs(part.size().z()-(1.f+.1f*i))<.0001f,"batch dimensions and IDs are deterministic");
  if(i)check(abs(part.p.x()-editor.plan.parts[i-1].p.x()-.15f)<.0001f,"the row leaves five centimetres of clearance");
 }

 auto temp=fs::temp_directory_path()/("kinetika-generated-"+to_string(chrono::steady_clock::now().time_since_epoch().count())+".kin");
 check(editor.plan.save(temp.string()),"save a generated batch");
 Plan restored;
 check(restored.load(temp.string()),"reopen a generated batch");
 fs::remove(temp);
 check(restored.parts.size()==3&&restored.parts.back().k==GeneratedBeam&&restored.parts.back().material==1
       &&abs(restored.parts.back().size().z()-1.2f)<.0001f,"dimensions and material survive save and load");
 Simulation sim(restored);
 const auto* box=static_cast<const btBoxShape*>(sim.child.at(restored.parts.back().id));
 check((box->getHalfExtentsWithMargin()-restored.parts.back().size()*.495f).length()<.0001f
       &&abs(sim.totalMass-restored.mass())<.001f,"real collision dimensions and mass reach the simulation");
 editor.undo(false);
 check(editor.plan.parts.empty(),"undo removes the entire batch");
 for(int i=0;i<249;i++)editor.plan.add(Block,O);
 int next=editor.plan.next;
 editor.place(beam,false,3,10);
 check(editor.plan.parts.size()==249&&editor.plan.next==next&&editor.past.empty(),
       "the build limit rejects an oversized batch without partial placement");

 Part aluminium=Procedural::make(GeneratedBeam,{10,10,100},2);
 check(abs(aluminium.mass()-27.f)<.001f&&SoftBody(beam).yield>SoftBody(aluminium).yield
       &&SoftBody(beam).stiffness>SoftBody(aluminium).stiffness,
       "steel and aluminium differ at the same dimensions");
 for(int kind=GeneratedBeam;kind<=GeneratedBlock;++kind){
  const auto vertices=catalogVertices(kind);
  check(!vertices.empty()&&vertices.size()%3==0,"generated families expose picking and deformation triangles");
  V lo=ONE*100.f,hi=-lo;
  for(const auto& vertex:vertices){
   V point(vertex.p[0],vertex.p[1],vertex.p[2]);
   lo.setMin(point);hi.setMax(point);
  }
  check((hi-lo-defs[kind].size).length()<.0001f,"procedural surface matches dimensional bounds");
 }

 auto heat=[](int material){
  Plan p;p.preset(4);
  p.thermal.enabled=true;
  const int engine=p.add(Engine,{0,1,0});
  Part sample=Procedural::make(GeneratedSheet,{60,2,60},material);
  sample.p=p.find(engine)->p+Y*(p.find(engine)->extent().y()+sample.extent().y()+.02f);
  sample.id=p.next++;p.parts.push_back(sample);
  Simulation run(p);
  run.motorTemperature[engine]=145;
  for(int i=0;i<5*120;i++)run.step({},1.f/120);
  return run.localHeat.nodes.at(sample.id).celsius;
 };
 float aluminiumC=heat(2),glassC=heat(4);
 check(aluminiumC>glassC+7.f,"material conductivity changes measured heating");
 printf("1.00 × 0.10 × 0.10 m: steel %.2f kg, aluminium %.2f kg; identical sheets after 5 s: aluminium %.2f C, glass %.2f C\n",
        beam.mass(),aluminium.mass(),aluminiumC,glassC);
}

static void temperatureDiagnostics(){
 Play play;
 check(!play.temperatureReading().part,"no temperature reading before a run");
 Plan p;p.preset(4);
 const int engine=p.add(Engine,{0,1,0});
 const int warmPart=p.add(Plate,{.5f,1,0});
 const int coolerPart=p.add(Panel,{.8f,1,0});
 p.thermal.enabled=true;
 play.start(p);
 auto& sim=*play.sim;
 auto& warm=sim.localHeat.nodes.at(warmPart);
 auto& cooler=sim.localHeat.nodes.at(coolerPart);
 warm.celsius=105;
 cooler.celsius=97;
 check(!play.temperatureReading().part,"uninitialized parts are omitted");

 sim.motorTemperature[engine]=140;
 auto reading=play.temperatureReading();
 check(reading.part&&reading.part->id==engine&&reading.engine&&reading.celsius==140,
       "hottest engine is shown when no part has softened");
 warm.initialized=cooler.initialized=true;
 warm.remaining=.86f;
 cooler.remaining=.73f;
 reading=play.temperatureReading();
 check(reading.part&&reading.part->id==warmPart&&reading.weakened()&&reading.stiffness==.86f,
       "hottest weakened part takes priority and reports retained stiffness");
 warm.remaining=cooler.remaining=1.f;
 warm.celsius=105;
 sim.motorTemperature[engine]=91;
 reading=play.temperatureReading();
 check(reading.part&&reading.part->id==warmPart&&!reading.engine&&!reading.weakened()&&reading.stiffness==1.f,
       "cooled parts display recovered stiffness and can be the hottest reading");
}
static void sceneSuite(){
 SetConfigFlags(FLAG_WINDOW_HIDDEN|FLAG_MSAA_4X_HINT);
 SetTraceLogLevel(LOG_WARNING);InitWindow(980,600,"Kinetika render check");
 Renderer r;r.init();
 Editor ed;ed.init(".");UI u;u.refresh();ed.updateCamera(u);
 Vector3 point=rv(ed.plan.parts[0].p);
 Ray ray={ed.camera.position,Vector3Normalize(Vector3Subtract(point,ed.camera.position))};
 V at=O,normal=Y;
 check(ed.pick(r,ray,at,normal)!=0,"pick original triangles");
 // A camera rotation does not change the directional light or the model.
 auto studio=[&](){
  ed.updateCamera(u);BeginDrawing();ClearBackground(BLACK);
  r.scene(ed.camera,ed.plan,nullptr,0,nullptr,ed.target);EndDrawing();
 };
 studio();auto first=r.shadowPasses;ed.yaw+=.34f;studio();
 check(r.shadowPasses==first,"stationary shadows must be reusable");
 ed.plan.parts.front().p+=X*.1f;studio();
 check(r.shadowPasses==first+1,"moving a part invalidates its shadow");
 Plan p;p.preset(6);Simulation s(p);
 for(V pt:{V(130,480,-2300),V(130,430,-3600),V(6600,2200,14000)}){
  Camera3D cam={rv(pt),rv(pt+V(0,-.8,-1)),rv(Y),61,CAMERA_PERSPECTIVE};
  BeginDrawing();ClearBackground(BLACK);r.scene(cam,s.plan,&s,0,nullptr,s.origin());
  rlDrawRenderBatchActive();Image img=LoadImageFromScreen();
  check(img.width==GetRenderWidth()&&img.height==GetRenderHeight(),"full drawable");
  int ground=0;
  for(int y=5;y<10;y++)for(int x=1;x<10;x++){
   auto pixel=GetImageColor(img,img.width*x/10,img.height*y/10);
   if(pixel.g>pixel.b+4&&pixel.r>pixel.b+3)++ground;
  }
  UnloadImage(img);EndDrawing();
  printf("altitude %.0fm, terrain pixels %d / 45\n",pt.y(),ground);
  check(ground>=30,"ground under flight path");
 }
 r.close();CloseWindow();
}
#include "fleet_tests.inl"
#include "garage_tests.inl"
#include "impact_tests.inl"
#include "hangar_tests.inl"
#include "fracture_tests.inl"
#include "sandbox_tests.inl"
#include "outdoor_tests.inl"
int main(int argc,char** argv){
 if(argc!=2)return 2;
 Str name=argv[1];
 if(name=="prevailingWind")prevailingWind();
 else if(name=="airDrift")airDrift();
 else if(name=="projectileWind")projectileWind();
 else if(name=="smoothKeys")smoothKeys();
 else if(name=="freeFallFleet")freeFallFleet();
 else if(name=="levelsAndLift")levelsAndLift();
 else if(name=="cascadeCourse")cascadeCourse();
 else if(name=="shared")sharedSuite();
 else if(name=="drift")driftSuite();
 else if(name=="climate")climateSuite();
 else if(name=="newguns")newGunSuite();
 else if(name=="mass")wreckMassSuite();
 else if(name=="materials")materialMatrix();
 else if(name=="secondary")secondarySuite();
 else if(name=="fleet")fleetBench();
 else if(name=="pilot")pilotSuite();
 else if(name=="armor")armorSuite();
 else if(name=="guns")arsenalSuite();
 else if(name=="damage")structuralDamage();
 else if(name=="offset")directionalDamage();
 else if(name=="debris")fragmentReview();
 else if(name=="catalog")nodeCatalog();
 else if(name=="pull")dragNodes();
 else if(name=="motors")motorsSuite();
 else if(name=="garage")garageCrashes();
 else if(name=="haul")articulatedSuite();
 else if(name=="cargo")softSuite();
 else if(name=="train")railSuite();
 else if(name=="rockets")rocketSuite();
 else if(name=="sprint")sprintSuite();
 else if(name=="replay")replaySuite();
 else if(name=="editor")editorSuite();
 else if(name=="player")playerSuite();
 else if(name=="pad")padSuite();
 else if(name=="extra")extraSuite();
 else if(name=="air")flightSuite();
 else if(name=="scene")sceneSuite();
 else if(name=="temperatureDiagnostics")temperatureDiagnostics();
 else if(name=="proceduralWorkshop")proceduralWorkshop();
 else return 2;
}
