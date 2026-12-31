// Refresh the contact surface only when its nodal envelope has changed.
// A dump bed keeps four open walls. Tyres feed the ray suspension directly.

map<int,array<V,SoftBody::N>> lastHull;
map<int,float> loadDose;
bool reshape(Part& p,SoftBody& skin){
 // Keep the constituent contact boxes, including gaps and recesses,
 // while the mount accumulates damage in the existing structural solver.
 if(Procedural::compoundProfile(p.k))return false;
 bool loose=broken.count(p.id);
 if(skin.wheel){
  if(!frames.at(p.group()).active||loose)return false;
  auto& g=links.at(p.group());
  auto& w=wheels.at(p.id);
  for(int j=0;j<g.shape->getNumChildShapes();j++)if(g.shape->getChildShape(j)==child.at(p.id)){
   T target=pos(p.p-g.com,p.q)*pos(w.offset,Q(Y,w.toe)*Q(Z,w.camber));
   if((target.getOrigin()-g.shape->getChildTransform(j).getOrigin()).length2()<.000064f)return false;
   g.shape->updateChildTransform(j,target,false);
   return true;
  }
  return false;
 }
 auto old=lastHull.find(p.id);
 if(old==lastHull.end()&&skin.deflection<.012f)return false;
 auto& prior=lastHull[p.id];
 float delta=0;
 if(old!=lastHull.end()){
  for(int i=0;i<SoftBody::N;i++)delta=max(delta,(skin.nodes[i].point()-prior[i]).length2());
  if(delta<.000064f)return false;
 }
 for(int i=0;i<SoftBody::N;i++)prior[i]=skin.nodes[i].point();
 auto& g=links.at(p.group());
 auto update=[&](btCollisionShape*& shape,V center,const vector<V>& points){
  if(!loose)g.shape->removeChildShape(shape);
  auto hull=shape->getShapeType()==CONVEX_HULL_SHAPE_PROXYTYPE?static_cast<btConvexHullShape*>(shape):make<btConvexHullShape>();
  if(!hull->getNumPoints())for(auto& n:points)hull->addPoint(n,false);
  else copy(points.begin(),points.end(),hull->getUnscaledPoints());
  hull->setUserIndex(p.id);hull->setMargin(generatedSection(p.k)?.002f:.005f);hull->recalcLocalAabb();
  shape=hull;
  if(loose){
   auto* b=broken.at(p.id);b->setCollisionShape(hull);
   world.updateSingleAabb(b);broad.getOverlappingPairCache()->cleanProxyFromPairs(b->getBroadphaseHandle(),&dispatcher);
  }else g.shape->addChildShape(pos(p.p-g.com,p.q)*pos(center),hull);
  hulls[p.id]=hull;
 };
 vector<V> points;points.reserve(SoftBody::N);
 if(p.k==Tipper){
  for(auto& wall:beds.at(p.id)){
   points.clear();
   for(int x:{-1,1})for(int y:{-1,1})for(int z=-1;z<=1;z++){
    V corner=wall.size*V(.5f*x,.5f*y,.5f*z);
    points.push_back(corner+skin.displacement(wall.center+corner));
   }
   update(wall.shape,wall.center,points);
  }
 }else{
  if(generatedSection(p.k)){
   points=Procedural::sectionHull(p,SoftBody::NZ);
   for(auto& point:points)point+=skin.displacement(point);
  }else for(auto& n:skin.nodes)points.push_back(n.point()*.988f);
  update(child.at(p.id),O,points);
 }
 return !loose;
}
// An absorber acts along its local Z axis. Only contacts on the block or its
// end plate soften. Tangential impacts, remote panels and a spent core stay rigid.
const Part* protection(int group,V point,V n){
 const Part* best=nullptr;float closest=.425f;
 for(int id:absorbers){
  Part& a=*plan.find(id);
  if(a.group()!=group||condition(id)<.055f)continue;
  T inv=pose(a).inverse();
  V local=inv*point,normal=inv.getBasis()*n;
  if(abs(normal.z())<.68f||normal.z()*local.z()>.025f)continue;
  V gap=local.absolute()-a.size()*.5f;gap.setMax(O);
  if(gap.length()<closest){best=&a;closest=gap.length();}
 }
 return best;
}
// Do not inject a large artificial impulse where two newly separated
// convex hulls start inside each other. After the first clear tick,
// the same pair can collide again, including debris rebounding off a wall.
bool releasePair(const btCollisionObject* a,const btCollisionObject* b)const{
 auto fresh=[&](auto body){auto i=released.find(body);return i!=released.end()&&tick-i->second<=2;};
 return fresh(a)||fresh(b)||overlapAtRelease.count(minmax(a,b));
}
bool overlapOnRelease(btPersistentManifold* m){
 if(!m->getNumContacts()||released.empty())return false;
 auto a=m->getBody0(),b=m->getBody1();
 if(!a->getBroadphaseHandle()||!b->getBroadphaseHandle())return false;
 int ga=a->getBroadphaseHandle()->m_collisionFilterGroup,gb=b->getBroadphaseHandle()->m_collisionFilterGroup;
 if(!((ga==64&&(gb&(2|64|targetCategory)))||(gb==64&&(ga&(2|targetCategory)))))return false;
 if(!releasePair(a,b))return false;
 auto key=minmax(a,b);
 overlapAtRelease[key]=tick;
 return true;
}
void prepareContacts(){
 erase_if(overlapAtRelease,[&](auto& entry){return entry.second+1<tick;});
 for(int i=0;i<dispatcher.getNumManifolds();i++){
  auto m=dispatcher.getManifoldByIndexInternal(i);
  if(owner(m->getBody0())!=this&&owner(m->getBody1())!=this)continue;
  if(overlapOnRelease(m)){m->clearManifold();continue;}
  for(auto& [id,g]:links){
   bool first=m->getBody0()==g.body;
   if(!first&&m->getBody1()!=g.body)continue;
   int count=m->getNumContacts();
   for(int j=0;j<count;j++){
    auto& p=m->getContactPoint(j);
    p.m_contactPointFlags&=~BT_CONTACT_FLAG_CONTACT_STIFFNESS_DAMPING;
    auto a=protection(id,first?p.getPositionWorldOnA():p.getPositionWorldOnB(),
                     first?p.m_normalWorldOnB:-p.m_normalWorldOnB);
    if(!a){
     int slot=first?p.m_index0:p.m_index1;
     if(slot<0||slot>=g.shape->getNumChildShapes())continue;
     int key=g.shape->getChildShape(slot)->getUserIndex();
     auto skin=soft.find(key);if(skin==soft.end())continue;
     auto& s=skin->second;
     // Series stiffness of the contact cell and its attachment. Remaining
     // travel falls as the lattice compresses, then the mount bottoms out.
     float crush=sat((s.deflection-p.getDistance())/max(.10f,s.dim.length()*.15f));
     float k=12.8e6f*s.effectiveStiffness()*(1.f+crush*crush*3.f);
     p.m_contactPointFlags|=BT_CONTACT_FLAG_CONTACT_STIFFNESS_DAMPING;
     p.m_combinedContactStiffness1=k/count;
     p.m_combinedContactDamping1=1.49f*sqrtf(k*max(1.f,g.mass))/count;
     continue;
    }
    float stroke=a->size().z()*.62f;
    float compression=sat(-p.getDistance()/max(.06f,stroke));
    float stiff=(a->k==Tubes?2.16e6f:a->k==Honeycomb?1.24e6f:1.67e6f)*a->scale.x()*a->scale.y()/a->scale.z();
    // Distribute the effective spring and damper over the contact patch.
    stiff*=1+3.1f*powf(compression,5);
    p.m_contactPointFlags|=BT_CONTACT_FLAG_CONTACT_STIFFNESS_DAMPING;
    p.m_combinedContactStiffness1=stiff/count;
    p.m_combinedContactDamping1=1.18f*sqrtf(stiff*max(1.f,g.mass))/count;
    p.m_combinedRestitution=0;
   }
  }
 }
}
float permanent(int id)const{
 auto it=soft.find(id);if(it==soft.end())return 0;
 return it->second.plastic;
}
// Buckling of a thin sheet. When a compressed span loses its chord
// length, the excess material bows away from the straight line. The two
// adjacent folds have opposing normals. No buckle below the elastic range.
void buckle(SoftBody& s){
 V delta[SoftBody::N];fill_n(delta,SoftBody::N,O);
 auto row=[&](int i,int d,int j,float original,V normal){
  auto& n=s.nodes;
  float chord=(n[i+d].point()-n[i-d].point()).length()*.5f;
  float length=original*.91f;
  if(chord>=length)return;
  float bulge=sqrtf(length*length-chord*chord);
  delta[i]+=normal*min(.17f,bulge*.54f)*(j%2?1.f:-.68f);
 };
 for(int z=0;z<s.NZ;z++)for(int y=0;y<s.NY;y++)for(int x=0;x<s.NX;x++){
  int i=s.index(x,y,z);
  if(z>0&&z+1<s.NZ)row(i,s.NX*s.NY,z,s.dim.z()/(s.NZ-1),V(.28f*(x-2),.59f+.24f*y,0));
  if(x>0&&x+1<s.NX)row(i,1,x,s.dim.x()/(s.NX-1),V(0,.66f,.18f*(z-2)));
 }
 for(int i=0;i<s.N;i++)s.nodes[i].bend+=delta[i];
}
void mapFrame(Part& a,SoftBody& skin){
 auto& frame=frames.at(a.group());
 auto inv=btMatrix3x3(a.q).transpose();
 V local=inv*frame.shift(a.p);
 if(isWheel(a.k)){
  auto& w=wheels.at(a.id);
  w.offset=local;
  V side=inv*(frame.shift(a.p+X*.21f)-frame.shift(a.p-X*.21f));
  w.camber=clamp(side.y()*2.2f,-1.2f,1.2f);
  w.toe=clamp(-side.z()*2.2f,-.89f,.89f);
  skin.transmitted=side.length()*.55f;
 }else{
  float follow=rotorLift(a.k)||eProp(a.k)||a.k==TailRotor?0.f:motor(a.k)||a.k==Battery||a.k==Seat||a.k==Tank?.22f:1.f;
  skin.transmitted=0;
  T t=a.local();
  for(auto& n:skin.nodes)n.bend=local.lerp(inv*frame.shift(t*n.start),follow);
  if(skin.effectiveStiffness()<=1&&!absorber(a.k)&&follow==1)buckle(skin);
  for(auto& n:skin.nodes){
   skin.transmitted=max(skin.transmitted,(n.bend-local).length());
   skin.deflection=max(skin.deflection,(n.point()-n.start).length());
  }
 }
 skin.plastic=max(skin.plastic,skin.transmitted);
 skin.peak=max(skin.peak,skin.deflection);
}
#include "connections.inl"
#include "mounts.inl"
void damageStep(V before,float dt){
 struct Hit{float impulse=0;V at=O,n=O;float external=0;};
 map<int,Hit> contacts;
 float total=0;
 for(auto& [group,g]:links)if(g.hit.impulse>.0001f){
  auto& frameHit=g.hit;
  auto& h=contacts[group];float J=frameHit.impulse*g.mass;
  total+=J;h.impulse=J;h.at=frameHit.at*J;h.n=frameHit.j*g.mass;
  if(bench.running&&(frameHit.wall||(bench.drop()&&frames.at(group).onFloor)))bench.wallHit=true;
 }
 for(int i=0;i<dispatcher.getNumManifolds();i++){
  auto m=dispatcher.getManifoldByIndexInternal(i);
  if(owner(m->getBody0())!=this&&owner(m->getBody1())!=this)continue;
  if(bench.running&&m->getNumContacts()&&(m->getBody0()->getUserIndex2()>0||m->getBody1()->getUserIndex2()>0)
     &&(m->getBody0()->getUserIndex()==5||m->getBody1()->getUserIndex()==5)){
   for(int k=0;k<m->getNumContacts();k++)if(m->getContactPoint(k).getAppliedImpulse()>0)bench.wallHit=true;
  }
  // Catch secondary impacts of both intact loose parts and individual
  // shards. Only nodes on the struck side of a torn seam receive the pulse.
  for(bool first:{true,false}){
   auto* object=first?m->getBody0():m->getBody1();
   auto it=looseContacts.find(object);
   if(it==looseContacts.end())continue;
   auto [id,cell]=it->second;
   auto& part=*plan.find(id);auto& skin=soft.at(id);
   auto cut=Cut::layout(part.k);
   T inv=cell<0?object->getWorldTransform().inverse():fragments.at(id)[cell].transform().inverse();
   for(int j=0;j<m->getNumContacts();j++){
    auto& p=m->getContactPoint(j);
    float dv=p.getAppliedImpulse()*(cell<0?1:cut.count())/max(.10f,part.mass());
    if(dv<.3f)continue;
    V at=inv*(first?p.getPositionWorldOnA():p.getPositionWorldOnB());
    V n=inv.getBasis()*(first?p.m_normalWorldOnB:-p.m_normalWorldOnB);
    if(cell<0){
     skin.impulse(at,n*min(45.f,dv*3.75f),.45f);
     loadDose[id]+=max(0.f,dv-1.6f)*dv/360.f;
    }else{
     for(auto& node:skin.nodes)if(cut.cell(node.start/skin.dim)==cell){
      float d=(node.point()-at).length2();
      node.v+=n*(min(30.f,dv*2.7f)/(1+8*d));
     }
    }
   }
  }
  for(auto& [id,g]:links){
   auto b=g.body;bool first=m->getBody0()==b;
   if(!first&&m->getBody1()!=b)continue;

   for(int j=0;j<m->getNumContacts();j++){
    auto& p=m->getContactPoint(j);
    float J=p.getAppliedImpulse();total+=J;
    if(J<=0)continue;
    if(bench.running&&(first?m->getBody1():m->getBody0())->getUserIndex()==5)bench.wallHit=true;
    auto& hit=contacts[id];
    V n=first?p.m_normalWorldOnB:-p.m_normalWorldOnB;
    int slot=first?p.m_index0:p.m_index1;
    if(slot>=0&&slot<g.shape->getNumChildShapes()){
     int key=g.shape->getChildShape(slot)->getUserIndex();
     if(auto it=soft.find(key);it!=soft.end()){
      auto& body=it->second;auto& part=*plan.find(key);
      T inv=surfacePose(part).inverse();
      V at=inv*(first?p.getPositionWorldOnA():p.getPositionWorldOnB());
      float dv=J/max(.1f,body.mass*SoftBody::N);
      V arm=(first?p.getPositionWorldOnA():p.getPositionWorldOnB())-b->getCenterOfMassPosition();
      float speedInto=-n.dot(g.velocity+g.omega.cross(arm));
      if(speedInto>9.f&&J>.021f*g.mass){
       // A short, sharp strike can shear a wingtip, track or attachment
       // even when opposing contacts nearly cancel at the mass centre.
       float mass=max(.08f*g.mass,body.mass*SoftBody::N);
       loadDose[key]+=(speedInto-9.f)*J/(mass*1160.f);
      }
      body.impulse(at,inv.getBasis()*n*min(dv*1.65f,10.f+J/max(1.f,g.mass)),.26f);
     }
    }
    // Use the centre of pressure for the main impact, not an arbitrary corner.
    V at=first?p.getPositionWorldOnA():p.getPositionWorldOnB();
    auto& frame=frames.at(id);
    if(frame.enabled&&J>.38f*g.mass){
     T inv=base(id).inverse();
     frame.strike(inv*at,inv.getBasis()*n*(J/g.mass));
    }
    if(hit.impulse&&hit.n.dot(n)<.65f*hit.impulse){
     if(J<hit.impulse)continue;
     hit={};
    }
    hit.impulse+=J;hit.at+=at*J;hit.n+=n*J;
    auto other=first?m->getBody1():m->getBody0();
    if(!g.body->isStaticObject()&&other!=sled){
     if(auto* source=owner(other))for(auto& [otherId,peer]:source->links)if(peer.body==other)
      hit.external=max(hit.external,peer.velocity.dot(n));
    }
    if(sled&&other==sled){
     hit.external=max(0.f,n.z()*sledVelocity);
     if(bench.running)bench.wallHit=true;
    }
    if(bench.running&&bench.drop()&&other==ground)bench.wallHit=true;
   }
  }
 }
 // An attached elastic bumper acts through its pins. The nodal
 // collision is already solved by Bullet. Recover the transmitted part
 // of the impulse from the change in carrier momentum, once per section.
 for(auto& [key,pad]:pads){
  auto& p=*plan.find(key);int id=p.group();
  if(pad.torn||p.mode%2||pad.strain<.025f||!frames.at(id).enabled)continue;
  auto& g=links.at(id);
  V dv=g.body->getLinearVelocity()-g.velocity-world.getGravity()*dt;
  float j=dv.length();
  if(j<.65f||contacts[id].impulse>j*g.mass*.35f)continue;
  V n=dv/j;
  if(g.velocity.dot(n)>-2.f)continue;
  V at=base(id)*p.p;
  float J=j*g.mass;
  contacts[id]={J,at*J,n*J};total+=J;
  T inv=base(id).inverse();
  frames.at(id).strike(inv*at,inv.getBasis()*dv);
 }
 float dv=(links[0].body->getLinearVelocity()-before).length();
 if(sled)dv=abs(sled->getLinearVelocity().z()-sledVelocity);
 float avg=total/max(1.f,links[0].mass);
 shock=max(shock-dt*3,min(1.f,avg*.15f));
 accG=accG*.81f+.19f*dv/(9.81f*dt);peakG=max(accG,peakG);
 for(auto& [id,h]:contacts){
  auto& frame=frames.at(id);
  if(h.impulse<=0||h.n.length2()<1.e-10f)continue;
  h.at/=h.impulse;h.n.normalize();
  float delta=h.impulse/max(1.f,links[id].mass);
  if(delta<.3f)continue;
  float j=clamp(delta,0.f,60.f);
  impactKJ=max(impactKJ,.0005f*links[id].mass*j*j);
  auto& g=links.at(id);
  float closing=max(0.f,h.external-g.velocity.dot(h.n)-.5f*j);
  if(frame.enabled&&g.hit.impulse<.0001f){
   T inv=base(id).inverse();
   frame.compress(inv*h.at,inv.getBasis()*h.n,closing*j);
  }
  auto core=protection(id,h.at,h.n);
  float shield=core?condition(core->id):0.f;
  for(auto& p:plan.parts){
   if(p.k==Cushion||p.group()!=id||broken.count(p.id))continue;
   T inv=surfacePose(p).inverse();
   V pt=inv*h.at,normal=inv.getBasis()*h.n;
   V gap=pt.absolute()-p.size()*.5f;gap.setMax(O);
   {
    // Work done by the normal impulse per kg, apportioned to nearby mounts.
    // Use the pre-impact relative speed, including a moving impactor.
    float r=1.36f;
    loadDose[p.id]+=closing*j*expf(-gap.length2()/(r*r))/325.f;
    // A long cantilever also bends at the root when the fuselage
    // decelerates. Only the lever perpendicular to the impulse contributes.
    if(wing(p.k)||p.k==TailBoom||p.k==Stabilizer){
     V lever=inv.inverse().getOrigin()-g.body->getCenterOfMassPosition();
     float reach=min(4.f,lever.cross(h.n).length());
     loadDose[p.id]+=max(0.f,closing-2.f)*j*reach/448.f;
    }
   }
   float range=.35f+.035f*j;
   float local=j*expf(-gap.length2()/(range*range));
   if(!absorber(p.k)&&p.k!=Guard)local*=1-.38f*shield;
   // Longitudinal compression of the sacrificial block displaces its outer guard.
   float shift=0;
   if(core&&(p.k==Guard||p.k==Bumper)&&gap.length()<.13f)
    shift=core->size().z()*.45f*shield*sat((local-2.f)/22.f);
   if(&p==core)local=max(local,j*.95f);
   if(local<.22f)continue;
   auto& skin=soft.at(p.id);
   float radius=clamp(.24f+j*.047f,.24f,1.58f);
   float pulse=local*(absorber(p.k)?.96f:2.52f)/sqrtf(skin.effectiveStiffness());
   skin.impulse(pt,normal*min(77.f,pulse),radius);
   if(shift>0)for(auto& node:skin.nodes)node.v+=normal*(shift/dt*.8f);
   if(local>2.f)wear[p.id]=sat(wear[p.id]+(local-2.f)/(30*sqrtf(skin.effectiveStiffness())));
  }

 }
}
void deformStep(float dt){
 resolveJoints(dt);
 for(auto& [id,l]:pads){
  if(!l.torn&&l.work>=mountStrength(Cushion))tearPad(id,l);
 }

 for(auto& [id,g]:links){
  g.velocity=g.velocity-g.body->getLinearVelocity()+world.getGravity()*dt;
  g.omega-=g.body->getAngularVelocity();
 }
 vector<int> changed;bool detached=false;
 for(auto& a:plan.parts){
  if(a.k==Cushion)continue;
  auto& skin=soft.at(a.id);auto& g=links.at(a.group());

  V inertia=O;
  if(!broken.count(a.id)&&!g.body->isStaticObject()){
   auto t=surfacePose(a);
   V dv=g.velocity+g.omega.cross(t.getOrigin()-g.body->getCenterOfMassPosition());
   // Very large impulses are resolved locally by the patch above.
   if(dv.length2()>.36f)dv*=.6f/dv.length();
   inertia=t.getBasis().transpose()*dv;
  }
  skin.solve(dt,inertia);
  auto& frame=frames.at(a.group());
  if(!broken.count(a.id)){
   if(frame.enabled&&frame.active)mapFrame(a,skin);
   if(a.k==TailRotor&&count(TailBoom)&&available(TailBoom)<.01f)loadDose[a.id]+=1.2f;
   // Pulling a point or stretching it against another object can rip a
   // mount even without a single large impulse at a wall.
   if(pull.id==a.id&&pull.force>50.f)
    loadDose[a.id]+=dt*min(4.f,pull.force/(a.mass()*9.f+1.f))*sat(skin.deflection/.11f);
   if(skin.fractures>52&&skin.strain>.1f)
    loadDose[a.id]+=dt*min(4.f,skin.strain*6);
   if(loadDose[a.id]>0&&updateMount(a,skin)){detached=true;changed.push_back(a.group());}
  }else if(!fragments.count(a.id)&&loadDose[a.id]>=shatterThreshold(a.k)){
   tear(a,skin,pose(a),Cut::layout(a.k),broken.at(a.id));
  }
  if(broken.count(a.id)&&!skin.wheel){
   for(auto& n:skin.nodes)skin.deflection=max(skin.deflection,(n.point()-n.start).length());
   skin.plastic=max(skin.plastic,skin.transmitted);
  }

  if(skin.plastic>.002f){
   maxDent=max(maxDent,skin.peak);
   wear[a.id]=max(wear[a.id],sat(skin.plastic/(.16f+.28f*skin.dim.length())));
  }
  if(fragments.count(a.id))refreshPieces(a,skin);
  else if(reshape(a,skin))changed.push_back(a.group());
 }
 if(detached){
  for(auto& [id,g]:links){
   if(g.retired||!g.core||!broken.count(g.core))continue;
   // An assembly with several structural rails retains support until the
   // last rail has failed. No remaining seats or axles float in mid-air.
   bool supported=false;
   for(auto& p:plan.parts)if(p.group()==id&&primaryShell(p.k)&&!broken.count(p.id))supported=true;
   if(supported)continue;
   for(auto& p:plan.parts)if(p.group()==id&&p.k!=Cushion&&!broken.count(p.id))
    updateMount(p,soft.at(p.id),true);
  }
  for(auto& [id,f]:frames)if(f.enabled)f.distribute(plan,broken);
 }
 ruptures=structuralBreaks()+jointsLost();
 for(auto& [id,s]:soft)ruptures+=s.fractures;
 for(auto& [id,l]:pads)ruptures+=l.fractures;
 for(auto& [id,g]:links)if(find(changed.begin(),changed.end(),id)!=changed.end()){
  if(g.retired)continue;
  if(detached&&frames.at(id).vertical&&joints.empty()){
   // The centre of mass can move metres after a stage separates. Rebase
   // every surviving collider without changing its world transform.
   V center=O;
   for(auto& p:plan.parts)if(p.group()==id&&p.k!=Cushion&&!broken.count(p.id))center+=p.massCenter()*p.mass();
   center/=g.mass;
   T pose=base(id)*pos(center);
   for(int i=0;i<g.shape->getNumChildShapes();i++){
    T childPose=g.shape->getChildTransform(i);
    childPose.setOrigin(childPose.getOrigin()+g.com-center);
    g.shape->updateChildTransform(i,childPose,false);
   }
   g.com=center;
   g.body->setCenterOfMassTransform(pose);
  }
  g.shape->recalculateLocalAabb();world.updateSingleAabb(g.body);
  if(g.body->getBroadphaseHandle())broad.getOverlappingPairCache()->cleanProxyFromPairs(g.body->getBroadphaseHandle(),&dispatcher);
  if(!g.body->isStaticObject()){
   V inertia;
   if(g.profileInertia)inertia=sectionInertia(id,g);
   else g.shape->calculateLocalInertia(g.mass,inertia);
   g.body->setMassProps(g.mass,inertia);g.body->updateInertiaTensor();
  }
 }
}
