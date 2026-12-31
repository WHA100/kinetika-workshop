// Ballistic traces live in simulation time, including slow motion and pause.
// A shot stores material coordinates separately from its moving world contact.
struct Contact {
 float distance=0;
 int id=0;
 V at=O,local=O,normal=Y;
 Body* body=nullptr;
};
// Tuning values in game units. All projectiles fly in the same fixed-step
// scene. A pellet group has one swept path per pellet.
struct Round {float speed,range,drop,drift;bool blast;};
inline static constexpr Round rounds[]={
 {196,148,5.6,.68,false},{315,295,5.7,.45,false},{47,280,2.1,.42,true},
 {139,800,5.7,.19,true},{0,0,0,0,false},{422,560,5.3,.32,false},
 {28,162,12.5,.51,true},{142,62,7,.82,false}
};
struct Missile {V p,v;int type;float life=0,travel=0;};
V flightSegment(Missile& m,float dt)const{
 const auto& spec=rounds[m.type];
 // Wind changes during the flight. Carry lateral momentum across
 // sheltered regions instead of translating a hit point at firing time.
 V air=space->climate.at(m.p);
 V force=(air-m.v)*spec.drift;
 V axis=m.v.length2()>.0001f?m.v.normalized():-Z;
 // Reduce axial drag for game range, retain full lateral drift.
 V dv=(force-axis*(.94f*axis.dot(force))-Y*spec.drop)*dt;
 V d=(m.v+dv*.5f)*dt;
 m.v+=dv;
 return d;
}
struct Fleck {V p,v;float life,r;int kind;};
vector<Missile> missiles;
vector<Fleck> flecks;
map<int,vector<Vector4>> scars;
const Mesh* geometry=nullptr;
unsigned int randomState=1947;
int struck=0,detonations=0;
float markTime=0,blastSound=0;
float jitter(){
 randomState=randomState*1664525u+1013904223u;
 return float(randomState>>8)/8388608-1.f;
}
bool surfaceTrace(Part& a,V p,V dir,Contact& result){
 T t=surfacePose(a),inv=t.inverse();
 V start=inv*p,d=inv.getBasis()*dir;
 const auto& skin=soft.at(a.id);
 float extent=skin.deflection+.065f;
 V limits=a.size()*.5f+ONE*extent;
 float near=0,far=result.distance;
 for(int k=0;k<3;k++){
  if(abs(d[k])<1.e-7f){if(abs(start[k])>limits[k])return false;continue;}
  float lo=(-limits[k]-start[k])/d[k],hi=(limits[k]-start[k])/d[k];
  near=max(near,min(lo,hi));far=min(far,max(lo,hi));
  if(far<near)return false;
 }
 float best=result.distance;
 V raw=O,n=Y;
 if(!Procedural::compoundProfile(a.k)&&geometry&&geometry[a.k].vertices){
  const auto& m=geometry[a.k];
  bool bend=skin.deflection>.00045f;
  for(int j=0;j<m.vertexCount*3;j+=9){
   float* v=m.vertices+j;
   auto read=[&](int i){return V(v[i],v[i+1],v[i+2])*a.scale;};
   V A=read(0),B=read(3),C=read(6);
   V x=A,y=B,z=C;
   if(bend){x+=skin.displacement(x);y+=skin.displacement(y);z+=skin.displacement(z);}
   V e=y-x,f=z-x,h=d.cross(f);
   float det=e.dot(h);if(abs(det)<1.e-9f)continue;
   V s=start-x;float u=s.dot(h)/det;
   if(u<0||u>1)continue;
   V q=s.cross(e);float w=d.dot(q)/det;
   if(w<0||u+w>1)continue;
   float range=f.dot(q)/det;
   if(range<.0001f||range>=best)continue;
   best=range;raw=A+(B-A)*u+(C-A)*w;
   n=e.cross(f).normalized();if(n.dot(d)>0)n=-n;
  }
 }else{
  // CPU-only simulations can use the current convex collision envelope.
  auto it=child.find(a.id);if(it==child.end())return false;
  btCollisionWorld::ClosestRayResultCallback cb(p,p+dir*best);
  btCollisionWorld::rayTestSingle(pos(p),pos(p+dir*best),links.at(a.group()).body,it->second,t,cb);
  if(!cb.hasHit())return false;
  best*=cb.m_closestHitFraction;raw=start+d*best;n=inv.getBasis()*cb.m_hitNormalWorld;
 }
 if(best>=result.distance)return false;
 result={best,a.id,p+dir*best,raw,t.getBasis()*n,links.at(a.group()).body};return true;
}
Contact traceShot(V p,V dir,float range,bool skipVehicle=false){
 V end=p+dir*range;
 btCollisionWorld::ClosestRayResultCallback cb(p,end);
 cb.m_collisionFilterMask=1|8|32|64;world.rayTest(p,end,cb);
 Contact result{range,0,end};
 if(cb.hasHit()){
  result.distance=range*cb.m_closestHitFraction;
  result.at=cb.m_hitPointWorld;result.normal=cb.m_hitNormalWorld;
  result.body=btRigidBody::upcast(const_cast<btCollisionObject*>(cb.m_collisionObject));
  auto* s=owner(result.body);if(!s)s=this;
  if(auto it=s->looseContacts.find(result.body);it!=s->looseContacts.end()){
   auto [id,cell]=it->second;
   result.id=id;
   auto t=cell<0?result.body->getWorldTransform():s->fragments.at(id).at(cell).transform();
   result.local=t.inverse()*result.at;
  }else if(result.body&&s->pads.count(result.body->getUserIndex2())){
   result.id=result.body->getUserIndex2();
  }
 }
 for(auto* s:world.residents)for(auto& a:s->plan.parts)
  if((!skipVehicle||s!=this||a.group()==targetGroup)&&a.k!=Cushion&&!s->broken.count(a.id))s->surfaceTrace(a,p,dir,result);
 return result;
}
void scoreImpact(int id){
 if(id){struck=id;markTime=1.44f;}
}
void hitPad(int id,V at,V dir,float force){
 auto& l=pads.at(id);
 float radius=max(.24f,l.radius*3);
 float nearest=1.e6f;
 for(auto* b:l.nodes)nearest=min(nearest,(b->getCenterOfMassPosition()-at).length2());
 for(auto* b:l.nodes){
  float gap=(b->getCenterOfMassPosition()-at).length2()-nearest;
  b->applyCentralImpulse(dir*(l.mass*min(31.f,force*18.f)*expf(-gap/(radius*radius))));
 }
 l.work+=force;
 wear[id]=sat(l.work/mountStrength(Cushion));
}
void strikeLoose(int id,int cell,V where,V dir,float force){
 auto& skin=soft.at(id);auto& part=*plan.find(id);
 auto t=cell<0?pose(part):fragments.at(id)[cell].transform();
 V at=t.inverse()*where;
 V dv=t.getBasis().transpose()*dir*min(37.f,force*18.f);
 if(cell<0){
  loadDose[id]+=force/sqrtf(skin.stiffness);
  skin.impulse(at,dv,.34f);
 }else{
  auto cut=Cut::layout(part.k);
  for(auto& n:skin.nodes)if(cut.cell(n.start/skin.dim)==cell)
   n.v+=dv/(1+8*(n.point()-at).length2());
 }
}
void applyWound(Part& a,V at,V local,V dir,float force,bool blast){
 auto& f=frames.at(a.group());auto& skin=soft.at(a.id);
 auto& link=links.at(a.group());
 T inv=surfacePose(a).inverse();
 float strength=skin.stiffness;
 bool armor=a.k==Bastion||a.k==Citadel||a.k==Armor;
 float scale=force/(armor?(blast?1.95f:10.f):sqrtf(strength));
 V d=inv.getBasis()*dir;
 float width=blast?.74f:.197f;
 float depth=min(.42f,scale*(blast?.147f:.11f));
 skin.impulse(local,d*min(28.f,scale*(blast?16.f:9.f)),width);
 // Permanent indentation is distributed over the closest nodes even
 // when the spacing of a large panel exceeds the impact patch.
 float nearest=1.e8f;
 for(auto& n:skin.nodes)nearest=min(nearest,(n.start-local).length2());
 for(auto& n:skin.nodes){
  float w=expf(-((n.start-local).length2()-nearest)/(width*width));
  V delta=d*depth*w;
  if((n.rest+delta-n.start).length()<min(.67f,skin.dim.length()*.45f)){
   n.x+=delta;n.rest+=delta;
  }
 }
 float dose=scale*(blast?1.45f:1.f);
 loadDose[a.id]+=dose;
 wear[a.id]=sat(wear[a.id]+dose*(isWheel(a.k)?.94f:motor(a.k)?.97f:.72f));
 if(joint(a.k)&&!link.torn)link.strainWork+=dose*96.f;
 if(f.enabled){
  T inverse=base(a.group()).inverse();
  V point=inverse*at,axis=inverse.getBasis()*dir;
  f.active=true;
  f.strike(point,axis*min(7.f,scale*(blast?4.7f:1.04f)));
 }
 auto& list=scars[a.id];
 if(list.size()==16)list.erase(list.begin());
 V material=local/a.scale;
 list.push_back({material.x(),material.y(),material.z(),(blast?.43f:.037f+.134f*force)/max(.4f,a.scale.y())});
}
void scatter(V where,V normal,bool blast){
 int count=blast?86:13;
 for(int i=0;i<count;i++){
  V noise(jitter(),jitter(),jitter());
  bool smoke=i<(blast?26:3);
  V v=(noise+normal*.57f)*(blast?11.f:4.7f);
  if(smoke)v=v*.28f+Y*(blast?2.45f:.54f);
  float life=(smoke?(blast?1.26f:.36f):(blast?.68f:.2f))*(1+.37f*jitter());
  flecks.push_back({where+normal*.025f,v,life,smoke?(blast?.34f:.064f):.012f,smoke?1:0});
 }
 if(blast)flecks.push_back({where,O,.22f,.33f,2});
}
void detonate(Contact hit,V dir,int type){
 float strength=type==3?1.25f:type==6?.74f:1.f;
 V center=hit.at;
 ++detonations;blastSound=1;
 scatter(center,hit.normal,true);
 for(auto* s:world.residents){
  Contact local=hit;
  if(s!=(owner(hit.body)?owner(hit.body):this))local.id=0;
  s->blastLocal(local,dir,strength);
 }
 for(auto& o:props)if(o.mass>0){
  Body* b=o.body;V d=b->getCenterOfMassPosition()-center;
  float r=d.length();if(r>6.6f)continue;
  V n=(d+Y*1.6f+dir*.68f);
  if(n.length2()<.001f)n=Y;
  b->activate();b->applyImpulse(n.normalized()*(o.mass*strength*22.f*sat(1-r/6.6f)),-d*.28f);
 }
}
void blastLocal(Contact hit,V dir,float strength){
 V center=hit.at;
 int closest=0;float best=1.e8f;
 for(auto& [id,g]:links){
  float top=0;V patch=O,axis=Y;
  for(auto& a:plan.parts){
   if(a.group()!=id||a.k==Cushion||broken.count(a.id))continue;
   T t=surfacePose(a);
   V half=a.size()*.5f,local=t.inverse()*center;
   local.setMax(-half);local.setMin(half);
   // A revolving disk has empty space between blades.
   if(a.k==MainRotor||a.k==TailRotor){
    if(abs(local.x())>abs(local.z()))local.setZ(0);else local.setX(0);
   }
   V p=t*local;
   bool direct=a.id==hit.id;
   if(direct){p=center;local=hit.local;}
   float gap=(p-center).length();
   if(gap>3.64f)continue;
   float power=strength*(direct?2.52f:1.79f*sat(1-gap/3.64f)*expf(-gap*.54f));
   V away=t.getOrigin()-center;
   if(away.length2()>.001f)away.normalize();
   V n=dir*(direct?1.12f:.52f)+away*.76f+Y*.23f;
   if(n.length2()<.001f)n=Y;else n.normalize();
   applyWound(a,p,local,n,power,true);
   if(power>top){top=power;patch=p;axis=n;}
   if(gap<best){best=gap;closest=a.id;}
  }
  if(top<=0||g.body->isStaticObject())continue;
  T inv=base(id).inverse();
  auto& f=frames.at(id);
  f.compress(inv*patch,inv.getBasis()*axis,top*(id!=targetGroup&&count(Bastion)?69.f:124.f));
  float impulse=min(6400.f,g.mass*5.25f)*top;
  g.body->activate();g.body->applyImpulse(axis*impulse,patch-g.body->getCenterOfMassPosition());
 }
 for(auto& [id,pad]:pads){
  float gap=1.e6f;
  for(auto* b:pad.nodes)gap=min(gap,(b->getCenterOfMassPosition()-center).length());
  if(gap<3.6f||hit.id==id)hitPad(id,center,dir,strength*(hit.id==id?2.45f:1.75f*sat(1-gap/3.6f)));
 }
 for(auto& [object,entry]:looseContacts){
  auto [id,cell]=entry;
  Body* b=cell<0?broken.at(id):fragments.at(id)[cell].body;
  V delta=b->getCenterOfMassPosition()-center;
  float r=delta.length();
  bool direct=hit.body==b;
  if(r>4.2f&&!direct)continue;
  float power=strength*(direct?3.56f:2.f*sat(1-r/4.2f));
  V axis=delta+dir*.82f+Y*.42f;
  if(axis.length2()<.0001f)axis=Y;else axis.normalize();
  b->activate();
  b->applyCentralImpulse(axis*(power*6.f/max(.002f,b->getInvMass())));
  strikeLoose(id,cell,center,axis,power);
 }
 scoreImpact(hit.id?hit.id:closest);
}
void shoot(V p,V dir,int type){
 dir.normalize();
 if(type==4){
  V right=dir.cross(Y);if(right.length2()<.0001f)right=X;else right.normalize();
  for(int j=0;j<10;j++){
   V d=dir;
   if(j)d+=(right*jitter()+right.cross(dir)*jitter())*.057f;
   shoot(p,d,7);
  }
  return;
 }
 missiles.push_back({p,dir*rounds[type].speed,type});
}
void bulletHit(Contact hit,V dir,int type){
 float dose=(type==5?.95f:type==7?.126f:type?.263f:.117f)*(.52f+.48f*abs(dir.dot(hit.normal)));
 if(pads.count(hit.id)){
  hitPad(hit.id,hit.at,dir,dose);scoreImpact(hit.id);
 }else if(broken.count(hit.id)){
  strikeLoose(hit.id,looseContacts.at(hit.body).second,hit.at,dir,dose);scoreImpact(hit.id);
 }else if(hit.id){
  Part& a=*plan.find(hit.id);
  applyWound(a,hit.at,hit.local,dir,dose,false);scoreImpact(a.id);
  // A rifle can reach components behind a thin skin. Armour stops it.
  if((type==1||type==5)&&soft.at(a.id).stiffness<2&&a.k!=Treads&&!isWheel(a.k)){
   Contact inside{1.36f};
   for(auto& b:plan.parts)if((motor(b.k)||booster(b.k)||b.k==Battery||b.k==Tank||b.k==Gyro)&&a.id!=b.id&&!broken.count(b.id))
    surfaceTrace(b,hit.at+dir*.008f,dir,inside);
   if(inside.id){
    applyWound(*plan.find(inside.id),inside.at,inside.local,dir,dose*.78f,false);
    scoreImpact(inside.id);
   }
  }
 }
 if(!hit.body->isStaticObject()){
  hit.body->activate();hit.body->applyImpulse(dir*(dose*61.f),hit.at-hit.body->getCenterOfMassPosition());
 }
 scatter(hit.at,hit.normal,false);
}
void stepWeapons(float dt){
 markTime=max(0.f,markTime-dt);
 for(auto& s:flecks){
  V air=space->climate.at(s.p);
  s.life-=dt;
  if(s.kind==0)s.v+=(air*.32f-Y*14.f)*dt;
  if(s.kind==1||s.kind==3){
   s.r+=dt*(s.kind==3?.81f:.295f);
   s.v+=(air*.62f-s.v)*(1-expf(-dt*1.7f));
  }
  if(s.kind==2)s.r+=dt*6.6f;
  s.p+=s.v*dt;
 }
 erase_if(flecks,[](auto& f){return f.life<=0;});
 for(auto& m:missiles){
  const auto& spec=rounds[m.type];
  V d=flightSegment(m,dt);
  float distance=d.length();
  if(distance<.000001f){m.life=10;continue;}
  V dir=d/distance;
  float segment=min(distance,spec.range-m.travel);
  Contact hit=traceShot(m.p,dir,segment,m.type==3&&m.life<.052f);
  if(hit.body){
   if(spec.blast)detonate(hit,dir,m.type);
   else{
    auto* victim=owner(hit.body);
    (victim?victim:this)->bulletHit(hit,dir,m.type);
   }
   m.life=10;continue;
  }
  if(spec.blast)flecks.push_back({m.p,-d*.4f,.42f,.058f,1});
  m.p+=dir*segment;m.life+=dt;m.travel+=segment;
 }
 erase_if(missiles,[](const auto& m){return m.life>6.f||m.travel>=rounds[m.type].range-.0001f;});
}
