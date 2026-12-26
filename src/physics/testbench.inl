// Controlled crash runs start in a fresh Simulation so the previous run cannot
// influence the result. A virtual tow keeps the approach speed until contact.
struct Bench {
 bool running=false,done=false;
 static constexpr int count=96;
 int samples=0,pattern=0;
 float target=0,entry=0,peak=0,energy=0,residual=0;
 bool wallHit=false;
 bool drop()const{return pattern==4||pattern==5;}
 array<float,count> trace{};
} bench;
Body* sled=nullptr;
float sledVelocity=0;
bool canTest()const{
 return plan.zone==2&&count(Seat)&&(bench.running||bench.done||links.at(0).mass>0)&&(!count(Anchor)||hasFrames());
}
// Exchange the physical wall itself so both detached parts and the
// individual frame nodes meet the same edge in an offset or pole test.
void barrier(int mode){
 bench.pattern=mode;
 if(count(Anchor)){
  // The foundation does not move. A free trolley strikes the arm instead.
  V size(2.4f,2.85f,1.15f);
  T pose=pos(start+V(0,1.55f,-10));
  sled=create(make<btBoxShape>(size*.5f),680,pose);
  sled->setGravity(O);sled->setDamping(0,0);
  sled->setAngularFactor(0);sled->setLinearFactor(Z);
  sled->setUserIndex(27);sled->setCcdMotionThreshold(.16f);sled->setCcdSweptSphereRadius(.22f);
  props.push_back({pose,size,0xeb6326,680,27,sled});
  return;
 }
 if(!mode||bench.drop())return;
 for(auto& o:props)if(o.kind==5){
  float w=mode==3?.62f:6.f;
  o.size.setX(w);
  float x=mode==3?0.f:(mode==1?1.f:-1.f)*(w*.5f+.20f*plan.span());
  o.t.setOrigin(spawnPoint(2)+V(x,2.46f,-79.f));
  o.body->setWorldTransform(o.t);
  o.body->setCollisionShape(make<btBoxShape>(o.size*.5f));
  world.updateSingleAabb(o.body);
 }
}
bool startTest(float kmh,int pattern=0){
 if(!canTest()||clock>0)return false;
 barrier(count(Anchor)?0:pattern);
 float front=0;
 for(auto& p:plan.parts)front=min(front,p.p.z()-p.extent().z());
 bench.running=true;bench.target=kmh/3.6f;
 if(sled){
  T t=sled->getWorldTransform();
  t.setOrigin(start+V(0,1.55f,front-.575f-bench.target*.43f));
  sled->setCenterOfMassTransform(t);world.updateSingleAabb(sled);tow();return true;
 }
 if(bench.drop()){
  // Place the complete assembly above the ground in a common transform.
  // The nose-down variant turns every section around the same point.
  Q q=pattern==5?Q(X,PI):Q::getIdentity();
  float bottom=1.e6f;
  for(auto& a:plan.parts)bottom=min(bottom,quatRotate(q,a.p).y()-a.extent().y());
  T release=pos(start+Y*(bench.target*.43f-bottom),q);
  for(auto& [id,g]:links){
   g.body->setCenterOfMassTransform(release*pos(g.com));
   world.updateSingleAabb(g.body);
  }
  for(auto& [id,pad]:pads){
   for(int i=0;i<Lattice::N;i++){
    auto* node=pad.nodes[i];
    node->setCenterOfMassTransform(release*pos(pad.local[i]));
    world.updateSingleAabb(node);
   }
   pad.previous=pad.positions();
  }
  tow();return true;
 }
 float offset=-78.2f-front+bench.target*.43f;
 for(auto& [id,g]:links){
  T t=g.body->getWorldTransform();
  t.setOrigin(t.getOrigin()+Z*offset);
  g.body->setWorldTransform(t);world.updateSingleAabb(g.body);
 }
 for(auto& [id,l]:pads){
  for(auto node:l.nodes){
   node->translate(Z*offset);world.updateSingleAabb(node);
  }
  l.previous=l.positions();
 }
 tow();return true;
}
void tow(){
 bench.energy=0;
 if(sled){
  sled->setLinearVelocity(Z*bench.target);
  bench.energy=.0005f*680*bench.target*bench.target;
  return;
 }
 for(auto& [id,l]:pads)for(auto node:l.nodes){
  V v=node->getLinearVelocity();if(bench.drop())v.setY(-bench.target);else v.setZ(-bench.target);node->setLinearVelocity(v);
  bench.energy+=.0005f*l.mass*v.length2();
 }
 for(auto& [id,g]:links){
  V v=g.body->getLinearVelocity();if(bench.drop())v.setY(-bench.target);else v.setZ(-bench.target);g.body->setLinearVelocity(v);
  bench.energy+=.0005f*g.mass*v.length2();
 }
}
void measure(V before){
 if(!bench.samples){
  if(clock>2.f){bench.running=false;return;}
  if(!bench.wallHit)return;
  bench.entry=3.6f*(sled?sledVelocity:bench.drop()?-before.y():-before.z());

 }
 bench.peak=max(bench.peak,accG);
 bench.trace[bench.samples++]=accG;
 if(bench.samples>=Bench::count){
  bench.done=true;bench.running=false;
  for(auto& [id,body]:soft)bench.residual=max(bench.residual,permanent(id));
 }
}
