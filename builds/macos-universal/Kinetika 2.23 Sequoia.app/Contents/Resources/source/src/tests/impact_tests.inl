// These tests exercise genuine contacts. No damage values are written by
// the tests, including during the free-driving and post-replay checks.
static void finishHit(Simulation& s,int kmh,int pattern=0){
 check(s.frame.enabled&&s.startTest(kmh,pattern),"test car and barrier");
 for(int n=0;n<250&&!s.bench.done;n++)s.step({},1.f/120);
 check(s.bench.done&&abs(s.bench.entry-kmh)<.2f,"impact speed");
 for(auto& n:s.frame.nodes)check(isfinite(n.v.length2())&&isfinite(n.x.length2()),"finite frame");
 float mass=s.links.at(0).mass;
 for(auto& [id,b]:s.broken){
  check(!s.condition(id),"detached equipment cannot act");
  if(s.fragments.count(id)){
   for(auto& piece:s.fragments.at(id))mass+=1.f/piece.body->getInvMass();
  }else mass+=1.f/b->getInvMass();
 }
 check(abs(mass-s.totalMass)<.01f,"mass conservation on separation");
 printf("%3d km/h   mode %d   %.2f m   %d frame breaks   %zu released\n",kmh,pattern,s.frame.shortening,s.frame.fractured,s.broken.size());
}
static void structuralDamage(){
 Plan p;p.preset(24);p.zone=2;
 Simulation gentle(p);finishHit(gentle,15);
 check(!gentle.ruptures&&gentle.broken.empty()&&gentle.frame.shortening<.1f,"minor impact");
 Simulation medium(p);finishHit(medium,64);
 check(medium.frame.shortening>.25f&&medium.frame.fractured>0,"plastic collapse");
 Simulation large(p);finishHit(large,100);
 check(large.frame.shortening>medium.frame.shortening+.25f&&large.power()<gentle.power(),"progressive failure");
 check(large.links.at(0).axles==2&&large.driveCount==2,"failed front suspension");
 for(auto& a:p.parts)if(isWheel(a.k)&&a.p.z()<0){
  check(large.broken.count(a.id)&&!large.wheels.at(a.id).load,"failed wheel load");
  check(large.broken.at(a.id)->getCollisionShape()->getShapeType()==CYLINDER_SHAPE_PROXYTYPE,"rolling debris");
 }
 float set=large.frame.shortening;
 for(int n=0;n<240;n++)large.step({},1.f/120);
 check(abs(large.frame.shortening-set)<.12f,"crush survives rebound");
 for(auto& a:p.parts)if(isWheel(a.k)&&a.p.z()<0)
  check((large.pose(a).getOrigin()-large.base()*a.p).length()>.65f,"wheel can separate from car");
 Simulation severe(p);finishHit(severe,140);
 check(severe.fragments.size()>=2&&severe.power()==0,"body fragments and loss of power");
 Simulation fast(p);finishHit(fast,200);
 check(fast.frame.shortening>severe.frame.shortening&&fast.broken.size()>=4,"high speed");
 Plan rod;rod.preset(26);rod.zone=2;
 Simulation engine(rod);finishHit(engine,140);
 check(engine.broken.count(engine.equipment[Blower][0])&&!engine.power(),"torn engine does not power wheel");
}
static void directionalDamage(){
 Plan p;p.preset(24);p.zone=2;
 for(int mode:{1,2}){
  Simulation s(p);finishHit(s,100,mode);
  for(auto& a:p.parts)if(isWheel(a.k)&&a.p.z()<0)
   check(s.broken.count(a.id)==((a.p.x()>0)==(mode==1)),"only impacted side loses a wheel");
  check(abs(s.links.at(0).body->getWorldTransform().getBasis()[0][2])>.12f,"offset torque");
 }
 Simulation pole(p);finishHit(pole,100,3);
 auto& f=pole.frame;
 V center=(f.hi+f.lo)*.5f;center.setZ(f.lo.z());
 check(f.shift(center).z()>f.shift(center+X*.96f).z()+.4f,"narrow pole folds centre");
 // Approach the same wall in free drive without a test, in reverse.
 Simulation free(p);Body* b=free.links.at(0).body;
 T t=b->getWorldTransform();t.setOrigin(t.getOrigin()-Z*70);t.setRotation(Q(Y,PI));b->setCenterOfMassTransform(t);
 b->setLinearVelocity(-Z*28.f);
 for(int j=0;j<175;j++)free.step({},1.f/120);
 check(!free.bench.running&&free.frame.fractured>5&&free.frame.displacement>.35f,"rear-end free crash");
 for(auto& a:p.parts)if(isWheel(a.k)&&a.p.z()<0)check(!free.broken.count(a.id),"front wheels survive rear impact");
}
static void fragmentReview(){
 Plan p;p.preset(24);int zone=p.zone;Play game;game.crashTest(p);
 check(p.zone==zone&&game.sim->plan.zone==2,"quick test preserves original starting zone");
 for(int j=0;j<280&&!game.paused;j++)game.advance({});
 auto& r=game.review;auto& sim=game.sim;
 check(game.paused&&!sim->fragments.empty(),"fragment recording");
 auto* live=sim.get();int broken=sim->ruptures;
 auto& end=r.frames.back();
 for(int pass=0;pass<2;pass++){
  r.seek(sim,0);
  check(sim->broken.empty()&&sim->fragments.empty()&&!sim->frame.active&&!sim->frame.fractured,"clean rewind");
  for(auto& n:sim->frame.nodes)check(n.x==n.ref,"restored structure");
  for(auto& b:sim->frame.bonds)check(!b.snapped,"restored beams");
  r.seek(sim,int(r.frames.size())-1);
  check(sim->ruptures==broken&&sim->fragments.size()==end.pieces.size(),"fractures restored");
  for(auto& [id,set]:sim->fragments)for(int j=0;j<int(set.size());j++){
   check(set[j].body->getWorldTransform()==end.pieces.at(id)[j].second,"fragment replay");
   check(isfinite(set[j].body->getWorldTransform().getOrigin().length2()),"finite debris");
  }
  for(int j=0;j<Chassis::N;j++)check(sim->frame.nodes[j].x==live->frame.nodes[j].x,"frame replay");
  for(int j=0;j<int(sim->frame.bonds.size());j++)check(sim->frame.bonds[j].snapped==live->frame.bonds[j].snapped,"beam replay");
 }
 r.finish(sim);check(sim.get()==live,"resume exact state");
 game.advance({});game.start(p);
 check(sim->fragments.empty()&&sim->broken.empty()&&sim->power()==p.power(),"reset repairs all");
}
