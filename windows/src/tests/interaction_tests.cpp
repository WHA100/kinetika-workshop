#include "play.hpp"
#include "composite_tools.hpp"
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

static void generatedProfilePhysics(){
 auto temp=fs::temp_directory_path()/("kinetika-profile-"+to_string(chrono::steady_clock::now().time_since_epoch().count())+".kin");
 Plan saved;saved.preset(4);
 for(int kind:{GeneratedRod,GeneratedTriangle}){
  Part sample=Procedural::make(kind,{20,20,100},1);
  sample.p=V(0,1,0);sample.id=saved.next++;
  saved.parts.push_back(sample);
  const auto surface=catalogVertices(kind);
  double volume=0;
  for(size_t i=0;i<surface.size();i+=3){
   auto point=[&](size_t j){const auto& v=surface[i+j];return V(v.p[0],v.p[1],v.p[2])*sample.scale;};
   volume+=point(0).dot(point(1).cross(point(2)))/6.;
  }
  check(abs(volume*7850-sample.mass())<.005f,"rendered volume matches solid material mass");
  Plan fixture;fixture.preset(4);fixture.parts.push_back(sample);
  Simulation run(fixture);
  const auto& group=run.links.at(0);
  check(run.child.at(sample.id)->getShapeType()==CONVEX_HULL_SHAPE_PROXYTYPE,"profiles use hulls for collision");
  check((group.com-sample.massCenter()).length()<.0001f,"body uses the polygon mass center");
  V moment=Procedural::localInertia(sample,sample.mass());
  V inverse=group.body->getInvInertiaDiagLocal();
  check((moment*inverse-ONE).length()<.0001f,"initial rigid inertia comes from section moments");
  auto hit=[&](float x,float y){
   T transform=run.pose(sample);
   V from=transform*V(x,y,-1),to=transform*V(x,y,1);
   btCollisionWorld::ClosestRayResultCallback trace(from,to);
   run.world.rayTest(from,to,trace);
   return trace.m_collisionObject==group.body;
  };
  check(hit(0,0)&&!hit(.089f,.079f),"ray hits the section and misses its empty bounding-box corner");
  float expected=kind==GeneratedRod?243.81f:157.f;
  check(abs(sample.mass()-expected)<.03f,"known polygon mass fixture");
  printf("%s %.2f kg, center Y %.4f m, axial inertia %.4f kg m^2\n",
         defs[kind].name,sample.mass(),group.com.y(),moment.z());
 }
 check(saved.save(temp.string()),"save both profiles");
 Plan restored;
 check(restored.load(temp.string()),"open both profiles");
 fs::remove(temp);
 check(restored.parts.size()==2&&restored.parts[0].k==GeneratedRod&&restored.parts[1].k==GeneratedTriangle
       &&restored.parts[0].scale==saved.parts[0].scale&&restored.parts[1].material==1,
       "generated profile IDs, dimensions and materials survive persistence");
}
static void hollowProfilePhysics(){
 auto temp=fs::temp_directory_path()/("kinetika-tube-"+to_string(chrono::steady_clock::now().time_since_epoch().count())+".kin");
 Plan saved;saved.preset(4);
 Part tube=Procedural::make(GeneratedTube,{20,20,100},1);
 tube.tubeWall=.02f;tube.p=Y;tube.id=saved.next++;
 check(tube.validTubeWall()&&abs(tube.mass()-113.04f)<.001f,"tube mass excludes the 160 mm bore");
 Part thinner=tube;thinner.tubeWall=.01f;
 check(abs(thinner.mass()-59.66f)<.001f,"thickness changes mass at the same outer dimensions");
 check(abs(Procedural::surfaceArea(tube)-1.4688f)<.0001f,"cooling area includes outer and inner walls and both rims");
 saved.parts.push_back(tube);
 check(saved.save(temp.string()),"save hollow tube");
 Plan loaded;
 check(loaded.load(temp.string())&&loaded.parts.size()==1&&loaded.parts[0].k==GeneratedTube
       &&loaded.parts[0].tubeWall==tube.tubeWall,"wall thickness survives reopening");
 Simulation run(loaded);
 auto* compound=static_cast<btCompoundShape*>(run.child.at(tube.id));
 check(compound->isCompound()&&compound->getNumChildShapes()==4,"four collision walls");
 V inertia=Procedural::localInertia(tube,tube.mass());
 check(abs(inertia.z()-tube.mass()*(.04f+.0256f)/6.f)<.0001f
       &&(inertia*run.links.at(0).body->getInvInertiaDiagLocal()-ONE).length()<.0001f,
       "hollow section moment reaches Bullet");
 auto ray=[&](float x,float y){
  T pose=run.pose(tube);
  V a=pose*V(x,y,-1),b=pose*V(x,y,1);
  btCollisionWorld::ClosestRayResultCallback hit(a,b);
  run.world.rayTest(a,b,hit);
  return hit.m_collisionObject==run.links.at(0).body;
 };
 check(!ray(0,0)&&ray(.09f,0)&&ray(0,.09f),"through bore is open and both wall families collide");
 tube.tubeWall=.2f;saved.parts[0]=tube;
 check(saved.save(temp.string())&&!loaded.load(temp.string()),"read rejects invalid wall without accepting a filled bore");
 fs::remove(temp);
 printf("20 mm wall: %.2f kg, 10 mm wall: %.2f kg, axial inertia %.4f kg m^2\n",
        run.plan.parts[0].mass(),thinner.mass(),inertia.z());
}
#include "part_library_tests.inl"
#include "mirror_balance_tests.inl"
static void customCompoundPhysics(){
 partLibraryRoundTrip();
 for(int axis=0;axis<3;++axis)for(int side:{-1,1}){
  vector<PartBox> draft={PartBox{}};
  check(CompositeTools::append(draft,0,axis,side),"copy on a selected face");
  check(!CompositeTools::append(draft,0,axis,side)&&draft.size()==2,"occupied face leaves the draft unchanged");
  for(float size:{.55f,.08f}){
   CompositeTools::resizeBlock(draft,1,axis,size);
   check(CompositeTools::valid(draft)&&abs(draft[1].center[axis]-side*(draft[0].size[axis]+size)*.5f)<.00001f,
         "resize holds the shared face in both directions");
  }
 }
 auto channel=CompositeTools::bracket(true);
 check(channel.size()==3&&CompositeTools::valid(channel),"three-block channel");
 CompositeTools::resizeBlock(channel,0,1,.04f);
 check(CompositeTools::valid(channel),"both walls stay on the resized web");
 vector<PartBox> chain={PartBox{}};
 for(int i=1;i<Part::maxBoxes;++i)check(CompositeTools::append(chain,i-1,0,1),"branch from the last block");
 check(!CompositeTools::append(chain,0,0,-1)&&chain.size()==Part::maxBoxes,"block limit");

 Editor editor;
 editor.plan.preset(4);
 Part sample;sample.k=GeneratedComposite;sample.material=5;
 sample.custom.density=1000;sample.custom.stiffness=.42f;sample.custom.yield=.031f;
 sample.custom.friction=.43f;sample.custom.thermal=12;
 sample.p=V(0,1,0);
 auto recipe=CompositeTools::bracket(false);
 check(sample.setBoxes(recipe),"face-connected L section");
 check(abs(sample.mass()-24.f)<.001f&&abs(Procedural::surfaceArea(sample)-.68f)<.0001f,
       "material mass and exposed area are calculated from both boxes");
 check((sample.massCenter()-(sample.p+V(-.05f,-.05f,0))).length()<.0001f,"offset center of mass");
 Part invalid=sample;
 recipe[1].center=O;
 check(!invalid.setBoxes(recipe)&&invalid.boxes.size()==2,"intersecting boxes are rejected atomically");
 recipe[1].center=V(0,1,0);
 check(!invalid.setBoxes(recipe),"separated boxes cannot be a rigid part");

 editor.place(sample,false);
 check(editor.plan.parts.size()==1,"custom geometry uses the ordinary assembly placement");
 auto path=fs::temp_directory_path()/("kinetika-compound-"+to_string(chrono::steady_clock::now().time_since_epoch().count())+".kin");
 check(editor.plan.save(path.string()),"save an authored shape");
 Plan reopened;
 check(reopened.load(path.string()),"reopen an authored shape");
 fs::remove(path);
 const Part& authored=reopened.parts[0];
 check(authored.k==GeneratedComposite&&authored.boxes.size()==2&&abs(authored.mass()-24.f)<.001f
       &&authored.custom.density==1000&&authored.custom.thermal==12,"geometry and a custom material round trip");

 Simulation run(reopened);
 check(abs(run.links.at(0).body->getFriction()-.43f)<.0001f
       &&abs(run.soft.at(authored.id).stiffness-.42f)<.0001f
       &&abs(run.soft.at(authored.id).yield-.031f)<.0001f,
       "custom material affects rigid contact and soft-body properties");
 auto* shape=static_cast<btCompoundShape*>(run.child.at(authored.id));
 check(shape->getNumChildShapes()==2,"both boxes become separate collision children");
 V expected=Procedural::localInertia(authored,authored.mass());
 check((expected*run.links.at(0).body->getInvInertiaDiagLocal()-ONE).length()<.0001f,
       "compound inertia reaches the body");
 auto hit=[&](float x,float y){
  auto pose=run.pose(authored);
  V a=pose*V(x,y,-1),b=pose*V(x,y,1);
  btCollisionWorld::ClosestRayResultCallback trace(a,b);run.world.rayTest(a,b,trace);
  return trace.m_collisionObject==run.links.at(0).body;
 };
 check(hit(.15f,-.10f)&&hit(-.15f,.10f)&&!hit(.15f,.10f),"collision preserves the L-section notch");
 printf("Authored L section %.2f kg, exposed area %.3f m^2, friction %.2f, axial inertia %.4f kg m^2\n",
        authored.mass(),Procedural::surfaceArea(authored),run.links.at(0).body->getFriction(),expected.z());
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
 else if(name=="generatedProfilePhysics")generatedProfilePhysics();
 else if(name=="hollowProfilePhysics")hollowProfilePhysics();
 else if(name=="customCompoundPhysics")customCompoundPhysics();
 else if(name=="mirrorAndBalance")mirrorAndBalance();
 else return 2;
}
