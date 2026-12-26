static void fleetBench(){
 int trials=0;
 for(int k=0;k<int(size(titles));++k){
  Plan p;p.preset(k);if(p.parts.empty())continue;
  p.zone=2;Simulation s(p);
  check(s.hasFrames()&&s.startTest(140),"structure for each mobile design");
  for(int i=0;i<320&&!s.bench.done;i++)s.step({},1.f/120);
  printf("Preset %d, %d broken beams, %zu detached parts\n",k,s.structuralBreaks(),s.broken.size());
  check(s.bench.done&&s.structuralBreaks()&&s.bench.residual>.05f&&!s.broken.empty(),"impact response for complete fleet");
  ++trials;
 }
 check(trials==38,"38 nonempty factory projects");
 for(int k:{12,13,16,18}){
  Plan p;p.preset(k);p.zone=2;
  Simulation s(p);check(s.startTest(15),"low speed");
  for(int i=0;i<600&&!s.bench.done;i++)s.step({},1.f/120);
  check(s.bench.done&&!s.structuralBreaks()&&s.broken.empty(),"gentle contact preserves assemblies");
  Play play;play.pattern=k==16?4:k==18?5:0;play.crashTest(p);
  for(int i=0;i<320&&!play.paused;i++)play.advance({});
  auto& r=play.review;auto& live=*play.sim;int end=int(r.frames.size())-1;
  int fractures=live.structuralBreaks(),lost=live.jointsLost();
  size_t broken=live.broken.size();
  V center=live.base().getOrigin();
  check(play.paused&&fractures&&broken,"trucks and vertical impacts");
  r.seek(play.sim,0);check(play.sim->broken.empty()&&!play.sim->structuralBreaks(),"rewind whole assembly");
  r.seek(play.sim,end);
  check(play.sim->jointsLost()==lost&&play.sim->structuralBreaks()==fractures&&play.sim->broken.size()==broken,"replay sections");
  check((play.sim->base().getOrigin()-center).length()<.001f,"replay origin after mass loss");
  r.finish(play.sim);check(&live==play.sim.get(),"restore live dynamics");
 }
}
static void pilotSuite(){
 for(int k=27;k<=30;k++){
  Plan p;p.preset(k);Play play;play.start(p);
  auto& s=*play.sim;bool helicopter=k>=29;
  for(int i=0;i<1220;i++){
   Controls c;c.fly=helicopter&&i>=60&&i<640;c.gas=i>(helicopter?480:60);
   c.turn=helicopter&&i>700&&i<890;
   play.advance(c);
  }
  V up=s.base().getBasis()*Y;
  printf("%d altitude %.2f m, speed %.1f, up %.3f\n",k,s.origin().y(),s.speed*3.6f,up.y());
  check(s.origin().y()>8&&up.y()>.89&&s.broken.empty(),"stable powered flight");
  if(helicopter){
   check(abs(s.links[0].body->getLinearVelocity().y())<.2f&&abs(s.origin().x()-s.start.x())>4,"hover with translation");
   float y=s.origin().y();
   for(int i=0;i<180;i++){Controls c;c.down=1;play.advance(c);}
   check(s.origin().y()<y-3,"descent");
  }else check(s.speed>36&&s.aeroLift>2000,"takeoff under own thrust");
 }
}
static void armorSuite(){
 for(int k:{31,32}){
  Plan p;p.preset(k);Play play;play.start(p);
  auto& s=*play.sim;
  check(s.links.count(Simulation::targetGroup)&&s.fullTank==p.fuelCapacity()&&s.totalMass==p.mass()&&s.driveCount==14,"range target isolated from powertrain");
  for(int i=0;i<120;i++)play.advance({});
  play.kit.trigger=true;play.advance({});
  check(s.missiles.size()==1&&!s.detonations,"shell has flight time");
  for(int i=0;i<91;i++)play.advance({});
  check(s.detonations==1&&s.struck&&s.plan.find(s.struck)->group()==Simulation::targetGroup,"cannon hits the parked truck");
  check(s.frames.at(Simulation::targetGroup).active&&!s.broken.empty()&&play.cannon(),"damage confined to training vehicle");
  check(!s.frame.active||s.frame.displacement<.04f,"remote impact does not crush shooter");
  V start=play.barrel(*play.cannon()).getBasis()*-Z;
  for(int i=0;i<140;i++){Controls c;c.slew=i<51;c.tilt=i>=51&&i<78;c.turn=i>78;play.advance(c);}
  V axis=play.barrel(*play.cannon()).getBasis()*-Z;
  printf("Tank %d, barrel %.2f %.2f %.2f\n",k,axis.x(),axis.y(),axis.z());
  check((start-axis).length()>.4f&&axis.y()>.04f&&abs((s.base().getBasis()*Z).x())>.05f,"powered yaw, elevation and skid steering");
 }
}
static void arsenalSuite(){
 // Load the exported triangles directly for the same surface traces as the GPU game.
 struct Data {float p[3],n[3];unsigned char rgba[4];};
 array<vector<float>,Count> vertices;array<Mesh,Count> model{};
 for(int i=0;i<Count;i++){
  ifstream f("assets/"+Str(defs[i].file)+".mesh",ios::binary);Data d;
  while(f.read(reinterpret_cast<char*>(&d),sizeof(d)))vertices[i].insert(vertices[i].end(),d.p,d.p+3);
  model[i].vertices=vertices[i].data();model[i].vertexCount=int(vertices[i].size()/3);
  check(model[i].vertexCount>0&&model[i].vertexCount%3==0,"mesh triangles");
 }
 Play play;play.geometry=model.data();
 Plan p;p.preset(24);play.start(p);
 for(int i=0;i<85;i++)play.advance({});
 play.walk();auto aim=[&](V eye,V at){
  play.player->setWorldTransform(pos(eye-Y*.731f));
  V delta=(at-eye).normalized();play.look=atan2f(-delta.x(),-delta.z());play.tilt=asinf(delta.y());
 };
 auto& s=*play.sim;aim(s.base()*V(4.74,1.628,-2.93),s.base()*V(0,.682,-.764));
 play.kit.held=play.kit.trigger=true;
 for(int i=0;i<60;i++)play.advance({});
 check(play.kit.rounds[0]==11&&s.struck&&s.maxDent>.002f&&s.broken.empty(),"one pistol round leaves a persistent dent");
 play.kit.select(1);
 for(int i=0;i<63;i++)play.advance({});
 check(play.kit.rounds[1]<=26&&s.scars.size()>=1&&s.maxDent>.02f,"automatic burst and accumulated wear");
 play.kit.held=false;play.kit.refill();
 for(int i=0;i<170;i++)play.advance({});
 check(play.kit.rounds[1]==30,"reload completed");
 s.stress=true;play.kit.trigger=true;play.advance({});check(play.kit.rounds[1]==30,"node inspector cannot fire");
 s.stress=false;play.kit.select(2);
 for(int i=0;i<28;i++)play.advance({});
 play.kit.trigger=true;play.advance({});
 check(s.missiles.size()==1&&!s.detonations&&play.kit.rounds[2]==0,"launched rocket");
 for(int i=0;i<85;i++)play.advance({});
 check(s.detonations==1&&s.ruptures&&!s.broken.empty()&&s.maxDent>.10f,"blast deforms and separates components");
 p.preset(29);play.start(p);
 for(int i=0;i<85;i++)play.advance({});
 auto& h=*play.sim;play.walk();
 aim(h.base()*V(5.9,1.628,-2.93),h.base()*V(0,2.774,-.764));
 play.kit.selected=1;play.kit.held=true;
 for(int i=0;i<80;i++)play.advance({});
 check(!h.available(MainRotor)&&!h.fragments.empty()&&h.liftForce<1,"severed rotor no longer provides lift");
 // A bullet cannot cross a solid obstruction to hit a hidden part.
 Plan block;block.preset(4);
 block.add(Armor,{0,1.6f,-.5f},0,0,Q(X,PI/2));block.add(Engine,{0,1.6f,1});
 Simulation target(block);target.geometry=model.data();
 target.shoot(target.base()*V(0,1.6,-4),Z,1);
 check(!target.struck&&target.missiles.size()==1,"round begins at muzzle");
 for(int i=0;i<3;i++)target.step({},1.f/120);
 check(target.struck==1&&target.condition(2)==1,"armor stops rifle");
}
