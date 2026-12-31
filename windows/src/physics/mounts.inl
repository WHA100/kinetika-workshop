// The deformed hull is rebuilt on fracture. Resolve any initial overlap
// of that new hull with a rigid obstacle before the first Bullet step.
// Do not change velocity or the allowed relative motion of fragments.
void seatDebris(Body* b){
 struct Depth:btCollisionWorld::ContactResultCallback{
  Body* body;
  float depth=.001f;
  V n=O;
  explicit Depth(Body* b):body(b){m_collisionFilterMask=32;}
  btScalar addSingleResult(btManifoldPoint& hit,const btCollisionObjectWrapper* a,int,int,const btCollisionObjectWrapper*,int,int)override{
   if(-hit.getDistance()>depth){
    depth=-hit.getDistance();n=hit.m_normalWorldOnB;
    if(a->getCollisionObject()!=body)n=-n;
   }
   return 0;
  }
 };
 Depth d(b);world.contactTest(b,d);
 if(d.depth>.001f){
  b->translate(d.n*min(.42f,d.depth-.001f));
  b->setInterpolationWorldTransform(b->getWorldTransform());world.updateSingleAabb(b);
 }
}
// Equivalent work to tear an attachment, relative to 325 J/kg.
// Support structure can carry the rest of the vehicle through local dents,
// but the failure of the last primary shell also releases its attachments.
static bool primaryShell(int k){
 switch(k){
  case Frame:case RaceFrame:case DriftFrame:case Mono:case RodFrame:case DesertFrame:
  case TruckFrame:case Deck:case IonFrame:case Bastion:case Anchor:
  case Swift:case Skylance:case Kite:case Condor:case Tipper:case Citadel:return true;
  default:return false;
 }
}
float mountStrength(int k)const{
 if(isWheel(k))return k==DesertWheel?.80f:.88f;
 if(motor(k))return 2.45f;
 switch(k){
  case Lights:case TailLamp:case Beacon:case Fender:case Splitter:return .32f;
  case Spoiler:case RodGrille:case IonWing:case IonTail:return .49f;
  case Bumper:case Spring:case Rack:case Strut:case Block:return .68f;
  case VelaGlass:case Hood:case Panel:case LongTravel:return 1.16f;
  case VelaNose:case VelaTail:case DesertPanels:case DesertRear:return 2.15f;
  case Roof:case VelaDoors:case Cargo:case Rocket:case Crate:return 1.95f;
  case Cap:case Outrigger:case VaneFin:case Fin:case Airbrake:return .42f;
  case Duct:case Jet:case MicroJet:case Lift:case HeavyLift:case Fan:case Thruster:case Pusher:return .70f;
  case MainRotor:case TailRotor:case TailBoom:return .62f;
  case Treads:return 1.1f;
  case Bore:return 1.4f;
  case Citadel:return 2.45f;
  case SweepL:case SweepR:case Wing:case LongWing:case Stabilizer:case Canard:case Flaps:return .81f;
  case Bell:return .98f;
  case Stage:return 1.72f;
  case Stack:case SideRail:case Mudguards:case Bracket:case Fork:return .55f;
  case Truss:case Beam:case Bogie:case Freight:case Cistern:return 1.10f;
  case TruckCab:return 2.16f;
  case TruckFrame:case Deck:return 4.65f;
  case Frame:case RaceFrame:case RodFrame:case DesertFrame:case IonFrame:case DriftFrame:case Mono:return 3.65f;
  case Bastion:return 4.12f;
  case Swift:case Skylance:case Kite:case Condor:return 2.74f;
  case Tipper:return 2.62f;
  case Anchor:return 4.7f;
  case Armor:case Ballast:return 2.85f;
  case Hinge:case Rotor:case Ram:case Hitch:case Drawbar:return 2.35f;
  case Tank:case Battery:case BoostTank:case PackXL:case TankXL:return 2.06f;
  case Seat:case Dash:case Gyro:return 1.65f;
  case Cage:case DesertCage:case RodCab:return 2.65f;
  case Honeycomb:case Crumple:case Tubes:return 3.28f;
  case Guard:return 2.47f;
  case Cushion:return 1.45f;
  default:return 1.26f*sqrtf(SoftBody::material(k));
 }
}
// Cut through the deformed lattice, with independent mass and momentum.
// A loose component can fracture in a second impact without charging its
// former carrier for a second copy of the component's mass.
void tear(const Part& p,SoftBody& skin,T t,Cut cut,Body* loose=nullptr){
 auto& frame=frames.at(p.group());auto& g=links.at(p.group());
 auto& pieces=fragments[p.id];
 pieceSteps=3;
 lastHull.erase(p.id);
 Body* parent=loose?loose:g.body;
 V bulk=parent->getLinearVelocity();
 V omega=parent->getAngularVelocity();
 if(!loose&&isWheel(p.k))omega-=t.getBasis()*X*(bulk.dot(t.getBasis()*-Z)/max(.09f,p.size().y()*.5f));
 float kg=p.mass()/cut.count();
 V momentum=O;
 V dim=p.size();
 for(int i=0;i<cut.count();i++){
  V local=cut.original(cut.middle(i))*dim;
  V center=local+skin.displacement(local);
  auto* hull=make<btConvexHullShape>();
  for(int x=-1;x<=1;x++)for(int y=-1;y<=1;y++)for(int z=-1;z<=1;z++){
   V point=cut.original(cut.middle(i)+cut.size()*V(x,y,z)*.47f)*dim;
   hull->addPoint(point+skin.displacement(point)-center,false);
  }
  hull->setMargin(.005f);hull->recalcLocalAabb();
  auto* b=create(hull,kg,t*pos(center),64);
  seatDebris(b);
  pieces.push_back({center,b});looseContacts[b]={p.id,i};
  V rel=t*center-parent->getCenterOfMassPosition();
  V velocity=bulk+omega.cross(rel);
  V change=O;
  if(frame.enabled&&!loose)change=frame.bind(p.local()*local).at([&](int j){return frame.nodes[j].v;});
  V slip=base(p.group()).getBasis()*change;
  // A torn sheet releases bending energy along its deformed surface.
  V flex=t.getBasis()*(center-local);
  V radius=t.getBasis()*local;
  slip+=radius*min(6.f,flex.length()*13.f+skin.strain*8);
  if(slip.length2()>196.f)slip*=14.f/slip.length();
  b->setLinearVelocity(velocity+slip);
  b->setAngularVelocity(omega+radius.cross(slip)/max(.14f,radius.length2()));
  b->setCcdMotionThreshold(.07f);b->setCcdSweptSphereRadius(.044f);
  momentum+=(velocity+slip-bulk)*kg;
 }
 for(auto& beam:skin.beams)if(!beam.snapped&&cut.cell(skin.nodes[beam.a].start/dim)!=cut.cell(skin.nodes[beam.b].start/dim)){
  beam.snapped=true;skin.fractures++;
 }
 broken[p.id]=pieces[0].body;
 wear[p.id]=1;
 // The fracture speeds are relative speeds. Subtract the same bulk
 // impulse from both sides of a massive release to conserve momentum
 // without launching the small remaining structure in reverse.
 if(loose){
  for(auto& piece:pieces)piece.body->setLinearVelocity(piece.body->getLinearVelocity()-momentum/p.mass());
  looseContacts.erase(loose);world.removeRigidBody(loose);
 }else if(frame.vertical||p.mass()>.30f*g.mass){
  V recoil=momentum/g.mass;
  for(auto& piece:pieces)piece.body->setLinearVelocity(piece.body->getLinearVelocity()-recoil);
  if(!g.body->isStaticObject())g.body->setLinearVelocity(g.body->getLinearVelocity()-recoil);
  g.mass-=p.mass();
 }else{
  g.mass-=p.mass();
  if(!g.body->isStaticObject())g.body->setLinearVelocity(g.body->getLinearVelocity()-momentum/g.mass);
 }
 shock=1;
}
// Wheels can fall off intact and roll until the rim fractures.
// Other lightly loaded attachments are also free to tear off in one piece.
float shatterThreshold(int k)const{
 if(isWheel(k))return k==RailWheel?3.55f:2.17f;
 if(primaryShell(k)||joint(k)||k==VelaGlass||k==MainRotor||k==TailRotor||k==Tipper)return mountStrength(k);
 return max(.68f,mountStrength(k));
}
pair<V,V> wreckMotion(int id)const{
 V center=O,velocity=O;float mass=0;
 for(auto& p:plan.parts)if(p.group()==id&&broken.count(p.id)){
  auto add=[&](Body* b){
   float m=1.f/b->getInvMass();mass+=m;
   center+=b->getCenterOfMassPosition()*m;
   velocity+=b->getLinearVelocity()*m;
  };
  if(fragments.count(p.id))for(auto& frag:fragments.at(p.id))add(frag.body);
  else add(broken.at(p.id));
 }
 return {center/max(mass,.0001f),velocity/max(mass,.0001f)};
}
void retireGroup(int group){
 auto& g=links.at(group);
 for(auto& [key,link]:links)if(link.motor&&(key==group||link.parent==group))severJoint(key);
 for(auto& [id,pad]:pads)if(plan.find(id)->group()==group)releasePins(pad);
 g.retired=true;g.mass=0;g.hit={};
 g.focusOffset=g.body->getCenterOfMassPosition()-wreckMotion(group).first;
 if(g.focusOffset.length2()>25)g.focusOffset=O;
 world.removeRigidBody(g.body);
 g.body->setMassProps(0,O);g.body->updateInertiaTensor();
}
void releaseAxle(const Part& p){
 auto& w=wheels.at(p.id);
 w.load=0;links.at(p.group()).axles--;driveCount-=drive(p);
}
bool updateMount(Part& p,SoftBody& skin,bool unsupported=false){
 auto& frame=frames.at(p.group());auto& g=links.at(p.group());int id=p.id;
 float dose=loadDose[id],local=frame.enabled?frame.damage(p.p):0.f;
 float load=dose*(.83f+.72f*local);
 if(motor(p.k)||booster(p.k)||p.k==Stage||p.k==PackXL||p.k==Battery||p.k==Tank||p.k==TankXL)
  wear[id]=max(wear[id],sat((load-.32f)*.61f));
 if(isWheel(p.k))wear[id]=max(wear[id],sat(load*.83f));
 float strength=mountStrength(p.k);
 if(!unsupported&&load<strength)return false;
 T t=surfacePose(p);
 if(joint(p.k)&&!p.detached)severJoint(id);
 btCollisionShape* shape=nullptr;
 if(p.k==Tipper){
  for(auto& wall:beds.at(id))g.shape->removeChildShape(wall.shape);
 }else{
  shape=child.at(id);g.shape->removeChildShape(shape);
 }
 bool last=!g.shape->getNumChildShapes();
 if(isWheel(p.k))releaseAxle(p);
 bool split=load>=shatterThreshold(p.k)||p.k==Tipper||joint(p.k)||skin.fractures>=46;
 if(split){
  tear(p,skin,t,Cut::layout(p.k));
  if(last)retireGroup(p.group());
  return true;
 }
 V axis=t.getBasis()*X;
 V spin=g.body->getAngularVelocity();
 if(isWheel(p.k)){
  auto& w=wheels.at(id);
  V half=p.size()*.495f;
  shape=make<btCylinderShapeX>(half);
  // A wheel is normally carried by the frame's wall contacts. Its full
  // cylinder can cross a wall in the tick in which the mount tears.
  // Sweep from the previous carrier pose and hand the new body to Bullet
  // at first contact, preserving its velocity for the restitution solve.
  T previous=g.previous*base(p.group()).inverse()*t;
  V a=previous.getOrigin(),b=t.getOrigin();
  if((b-a).length2()>1.e-6f){
   btCollisionWorld::ClosestConvexResultCallback hit(a,b);
   hit.m_collisionFilterMask=32;
   world.convexSweepTest(static_cast<btConvexShape*>(shape),previous,t,hit);
   if(hit.hasHit()&&hit.m_hitNormalWorld.dot(b-a)<0){
    V n=hit.m_hitNormalWorld;
    t.getOrigin()+=n*max(0.f,(a.lerp(b,hit.m_closestHitFraction)-b).dot(n)-.001f);
   }
  }
  V forward=t.getBasis()*quatRotate(Q(X,-w.spin),-Z);
  V v=g.body->getVelocityInLocalPoint(t.getOrigin()-g.body->getCenterOfMassPosition());
  spin-=axis*(v.dot(forward)/half.y());

 }else{
  // Preserve the actual folded shape. Rebase the local grid around its
  // displaced centre before constructing the free body's collision hull.
  V offset=O;for(auto& n:skin.nodes)offset+=n.bend;
  offset/=SoftBody::N;
  t*=pos(offset);
  for(auto& n:skin.nodes)n.bend-=offset;
  lastHull.erase(id);
 }
 V rel=t.getOrigin()-g.body->getCenterOfMassPosition();
 V v=g.body->getVelocityInLocalPoint(rel);
 V flex=O;
 if(frame.enabled)flex=frame.bind(p.p).at([&](int i){return frame.nodes[i].v;});
 V slip=base(p.group()).getBasis()*flex;
 // Stored strain at a failing suspension joint unloads along the axle.
 if(isWheel(p.k))slip+=axis*copysignf(sqrtf(15.f*load),p.p.x());
 if(slip.length2()>100)slip*=10.f/slip.length();
 auto* b=create(shape,p.mass(),t,64);
 seatDebris(b);
 b->setLinearVelocity(v+slip);
 b->setAngularVelocity(spin+rel.cross(slip)/max(.3f,rel.length2()));
 b->setCcdMotionThreshold(.08f);
 b->setCcdSweptSphereRadius(min(.10f,p.size()[p.size().minAxis()]*.33f));
 if(isWheel(p.k)){b->setFriction(.87);b->setRollingFriction(.024);b->setRestitution(.26);}
 broken[id]=b;looseContacts[b]={id,-1};wear[id]=1;
 bool heavy=last||frame.vertical||p.mass()>.30f*g.mass;
 V recoil=(v+slip-g.body->getLinearVelocity())*(p.mass()/(heavy?g.mass:g.mass-p.mass()));
 if(heavy)b->setLinearVelocity(v+slip-recoil);
 g.mass-=p.mass();
 if(!g.body->isStaticObject())g.body->setLinearVelocity(g.body->getLinearVelocity()-recoil);
 if(last)retireGroup(p.group());
 shock=1;
 return true;
}

// Maintain each separated piece's contact hull as its own remaining
// springs flex. Rigid translation and rotation never require a rebuild.
// Revisit neighbours for two more ticks as newly split pieces come
// out of the release filter. Stable shapes use Bullet alone thereafter.
int pieceSteps=0;
void refreshPieces(const Part& p,const SoftBody& skin){
 auto [it,initial]=lastHull.try_emplace(p.id);
 auto& prior=it->second;
 if(!initial){
  bool moved=false;
  for(int i=0;i<SoftBody::N;i++)if((skin.nodes[i].point()-prior[i]).length2()>.0004f){moved=true;break;}
  if(!moved)return;
 }
 for(int i=0;i<SoftBody::N;i++)prior[i]=skin.nodes[i].point();
 if(initial)return;
 auto cut=Cut::layout(p.k);
 auto& pieces=fragments.at(p.id);
 for(int i=0;i<cut.count();i++){
  auto& piece=pieces[i];auto b=piece.body;
  auto* hull=static_cast<btConvexHullShape*>(b->getCollisionShape());
  int index=0;float delta=0;V updated[27];
  for(int x=-1;x<=1;x++)for(int y=-1;y<=1;y++)for(int z=-1;z<=1;z++){
   V point=cut.original(cut.middle(i)+cut.size()*V(x,y,z)*.47f)*skin.dim;
   updated[index]=point+skin.displacement(point)-piece.center;
   delta=max(delta,(updated[index]-hull->getUnscaledPoints()[index]).length2());index++;
  }
  // Don't discard the other pieces' persistent contacts when only
  // one corner of a torn panel moved. Compare against the actual hull
  // so small updates accumulate to the same 8 mm tolerance as reshape.
  if(delta<.000064f)continue;
  pieceSteps=3;
  copy_n(updated,index,hull->getUnscaledPoints());
  hull->recalcLocalAabb();
  V inertia;float mass=1.f/b->getInvMass();hull->calculateLocalInertia(mass,inertia);
  b->setMassProps(mass,inertia);b->updateInertiaTensor();
  world.updateSingleAabb(b);
  broad.getOverlappingPairCache()->cleanProxyFromPairs(b->getBroadphaseHandle(),&dispatcher);
 }
}
