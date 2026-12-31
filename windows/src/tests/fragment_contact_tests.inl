// A direct narrow-phase query also sees a hull that changed after Bullet
// solved contacts and whose old manifold had to be invalidated.
static float fragmentDepth(Simulation& s,Body* a,Body* b){
 struct Depth:btCollisionWorld::ContactResultCallback{
  float depth=0;
  btScalar addSingleResult(btManifoldPoint& p,const btCollisionObjectWrapper*,int,int,
                           const btCollisionObjectWrapper*,int,int)override{
   depth=max(depth,-p.getDistance());return 0;
  }
 } query;
 s.world.contactPairTest(a,b,query);return query.depth;
}
static void fragmentContacts(){
 Plan plan;plan.preset(24);plan.zone=2;
 {
  Simulation s(plan);
  // A pair of separated fragments. Simulate a shape update that expands
  // the left face of B into A after the normal collision solve.
  V origin(0,100,0);
  auto box=[&](float kg,float x){
   auto b=s.create(s.make<btBoxShape>(ONE*.25f),kg,pos(origin+X*x),64);
   s.fragments[5].push_back({O,b});return b;
  };
  auto a=box(2,0),b=box(1,.44f);
  s.tick=4;a->setLinearVelocity(X);b->setLinearVelocity(-X*2);
  auto centre=[&]{return (a->getCenterOfMassPosition()*2+b->getCenterOfMassPosition())/3;};
  auto before=centre();
  check(fragmentDepth(s,a,b)>.05f,"test pair must initially overlap");
  s.pieceSteps=1;s.projectPieces();
  check(fragmentDepth(s,a,b)<.003f&&(centre()-before).length()<1.e-5f,"mass weighted fragment separation");
  auto va=a->getLinearVelocity(),vb=b->getLinearVelocity();
  auto momentum=(2*va+vb).length(),energy=va.length2()+.5f*vb.length2();
  check(a->getInvMass()==.5f&&b->getInvMass()==1&&momentum<1.e-6f&&abs(energy-3)<1.e-6f,
        "separation must conserve mass, momentum and kinetic energy");
  // A thin wall across a 5 mm gap limits B's correction. It must not
  // disappear behind this wall while A and B separate.
  a->setCenterOfMassTransform(pos(origin));b->setCenterOfMassTransform(pos(origin+X*.44f));
  auto wall=s.create(s.make<btBoxShape>(V(.01f,1,1)),0,pos(origin+X*.705f),32);
  s.pieceSteps=1;s.projectPieces();
  check(b->getCenterOfMassPosition().x()<.448f&&fragmentDepth(s,b,wall)<.003f&&
        fragmentDepth(s,a,b)<.01f,"third obstacle must constrain fragment travel");
  printf("fragment pair: momentum error %.8g kg m/s, kinetic %.8g J, wall overlap %.8g m\n",
         momentum,energy,fragmentDepth(s,b,wall));
 }
 Simulation s(plan,true);
 check(s.startTest(140,0),"Vela crash start");
 float direct=0,manifold=0,wallDepth=0;
 Body* wall=nullptr;
 for(auto& prop:s.props)if(prop.kind==5)wall=prop.body;
 check(wall!=nullptr,"test wall");
 int samples=0;bool impact=false;
 for(int i=1;i<350&&s.bench.running;i++){
  s.step({},1.f/120);
  if(!s.fragments.count(5))continue;
  auto& set=s.fragments.at(5);
  check(set.size()==16,"Vela glass shards retained");
  auto a=set[0].body,b=set[8].body;
  direct=max(direct,fragmentDepth(s,a,b));++samples;
  for(auto& piece:set)wallDepth=max(wallDepth,fragmentDepth(s,piece.body,wall));
  for(int j=0;j<s.dispatcher.getNumManifolds();j++){
   auto m=s.dispatcher.getManifoldByIndexInternal(j);
   auto x=m->getBody0(),y=m->getBody1();
   for(int k=0;k<m->getNumContacts();k++){
    auto& p=m->getContactPoint(k);
    if((x==a&&y==b)||(x==b&&y==a))manifold=max(manifold,-p.getDistance());
    if((x==wall||y==wall)&&p.getAppliedImpulse()>0){
     auto it=s.looseContacts.find(x==wall?y:x);
     impact|=it!=s.looseContacts.end()&&it->second.first==5;
    }
   }
  }
 }
 printf("Vela glass: %d steps, 0/8 direct %.8g m, manifold %.8g m, glass/wall direct %.8g m\n",
        samples,direct,manifold,wallDepth);
 check(s.bench.done&&samples>=60&&impact,"complete run with real wall impulses");
 check(direct<.05f&&manifold<.05f&&wallDepth<.05f,"secondary glass contacts");
}
