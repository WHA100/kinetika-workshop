static void articulatedSuite(){
 for(int design:{12,13}){
  Plan p;p.preset(design);Simulation s(p);
  check(s.links.size()==(design==12?2:3)&&s.links.at(0).axles==6,"independent trailer groups");
  float angle=0,slip=0;
  for(int n=0;n<740;n++){
   Controls c;c.gas=n<340;c.turn=n>=200&&n<361?.7f:0;c.brake=n>=365;
   s.step(c,1.f/120);angle=max(angle,s.articulation());
   for(auto& a:p.parts)if(coupling(a.k)){
    V pull=s.base(a.parent)*a.p,tail=s.base(a.id)*a.p;
    slip=max(slip,(pull-tail).length());
    check((s.base(a.id).getBasis()*Y).y()>.8f,"trailer stability");
   }
  }
  printf("Truck %d  %.2f degrees  %.2f cm pivot error  %.3f m/s\n",design,angle,100*slip,s.speed);
  check(angle>5&&angle<74&&slip<.04f&&abs(s.speed)<.2f,"articulation and trailer brakes");
 }
 Plan p;p.preset(22);p.zone=7;Simulation s(p);
 auto& wheels=s.equipment[DesertWheel];
 check(wheels.size()==4&&s.steeringMode==1,"4WD buggy configuration");
 auto angle=[&](int i){return s.steeringAngle(*p.find(wheels[i]),s.links.at(0));};
 s.steer=.4f;s.steeringMode=0;
 check(angle(0)>angle(1)&&angle(1)>0&&angle(2)==0,"inside wheel turns farther");
 s.steeringMode=1;check(angle(0)>0&&angle(2)<0,"opposing rear axle");
 s.steeringMode=2;check(angle(0)==angle(1)&&angle(1)==angle(2),"parallel wheel angles");
 s.speed=25;check(angle(2)==0&&angle(0)>0,"rear steering fades at speed");
}
static void softSuite(){
 Plan p;p.preset(14);Simulation s(p);
 check(s.pads.size()==2,"dump loads");
 for(int n=0;n<785;n++){
  Controls c;c.brake=1;c.tilt=n>120&&n<370?1:n>520?-1:0;
  s.step(c,1.f/120);
 }
 for(auto& [id,pad]:s.pads){
  V center=O;for(auto pt:pad.positions())center+=pt/Lattice::N;
  printf("Cargo %d   height %.2f m   strain %.1f%% -> %.1f%%\n",id,center.y(),pad.peak*100,pad.strain*100);
  check(center.y()<1.25f&&center.z()>s.start.z()+3.6f&&pad.peak>.02f&&pad.strain<.03f,"cargo leaves bed and recovers");
 }
 p.preset(17);
 for(int speed:{0,1,2,3}){
  Play g;g.speedIndex=speed;g.crashTest(p);
  for(int n=0;n<320&&!g.paused;n++)g.advance({});
  auto& r=g.review;
  check(g.paused&&g.sim->bench.done&&abs(g.sim->bench.entry-g.speeds[speed])<.2f,"soft bumper initiates wall test");
  int id=g.sim->pads.begin()->first;
  auto& pad=g.sim->pads.at(id);
  printf("Bumper %d km/h   strain %.1f%% -> %.1f%%\n",g.speeds[speed],pad.peak*100,pad.strain*100);
  check(pad.peak>.05f&&isfinite(pad.strain)&&pad.strain<pad.peak&&g.sim->speed<1.f,"elastic two-way impact");
  auto saved=pad.positions();
  int frame=int(r.frames.size())-87;
  r.seek(g.sim,frame);
  check(g.sim->pads.at(id).positions()==r.frames.at(frame).pads.at(id).points,"replay particle positions");
  r.finish(g.sim);check(g.sim->pads.at(id).positions()==saved,"live soft body restored");
 }
}
static void railSuite(){
 for(int t:{15,20}){
  Plan p;p.preset(t);Simulation s(p);
  check(s.wheels.size()==(t==15?24:16)&&s.pads.size()==(t==15?0:3),"rail wheel and cargo count");
  s.links.at(0).body->applyCentralImpulse(X*930);
  float error=0;
  for(int n=0;n<7000;n++){
   float left=s.base().getOrigin().z()+310;
   Controls c;c.gas=left>5&&s.speed<min(16.f,sqrtf(max(0.f,left)*3.2f));
   c.turn=n<500;c.brake=left<5||s.speed>sqrtf(max(0.f,left)*3.6f);
   s.step(c,1.f/120);
   for(auto& [id,g]:s.links)error=max(error,abs(g.body->getCenterOfMassPosition().x()-368));
   if(left<5&&abs(s.speed)<.1f)break;
  }
  float stop=s.base().getOrigin().z()+310;
  printf("Rail %d   max lateral offset %.2f m   stop %.2f m   %.2f m/s\n",t,error,stop,s.speed);
  check(error<.2f&&abs(stop)<4&&abs(s.speed)<.2f,"rail guidance and station stop");
 }
}
static void rocketSuite(){
 for(int t:{16,18}){
  Plan p;p.preset(t);Simulation s(p);
  float high=0,turn=0;
  check(abs(s.boostSeconds()-(t==16?29.f:43.5f))<.01f,"full throttle duration includes power settings");
  for(int n=0;n<1150;n++){
   Controls c;c.boost=n>30&&n<195;c.pitch=n>72&&n<122?.46f:0;
   c.fly=n>=195&&n<960;c.down=n>=960;
   s.step(c,1.f/120);high=max(high,s.origin().y());
   turn=max(turn,abs((s.base().getBasis()*Y).z()));
   if(n==952)check(abs(s.links.at(0).body->getLinearVelocity().y())<.35f,"assisted rocket hover");
  }
  float vy=s.links.at(0).body->getLinearVelocity().y();
  printf("Rocket %d   peak %.2f m   descent %.2f m/s   tilt %.2f\n",t,high,vy,turn);
  check(high>25&&turn>.06f&&turn<.7f&&s.burn<s.reserve&&vy<-1&&vy>-2,"gimbal and landing control");
  s.burn=0;Controls c;c.boost=1;s.step(c,1.f/120);check(s.liftForce==0,"tank cutoff");
 }
 Plan p;p.preset(19);Simulation truck(p);Controls c;c.gas=c.boost=1;
 for(int n=0;n<360;n++)truck.step(c,1.f/120);
 check(truck.speed>25&&truck.boostForce>40000,"five horizontal boosters");
 p.preset(21);Play vtol;vtol.start(p);
 for(int n=0;n<590;n++){Controls u;u.fly=n<390;u.gas=n>320;vtol.advance(u);}
 check(vtol.sim->origin().y()>6&&vtol.sim->speed>5,"winged VTOL");
}
