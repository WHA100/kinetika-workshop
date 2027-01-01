#pragma once
#include "editor.hpp"
#include "replay.hpp"
#include <atomic>
#include "keyboard.hpp"
#include "climate_profile.hpp"
struct EngineSound {
 AudioStream stream{};bool enabled=false;
 static inline atomic<float> rev=0,volume=0,impact=0,blast=0;
 static inline atomic<int> cylinders=0,shot=0;
 static inline atomic<float> boom=0;
 static inline atomic<float> boost=0,skid=0,rain=0,gust=0;
 static void quiet(){volume=blast=rain=gust=skid=0;}
 static void callback(void* data,unsigned int frames){
  static float phase=0,amp=0,hz=0,hit=0;
  static unsigned int seed=81;
  float *p=(float*)data;float noise=blast;float goal=rev/60.f;int firing=cylinders;float spool=boost;
  static float bark=0,bass=0,tail=0,tone=0;
  static float water=0,air=0,squeal=0,filtered=0,whine=0;
  float road=skid,wet=rain,breeze=gust;
  int shotType=shot.exchange(0);
  if(shotType){bark=.38f;tail=shotType==1?.9984f:shotType==2?.99795f:.99933f;tone=shotType==1?235:shotType==2?142:77;}
  bass=max(bass,boom.exchange(0)*.47f);
  hit=max(hit,impact.exchange(0));
  for(unsigned int i=0;i<frames;i++){
   seed=1664525u*seed+1013904223u;
   float n=float(seed>>8)/8388608-1.f;
   amp+=(volume-amp)*.002f;hz+=(goal-hz)*.003f;
   phase=fmodf(phase+2*PI*hz/44100.f,2*PI);
   float a=phase*(firing*.5f);
   float sig=!firing?(.24f*sinf(phase*4)+.09f*sinf(phase*9)):
     (.78f*sinf(a)+.32f*sinf(a*2)+.18f*sinf(a*3)+.23f*sinf(phase*(firing==8?1:2))+.12f*n+spool*(.17f*n+.12f*sinf(phase*13)));
   static float wave=0,low=0;
   wave=fmodf(wave+tone*.000142476f,2*PI);
   low=low*.971f+n*.029f;
   float fx=bark*(.6f*n+.4f*sinf(wave))+bass*(low*2.7f+.46f*sinf(wave*.5f));
   water+=(wet-water)*.001f;air+=(breeze-air)*.001f;squeal+=(road-squeal)*.0016f;
   filtered+=(n-filtered)*.026f;
   whine=fmodf(whine+.104f+.038f*squeal+filtered*.13f,2*PI);
   fx+=.025f*water*(n-low)+.29f*air*filtered+
       .047f*squeal*(.57f*sinf(whine)+.25f*sinf(whine*2)+n*.45f);
   *p++=clamp(amp*sig+(hit*.17f+noise*.056f)*n+fx,-.95f,.95f);
   hit*=.99931f;bark*=tail;bass*=.999837f;
  }
 }
 void init(){InitAudioDevice();if(!IsAudioDeviceReady())return;SetAudioStreamBufferSizeDefault(1024);
  stream=LoadAudioStream(44100,32,1);if(!IsAudioStreamValid(stream))return;
  SetAudioStreamCallback(stream,callback);PlayAudioStream(stream);enabled=true;
 }
 void close(){if(enabled)UnloadAudioStream(stream);if(IsAudioDeviceReady())CloseAudioDevice();}
};
struct Play {
 unique_ptr<Simulation> sim;
 Keyboard keyboard;
 Climate settings;
 int labLayer=0;
 bool controlled=false;
 void keepSettings(){
  if(sim&&!controlled)settings=sim->space->climate;
 }
 #include "map.inl"
 #include "atmosphere.inl"
 CrashReview review;
 static constexpr int speeds[]={40,64,100,140,200};
 static constexpr const char* patterns[]={"Стена","Удар справа","Удар слева","Столб","На опоры","Носом вниз"};
 int speedIndex=3,pattern=0;
 int patternCount()const{return sim->count(Anchor)?1:sim->count(Bell)?6:4;}
 bool showFrame=false;
 float bestSprint=0;
 Simulation::Bench lastBench{},reference{};
 void crashTest(Plan plan){
  plan.zone=2;start(plan,true);
  if(pattern>=patternCount())pattern=0;
  if(sim->startTest(speeds[speedIndex],pattern)){
   review.record(*sim);reference=lastBench;slow=true;look=pattern==2?-1.49f:1.49f;tilt=-.072f;arm=6.7f;
   if(sim->count(TruckFrame))arm=12.4f;
   if(sim->count(Bell)){arm=10.4f;tilt=.03f;look=1.28f;}
   if(sim->count(Anchor)){arm=10.8f;look=1.32f;}
  }
 }
 void advance(Controls c){
  bool done=sim->bench.done,recording=sim->bench.running;
  if(recording||(seat&&(sim->broken.count(seat)||!sim->connected(sim->plan.find(seat)->group())))){
   keyboard.clear();c={};
  }else c=keyboard.sample(c,1.f/120,sim->airborneDesign,sim->drift());
  armTick(1.f/120);sim->step(c,1.f/120);tireFX();waterFX();checkLandings();
  if(scenario.enabled&&!controlled&&!poolTrial){
   scenarioTime+=1.f/120;
   V delta=sim->origin()-scenarioOrigin;delta.setY(0);scenarioDistance=delta.length();
   scenarioCargo=0;
   for(auto& p:sim->plan.parts)if((p.k==Cargo||p.k==Freight||p.k==Crate||p.k==Parcel)&&!sim->broken.count(p.id)){
    V cargoPos=sim->pose(p).getOrigin();
    if(hypotf(cargoPos.x()-scenario.targetX,cargoPos.z()-scenario.targetZ)<=scenario.radius)
     scenarioCargo+=p.mass();
   }
   if(scenarioResult==Scenarios::Scenario::Result::Running)
    scenarioResult=scenario.arrival(scenarioTime,sim->origin().x(),sim->origin().z(),scenarioCargo,seat&&sim->broken.count(seat));
  }
  if(recording)review.record(*sim);
  if(sim->sprint.done&&(!bestSprint||sim->sprint.elapsed<bestSprint))bestSprint=sim->sprint.elapsed;
  if(!done&&sim->bench.done){
   lastBench=sim->bench;paused=true;acc=0;slow=false;
  }
 }
 Camera3D cam{};bool inside=false,paused=false,slow=false,silent=false,help=false;
 int seat=0,nearby=0;float look=0,tilt=0,arm=6.9,acc=0,heading=0,walkPhase=0;
 Body* player=nullptr;
 T seatPose(){return sim->pose(*sim->plan.find(seat));}
 Scenarios::Scenario scenario;
 float scenarioTime=0,scenarioDistance=0,scenarioCargo=0;
 V scenarioOrigin=O;
 Scenarios::Scenario::Result scenarioResult=Scenarios::Scenario::Result::Running;
 int site=0;
 bool poolTrial=false;
 void start(Plan& plan,bool test=false,int location=0,bool forcePool=false){
  poolTrial=forcePool&&!test&&!location;
  site=location;landed=0;
  keepSettings();controlled=test;keyboard.clear();
  wash.clear();washSeed=1931;tracks.clear();previousPatch.clear();clearMap();review=CrashReview{};
  scenarioTime=scenarioDistance=scenarioCargo=0;
  scenarioResult=Scenarios::Scenario::Result::Running;
  Plan water;
  const bool wheeled=any_of(plan.parts.begin(),plan.parts.end(),[](auto& p){return isWheel(p.k);});
  const bool dive=poolTrial||(!test&&!site&&!scenario.enabled&&!wheeled&&(plan.watercraft.mode==2||
      any_of(plan.parts.begin(),plan.parts.end(),[](auto& p){return p.forged()&&p.forge.module==5;})));
  if(dive){water=plan;Forge::configureWater(water);water.zone=8;}
  V scenarioStart=dive?(poolTrial?V(570,6.6f,-338):V(570,5.9f,-332.5f)):site?Heights::spawn(site):spawnPoint(plan.zone);
  if(!dive)scenarioStart+=V(scenario.startX,scenario.startY,scenario.startZ);
  sim=make_unique<Simulation>(dive?water:plan,true,nullptr,pos(),site,(scenario.enabled&&!test)||dive?&scenarioStart:nullptr);
  scenarioOrigin=sim->origin();
  if(!test)sim->space->climate=settings;
  if(scenario.enabled&&!test&&!poolTrial)sim->space->climate.state=scenario.seed;
  sim->space->climate.towers=sim->space->lift.deck!=nullptr;
  sim->geometry=geometry;kit={};if(pattern>=patternCount())pattern=0;paused=slow=help=false;acc=0;seat=0;nearby=0;inside=false;look=tilt=0;heading=0;
  player=nullptr;for(auto& a:plan.parts)if(a.k==Seat){seat=a.id;break;}
  if(!seat)walk();
  arm=plan.design==2?9:plan.aviation()?10.6:plan.count(Rocket)?8.4:6.9;
  if(plan.count(TruckFrame))arm=plan.design==23?16.8f:plan.count(Deck)>=2?(plan.count(RailWheel)?29.f:24.f):plan.count(Deck)?18.f:11.8f;
  if(plan.design==24||plan.design==25||plan.design==26)arm=6.18f;
  if(plan.count(MainRotor))arm=plan.count(Condor)?15.8f:12.9f;
  if(plan.count(Bore))arm=plan.design==31?8.7f:10.4f;
  if(plan.count(Bell))arm=13.7f;
  if(dive)arm=10.4f;
  sim->hover=site!=21&&plan.count(Gyro)&&plan.vertical();
  if(site==21){tilt=.40f;arm=max(arm,9.f);sim->assist=false;}
 }
 void walk(){
  keyboard.clear();
  T base=seat?seatPose():sim->base();
  V center=base.getOrigin(),side=base.getBasis()*X;side.setY(0);
  if(side.length2()<.01)side=X;side.normalize();
  float distance=3.12f;
  if(sim->count(Swift)||sim->count(Skylance)||sim->count(Bell))distance=max(distance,sim->plan.span()+.72f);
  V p=center+side*distance;p.setY(max(1.02f,center.y()-.25f));
  kit.trigger=kit.held=kit.aiming=false;kit.flash=kit.kick=kit.zoom=0;
  player=sim->create(sim->make<btCapsuleShape>(.28,1.18),79,pos(p),4);
  player->setAngularFactor(0);player->setFriction(.1);player->setActivationState(DISABLE_DEACTIVATION);
  seat=0;nearby=0;look=atan2f(side.x(),side.z());
  tilt=atan2f(center.y()-p.y()-.793f,distance);inside=false;
 }
 void enter(int id){
  keyboard.clear();
  sim->world.removeRigidBody(player);sim->bodies.erase(remove_if(sim->bodies.begin(),sim->bodies.end(),[&](auto& b){return b.get()==player;}),sim->bodies.end());player=nullptr;
  if(closestSeat&&closestSeat!=sim.get()){
   for(auto& parked:others)if(parked.get()==closestSeat){swap(sim,parked);break;}
   previousPatch.clear();arm=sim->count(TruckFrame)?12.f:sim->airborneDesign?14.f:7.f;
   V aft=sim->base().getBasis()*Z;heading=atan2f(aft.x(),aft.z());
  }
  closestSeat=nullptr;nearby=0;
  seat=id;inside=!sim->count(Bore);look=tilt=0;kit.aiming=kit.held=kit.trigger=false;kit.flash=kit.kick=kit.zoom=0;
 }
 void scan(){
  closestSeat=nullptr;nearby=0;float best=3.45;
  for(auto* sim:this->sim->world.residents)
  for(auto& a:sim->plan.parts)if(a.k==Seat){
   if(sim->broken.count(a.id)||!sim->connected(a.group()))continue;
   float d=(player->getCenterOfMassPosition()-sim->pose(a).getOrigin()).length();
   if(sim->count(Swift)||sim->count(Skylance)||sim->count(Bell))d=max(0.f,d-max(0.f,sim->plan.span()-2.35f));
   if(d<best){best=d;nearby=a.id;closestSeat=sim;}
  }
 }
 V direction(){
  return V(-sinf(look)*cosf(tilt),sinf(tilt),-cosf(look)*cosf(tilt));
 }
 void camera(float dt){
  V eye,aim,up=Y;float fov=64;
  if(seat){
   T t=sim->pose(*sim->plan.find(seat),true);
   if((inside||kit.aiming)&&cannon()){
    T sight=barrel(*cannon(),true);
    eye=sight*V(0,.153f,.01f);aim=eye+sight.getBasis()*-Z;up=sight.getBasis()*Y;fov=kit.aiming?24:49;
   }else if(inside){
    eye=t*V(0,.39,sim->count(Bell)?-.948f:.025f);aim=eye+t.getBasis()*direction();up=t.getBasis()*Y;fov=76;
    if(inBasin()&&sim->marineHull){
     // Hulls are opaque. The forward camera belongs on the bow.
     float nose=0;
     for(auto& p:sim->plan.parts)nose=min(nose,p.p.z()-p.extent().z());
     eye=sim->visualBase()*V(0,sim->plan.center().y(),nose-.15f);
     aim=eye+sim->visualBase().getBasis()*direction();
    }
    if(sim->count(IonFrame)){
     eye=t*V(-.067,.321,-.024);aim=eye+t.getBasis()*quatRotate(Q(X,-.245f),direction());
    }
    if(sim->count(RodFrame)){
     eye=t*V(-.058,.416,.025);aim=eye+t.getBasis()*direction();
    }
   }else{
    auto m=sim->visualBase();V back=m.getBasis()*Z;
    if(sim->plan.design==2)back=t.getBasis()*Z;
    if(auto gun=cannon())back=barrel(*gun,true).getBasis()*Z;
    float a=atan2f(back.x(),back.z());
    heading+=remainderf(a-heading,2*PI)*min(1.f,dt*7.f);
    aim=m*V(0,1.035,-.66);
    if(sim->count(TruckFrame)){
     aim=m*V(0,1.92f,sim->count(Deck)>=2?(sim->count(RailWheel)?8.73f:6.14f):sim->count(Drawbar)?4.2f:sim->count(Hitch)||sim->plan.design==23?2.4f:0.f);
    }
    if(sim->count(IonFrame))aim=m*V(0,.59,-.34);
    if(sim->count(Mono))aim=m*V(0,.64,-.355);
    if(sim->count(Bore))aim=m*V(0,1.74f,-.25f);
    if(sim->count(Bell))aim=m*V(0,3.012,0);
    if(sim->plan.design==2)aim=m*V(0,1.75,0);
    float offset=sim->count(RailWheel)?.86f:sim->count(Deck)?.58f:sim->count(Tipper)?.69f:sim->plan.design==23?.93f:0;
    if(sim->bench.running||sim->bench.done){
     // A fixed horizon keeps the collision in view when the rocket breaks
     // up or the tractor turns across a trailer. Keep wheel zoom available.
     heading=0;offset=0;
     if(sim->count(TruckFrame))aim=m*V(0,1.82,.15);
     if(sim->count(Bore))aim=m*V(0,1.74f,-.25f);
    if(sim->count(Bell))aim=sim->origin()+Y*.32f;
     if(sim->count(Anchor))aim=sim->start+V(0,1.85,-1.69);
     if(!sim->bench.drop()&&!sim->count(Anchor))aim.setZ(max(-77.42f,aim.z()));
     aim.setY(max(1.05f,aim.y()));
    }
    float pitch=clamp((sim->count(Bell)?.147f:sim->count(TruckFrame)?.41f:.318f)+tilt,-.08f,1.47f);
    eye=aim+V(sinf(heading+look+offset)*cosf(pitch),sinf(pitch),cosf(heading+look+offset)*cosf(pitch))*arm;
    if(inBasin()){
     aim=sim->visualBase()*sim->plan.center();
     float angle=heading+look+.74f;
     float level=7.1f; // Use mean water height to avoid following the short waves.
     float view=clamp(.24f+tilt,-.45f,1.18f);
     V delta=V(sinf(angle)*cosf(view),sinf(view),cosf(angle)*cosf(view))*arm;
     // Keep the chase camera in the basin when submerged, even near a wall.
     if(aim.y()<level+.35f){
      float a=angle;
      for(int j=0;j<16;++j){
       V test=aim+delta;
       if(test.x()>551&&test.x()<589&&test.z()>-364&&test.z()<-326)break;
       a+=PI/8;
       delta=V(sinf(a)*cosf(view),sinf(view),cosf(a)*cosf(view))*arm;
      }
     }
     eye=aim+delta;
     float dive=sat((level-aim.y()-.72f)/.92f);
     float blend=dive*dive*(3-2*dive)*sat((.45f-tilt)/.23f);
     eye.setY(eye.y()+blend*(min(eye.y(),level-.42f)-eye.y()));
    }
    float ceiling=sim->space->lift.deck?Heights::ceiling(aim):10000;
    if(ceiling<1000)eye.setY(min(eye.y(),ceiling-.67f));
    eye.setY(max(.46f,eye.y()));fov=53+min(11.f,abs(sim->speed)*.36f);
   }
  }else{
   eye=eyePoint();aim=eye+direction();fov=72-kit.zoom*(kit.selected==4?56.f:31.f);
  }
  if(kit.shake>0){
   V kick=Y*(.038f*kit.shake*sinf(sim->clock*101.f));
   eye+=kick;aim+=kick;
  }
  cam={rv(eye),rv(aim),rv(up),fov,CAMERA_PERSPECTIVE};
 }
 void pedestrian(float dt,bool jump){
  V fw=V(-sinf(look),0,-cosf(look)),right=fw.cross(Y);
  V dir=fw*(IsKeyDown(KEY_W)-IsKeyDown(KEY_S))+right*(IsKeyDown(KEY_D)-IsKeyDown(KEY_A));
  if(dir.length2()>.1)dir.normalize();
  dir*=IsKeyDown(KEY_LEFT_SHIFT)?6.6:3.5;
  V vel=player->getLinearVelocity(),p=player->getCenterOfMassPosition();
  V flat(vel.x(),0,vel.z());
  float run=keyboard.duration();
  V change=(dir-flat)*(-expm1f(-dt*11.f/run));
  float maxDelta=dt*22.f/run;
  if(change.length2()>maxDelta*maxDelta)change*=maxDelta/change.length();
  vel+=change;
  walkPhase+=dt*min(13.f,flat.length()*2.57f);
  if(jump&&abs(vel.y())<.2f){
   btCollisionWorld::ClosestRayResultCallback hit(p,p-Y*1.04);hit.m_collisionFilterMask=3;sim->world.rayTest(p,p-Y*1.04,hit);if(hit.hasHit())vel.setY(5.5);
  }
  player->setLinearVelocity(vel);
 }
 #include "inspector.inl"
 #include "arsenal.inl"
 bool input(float dt,Editor& ed){
  bool panelKey=IsKeyPressed(KEY_F2)||IsKeyPressed(KEY_MINUS);
  bool towerKey=IsKeyPressed(KEY_F3)||IsKeyPressed(KEY_SLASH);
  if(!help&&!sim->bench.running&&!sim->bench.done&&(towerKey||panelKey||IsKeyPressed(KEY_F1)||IsKeyPressed(KEY_EQUAL)||IsKeyPressed(KEY_GRAVE)||IsKeyPressed(KEY_BACKSLASH))){
   int page=towerKey?4:panelKey?3:1;
   if(mapMode>=3&&page==1){mapMode=1;camera(.2f);}
   else if(mapMode&&(page==mapMode||page==1))closeMap();
   else{
    if(!mapMode){openMap();EnableCursor();SetMousePosition(GetScreenWidth()/2,GetScreenHeight()/2);}
    if(panelKey||towerKey){mapMode=page;draggingWind=0;camera(.2f);}
   }
   EngineSound::quiet();return true;
  }
  if(mapMode){mapControl(dt);return true;}
  if(IsKeyPressed(KEY_H)){help=!help;sim->pull={};if(help||inspectorCursor)EnableCursor();else DisableCursor();}
  if(help){
   if(IsKeyPressed(KEY_ESCAPE)){help=false;if(!inspectorCursor)DisableCursor();}
   EngineSound::quiet();return true;
  }
  if(IsKeyPressed(KEY_TAB)||IsKeyPressed(KEY_ENTER)||IsKeyPressed(KEY_ESCAPE)){inspectorCursor=false;return false;}
  bool inspectWasOn=sim->stress;
  if(IsKeyPressed(KEY_R)){
   if(IsKeyDown(KEY_LEFT_SHIFT)||IsKeyDown(KEY_RIGHT_SHIFT))start(ed.plan,false,0,poolTrial);
   else if(seat)resetMap(ed.plan);
   else kit.refill();
  }
  if(!seat){
   for(int i=0;i<6;i++)if(IsKeyPressed(KEY_ONE+i))kit.select(i);
  }else for(int i=0;i<size(zones);i++)if(IsKeyPressed(i==9?KEY_ZERO:KEY_ONE+i)){ed.plan.zone=i;start(ed.plan);}
  if(sim->canTest()){
   if(IsKeyPressed(KEY_Z))speedIndex=(speedIndex+1)%size(speeds);
   if(IsKeyPressed(KEY_Q))pattern=(pattern+1)%patternCount();
  }
  if(IsKeyPressed(KEY_T)&&seat&&(sim->canTest()||sim->hasFrames())){
   crashTest(sim->links.count(Simulation::targetGroup)?ed.plan:sim->plan);
  }
  sim->stress=inspectWasOn;
  if(IsKeyPressed(KEY_Q)&&sim->count(Flaps)&&!(sim->canTest()&&sim->frame.enabled))sim->flaps=!sim->flaps;
  if(IsKeyPressed(KEY_G)&&!sim->count(Treads)&&!sim->count(RailWheel))sim->steeringMode=(sim->steeringMode+1)%3;
  if(IsKeyPressed(KEY_V))sim->assist=!sim->assist;
  if(IsKeyPressed(KEY_N)){sim->stress=!sim->stress;if(sim->stress){inside=false;if(seat&&!sim->bench.running&&!sim->bench.done){look=2.28f;tilt=-.068f;}}}
  if(sim->stress&&sim->hasFrames()&&IsKeyPressed(KEY_F))showFrame=!showFrame;
  if(IsKeyPressed(KEY_P)){
   if(sim->bench.done)review.finish(sim);
   paused=!paused;
  }
  bool reviewing=paused&&sim->bench.done&&!review.frames.empty();
  if(reviewing){
   if(IsKeyPressed(KEY_SPACE)){
    if(review.cursor+1==int(review.frames.size()))review.seek(sim,0);
    review.playing=!review.playing;review.partial=0;
   }
   auto tap=[](int key){return IsKeyPressed(key)||IsKeyPressedRepeat(key);};
   int dir=(tap(KEY_RIGHT)||tap(KEY_PERIOD))-(tap(KEY_LEFT)||tap(KEY_COMMA));
   if(dir){
    review.playing=false;
    review.seek(sim,review.cursor+dir*(IsKeyDown(KEY_LEFT_SHIFT)?10:1));
   }
   if(IsWindowFocused())review.step(sim,dt);
  }
  if(IsKeyPressed(KEY_B))slow=!slow;
  if(IsKeyPressed(KEY_M))silent=!silent;
  if(!seat)scan();
  if(IsKeyPressed(KEY_E)&&!sim->bench.running&&!reviewing){
   if(seat)walk();else if(nearby)enter(nearby);
  }
  if(IsKeyPressed(KEY_C)&&seat){inside=!inside;look=tilt=0;}
  if(inside)sim->stress=false;
  inspectInput(reviewing);
  Vector2 d=GetMouseDelta();
  if(abs(d.x)+abs(d.y)>250)d={};
  bool armed=(!seat||sim->count(Bore))&&IsWindowFocused()&&!paused&&!sim->stress&&!sim->bench.running&&!reviewing;
  kit.aiming=armed&&IsMouseButtonDown(1);
  bool orbit=seat&&IsKeyDown(KEY_LEFT_SHIFT);
  kit.held=armed&&!orbit&&IsMouseButtonDown(0);
  kit.trigger=armed&&!orbit&&(kit.trigger||IsMouseButtonPressed(0));
  if(kit.aiming){float ratio=!seat&&kit.selected==4?.23f:.54f;d.x*=ratio;d.y*=ratio;}
  if(seat&&sim->count(Bore)&&kit.aiming){
   look=tilt=0;
  }else if((!seat&&!sim->stress)||inside||IsMouseButtonDown(1)||(IsMouseButtonDown(0)&&(!armed||IsKeyDown(KEY_LEFT_SHIFT))&&(!sim->stress||IsKeyDown(KEY_LEFT_SHIFT)))){
   look-=d.x*.0042;
   tilt=clamp(tilt+d.y*(seat&&!inside?.0042f:-.0042f),-1.42f,1.42f);
   if(inside)look=clamp(look,-2.16f,2.16f);
  }else if(!sim->stress&&!paused&&!sim->bench.running){look=approach(look,0,dt*2);tilt=approach(tilt,0,dt);}
  arm=clamp(arm-GetMouseWheelMove()*.52f,3.8f,40.f);
  Controls c;
  if(seat){c.gas=IsKeyDown(KEY_W)-IsKeyDown(KEY_S);c.turn=IsKeyDown(KEY_A)-IsKeyDown(KEY_D);c.brake=IsKeyDown(KEY_SPACE);if(sim->drift()){c.hand=c.brake;c.brake=0;}}
  else c.brake=1;
  c.slew=IsKeyDown(KEY_J)-IsKeyDown(KEY_L);c.tilt=IsKeyDown(KEY_I)-IsKeyDown(KEY_K);c.lift=IsKeyDown(KEY_U)-IsKeyDown(KEY_O);c.fly=IsKeyDown(KEY_F)&&!sim->stress;
  if(onLift()){
   auto& lift=sim->space->lift;
   int step=IsKeyPressed(KEY_U)-IsKeyPressed(KEY_O);
   if(step)lift.command(lift.target+step);
   c.lift=0;
  }else if(int floor=sim->space->lift.callFloor(observer());floor>=0){
   if(IsKeyPressed(KEY_U))sim->space->lift.command(floor);
   c.lift=0;
  }
  c.boost=seat&&(IsKeyDown(KEY_LEFT_SHIFT)||IsKeyDown(KEY_RIGHT_SHIFT));
  c.pitch=seat?(IsKeyDown(KEY_UP)-IsKeyDown(KEY_DOWN)):0;
  c.roll=seat?(IsKeyDown(KEY_LEFT)-IsKeyDown(KEY_RIGHT)):0;c.down=seat&&IsKeyDown(KEY_X);
  if(seat&&(sim->broken.count(seat)||!sim->connected(sim->plan.find(seat)->group())))c={};
  else if(seat&&hasTanks()&&inBasin()&&!reviewing&&!sim->stress){
   c.trim=IsKeyDown(KEY_RIGHT)-IsKeyDown(KEY_LEFT);
   c.roll=0;
   if(IsKeyPressed(KEY_Y))sim->toggleDepthHold();
   if(IsKeyPressed(KEY_LEFT_BRACKET))sim->adjustDepth(-.5f);
   if(IsKeyPressed(KEY_RIGHT_BRACKET))sim->adjustDepth(.5f);
  }
  bool running=!paused&&IsWindowFocused();
  if(running)acc+=min(dt,.08f)*(slow?.22f:1.f);
  if(paused&&!reviewing&&IsKeyPressed(KEY_PERIOD)&&IsWindowFocused())acc=1.f/120;
  bool jump=IsKeyPressed(KEY_SPACE);
  while(acc>=1.f/120){
   if(!seat)pedestrian(1.f/120,jump);jump=false;
   float old=sim->shock;acc-=1.f/120;advance(c);
   if(sim->shock>old+.25f&&!silent)EngineSound::impact=sim->shock;
  }
  running=running&&!paused;
  auto& weather=sim->space->climate;
  float sound=silent||!running?0.f:1.f;
  V listener=player?player->getCenterOfMassPosition():sim->origin();
  float outside=weather.indoors(listener)?.21f:1.f;
  EngineSound::skid=sound*(seat&&sim->sliding?sat(abs(sim->angle)/32.f):0.f);
  EngineSound::rain=sound*outside*(weather.weather==1||weather.weather==2?weather.wet():0.f);
  EngineSound::gust=sound*sat(weather.at(listener).length()/26.f);
  EngineSound::cylinders=sim->cylinders;EngineSound::boost=sim->turbo;EngineSound::rev=sim->rpm;
  EngineSound::blast=silent||!running?0.f:sat((abs(sim->boostForce)+sim->liftForce)*.0001f);
  EngineSound::volume=silent||!running||!sim->power()?0:(seat?.034f:.008f)+abs(keyboard.out.gas)*.037f;
  if(sim->base().getOrigin().y()< -20||(!seat&&player->getCenterOfMassPosition().y()< -10))start(ed.plan);
  for(auto& other:others)other->interpolate(running&&seat?sat(acc*120.f):1.f);
  sim->interpolate(running&&seat?sat(acc*120.f):1.f);
  camera(dt);return true;
 }
 struct TemperatureReading {
  const Part* part=nullptr;
  float celsius=0,stiffness=1;
  bool engine=false;
  bool weakened()const{return stiffness<1.f;}
 };
 TemperatureReading temperatureReading()const{
  TemperatureReading best;
  if(!sim)return best;
  auto consider=[&](int id,float celsius,float stiffness,bool engine){
   const auto* part=sim->plan.find(id);
   if(!part)return;
   TemperatureReading reading{part,celsius,stiffness,engine};
   bool focused=reading.weakened()!=best.weakened()?reading.weakened():reading.celsius>best.celsius;
   if(!best.part||focused)best=reading;
  };
  for(const auto& [id,node]:sim->localHeat.nodes)if(node.initialized)
   consider(id,node.celsius,node.remaining,false);
  for(const auto& [id,celsius]:sim->motorTemperature)consider(id,celsius,1.f,true);
  return best;
 }
 #include "marine_panel.inl"
 void hud(UI& u,Editor& ed,Renderer* renderer=nullptr){
  if(mapMode){mapHUD(u,ed,renderer);return;}
  if(help){
   if(seat&&inBasin()){marineHelp(u);return;}
   ed.menu=2;ed.dialog(u);if(!ed.menu){help=false;if(!inspectorCursor)DisableCursor();}ed.menu=0;return;
  }
  bool reviewing=paused&&sim->bench.done&&!review.frames.empty();
  if(sim->stress)nodeView(u);
  if(labLayer){
   auto screen=[&](V p){auto q=GetWorldToScreen(rv(p),cam);return Vector2{q.x/u.unit,q.y/u.unit};};
   if(labLayer==1){
    V com=O;float mass=0;
    for(auto& p:sim->plan.parts)if(!sim->broken.count(p.id)){
     float m=p.mass();com+=sim->pose(p).getOrigin()*m;mass+=m;
    }
    if(mass>0){
     auto q=screen(com/mass);u.dot(q.x,q.y,8,accent);u.dot(q.x,q.y,3,ink);
     u.label("Центр масс",q.x+12,q.y-10,15,lime);
    }
   }else if(labLayer==2){
    for(auto& [id,w]:sim->wheels)if(w.load>0){
     auto a=screen(w.patch),b=screen(w.patch+Y*min(3.f,w.load*.00012f));
     u.ln(a.x,a.y,b.x,b.y,lime,3);u.dot(b.x,b.y,4,accent);
     u.label(str(w.load,0)+" Н",b.x+6,b.y-8,14,ink);
    }
   }else if(labLayer==4){
    V center=sim->origin();auto& air=sim->space->climate;
    for(int ix=-3;ix<=3;ix++)for(int iz=-3;iz<=3;iz++)for(int iy:{0,1}){
     V p=center+V(ix*2.f,iy*2.f,iz*2.f);
     V v=air.at(p);if(v.length()<.05f)continue;
     auto a=screen(p),b=screen(p+v*.12f);
     u.ln(a.x,a.y,b.x,b.y,lime,2);
     u.dot(b.x,b.y,3,accent);
    }
   }else if(labLayer==5){
    for(auto& p:sim->plan.parts)if(!sim->broken.count(p.id)){
     V v=sim->pose(p).getOrigin();auto q=screen(v);
     if(p.parent)if(auto* parent=sim->plan.find(p.parent)){
      auto t=screen(sim->pose(*parent).getOrigin());u.ln(q.x,q.y,t.x,t.y,lime,1);
     }
     u.dot(q.x,q.y,3,accent);
     if(motor(p.k)||joint(p.k)||p.k==Battery||p.k==Tank)
      u.label(Str(defs[p.k].name)+" #"+num(p.id),q.x+5,q.y-9,13,ink);
    }
   }else if(labLayer==3){
    for(auto& [id,node]:sim->localHeat.nodes)if(node.initialized)if(auto* p=sim->plan.find(id)){
     auto q=screen(sim->pose(*p).getOrigin());
     bool weakened=node.remaining<1.f;
     u.dot(q.x,q.y,weakened?9:5,weakened?accent:lime);
     if(weakened)u.dot(q.x,q.y,4,bg);
     Str reading="#"+num(id)+"  "+str(node.celsius,1)+" °C";
     if(weakened)reading+="  /  Жёсткость "+str(node.remaining*100.f,1)+" %";
     u.label(reading,q.x+11,q.y+8,13,weakened?accent:ink);
    }
    for(auto& [id,temp]:sim->motorTemperature)if(auto* p=sim->plan.find(id)){
     auto q=screen(sim->pose(*p).getOrigin());
     u.dot(q.x,q.y,11,temp>=110?accent:lime);
     u.label(str(temp,1)+" °C",q.x+13,q.y-8,15,ink);
    }
   }
  }
  if(scenario.enabled&&!controlled&&!poolTrial){
   auto goal=GetWorldToScreen(rv(V(scenario.targetX,scenarioOrigin.y()-1,scenario.targetZ)),cam);
   float gx=goal.x/u.unit,gy=goal.y/u.unit;
   if(gx>0&&gx<u.w&&gy>0&&gy<u.h){
    u.dot(gx,gy,10,accent);u.dot(gx,gy,5,bg);u.label("Цель",gx+14,gy-10,15,lime);
   }
   float yy=u.h-166;
   u.card(19,yy,292,79);
   u.label(scenarioResult==Scenarios::Scenario::Result::Success?"Испытание пройдено":scenarioResult==Scenarios::Scenario::Result::Failed?"Испытание завершено":"Испытание",34,yy+9,17,lime);
   float remaining=hypotf(sim->origin().x()-scenario.targetX,sim->origin().z()-scenario.targetZ);
   u.label("До цели  "+str(remaining,1)+" м    "+str(scenarioTime,1)+" с",34,yy+32,15,ink);
   u.label("Доставлено  "+str(scenarioCargo,0)+" / "+str(scenario.cargoKg,0)+" кг",34,yy+52,14,muted);
  }
  bool sub=seat&&inBasin();
  u.card(19,18,292,60);u.dot(40,47,5,paused?accent:lime);
  u.label(reviewing?(review.playing?"ПОВТОР    ×0,25":"ПОВТОР    /    ПАУЗА"):paused?"ПАУЗА":slow?"Время   /   ×0,22":sub?"Бассейн   /   дно 7,1 м":zones[sim->plan.zone],56,28,14,lime);
  u.label(seat?(inside?(sub&&sim->marineHull?"Носовая камера":"В кабине"):"Внешняя камера"):"Пешком",56,47,17);
  u.label("H   ?",275,40,14,muted,.5);
  u.card(u.w-251,18,232,60);u.label("Tab   В мастерскую",u.w-230,28,16);
  u.label(seat?"R   Сброс     P   Пауза     B   Время":"Shift + R   Сброс     P   Пауза",u.w-230,50,13,muted);
  if(!sim->stress&&!sim->bench.running&&!sim->bench.done)windHUD(u);
  if(sub&&!sim->stress)marineHUD(u);
  if(seat&&!sim->motorTemperature.empty()&&!sim->stress&&!sim->bench.running){
   float hottest=-1000;int id=0;
   for(auto& entry:sim->motorTemperature)if(entry.second>hottest){hottest=entry.second;id=entry.first;}
   float yy=sim->plan.logic.empty()?89.f:198.f;
   u.card(u.w-281,yy,262,53);
   u.label("Двигатель #"+num(id),u.w-266,yy+7,15,muted);
   u.label(str(hottest,1)+" °C",u.w-31,yy+25,17,hottest>=110?accent:lime,1);
  }
  if(seat&&!sim->plan.logic.empty()&&!sim->stress&&!sim->bench.running){
   auto state=sim->logic.snapshot();
   float lx=u.w-281,ly=89;
   u.card(lx,ly,262,102);
   u.label("Логика",lx+13,ly+8,17,lime);
   u.label(str(state.speedLong*3.6f,1)+" км/ч",lx+249,ly+9,15,ink,1);
   u.label("Запрос  "+str(state.driverGas*100,0)+"%   /   Тяга  "+str(state.sentGas*100,0)+"%",lx+13,ly+34,14,ink,0,238);
   u.label(!state.hasRecord?"Нет записи сигнала":!state.enabled?"Отключена":state.fault!=LogicInstance::Fault::None?"Ошибка контроллера":state.positiveScale<.999f?"Тяга ограничена":"Тяга доступна",lx+13,ly+57,15,state.positiveScale<.999f?accent:muted,0,235);
   u.rect(lx+13,ly+82,236,4,lineC);
   u.rect(lx+13,ly+82,max(.01f,236*state.positiveScale),4,accent);
  }
  bool air=sim->airborneDesign,bell=sim->count(Bell),rocket=sim->count(Rocket)||bell;
  if(!sub&&seat&&(air||rocket)&&!sim->canTest()){
   u.card(19,87,292,air?119:82);
   if(air){
    u.label("Высота    "+str(max(0.f,sim->origin().y()))+" м",36,100,16,ink);
    u.label(str(sim->links[0].body->getLinearVelocity().y())+" м/с",290,100,15,lime,1);
    u.label("Подъём    "+str((sim->aeroLift+sim->liftForce)*.001f,2)+" кН",36,125,15,ink);
    u.label(bell?"РД-36":"Кольца   "+num(sim->gatesHit)+" / 6",291,125,14,muted,1);
    u.label(sim->count(Gyro)?(sim->assist?(sim->hover?"V    Висение":"V    Стабилизация"):"V    Ручной режим"):"Без гироскопа",36,150,15,accent);
   }
   float yy=air?177:103;
   if(rocket){
    u.label(bell?"Shift    Старт":"Shift    Ускоритель",36,yy,15,accent);u.label(str(sim->boostSeconds())+" с",290,yy,15,ink,1);
    if(!air){u.rect(37,131,254,5,lineC);u.rect(37,131,254*sim->burn/max(1.f,sim->reserve),5,accent);u.label("Тяга   "+str(sim->boostForce*.001f)+" кН",36,141,14,muted);}
   }else u.label("Тяга    "+str(sim->boostForce*.001f)+" кН",36,yy,15,muted);
  }
  if(!sub&&seat&&sim->drift()&&!air&&!rocket&&!sim->canTest()&&!sim->stress){
   float y=sim->plan.zone==1||sim->plan.zone==5?214:87;
   u.card(19,y,292,109);
   u.label("ДРИФТ    "+str(abs(sim->angle),0)+"°",36,y+12,17,sim->sliding?accent:lime);
   u.label("×"+str(1+sim->combo),292,y+12,16,muted,1);
   u.label(num(int(sim->chain)),36,y+32,31,ink);
   u.label("Лучший    "+num(int(sim->bestChain)),292,y+45,15,ink,1);
   u.rect(36,y+70,256,3,lineC);if(sim->gap>0)u.rect(36,y+70,256*sat(sim->gap/1.2f),3,accent);
   u.label(sim->assist?"V    Контрруление включено":"V    Ручное управление",36,y+81,15,muted);
  }else if(!sub&&seat&&!air&&!rocket&&!sim->canTest()&&!sim->wheels.empty()){
   float sy=(sim->plan.zone==1||sim->plan.zone==5)?214:87;
   if(sim->count(RailWheel)){
    float remain=sim->base().getOrigin().z()+310;
    bool arrived=abs(remain)<4&&abs(sim->speed)<.35f&&abs(sim->origin().x()-368)<1.9f;
    u.card(19,sy,292,82);
    u.label(sim->plan.zone!=6?"7    Железная дорога":arrived?"Точная остановка":"Станция   /   400 м",36,sy+11,16,lime);
    u.label("Вагоны    "+num(sim->count(Deck)),36,sy+35,15);
    u.label(str(remain)+" м",293,sy+35,15,accent,1);
    u.label("Остановитесь у зелёных стоек",36,sy+56,14,muted);
   }else{
    const char* modes[]={"Передние колёса","Все колёса","Крабовый ход"};
    bool tow=sim->count(Hitch)||sim->count(Drawbar);
    u.card(19,sy,292,tow?72:43);
    u.label(sim->count(Treads)?Str("Гусеничный привод"):Str("G    ")+modes[sim->steeringMode],36,sy+11,16,lime);
    if(tow){
     u.label("Угол сцепки",36,sy+38,15,muted);
     u.label(str(sim->articulation())+"°",291,sy+38,17,accent,1);
    }
   }
  }
  if(!sim->pads.empty()&&!sim->stress){
   float strain=0,peak=0;
   for(auto& [id,p]:sim->pads){strain=max(strain,p.strain);peak=max(peak,p.peak);}
   float y=u.h-248;
   u.card(u.w-275,y,256,86);
   u.label("Мягкое тело",u.w-257,y+10,16,lime);
   u.label(num(sim->pads.size()*Lattice::N)+" узл.",u.w-36,y+11,14,muted,1);
   u.label("Деформация   "+str(strain*100)+"%",u.w-257,y+35,14);
   u.label("Пик  "+str(peak*100)+"%",u.w-36,y+35,14,accent,1);
   u.rect(u.w-257,y+61,218,5,lineC);u.rect(u.w-257,y+61,218*sat(strain*2.5),5,accent);
  }
  if(seat&&sim->count(Flaps)&&!sim->canTest()){u.card(321,162,291,33);u.label(sim->flaps?"Q   Закрылки выпущены":"Q   Закрылки убраны",466,169,15,sim->flaps?lime:ink,.5);}
  if(!sub&&seat&&sim->canTest()){
   auto& b=sim->bench;
   float x=19,y=87;
   u.card(x,y,292,b.samples?240:88);
   u.label("КРАШ-ТЕСТ",x+16,y+13,14,accent);
   u.label("Z     "+num(speeds[speedIndex])+" км/ч   >",x+275,y+12,15,ink,1);
   if(!sim->count(Anchor)){
    u.label(b.running?"B   Темп":"T   Старт",x+16,y+40,16,lime);
    u.label(Str("Q   ")+patterns[pattern]+"   >",x+275,y+40,15,ink,1);
   }else u.label(b.running?"B    Сменить темп":"T    Удар тележкой",x+16,y+40,16,lime);
   if(!b.samples)u.label(b.target>0&&!b.running?"Нет контакта с преградой":"Заданная скорость перед ударом",x+16,y+62,13,muted);
   else{
    u.label(str(b.entry,0)+" км/ч     "+str(b.energy,0)+" кДж",x+16,y+71,15);
    u.label(str(b.peak)+" g",x+275,y+71,16,accent,1);
    float top=max({1.f,b.peak,reference.peak})*1.08f;
    float gx=x+17,gy=y+151;
    for(int i=0;i<4;i++)u.ln(gx,gy-17*i,gx+258,gy-17*i,lineC);
    auto graph=[&](const Simulation::Bench& trace,Color color){
     float step=258.f/(trace.count-1);
     for(int i=1;i<trace.samples;i++)
      u.ln(gx+step*(i-1),gy-51*trace.trace[i-1]/top,gx+step*i,gy-51*trace.trace[i]/top,color,2);
    };
    graph(reference,muted);graph(b,accent);
    if(reviewing){
     int i=review.frames.at(review.cursor).samples-1;
     if(i>=0){
      float xx=gx+258.f*i/(b.count-1);
      u.ln(xx,gy-54,xx,gy+1,lime,1.5);
      u.dot(xx,gy-51*b.trace[i]/top,3.8,lime);
     }
    }
    u.label("Удар",gx,gy+4,12,muted);u.label("0,8 с",gx+258,gy+4,12,muted,1);
    if(b.done)u.label("Смятие деталей   "+str(b.residual*100)+" см",gx,y+178,15);
    else u.label("Запись перегрузки",gx,y+178,15);
    if(reference.done)u.label("Было   "+str(reference.entry,0)+" км/ч     "+str(reference.peak)+" g     "+str(reference.residual*100)+" см",gx,y+205,14,muted,0,256);
    else u.label("Следующий заезд сравним с этим",gx,y+205,14,muted);
   }
  }
  if(!sim->stress&&(sim->maxDent>.01||sim->plan.zone==2)){
   float xx=u.w-251;
   vector<pair<float,int>> worst;
   if(sim->bench.samples){
    for(auto& [id,body]:sim->soft)if(body.plastic>.002f)worst.emplace_back(sim->permanent(id),id);
    sort(worst.rbegin(),worst.rend());
    if(worst.size()>4)worst.resize(4);
   }
   u.card(xx,87,232,worst.empty()?111:148+worst.size()*25);
   u.label("N    Узлы и связи",xx+18,100,16,sim->stress?accent:ink);
   u.label(sim->hasFrames()?"Прогиб рамы   "+str(sim->frameBend()*100,1)+" см":"Пик смятия    "+str(sim->maxDent*100,1)+" см",xx+18,125,15,ink,0,202);
   u.label("Смято деталей    "+num(sim->dentCount()),xx+18,147,15,muted);
   u.label("Разорвано связей    "+num(sim->ruptures),xx+18,169,15,sim->ruptures?accent:muted);
   if(!worst.empty()){
    u.ln(xx+17,197,xx+215,197,lineC);
    u.label("СМЕЩЕНИЕ УЗЛОВ",xx+18,207,12,muted);
    float y=230;
    for(auto [amount,id]:worst){
     const Part& part=*sim->plan.find(id);
     u.label(defs[part.k].name,xx+18,y,15,ink,0,126);
     u.label(str(amount*100)+" см",xx+215,y,15,accent,1);y+=25;
    }
   }
  }
  if(sim->plan.zone==1&&!air&&seat){
   auto& s=sim->sprint;
   float y=rocket?179:87;
   u.card(19,y,292,116);
   u.label(s.outside?"ВНЕ ПОЛОСЫ":s.done?"ФИНИШ   /   402 М":"СПРИНТ   /   402 М",36,y+13,14,s.outside?accent:lime);
   u.label(str(s.elapsed,2)+" с",292,y+8,21,ink,1);
   u.rect(36,y+42,256,4,lineC);
   if(s.metres>0)u.rect(36,y+42,256*sat(s.metres/Sprint::finish),4,accent);
   u.label("0–100 км/ч",36,y+56,15,muted);
   u.label(s.split?str(s.split,2)+" с":"—",292,y+55,16,ink,1);
   u.label(s.outside?"R    Начать заново":s.done?str(s.trap,0)+" км/ч":s.moving?str(max(0.f,Sprint::finish-s.metres),0)+" м до финиша":"W    Старт с места",36,y+84,15,accent);
   if(bestSprint)u.label("Рекорд   "+str(bestSprint,2)+" с",292,y+84,14,muted,1);
  }
  if(seat&&sim->plan.zone==5){
   auto& lap=sim->race;
   float yy=air?216:rocket?179:87;
   u.card(19,yy,292,110);
   u.label("КРУГ   "+num(lap.laps+1),36,yy+13,14,lime);
   u.label(str(lap.elapsed,2)+" с",292,yy+9,21,ink,1);
   V d=lap.goal()-sim->base().getOrigin();
   u.label("Ворота    "+num(lap.next)+" / "+num(Circuit::sectors),36,yy+42,16);
   u.label(str(d.length(),0)+" м",292,yy+42,16,accent,1);
   if(lap.best)u.label("Прошлый   "+str(lap.previous,2)+"    Лучший   "+str(lap.best,2),36,yy+75,14,muted,0,252);
   else u.label("Между бирюзовыми стойками",36,yy+75,14,muted);
   float cx=113,cy=u.h-226;
   u.card(19,cy-99,188,198);
   auto xy=[&](V v){return Vector2{cx+(v.x()+412)*.384f,cy+(v.z()+135)*.384f};};
   for(int i=0;i<96;i++){
    auto a=xy(Circuit::sample(Circuit::length*i/96)),b=xy(Circuit::sample(Circuit::length*(i+1)/96));
    u.ln(a.x,a.y,b.x,b.y,i<(lap.next-1)*4?lime:muted,5);
   }
   auto dot=xy(lap.goal()),me=xy(sim->origin());
   u.dot(dot.x,dot.y,6,lime);
   if(abs(me.x-cx)<87&&abs(me.y-cy)<93){u.dot(me.x,me.y,8,bg);u.dot(me.x,me.y,5,accent);}
   u.label("1,03 км",cx,cy-8,14,ink,.5);
  }
  if(seat){
   float x=u.w-275,y=u.h-153;
   u.card(x,y,256,134);
   u.label(str((bell?sim->links[0].body->getLinearVelocity().length():abs(sim->speed))*3.6,0),x+18,y+6,53,ink,0,94);u.label("км/ч",x+115,y+33,17,muted);
   u.label(bell?(sim->links[0].body->getLinearVelocity().y()<0?"↓":"↑"):sim->speed<-.25?Str("R"):sim->cylinders?"D"+num(sim->gear):Str("D"),x+217,y+18,25,accent,.5);
   u.rect(x+19,y+70,218,5,lineC,2);u.rect(x+19,y+70,218*sat(bell?sim->burn/max(1.f,sim->reserve):sim->rpm/sim->limit),5,accent,2);
   u.label(bell?"РД   "+str(sim->liftForce*.001f,1)+" кН":str(sim->rpm,0)+" об/мин",x+19,y+87,15);
   u.label(bell?str(max(0.f,sim->origin().y()),0)+" м":(sim->primary<0?Str(""):(sim->primary==GeneratedComposite?Str("KPF"):Str(motor(sim->primary)->name))+"   ")+num(int(sim->power()))+" кВт",x+234,y+87,15,ink,1,112);
   u.label(bell?"Топливо   "+str(sim->burn*100/max(1.f,sim->reserve),0)+"%":sim->fullTank?str(sim->litres,2)+" л":str(sim->energy,2)+" кВт·ч",x+19,y+107,14,lime);
   u.label("Обломков   "+num(sim->pieceCount()),x+234,y+107,14,!sim->pieceCount()?muted:accent,1);
  }else{
   if(sim->stress)u.dot(u.w/2,u.h/2,3,ink);
   if(nearby&&closestSeat&&!kit.aiming&&!sim->stress){
    u.card(u.w/2-151,u.h*.63,302,42);
    u.label(Str("E   Сесть    /    ")+titles[closestSeat->plan.design],u.w/2,u.h*.63+11,17,ink,.5,278);
   }
  }
  if(!sub)heightHUD(u);
  weaponHUD(u);
  if(reviewing){
   const auto& f=review.frames.at(review.cursor);
   float y=u.h-115;
   u.card(19,y,516,96);
   u.label(review.playing?"Пробел   Пауза":"Пробел   Повтор",36,y+11,16,lime);
   u.label("←  →   По кадрам     Shift   По 10",198,y+12,14,ink);
   float relative=(review.cursor-int(review.frames.size())+Simulation::Bench::count)/120.f;
   u.label((relative>0?"+":Str(""))+str(relative,3)+" с",518,y+11,16,accent,1);
   float line=480.f*review.cursor/max(1,int(review.frames.size())-1);
   u.rect(36,y+45,480,4,lineC);u.rect(36,y+45,line,4,accent);
   float hit=36+480.f*(review.frames.size()-Simulation::Bench::count)/(review.frames.size()-1);
   u.ln(hit,y+39,hit,y+55,lime,2);u.dot(36+line,y+47,5,ink);
   u.label("Мышь   Обзор      P   Продолжить после удара",36,y+64,15,muted);
   u.label(str(f.accG,1)+" g",518,y+63,16,ink,1);
   return;
  }
  if(sub&&hasTanks()){
   u.card(19,u.h-119,490,100);
   u.label("X   Погружение    U   Всплытие    Y   Удержание    [ ]   Цель",36,u.h-105,15,ink,0,455);
   u.label("←  →   Перекачка в корму / нос      I / K   Нос вверх / вниз",36,u.h-78,15,ink,0,455);
   u.label("W / S   Ход     A / D   Курс     C   Камера     R   Заново",36,u.h-53,15,muted,0,431);
   return;
  }
  u.card(19,u.h-91,464,72);
  if(sub){
   u.label("W / S   Ход     A / D   Курс     C   Камера     R   Заново",36,u.h-78,15,ink,0,431);
   u.label("H   О плавучести и подводных модулях",36,u.h-53,15,muted,0,431);return;
  }
  u.label(seat&&sim->count(MainRotor)?"F / X   Вверх и вниз      WASD   Полёт      E   Выйти":seat&&(sim->count(Swift)||sim->count(Skylance))?"W   Разгон      A / D   Курс      C   Камера      E   Выйти":seat&&bell?"Shift   Взлёт      F   Висеть      X   Снижаться      C   Камера":seat&&sim->drift()?"WASD   Ехать      Пробел   Ручник      C   Камера      E   Выйти":seat?"WASD   Ехать      Пробел   Тормоз      C   Камера      E   Выйти":"WASD   Идти      Shift   Бежать      Пробел   Прыжок",36,u.h-78,15);
  u.label(paused?".    Шаг 1/120 с       Мышь    Осмотр       P    Продолжить":!seat?"ЛКМ   Огонь      ПКМ   Прицел      R   Перезарядка      E   Сесть":sim->drift()?"9   Паркинг      0   Дрифт-парк      F3   Высотные трассы":sim->count(Bore)?"J / L   Башня     I / K   Ствол     ЛКМ   Огонь     ПКМ   Прицел":sim->count(Swift)||sim->count(Skylance)?"Стрелки   Тангаж и крен      Пробел   Тормоз      V   Гироскоп":bell?"Стрелки   Наклон      A / D   Курс      V   Гироскоп":sim->count(Hitch)?"G   Руление      N   Урон      8   Грузовой двор":sim->count(Tipper)?"I / K   Поднять и опустить кузов      G   Руление      B   Время":sim->count(RailWheel)?"W / S   Тяга и реверс      Пробел   Тормоз      7   На рельсы":air?"Стрелки   Тангаж и крен      F / X   Вверх и вниз      V   Гироскоп":rocket?"Shift   Ускоритель      N   Урон      1–0   Смена точки старта":sim->joints.empty()?sim->frame.enabled?"T   Краш-тест      N   Узлы      2   Спринт      3   Краш-центр":"N   Потянуть за узлы      2   Спринт      3   Краш-центр":"J L   Ротор      I K   Наклон      U O   Шток      N   Узлы",36,u.h-53,15,muted,0,431);
 }
};
