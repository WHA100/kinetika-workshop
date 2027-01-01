#pragma once
#include "assembly.hpp"
#include "logic.hpp"
#include "electrical.hpp"
#include "thermal.hpp"
#include "procedural_parts.hpp"
#include "fluids.hpp"
#include "hydraulics.hpp"
#include "pneumatics.hpp"
#include "aero_model.hpp"
#include "world_materials.hpp"
#include <BulletDynamics/ConstraintSolver/btFixedConstraint.h>

#include "soft.hpp"
#include "lattice.hpp"
#include "sprint.hpp"
#include "grounds.hpp"
#include "chassis.hpp"
#include "climate.hpp"
#include "tearing.hpp"
struct Controls {float gas=0,turn=0,brake=0,slew=0,tilt=0,lift=0,fly=0,boost=0,pitch=0,roll=0,down=0,hand=0,trim=0;};
struct Link {int core=0;bool retired=false;V focusOffset=O;btJointFeedback feedback{};Chassis::Hit hit;float strainWork=0;bool torn=false;V velocity=O,omega=O;int parent=0,axles=0;float frontLine=0,fore=500,rear=-500;T previous=pos(),display=pos();Body* body=nullptr;btCompoundShape* shape=nullptr;V com=O;float mass=0;bool dumpBed=false,profileInertia=false;btTypedConstraint* motor=nullptr;};
struct Wheel {V offset=O;V patch=O;float slip=0;bool bottomed=false;float camber=0,toe=0;float turn=0,spin=0,travel=0,load=0;};
inline float suspensionLoad(float springRate,float travel,float normalSpeed,float massPerWheel,
                            float damper,float stiffnessScale,float dampingScale){
 return clamp(springRate*stiffnessScale*(travel+.062f)-normalSpeed*massPerWheel*damper*dampingScale,
              0.f,massPerWheel*64.f);
}
struct Simulation {
 inline static unsigned long counter=0;
 unsigned long runId=++counter;
 // Each scene owns exactly one solver. Each assembly owns its own component
 // ids, deformable lattices, powertrain, constraints and dynamic bodies.
 struct Space {
  Climate climate;
  bool waterEnabled=false;
  float gravity=9.81f;
  Heights::Elevator lift;
  vector<Prop> props;
  struct SoilTile {Body* body=nullptr;T original=pos();float rut=0;};
  map<const btCollisionObject*,SoilTile> soil;
  btDefaultCollisionConfiguration config;
  btCollisionDispatcher dispatcher{&config};
  btDbvtBroadphase broad;
  btSequentialImpulseConstraintSolver solver;
  struct Filter:btOverlapFilterCallback{
   bool needBroadphaseCollision(btBroadphaseProxy* a,btBroadphaseProxy* b)const override{
    if(!(a->m_collisionFilterGroup&b->m_collisionFilterMask)||!(b->m_collisionFilterGroup&a->m_collisionFilterMask))return false;
    if(a->m_collisionFilterGroup==2&&b->m_collisionFilterGroup==2){
     auto owner=[](btBroadphaseProxy* x){return ((btCollisionObject*)x->m_clientObject)->getUserPointer();};
     if(owner(a)==owner(b))return a->m_collisionFilterMask&b->m_collisionFilterMask&128;
    }
    return true;
   }
  } filter;
  struct World:btDiscreteDynamicsWorld{
   vector<Simulation*> residents;
   using btDiscreteDynamicsWorld::btDiscreteDynamicsWorld;
   void solveConstraints(btContactSolverInfo& info)override{
    for(auto* s:residents)if(!s->asleep||s->links[0].body->isActive())s->prepareContacts();
    btDiscreteDynamicsWorld::solveConstraints(info);
   }
  } world{&dispatcher,&broad,&solver,&config};
  Space(){broad.getOverlappingPairCache()->setOverlapFilterCallback(&filter);}
 };
 shared_ptr<Space> space;
 btCollisionDispatcher& dispatcher=space->dispatcher;
 btDbvtBroadphase& broad=space->broad;
 Space::World& world=space->world;
 static Simulation* owner(const btCollisionObject* body){return body?static_cast<Simulation*>(body->getUserPointer()):nullptr;}
 vector<unique_ptr<btCollisionShape>> shapes;
 vector<unique_ptr<Body>> bodies;
 vector<unique_ptr<btTypedConstraint>> joints;
 vector<unique_ptr<btTypedConstraint>> structureJoints;
 map<int,Link> links;
 map<int,Wheel> wheels;
 map<int,float> differentialWeights;
 map<int,Body*> broken;
 map<const btCollisionObject*,pair<int,int>> looseContacts;
 using BodyPair=pair<const btCollisionObject*,const btCollisionObject*>;
 map<BodyPair,unsigned> overlapAtRelease;
 map<const btCollisionObject*,unsigned> released;
 unsigned tick=0;
 map<int,vector<Fragment>> fragments;
 map<int,btCollisionShape*> child;
 vector<Prop>& props=space->props;
 Body* ground=nullptr;
 Plan plan;Circuit race;Sprint sprint;
 // Stage B executor: built once from the immutable plan of this run.
 LogicInstance logic;
 ElectricalNetwork electrical;
 FluidNetwork fluids;
 ThermalNetwork thermal;
 LocalPartHeat localHeat;
 HydraulicNetwork hydraulics;
 PneumaticNetwork pneumatics;
 map<int,float> motorTemperature; // Celsius for enabled systems simulations
 bool marineHull=false;
 vector<int> marineParts;
 float wetVolume=0,propellerThrust=0,waterDepth=0,immersion=0;
 float ballastLitres=0,floodFraction=0,waterPowerKW=0,gasLoss=0;
 bool depthHold=false,manualTrim=false;
 float depthTarget=0,bowLitres=0,sternLitres=0,trimDegrees=0,pumpLps=0,floodLitres=0;
 float neutralBallastLitres=0,usableBallastLitres=0;
 V buoyancyCenter=O;
 void toggleDepthHold(){
  if(depthHold){depthHold=false;return;}
  if(marineHull&&plan.watercraft.ballast>0&&space->waterEnabled&&WorldPhysics::pool(origin())){
   depthTarget=clamp(waterDepth,.3f,5.5f);depthHold=true;manualTrim=false;
  }
 }
 void adjustDepth(float metres){
  if(!depthHold)toggleDepthHold();
  if(depthHold)depthTarget=clamp(depthTarget+metres,.3f,5.5f);
 }
 // This plan is immutable for one run. Cache installed counts independently
 // of wear. Only working parts contribute power and forces.
 array<int,Count> installed{};
 vector<int> equipment[Count];
 int count(int k)const{return installed[k];}
 bool airborneDesign=false;
 float totalMass=0;
 map<int,SoftBody> soft;
 map<int,Chassis> frames;
 Chassis& frame=frames[0];
 bool hasFrames()const{
  for(auto& [id,f]:frames)if(f.enabled)return true;
  return false;
 }
 int tornPads()const{int n=0;for(auto& [id,p]:pads)n+=p.torn;return n;}
 int pieceCount()const{
  int n=broken.size()+2*tornPads();
  for(auto& [id,set]:fragments)n+=int(set.size())-1;
  return n;
 }
 int structuralBreaks()const{
  int n=0;for(auto& [id,f]:frames)n+=f.fractured;
  return n;
 }
 float frameBend()const{
  float d=0;for(auto& [id,f]:frames)d=max(d,f.displacement);
  return d;
 }
 int jointsLost()const{
  int n=0;for(auto& [id,g]:links)n+=g.torn;
  return n;
 }
 // The unoccupied training truck shares this world but never the
 // player's powertrain, links, motor settings, or workshop save.
 static constexpr int targetGroup=-1,targetCategory=16;
 bool connected(int id)const{
  auto root=links.find(0);
  if(id==targetGroup||root==links.end()||root->second.retired)return false;
  size_t remaining=links.size();
  while(id){
   auto it=links.find(id);
   if(it==links.end()||!remaining--)return false;
   auto& g=it->second;
   if(g.torn||g.retired)return false;
   id=g.parent;
  }
  return true;
 }

 struct BedWall {V center,size;btCollisionShape* shape;};
 map<int,vector<BedWall>> beds;
 struct Pull {int id=0,index=0;V target=O;float force=0;} pull;
 int inspect=0;
 int nodesCount()const{
  int n=soft.size()*SoftBody::N+pads.size()*Lattice::N;
  for(auto& [id,f]:frames)if(f.enabled)n+=Chassis::N;
  return n;
 }
 int beamCount()const{
  int n=0;for(auto& [id,f]:frames)n+=f.bonds.size()-f.fractured;
  for(auto& [id,s]:soft)n+=s.beams.size()-s.fractures;
  for(auto& [id,l]:pads)n+=l.edges.size()-l.fractures;
  return n;
 }
 int dentCount()const{
  int n=0;for(auto& [id,s]:soft)n+=s.plastic>.002f;return n;
 }
 map<int,Lattice> pads;
 float blend=1;
 map<int,float> wear,output,rotorPhase;
 map<int,btConvexHullShape*> hulls;
 bool flaps=false;float flapAngle=0;
 bool assist=true,hover=false,braking=false,stress=false;
 float burn=0,reserve=0,aeroLift=0,liftForce=0,boostForce=0,peakG=0,maxDent=0,impactKJ=0,accG=0;
 int gatesHit=0,ruptures=0;V start=O;
 V origin(){return links[0].body->getCenterOfMassPosition();}
 float condition(int id)const{
  if(broken.count(id))return 0;
  auto it=wear.find(id);return it==wear.end()?1.f:1.f-it->second;
 }
 float available(int k)const{
  float a=0;for(int id:equipment[k])a+=condition(id);return a;
 }
 float thrustFactor(const Part& p)const{
  if(!connected(p.group()))return 0;
  if(p.k==Bell&&count(Stage)&&available(Stage)<.08f)return 0;
  return gain(p.mode)*condition(p.id);
 }
 // All booster tanks share a reserve measured in nominal engine-seconds.
 // Show the time left at the installed engines' current maximum output.
 float boostSeconds()const{
  float flow=0;
  for(const auto& part:plan.parts)if(part.k==Rocket||part.k==Bell)flow+=abs(thrustFactor(part));
  return flow>.0001f?burn/flow:0;
 }
 float energy=0,capacity=0,litres=0,fullTank=0,speed=0,steer=0,shock=0,clock=0,hitTime=-1,rpm=0;
 vector<int> absorbers;
 int driveCount=0,springs=0;
 template<class S,class... A> S* make(A... args){
  S* s=new S(args...);shapes.emplace_back(s);return s;
 }
 V sectionInertia(int group,const Link& link)const{
  V moment=O;
  for(const Part& part:plan.parts)if(part.group()==group&&part.k!=Cushion&&!broken.count(part.id)){
   float mass=part.mass();
   V local=Procedural::localInertia(part,mass);
   V offset=part.massCenter()-link.com;
   btMatrix3x3 rotation(part.q);
   for(int axis=0;axis<3;++axis){
    const V& row=rotation[axis];
    moment[axis]+=local.dot(row*row)+mass*(offset.length2()-offset[axis]*offset[axis]);
   }
  }
  return moment;
 }
 Body* create(btCollisionShape* s,float kg,T t,int cat=1,bool nodeWalls=false){
  V inertia=O;if(kg)s->calculateLocalInertia(kg,inertia);
  auto b=new Body(kg,nullptr,s,inertia);bodies.emplace_back(b);
  b->setWorldTransform(t);b->setFriction(.76);b->setRestitution(.075);b->setDamping(.027,.15);
  if(cat==2&&kg)b->setActivationState(DISABLE_DEACTIVATION);
  // A torn shell can subsequently hit the frame and other pieces.
  int mask=cat==64?1|2|32|64:cat==2?(nodeWalls?1|4|8|64:1|4|8|32|64):1|2|4|8|32|64;
  if(cat==targetCategory)mask=1|2|4|8|64;
  else mask|=targetCategory;
  if(cat==64)released.emplace(b,tick);
  b->setUserPointer(this);if(cat==2)mask|=2;
  world.addRigidBody(b,cat,mask);return b;
 }
 T base(int id=0){
  auto& g=links.at(id);return g.body->getWorldTransform()*pos(-g.com);
 }
 // At 300 km/h a single physics tick moves the car almost 70 cm.
 // Interpolate the camera and every attached part on the same timeline.
 // Bullet, contact detection and replay recording always use the exact pose.
 bool interpolated=false;
 void interpolate(float fraction){
  interpolated=fraction<1&&clock>0&&!bench.running&&!bench.done;
  blend=interpolated?fraction:1;
  if(!interpolated)return;
  for(auto& [id,g]:links){
   auto& prev=g.previous;
   T now=base(id);
   g.display=pos(prev.getOrigin().lerp(now.getOrigin(),fraction),
                 prev.getRotation().slerp(now.getRotation(),fraction).normalized());
  }
 }
 T visualBase(int id=0){return interpolated?links.at(id).display:base(id);}
 T pose(const Part& p,bool visual=false){
  if(broken.count(p.id))return broken.at(p.id)->getWorldTransform();
  T t=(visual?visualBase(p.group()):base(p.group()))*p.local();
  if(isWheel(p.k)){
   auto& w=wheels.at(p.id);t=t*pos(w.offset+Y*w.travel,Q(Y,w.turn)*Q(Z,w.camber)*Q(X,w.spin));
  }return t;
 }
 #include "drivetrain.inl"
 bool drive(const Part& p)const{return p.mode==0||p.mode==1||p.mode==4;}
 bool steerable(const Part& p)const{return p.mode==0?p.p.z()<links.at(p.group()).frontLine:p.mode==2||p.mode==4;}
 #include "handling.inl"
 bool drift()const{return count(DriftFrame)>0;}
 float angle=0,chain=0,bestChain=0,combo=0,gap=0;
 bool sliding=false;
 void scoreDrift(float dt){
  if(!drift())return;
  auto v=base().getBasis().transpose()*links[0].body->getLinearVelocity();
  angle=atan2f(v.x(),max(.01f,-v.z()))*RAD2DEG;
  int loaded=0;for(auto& [id,w]:wheels)if(w.load>10&&!broken.count(id))++loaded;
  sliding=loaded>=3&&v.z()<-5&&abs(angle)>11&&abs(angle)<78&&shock<.18f;
  if(sliding){
   gap=1.2f;combo=min(4.f,combo+dt*.34f);
   chain+=dt*v.length()*abs(angle)*.18f*(1+combo);bestChain=max(bestChain,chain);
  }else if((gap-=dt)<=0||shock>.48f){chain=combo=0;}
 }
 Simulation(const Plan& source,bool withRange=false,Simulation* host=nullptr,T placement=pos(),int site=0,const V* spawnOverride=nullptr):
  space(host?host->space:make_shared<Space>()),plan(source){
  marineHull=Forge::configureWater(plan);
  if(marineHull){
   for(auto& p:plan.parts)if(p.forged()&&!p.group()&&p.forge.module>=5)marineParts.push_back(p.id);
   prepareBallast();
   if(!host&&!site&&!spawnOverride&&!withRange)plan.zone=8;
  }
  if(!host){props=rangeProps(plan.zone);space->climate.towers=plan.zone==8||plan.zone==9;space->waterEnabled=space->climate.towers;}
  for(const auto& part:plan.parts){++installed[part.k];equipment[part.k].push_back(part.id);}
  if(plan.design==22)steeringMode=1;
  logic.build(plan.logic,plan);
  electrical.build(plan);
  fluids.build(plan);
  localHeat.build(plan);
  hydraulics.build(plan);
  pneumatics.build(plan);
  logic.partExists=[this](int id){return plan.find(id)!=nullptr;};
  logic.partCondition=[this](int id){return condition(id);};
  logic.partBroken=[this](int id){return broken.count(id)!=0;};
  logic.sectionConnected=[this](int id){
   const Part* pa=plan.find(id);
   if(!pa)return false;
   if(links.find(pa->group())==links.end())return false;
   return connected(pa->group());
  };
  logic.speed=nullptr;   // speeds come from logic.speedLong/speedFull (beginStep)
  logic.partSpeed=[this](int id,bool full){
   const Part* pa=plan.find(id);
   if(!pa)return 0.f;
   auto it=links.find(pa->group());
   if(it==links.end()||!it->second.body)return 0.f;
   V velocity=it->second.body->getLinearVelocity();
   return full?velocity.length():velocity.dot(base(pa->group()).getBasis()*-Z);
  };
  airborneDesign=plan.aviation();totalMass=plan.mass();
  if(!host){space->gravity=source.constants.gravity;world.setGravity(-space->gravity*Y);}
  world.getSolverInfo().m_numIterations=28;
  ground=host?host->ground:create(make<btStaticPlaneShape>(Y,0.f),0,pos());
  if(withRange&&source.zone==7){
   Plan truck;truck.preset(12);
   for(auto& a:truck.parts)if(!a.group()&&a.k!=Seat){
    plan.add(a.k,a.p,a.k==TruckCab?4:a.paint,targetGroup,a.q,a.scale);
    if(isWheel(a.k))plan.parts.back().mode=3;
   }
  }
  for(auto& a:plan.parts)frames.try_emplace(a.group());
  for(auto& [id,f]:frames){
   f.make(plan,id);
   if(plan.constants.stiffness!=1)for(auto& bond:f.bonds)bond.k*=plan.constants.stiffness;
   if(plan.fatigue)f.enableFatigue();
  }
  bool structural=hasFrames();
  if(!host)for(auto& o:props){
   bool barrier=structural&&o.mass==0&&o.size.y()>.61f&&abs((o.t.getBasis()*Y).y())>.9999f;
   o.body=create(make<btBoxShape>(o.size*.5),o.mass,o.t,barrier?32:1);
   if(o.kind==43){
    space->lift.deck=o.body;
    o.body->setCollisionFlags((o.body->getCollisionFlags()&~btCollisionObject::CF_STATIC_OBJECT)|btCollisionObject::CF_KINEMATIC_OBJECT);
    o.body->setActivationState(DISABLE_DEACTIVATION);
   }
   if(barrier)o.body->setUserIndex2(-20);
   if(o.kind==5)o.body->setUserIndex(5);
   if(o.kind==62){o.body->setUserIndex(62);space->soil[o.body]={o.body,o.t,0};}
  }
  if(!host){
   auto connectStructure=[&](Body* a,Body* b,V point,float limit){
    if(!a||!b)return;
    T joint=pos(point);
    auto c=make_unique<btFixedConstraint>(*a,*b,a->getWorldTransform().inverse()*joint,b->getWorldTransform().inverse()*joint);
    c->setBreakingImpulseThreshold(limit);
    world.addConstraint(c.get(),true);
    structureJoints.push_back(std::move(c));
   };
   for(auto& o:props)if(o.kind==60){
    V p=o.t.getOrigin(),bottom=p-Y*(o.size.y()*.5f);
    Body* support=ground;
    float best=1.e9f;
    for(auto& floor:props)if(floor.kind==61){
     V f=floor.t.getOrigin(),top=f+Y*(floor.size.y()*.5f);
     float d=abs(top.y()-bottom.y());
     if(d<.3f&&abs(p.x()-f.x())<floor.size.x()*.5f&&abs(p.z()-f.z())<floor.size.z()*.5f&&d<best){best=d;support=floor.body;}
    }
    connectStructure(support,o.body,bottom,2600.f);
   }
   for(auto& floor:props)if(floor.kind==61){
    V f=floor.t.getOrigin();
    for(auto& col:props)if(col.kind==60){
     V p=col.t.getOrigin(),top=p+Y*(col.size.y()*.5f);
     if(abs(top.y()-(f.y()-floor.size.y()*.5f))<.3f&&abs(p.x()-f.x())<floor.size.x()*.5f&&abs(p.z()-f.z())<floor.size.z()*.5f)
      connectStructure(col.body,floor.body,top,1600.f);
    }
   }
  }
  capacity=energy=source.batteryCapacity();fullTank=litres=source.fuelCapacity();
  springs=count(Spring);
  burn=reserve=12.f*count(Rocket)+20.f*count(BoostTank)+5.f*count(Bell)+24.f*count(Stage);
  start=site?Heights::spawn(site):spawnPoint(plan.zone);
  if(plan.maglev&&!host)start=V(820,1.4f,-160);
  if(plan.watercraft.mode==2&&!host&&!site&&!withRange&&space->waterEnabled)start=V(570,5.9f,-332.5f);
  if(spawnOverride&&!host)start=*spawnOverride;
  bool anchor=count(Anchor)&&site!=21;
  if(host&&anchor){
   V p=placement.getOrigin();
   btCollisionWorld::ClosestRayResultCallback support(p+Y*.1f,p-Y*.18f);
   support.m_collisionFilterMask=1|32;world.rayTest(p+Y*.1f,p-Y*.18f,support);
   anchor=support.hasHit();
  }
  links[0]; float bottom=500;
  for(auto& a:plan.parts){
   if(absorber(a.k))absorbers.push_back(a.id);
   auto& l=links[a.group()];
   if(primaryShell(a.k)&&(!l.core||a.mass()>plan.find(l.core)->mass()))l.core=a.id;
   if(a.k!=Cushion){l.mass+=a.mass();l.com+=a.massCenter()*a.mass();l.profileInertia|=generatedSection(a.k)||Procedural::compoundProfile(a.k);}
   if(a.group()!=targetGroup)bottom=min(bottom,a.p.y()-a.extent().y());
   if(isWheel(a.k)){wheels[a.id]={};l.frontLine+=a.p.z();l.axles++;driveCount+=drive(a);
    l.fore=min(l.fore,a.p.z());l.rear=max(l.rear,a.p.z());}
  }
  for(auto& [id,g]:links)if(g.axles)g.frontLine/=g.axles;
  V offset=start+Y*(.022f-bottom);
  for(auto& [id,g]:links){
   if(g.mass)g.com/=g.mass;
   g.shape=make<btCompoundShape>();
   for(auto& a:plan.parts)if(a.group()==id&&a.k!=Cushion){
    if(a.k==Tipper){
     g.dumpBed=true;
     auto wall=[&](V p,V size){
      auto* box=make<btBoxShape>(size*a.scale*.5f);box->setUserIndex(a.id);
      beds[a.id].push_back({p*a.scale,size*a.scale,box});
      g.shape->addChildShape(pos(a.p-g.com,a.q)*pos(p*a.scale),box);
     };
     wall({0,-.655,0},{2.63,.16,4.22});
     wall({0,0,-2.015},{2.63,1.46,.17});
     for(int s:{-1,1})wall({s*1.245f,0,0},{.14,1.43,4.21});
     continue;
    }
    btCollisionShape* shape;
    if(a.forged()){
     auto* compound=make<btCompoundShape>();
     for(const auto& points:a.forgeGeometry->hulls){
      auto* hull=make<btConvexHullShape>();
      for(V point:points)hull->addPoint(point*a.scale,false);
      hull->setMargin(.00005f);hull->recalcLocalAabb();hull->setUserIndex(a.id);
      compound->addChildShape(pos(),hull);
     }
     shape=compound;
    }else if(Procedural::compoundProfile(a.k)){
     auto* compound=make<btCompoundShape>();
     Procedural::eachBox(a,[&](const PartBox& section){
      auto* box=make<btBoxShape>(section.size*.5f);
      box->setMargin(min(.001f,section.size[section.size.minAxis()]*.25f));
      box->setUserIndex(a.id);
      compound->addChildShape(pos(section.center),box);
     });
     shape=compound;
    }else if(generatedSection(a.k)){
     auto* hull=make<btConvexHullShape>();
     for(V point:Procedural::sectionHull(a,SoftBody::NZ))hull->addPoint(point,false);
     hull->setMargin(.002f);hull->recalcLocalAabb();
     shape=hull;
    }else{
     V d=a.size()*.495f;
     if(isWheel(a.k)&&!a.detached)d*=V(.87,.64,.85);
     if(a.k==Cage)d*=V(.94,1,.92);
     auto* box=make<btBoxShape>(d);box->setMargin(.008);
     shape=box;
    }
    shape->setUserIndex(a.id);child[a.id]=shape;
    g.shape->addChildShape(pos(a.p-g.com,a.q),shape);
   }
   if(!g.mass)g.shape->addChildShape(pos(),make<btEmptyShape>());
   if(id==targetGroup){
    T stand=pos(start+V(count(Bore)?2.18f:8.45f,.022,-26),Q(Y,PI/2));
    g.body=create(g.shape,g.mass,stand*pos(g.com),targetCategory);
    g.body->setActivationState(DISABLE_DEACTIVATION);
   }else g.body=create(g.shape,id==0&&anchor?0:g.mass,pos(g.com+offset),2,frames.at(id).enabled);
   if(g.profileInertia&&g.mass>0&&!g.body->isStaticObject()){
    g.body->setMassProps(g.mass,sectionInertia(id,g));
    g.body->updateInertiaTensor();
   }
   if(count(Skid))g.body->setFriction(.18);
   if(g.profileInertia&&g.mass>0){
    float massWithFriction=0,frictionMass=0;
    for(const auto& part:plan.parts)if(part.group()==id&&part.k==GeneratedComposite&&part.material==5){
     massWithFriction+=part.mass();
     frictionMass+=part.mass()*part.custom.friction;
    }
    if(massWithFriction>0)
     g.body->setFriction(((g.mass-massWithFriction)*g.body->getFriction()+frictionMass)/g.mass);
   }
  }
  for(auto& m:engines)if(count(m.kind))drives.push_back({m});
  for(auto& part:plan.parts)if(part.forged()){
   if(auto m=motor(part))drives.push_back({*m});
   if(part.forge.module==2)forgeGears.push_back(part.id);
   if(part.forge.module==3)forgeSprings.push_back(part.id);
  }
  for(auto& a:plan.parts)if(joint(a.k)&&!a.detached){
   auto& b=links[a.id];auto& u=links[a.parent];
   V pa=a.p-u.com,pb=a.p-b.com;
   if(coupling(a.k)){
    Q q=a.q*Q(Z,PI/2); // cone twist axis follows local Y
    auto hitch=new btConeTwistConstraint(*u.body,*b.body,pos(pa,q),pos(pb,q));
    float limit=a.mode==1?.36f:a.mode==2?.025f:a.k==Hitch?1.26f:1.04f;
    hitch->setLimit(.20f,.22f,limit,.94f,.31f,1.f);
    hitch->setDamping(.12f);b.motor=hitch;
   }else if(a.k==Ram){
    Q q=a.q*Q(Z,PI/2);
    auto s=new btSliderConstraint(*u.body,*b.body,pos(pa,q),pos(pb,q),true);
    s->setLowerLinLimit(0);s->setUpperLinLimit(1.4);s->setLowerAngLimit(0);s->setUpperAngLimit(0);
    s->setPoweredLinMotor(true);s->setMaxLinMotorForce(25000);s->setTargetLinMotorVelocity(0);b.motor=s;
   }else{
    V axis=quatRotate(a.q,a.k==Hinge?X:Y);
    auto h=new btHingeConstraint(*u.body,*b.body,pa,pb,axis,axis,true);
    if(a.k==Hinge){if(count(Bore))h->setLimit(-.087,.54);else h->setLimit(b.dumpBed?0:-1.32,1.32);}
    b.motor=h;
   }
   b.parent=a.parent;b.motor->enableFeedback(true);b.motor->setJointFeedback(&b.feedback);
   joints.emplace_back(b.motor);world.addConstraint(b.motor,true);
  }
  for(auto& a:plan.parts){
   if(a.k==Cushion)createLattice(a,offset);
   else {
    auto& s=soft.try_emplace(a.id,a).first->second;
    s.stiffness*=plan.constants.stiffness;s.dampingScale=plan.constants.damping;
    if(plan.fatigue)s.enableFatigue();
   }
  }
  if(!plan.parts.empty()){
   inspect=plan.parts.front().id;
   for(int k:{VelaNose,DesertPanels,IonWing,RodGrille,Cushion,Crumple})if(count(k)){inspect=equipment[k][0];break;}
  }
  if(host){
   T warp=placement*pos(-start);
   start=placement.getOrigin();
   for(auto& b:bodies){
    auto t=warp*b->getWorldTransform();
    b->setWorldTransform(t);b->setInterpolationWorldTransform(t);
    world.updateSingleAabb(b.get());
   }
   for(auto& [id,p]:pads)p.previous=p.positions();
   for(auto& [id,l]:links)l.previous=l.display=base(id);
   geometry=host->geometry;
  }
  transmission(0,0,0);
  world.residents.push_back(this);
 }
 ~Simulation(){
  erase(world.residents,this);
  for(auto& j:structureJoints)world.removeConstraint(j.get());
  for(auto& j:joints)if(j->isEnabled())world.removeConstraint(j.get());
  for(auto& b:bodies)if(b->isInWorld())world.removeRigidBody(b.get());
 }
 // Each tire samples the ground along its own strut. Forces act at the contact patch.
 void tire(const Part& a,const Controls& c,float dt,float thrust){
  auto& w=wheels[a.id];auto& g=links[a.group()];Body* b=g.body;
  T t=base(a.group())*a.local()*pos(w.offset);V up=t.getBasis()*Y;
  auto& skin=soft.at(a.id);
  auto inverse=pose(a).getBasis().transpose();
  float r=skin.rollingRadius(inverse*(-up));
  float stroke=count(LongTravel)&&a.k==DesertWheel?.312f:.18f;
  V from=t.getOrigin()+up*.23,to=t.getOrigin()-up*(r+stroke);
  btCollisionWorld::ClosestRayResultCallback hit(from,to);hit.m_collisionFilterMask=1;world.rayTest(from,to,hit);
  w.turn=w.toe+(connected(a.group())?steeringAngle(a,g):0.f)+(1-condition(a.id))*(a.p.x()<0?-.24f:.24f);w.load=w.slip=0;
  if(!hit.hasHit()||hit.m_hitNormalWorld.dot(up)<.21){w.bottomed=false;w.travel=approach(w.travel,-stroke,dt*2);return;}
  V n=hit.m_hitNormalWorld,rel=hit.m_hitPointWorld-b->getCenterOfMassPosition();
  V vel=b->getVelocityInLocalPoint(rel);
  if(hit.m_collisionObject==space->lift.deck)vel-=Y*space->lift.speed;
  V fw=t.getBasis()*quatRotate(Q(Y,w.turn),-Z);
  V side=fw.cross(n);if(side.length2()<.0001)return;side.normalize();fw=n.cross(side);
  float unit=g.mass/max(1,g.axles);
  float stiffness=unit*(a.k==RailWheel?246.f:a.k==TruckTire?224.f:count(IonFrame)?322.f:count(Mono)?206.f:count(RodFrame)?188.f:126.f+min(4.f,available(Spring))*14.f);
  w.travel=clamp(r+.23f-(from-hit.m_hitPointWorld).length(),-stroke,stroke);
  w.load=suspensionLoad(stiffness*moduleScale(forgeSprings),w.travel,vel.dot(up),unit,
                        a.k==TruckTire||a.k==RailWheel?24.f:18.f,
                        plan.constants.stiffness,plan.constants.damping);
  // An overloaded strut transfers energy at its own wheel. Using only
  // the body's net impulse misses simultaneous contacts on long wheelbases.
  float closing=-vel.dot(n);
  if(!w.bottomed&&w.load>0&&closing>8.f&&w.travel+dt*closing>.045f){
   w.bottomed=true;
   float energy=(closing*closing-64.f);
   float dose=energy/(airborneDesign?131.f:345.f);
   loadDose[a.id]+=dose;
   skin.impulse(inverse*(-n*r),inverse*n*min(28.f,.91f*closing),r*.86f);
   if(dose>.14f){
    T inv=base(a.group()).inverse();
    auto& frame=frames.at(a.group());
    frame.strike(inv*hit.m_hitPointWorld,inv.getBasis()*n*(closing*.39f));
    for(auto& q:plan.parts)if(q.group()==a.group()&&!broken.count(q.id)&&!isWheel(q.k)&&q.k!=Cushion){
     V gap=(q.p-a.p).absolute()-q.extent();gap.setMax(O);
     loadDose[q.id]+=dose*.088f*expf(-gap.length2()/1.58f);
    }
   }
  }
  float v=vel.dot(fw);
  float fx=drive(a)?thrust:0.f;
  auto weight=differentialWeights.find(a.id);
  if(weight!=differentialWeights.end())fx*=weight->second;
  float coast=a.k==RailWheel?.014f:a.k==TruckTire?.026f:count(DesertFrame)?.062f:count(Mono)||count(IonFrame)||count(RodFrame)?.02f:.045f;
  fx-=(1-c.brake)*clamp(v*unit*coast,-w.load,w.load)+c.brake*clamp(v*unit*20.f,-w.load,w.load);
  float fy=-vel.dot(side)*unit*15.f;
  if(count(Treads)&&a.mode==1){
   float health=0;
   for(int id:equipment[Treads])if(plan.find(id)->p.x()*a.p.x()>0)health=max(health,condition(id));
   // Differential drive, including a pivot on the spot. Lost tracks drag.
   float yaw=b->getAngularVelocity().dot(up);
   float goal=c.turn*1.38f/(1+.08f*abs(speed));
   float turn=!power()?0:(1-c.brake)*clamp((goal-yaw)*1.3f,-1.f,1.f)*(a.p.x()>0?1:-1);
   fx=(fx*(1-.53f*abs(turn))+unit*7.4f*turn)*health-clamp(v*unit*4.f,-w.load,w.load)*(1-health);
   fy*=.24f;
  }
  V patch=hit.m_hitPointWorld;
  bool softSoil=hit.m_collisionObject&&hit.m_collisionObject->getUserIndex()==62;
  if(softSoil){
   auto it=space->soil.find(hit.m_collisionObject);
   if(it!=space->soil.end()){
    auto& tile=it->second;
    float next=WorldPhysics::soilRut(tile.rut,w.load,v,dt);
    if(next>tile.rut){
     tile.rut=next;T t=tile.original;t.getOrigin()-=Y*next;
     tile.body->setWorldTransform(t);world.updateSingleAabb(tile.body);
    }
   }
  }
  bool dirt=abs(patch.x()-234.f)<20.f&&patch.z()<10.f&&patch.z()>-220.f;
  float mu=dirt?(a.k==Trail?1.07f:a.k==Slick?.48f:.76f):(a.k==Trail?1.01f:a.k==Slick?1.34f:1.14f);
  if(a.k==Forged)mu=dirt?.48f:1.41f;
  if(a.k==DragWheel)mu=dirt?.42f:2.17f;
  if(a.k==Sand||a.k==DesertWheel)mu=dirt?1.19f:.87f;
  if(a.k==RailWheel){
   mu=.33f;
   // The flanges press on the rail while the wheel is on the track.
   // There is no teleport back to the line after a derailment.
   float dx=patch.x()-(368.f+copysignf(.76f,a.p.x()));
   if(abs(dx)<.235f&&abs(patch.y())<.18f&&w.load>0)
    b->applyForce(X*clamp(-unit*(dx*498.f+vel.x()*34.f),-w.load*2,w.load*2),rel);
  }
  if(a.k==Kart)mu=dirt?.57f:1.21f;
  if(softSoil)mu*=.72f;
  if(a.material==5)mu=a.custom.friction;
  else if(a.material==1)mu=.55f;
  else if(a.material==2)mu=.48f;
  else if(a.material==3)mu=1.15f;
  else if(a.material==4)mu=.40f;
  mu*=space->climate.grip(patch);
  bool rear=drift()&&!steerable(a);
  float lock=rear?c.hand:0;
  if(drift()){
   if(rear){
    float spin=sat(abs(fx)/(1+w.load)-.21f)*sat(abs(v)*.17f);
    mu*=(1-lock)*(1-spin*.174f)+lock*.49f;
    fy*=(1-lock)*(.78f-.37f*spin)+lock*.21f;
    fx=fx*(1-lock)-lock*clamp(v*unit*22.f,-w.load,w.load);
   }else{
    fy*=1.24f;
    if(drive(a))fx*=.59f;
   }
   w.patch=patch;
   w.slip=max(abs(vel.dot(side)),lock*abs(v));
  }
  float factor=min(1.f,w.load*mu*(.19f+.81f*condition(a.id))/sqrtf(fx*fx+fy*fy+.001f));
  if(plan.fatigue&&a.k!=RailWheel){
   float slipSpeed=abs(vel.dot(side))+(1-factor)*abs(v);
   float work=w.load*mu*slipSpeed*dt;
   wear[a.id]=clamp(wear[a.id]+work/max(1.f,a.mass()*2.e5f),0.f,.85f);
  }
  V traction=(fx*fw+fy*side)*factor;
  b->applyForce(n*w.load,rel);
  b->applyForce(traction,rel-up*min(0.f,rel.dot(up)*.47f));
  w.spin=fmodf(w.spin-(1-max(c.brake,lock))*(v+(rear?copysignf((1-factor)*abs(c.gas)*8.f,fx):0.f))*dt/r,2*PI);
  inverse=pose(a).getBasis().transpose();
  skin.road(inverse*(-n),inverse*(n*w.load+traction),dt);
 }
 // Position shared by the inspector, point constraint and live drawing.
 T surfacePose(const Part& p,bool visual=false){
  T t=pose(p,visual);
  if(broken.count(p.id))return t;
  if(rotorLift(p.k)||p.k==TailRotor)t*=pos(O,Q(Y,rotorPhase[p.id]));
  if(eProp(p.k)||(p.forged()&&p.forge.module==7))t*=pos(O,Q(Z,rotorPhase[p.id]));
  if(p.k==Flaps)t=t*pos(-Z*.185f,Q(X,flapAngle))*pos(Z*.185f);
  if(p.k==Airbrake&&braking)t=t*pos(-Z*.32f,Q(X,-1.23f))*pos(Z*.32f);
  return t;
 }
 V nodePoint(int id,int index,bool visual=false){
  if(auto pad=pads.find(id);pad!=pads.end()){
   auto& l=pad->second;return l.previous[index].lerp(l.nodes[index]->getCenterOfMassPosition(),visual?blend:1.f);
  }
  auto& skin=soft.at(id);auto& n=skin.nodes[index];
  if(auto it=fragments.find(id);it!=fragments.end()){
   int j=Cut::layout(plan.find(id)->k).cell(n.start/skin.dim);
   return it->second[j].transform()*n.point();
  }
  return surfacePose(*plan.find(id),visual)*n.point();
 }
 void applyPull(float dt){
  auto& a=*plan.find(pull.id);
  V point=nodePoint(pull.id,pull.index);
  if(a.k==Cushion){
   auto& l=pads.at(a.id);auto* b=l.nodes[pull.index];
   V f=(pull.target-point)*5500-b->getLinearVelocity()*93.f;
   if(f.length2()>6.25e6f)f*=2500.f/f.length();
   b->applyCentralForce(f);pull.force=f.length();return;
  }
  auto& body=soft.at(a.id);auto& n=body.nodes[pull.index];
  auto* carrier=broken.count(a.id)?broken.at(a.id):links.at(a.group()).body;
  auto R=surfacePose(a).getBasis();
  if(auto it=fragments.find(a.id);it!=fragments.end()){
   int cell=Cut::layout(a.k).cell(n.start/body.dim);
   carrier=it->second.at(cell).body;
   R=carrier->getWorldTransform().getBasis();
  }
  V rel=point-carrier->getCenterOfMassPosition();
  V velocity=R*n.v+carrier->getVelocityInLocalPoint(rel);
  // Damped point spring. The force accelerates the section; local motion
  // is relative to that same acceleration in damageStep.
  float kg=body.mass;
  V f=((pull.target-point)*5100.f-velocity*52.f)*(kg/(1+dt*52+dt*dt*5100));
  float maximum=min(14500.f,kg*4400.f);
  if(f.length2()>maximum*maximum)f*=maximum/f.length();
  pull.force=f.length();
  n.v+=R.transpose()*f*(dt/kg);
  carrier->activate();carrier->applyForce(f,rel);
 }
 #include "wind.inl"
 #include "flight.inl"
 #include "damage.inl"
 #include "testbench.inl"
 #include "weapons.inl"
 // At rest on the permanent ground plane the suspension needs no new
 // solve. Keep the proxies in Bullet so even a sleeping vehicle can be
 // hit, and resume the deformation pass on the very tick of the impact.
 bool asleep=false;
 int stillTicks=0;
 void wake(){
  if(!asleep)return;
  asleep=false;stillTicks=0;
  links[0].body->forceActivationState(DISABLE_DEACTIVATION);
 }
 bool parked(bool driven){
  auto& g=links[0];auto b=g.body;
  if(driven||logic.awake()||electrical.enabled||fluids.enabled||plan.thermal.enabled||hydraulics.enabled||pneumatics.enabled||plan.airshipVolume>0||plan.maglev||plan.watercraft.mode||space->climate.gust()>0||links.size()!=1||!pads.empty()||!broken.empty()||
     !missiles.empty()||!flecks.empty()||!scars.empty()||pull.id||frame.active||g.retired){
   stillTicks=0;wake();return false;
  }
  if(asleep){
   if(b->isActive())wake();
   return asleep;
  }
  bool onRoad=wheels.size()>=4;
  if(onRoad){
   for(auto& [key,w]:wheels)if(w.load<=0||abs(w.patch.y())>.004f){onRoad=false;break;}
  }else if(plan.parts.size()==1&&plan.parts[0].detached&&!b->isStaticObject()){
   V lo,hi;b->getAabb(lo,hi);onRoad=abs(lo.y())<.05f;
  }
  if(!onRoad||b->getLinearVelocity().length2()>.0004f||b->getAngularVelocity().length2()>.0004f){
   stillTicks=0;return false;
  }
  if(++stillTicks<120)return false;
  b->setLinearVelocity(O);b->setAngularVelocity(O);
  g.previous=base();g.velocity=g.omega=O;
  b->forceActivationState(ISLAND_SLEEPING);
  asleep=true;return true;
 }
 void step(Controls c,float dt){
  space->climate.step(dt);
  space->lift.advance(dt,world);
  for(auto* s:world.residents){
   if(s->parked(s==this)){s->clock+=dt;++s->tick;continue;}
   s->beginStep(s==this?c:Controls{0,0,1},dt);
  }
  // Apply water forces once per shared world, including loose debris.
  struct WetBodies:btBroadphaseAabbCallback{
   vector<Body*> bodies;
   bool process(const btBroadphaseProxy* proxy)override{
    auto* b=btRigidBody::upcast(static_cast<btCollisionObject*>(proxy->m_clientObject));
    if(b&&!b->isStaticOrKinematicObject())bodies.push_back(b);
    return true;
   }
  } wet;
  if(space->waterEnabled){
   broad.aabbTest(V(512,-2,-324),V(548,2,-296),wet);
   broad.aabbTest(V(550,-2,-365),V(590,8,-325),wet);
  }
  for(auto* b:wet.bodies){
   if(!b||b->isStaticOrKinematicObject())continue;
   V center=b->getCenterOfMassPosition();
   if(auto* s=owner(b);s&&s->ordinaryWater(b,dt))continue;
   if(!WorldPhysics::pool(center))continue;
   V lo,hi;b->getAabb(lo,hi);
   float level=WorldPhysics::waterHeight(center,space->climate.time);
   float sub=WorldPhysics::submerged(lo.y(),hi.y(),level);
   if(sub<=0)continue;
   V dims=hi-lo;
   float volume=dims.x()*dims.y()*dims.z();
   float mass=1.f/b->getInvMass();
   // A carrier's bounding box includes empty cabin space.
   float displaced=volume*sub*(b->getUserIndex2()<0?.32f:.60f);
   if(auto* s=owner(b);s&&s->plan.watercraft.mode&&s->links.count(0)&&s->links.at(0).body==b){
    if(s->marineHull)continue; // its per-hull buoyancy was already applied
    displaced=s->plan.watercraft.displacement*sub*(1-s->floodFraction);
   }
   float buoyancy=min(1000.f*space->gravity*displaced,mass*space->gravity*3.f);
   V pressureCenter=center;
   pressureCenter.setY((lo.y()+min(hi.y(),level))*.5f);
   b->applyForce(Y*buoyancy,pressureCenter-center);
   V current=WorldPhysics::waterCurrent(center,space->climate.time);
   V relative=b->getLinearVelocity()-current;
   float drag=min(mass/max(dt,1.e-5f)*.7f,1000.f*sub*max(.01f,dims.x()*dims.z())*.38f*relative.length());
   b->applyCentralForce(-relative*drag);
   b->activate(true);
  }
  world.stepSimulation(dt,0);
  // Read impulses on BOTH bodies before a broken mount can remove its
  // collision manifold. Pre-impact velocities must stay unchanged, too.
  for(auto* s:world.residents){
   if(s->asleep&&s->links[0].body->isActive())s->wake();
   if(!s->asleep)s->readContacts(dt);
  }
  for(auto* s:world.residents)if(!s->asleep)s->endStep(dt);
  for(auto* s:world.residents)if(!s->asleep)s->projectPieces();
 }
 #include "projection.inl"
 #include "forge_water.inl"
 V beforeCenter=O;
 void beginStep(Controls c,float dt){
  if(bench.running){if(!bench.samples)tow();c={};}
  ++tick;clock+=dt;stepWeapons(dt);auto b=links[0].body;
  V vel=b->getLinearVelocity();speed=vel.dot(base().getBasis()*-Z);
  if(!marineHull){wetVolume=waterDepth=0;buoyancyCenter=origin();}
  if(plan.airshipVolume>0){
   float damage=0,weight=0;
   for(auto& p:plan.parts)if(p.group()==0&&!isWheel(p.k)){
    damage+=(1-condition(p.id))*p.mass();weight+=p.mass();
   }
   if(weight>0)gasLoss=clamp(gasLoss+max(0.f,damage/weight-.025f)*dt*.08f,0.f,1.f);
   float rho=space->climate.airDensity(b->getCenterOfMassPosition().y());
   float lift=rho*(1.f-.178f/1.225f)*space->gravity*plan.airshipVolume*(1-gasLoss);
   V arm=base().getBasis()*Y*2.f;
   b->applyForce(Y*lift,arm);
  }
  waterPowerKW=0;
  if(plan.maglev){
   V p=b->getCenterOfMassPosition();
   float dx=p.x()-820.f;
   if(b->getInvMass()>0&&abs(dx)<3&&p.z()>-240&&p.z()<-120&&power()>0){
    V lo,hi;b->getAabb(lo,hi);
    float gap=lo.y()-.7f;
    if(gap<2.5f&&gap>-.9f){
     float mass=1.f/b->getInvMass();
     float lift=mass*clamp(space->gravity+36.f*(.35f-gap)-8.f*vel.y(),0.f,25.f);
     b->applyCentralForce(Y*lift-X*clamp(mass*(dx*9.f+vel.x()*4.f),-mass*15,mass*15));
     float push=min(power()*1000.f/max(2.f,vel.length()),mass*4)*c.gas;
     b->applyCentralForce((base().getBasis()*-Z)*push);
     waterPowerKW+=5+abs(push)*max(2.f,vel.length())/1000.f;
    }
   }
  }
  if(marineHull)marineStep(c,dt);
  else if(plan.watercraft.mode){
   V center=b->getCenterOfMassPosition();
   bool wet=WorldPhysics::pool(center)&&center.y()<WorldPhysics::waterHeight(center,space->climate.time)+1;
   if(plan.watercraft.mode==2&&wet&&power()>0){
    ballastLitres=clamp(ballastLitres+(c.down-c.lift)*80.f*dt,0.f,plan.watercraft.ballast);
    if(c.down>0||c.lift>0)waterPowerKW+=.8f;
   }
   float damage=0,weight=0;
   for(auto& p:plan.parts)if(p.group()==0&&!isWheel(p.k)){
    damage+=(1-condition(p.id))*p.mass();weight+=p.mass();
   }
   if(wet&&weight>0)floodFraction=clamp(floodFraction+max(0.f,damage/weight-.04f)*dt*.12f,0.f,1.f);
   b->applyCentralForce(-Y*(ballastLitres*space->gravity));
   if(wet){
    float availableKW=power();
    float thrust=min(availableKW*1000.f/ max(2.f,vel.length()),availableKW*120.f)*c.gas;
    b->applyCentralForce((base().getBasis()*-Z)*thrust);
    b->applyTorque(Y*(c.turn*abs(thrust)*1.8f));
    waterPowerKW+=abs(thrust)*max(2.f,vel.length())/1000.f;
   }
  }
  if(fluids.enabled){
   fluids.begin(dt,[this](int id){
    const Part* p=plan.find(id);
    return p&&connected(p->group())?condition(id):0.f;
   });
   litres=fluids.fuelTotal();
  }
  if(electrical.enabled)electrical.begin(dt,[this](int id){
   const Part* p=plan.find(id);
   auto m=p?motor(*p):nullopt;
   return p&&!broken.count(id)&&connected(p->group())&&condition(id)>.01f&&
    (!fluids.enabled||!m||!m->cylinders||fluids.available(id,0)>0);
  },litres>0);
  differentialWeights.clear();
  if(plan.transmission.differential){
   float sum=0,weak=1.e30f;
   int n=0;
   for(auto& p:plan.parts)if(isWheel(p.k)&&drive(p)&&!broken.count(p.id)){
    float load=max(0.f,wheels[p.id].load);
    weak=min(weak,load);sum+=load;n++;
   }
   if(n&&sum>1){
    for(auto& p:plan.parts)if(isWheel(p.k)&&drive(p)){
     float load=max(0.f,wheels[p.id].load);
     float bias=load*n/sum;
     float mode=plan.transmission.differential;
     differentialWeights[p.id]=mode==1?min(1.f,weak*n/sum):mode==2?(.5f+.5f*bias):bias;
    }
   }
  }
  float kw=power(),v=abs(speed);
  float lock=.545f/(1+.054f*v)+.19f*sat(1-v/12);
  if(count(TruckTire))lock=min(lock,atanf(4.5f*5.6f/max(1.f,v*v)));
  float goal=c.turn*lock;
  if(drift()){
   lock=.985f-.62f*sat((v-4)/21);
   float counter=assist?(-angle*DEG2RAD*.84f-b->getAngularVelocity().y()*.216f)*sat(speed*.18f):0;
   goal=clamp(lock*c.turn+counter,-1.03f,1.03f);
  }
  steer=approach(steer,goal,dt*(drift()?5.5f:c.turn?3.16f:4.6f));
  if(abs(speed)>1.2f&&speed*c.gas<0){c.brake=max(c.brake,abs(c.gas));c.gas=0;}
  // Stage B logic: sensors at the start of the step, then evaluate once.
  // Only the positive gas channel is scaled (multiplication only, so a
  // zero request can never create gas); boost/rotors/joints/brake/reverse
  // are untouched. Consumption below is from the actual thrust.
  // Speed snapshots come from the owner's section (links[owner.group()]),
  // i.e. the body the SpeedSensor is mounted on; no owner/part -> zero
  // (the executor reports OwnerLost/ObservedMissing separately).
  {
   int grp=0;
   if(logic.ownerId)if(const Part* op=plan.find(logic.ownerId))grp=op->group();
   auto li=links.find(grp);
   if(li!=links.end()&&li->second.body){
    V vel0=li->second.body->getLinearVelocity();
    logic.speedLong=vel0.dot(base(grp).getBasis()*-Z);
    logic.speedFull=vel0.length();
   }else{logic.speedLong=0;logic.speedFull=0;}
  }
  logic.driverGas=max(0.f,c.gas);
  logic.evaluate(dt);
  if(c.gas>0)c.gas*=logic.positiveGasScale();
  logic.sentGas=max(0.f,c.gas);
  float input=(1-c.brake)*c.gas;
  float thrust=input*transmission(v,abs(input),dt)/max(driveCount,1);
  if(speed<-12&&input<0)thrust=0;
  windForces();
  braking=c.brake>.09f||c.hand>.09f;
  float used=abs(thrust*driveCount)*max(v,2.f)/(1000.f*plan.transmission.efficiency);
  int activeRams=0;
  for(auto& a:plan.parts)if(a.k==Ram&&!broken.count(a.id)&&connected(a.id)&&abs(c.lift)>.01f)activeRams++;
  if(hydraulics.enabled){
   float shaft=0;
   if(const Part* p=plan.find(hydraulics.pump))if(auto m=motor(*p))
    shaft=supplied(*m)/(m->forgeId?1:max(1,count(p->k)));
   hydraulics.step(dt,shaft,activeRams,plan,[this](int id){
    const Part* p=plan.find(id);
    return p&&connected(p->group())?condition(id):0.f;
   });
  }
  if(pneumatics.enabled){
   float shaft=0;
   if(const Part* p=plan.find(pneumatics.compressor))if(auto m=motor(*p))
    shaft=supplied(*m)/(m->forgeId?1:max(1,count(p->k)));
   pneumatics.step(dt,shaft,activeRams,plan,[this](int id){
    const Part* p=plan.find(id);
    return p&&connected(p->group())?condition(id):0.f;
   });
  }
  for(auto& a:plan.parts){
   if(a.detached)continue;
   if(isWheel(a.k)&&!broken.count(a.id)){
    if(connected(a.group()))tire(a,c,dt,thrust);
    else {Controls idle;idle.brake=a.group()==targetGroup;tire(a,idle,dt,0);}
   }
   if(!joint(a.k)||coupling(a.k)||!connected(a.id)||broken.count(a.id))continue;
   auto m=links[a.id].motor;
   float dir=a.k==Rotor?c.slew:a.k==Hinge?c.tilt:c.lift;
   if(a.mode==1)dir=-dir;
   if(a.mode==2)dir=1;
   if(plan.walker&&a.k==Hinge&&kw>0){
    auto* hinge=static_cast<btHingeConstraint*>(m);
    float phase=clock*4.f+(a.p.x()>0?PI:0)+(a.p.z()>0?PI:0);
    float target=.62f*sinf(phase)*abs(c.gas);
    float velocity=clamp((target-hinge->getHingeAngle())*5.f,-3.f,3.f);
    hinge->enableAngularMotor(true,velocity,dt*18000.f);
    used+=abs(velocity)*2.f;
    continue;
   }
   if(!kw)dir=0;
   if(a.k!=Ram||(!hydraulics.enabled&&!pneumatics.enabled))used+=abs(dir)*6;
   if(a.k==Ram){
    auto* slider=static_cast<btSliderConstraint*>(m);
    if(pneumatics.enabled){
     slider->setMaxLinMotorForce(pneumatics.force(a.id));
     slider->setTargetLinMotorVelocity(dir*pneumatics.velocity(a.id,activeRams));
    }else if(hydraulics.enabled){
     slider->setMaxLinMotorForce(hydraulics.force(a.id));
     slider->setTargetLinMotorVelocity(dir*hydraulics.velocity(a.id,activeRams));
    }else slider->setTargetLinMotorVelocity(dir*.9f);
   }
   else static_cast<btHingeConstraint*>(m)->enableAngularMotor(true,dir*(a.k==Hinge?.85f:1.55f),dt*(a.k==Hinge&&links.at(a.id).dumpBed?75000:18000));
  }
  used+=flight(c,dt)+waterPowerKW+(pneumatics.enabled?pneumatics.usedKW:hydraulics.usedKW);
  float fuelBefore=litres;
  if(electrical.enabled){
   map<int,float> demand;
   float electricKW=electricPower();
   float electricUsed=kw>0?used*electricKW/kw:0;
   for(auto& load:electrical.loads){
    const Part* p=plan.find(load.id);
    if(p&&electricKW>0)demand[load.id]=electricUsed*electrical.available(load.id)/electricKW;
   }
   electrical.finish(dt,demand,litres>0,[this](int id){return !broken.count(id);});
   energy=electrical.totalCharge();
   float share=kw>0?electricKW/kw:0;
   litres=max(0.f,litres-dt*(used*(1-share)/10200+electrical.generatedKW/10200+((kw>electricKW)?.00034f:0)));
  }else if(kw){
   float share=electricPower()/kw;
   energy=max(0.f,energy-dt*used*share/3300);
   litres=max(0.f,litres-dt*(used*(1-share)/10200+((kw>electricPower())?.00034f:0)));
  }
  if(electrical.enabled||fluids.enabled||plan.thermal.enabled){
   float electricKW=electrical.enabled?electricPower():0;
   float electricUsed=kw>0?used*electricKW/kw:0;
   float mechanicalKW=max(0.f,used-electricUsed);
   float combustionRating=0;
   for(auto& d:drives)if(d.spec.cylinders)combustionRating+=d.spec.kw;
   for(auto& part:plan.parts)if(auto m=motor(part)){
    float waste=0;
    if(m->cylinders){
     float shaft=combustionRating>0?mechanicalKW*m->kw/combustionRating:0;
     if(electrical.sourceUsed.count(part.id))shaft+=electrical.sourceUsed.at(part.id);
     waste=shaft*(1.f/.30f-1.f);
    }else{
     float shaft=electrical.enabled?electricUsed*electrical.available(part.id)/max(1.f,electricKW):0;
     waste=shaft*(1.f/.92f-1.f);
    }
    float ambient=space->climate.temperatureC;
    float& temp=motorTemperature.try_emplace(part.id,ambient).first->second;
    float cooling=!plan.thermal.enabled&&fluids.enabled&&m->cylinders&&fluids.available(part.id,1)>0?4.f:1.f;
    // Let an initially warmer motor cool below its initial temperature in winter.
    temp=MotorHeat::advance(temp,ambient,part.mass(),waste,dt,m->cylinders!=0,cooling);
   }
   if(plan.thermal.enabled){
    float ambient=space->climate.temperatureC;
    thermal.step(dt,ambient,abs(speed),kw>0,plan,fluids,motorTemperature,[this](int id){
     const Part* p=plan.find(id);
     return p&&connected(p->group())?condition(id):0.f;
    });
    localHeat.step(dt,ambient,motorTemperature,[this](int id){return !broken.count(id);});
    for(auto& [id,node]:localHeat.nodes)soft.at(id).thermalResponse=node.remaining;
   }
  }
  if(fluids.enabled){
   float requested=max(0.f,fuelBefore-litres),rating=0;
   for(auto& p:plan.parts)if(auto m=motor(p))
    if(m->cylinders&&fluids.available(p.id,0)>0)rating+=m->kw;
   if(rating>0)for(auto& p:plan.parts)if(auto m=motor(p))
    if(m->cylinders)fluids.takeFuel(p.id,requested*m->kw/rating);
   litres=fluids.fuelTotal();
  }

  interpolated=false;blend=1;
  for(auto& [id,g]:links){
   g.previous=base(id);g.velocity=g.body->getLinearVelocity();g.omega=g.body->getAngularVelocity();
  }
  if(pull.id&&!bench.running)applyPull(dt);
  beforeCenter=origin();
  for(auto& [id,l]:pads)l.predict(dt);
  for(auto& [id,f]:frames)if(f.vertical&&f.enabled){
   auto& g=links.at(id);
   if(g.retired)continue;
   bool nodal=f.useNodesOnFloor(g.body,g.previous);
   if(nodal==f.onFloor)continue;
   f.onFloor=nodal;
   g.body->setIgnoreCollisionCheck(ground,nodal);
   broad.getOverlappingPairCache()->cleanProxyFromPairs(g.body->getBroadphaseHandle(),&dispatcher);
  }
  if(sled)sledVelocity=sled->getLinearVelocity().z();
 }
 void readContacts(float dt){
  for(auto& [id,g]:links){
   auto& f=frames.at(id);
   if(g.retired){
    // Leave the last section's camera reference on a real piece of debris.
    // There is no invisible carrier taking contacts or applying forces.
    auto [center,velocity]=wreckMotion(id);
    auto transform=g.body->getWorldTransform();
    transform.setOrigin(center+g.focusOffset);
    g.body->setWorldTransform(transform);
    g.body->setLinearVelocity(velocity);
    g.hit={};continue;
   }
   if(!f.enabled)continue;
   g.hit=f.advance(g.body,base(id),g.com,props,dt);
   if(g.hit.impulse>0)world.updateSingleAabb(g.body);
  }
  for(auto& [id,l]:pads)l.measure();
  damageStep(links[0].velocity,dt);
 }
 void endStep(float dt){
  auto& main=links.at(0);auto b=main.body;
  V previous=main.previous.getOrigin(),previousCenter=beforeCenter,vel=main.velocity;
  deformStep(dt);
  scoreDrift(dt);
  if(bench.running)measure(vel);
  if(plan.zone==1&&!airborneDesign&&count(Seat))
   sprint.tick(previous,base().getOrigin(),-vel.z(),-b->getLinearVelocity().z(),dt);
  if(plan.zone==5)race.tick(base().getOrigin(),dt);
  if(gatesHit<size(gates)){
   V old=previousCenter-gates[gatesHit],now=origin()-gates[gatesHit];
   if(old.z()>0&&now.z()<=0){
    V crossing=old.lerp(now,old.z()/(old.z()-now.z()));
    if(crossing.length2()<13.f*13.f)gatesHit++;
   }
  }
 }
};
