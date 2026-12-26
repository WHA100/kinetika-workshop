// Regressions use the same fixed-step inputs as the interactive build.
static void prevailingWind(){
 Climate c;c.wind=12;
 V start=c.direction();
 for(int i=0;i<120*90;i++){
  V prior=c.direction();c.step(1.f/120);
  check((prior-c.direction()).length()<.002,"no heading jumps");
  if(i==1200)check((start-c.direction()).length()>.15f,"wind veers with time");
 }
 c.point(-PI*.5f);c.gustLevel=0;
 for(int i=0;i<1800;i++)c.step(1.f/120);
 check(c.degrees()==270&&abs(c.at(O).x()+12)<.001f,"lock heading and speed");
 check(c.at({643,72,17}).length()==0&&c.at({721,56,23}).length()==0,"sheltered stories");
 check(c.at({643,80,17}).length()>13,"stronger on roof");
 c.wind=0;c.step(.01f);check(c.gust()>10,"gusts ease out");
 for(int i=0;i<480;i++)c.step(1.f/120);
 check(c.gust()==0,"calm air");
}
static void airDrift(){
 for(int k:{27,29,16,18}){
  for(int direction:{-1,1}){
   Play g;Plan p;p.preset(k);g.start(p);
   auto& c=g.sim->space->climate;c.wind=12;c.gustLevel=0;c.point(direction*PI*.5f);
   for(int i=0;i<860;i++){
    Controls in;
    if(i>50){in.gas=k==27;in.fly=k==29;in.boost=k==16||k==18;}
    g.advance(in);
   }
   V dp=g.sim->origin()-g.sim->start;
   check(dp.y()>6&&dp.x()*direction>3,"takeoff and lateral drift");
   check(g.sim->pieceCount()==0,"normal flight preserves mounts");
  }
 }
}
static void projectileWind(){
 Plan p;p.preset(33);Simulation s(p);
 auto& c=s.space->climate;c.wind=16;c.gustLevel=0;
 for(int type=0;type<=6;type++)for(int dir:{-1,1}){
  s.missiles.clear();c.point(dir*PI*.5f);
  V start(20,170,0);s.shoot(start,-Z,type);
  for(int i=0;i<40;i++)s.stepWeapons(1.f/120);
  check(s.missiles.size()==(type==4?10:1),"finite flight");
  V delta=s.missiles[0].p-start;
  check(delta.x()*dir>.1f&&delta.y()<0&&delta.z()<-8,"wind and gravity along a swept shot");
 }
}
static void smoothKeys(){
 float last=2;
 for(int i=0;i<3;i++){
  Keyboard k;k.style=i;Controls c;
  c.turn=c.gas=c.slew=c.tilt=c.lift=c.fly=c.pitch=c.roll=c.down=c.boost=c.brake=c.hand=1;
  Controls a=k.sample(c,1.f/120,true,false);
  for(float v:{a.turn,a.gas,a.slew,a.tilt,a.lift,a.fly,a.pitch,a.roll,a.down,a.boost,a.brake,a.hand})
   check(v>0&&v<.14f,"small first step");
  check(a.turn<last,"three different rise times");last=a.turn;
  for(int t=0;t<120;t++)k.sample(c,1.f/120,true,false);
  check(k.out.turn==1&&k.out.fly==1&&k.out.pitch==1,"full deflection");
  c.turn=-1;
  check(k.sample(c,1.f/120,true,false).turn>.85,"no instantaneous reversal");
  for(int t=0;t<150;t++)k.sample(c,1.f/120,true,false);
  check(k.out.turn==-1,"held opposite input");
  k.clear();check(k.out.fly==0&&k.state.turn==0,"reset axes");
 }
}
static void freeFallFleet(){
 int n=0;
 for(int k=0;k<int(size(titles));k++){
  if(k==4)continue; // empty workshop
  Plan p;p.preset(k);p.zone=8;Play g;g.start(p,false,21);
  auto& s=*g.sim;
  for(int t=0;t<960;t++){
   g.advance({});
   if(t>400&&s.pieceCount()&&s.maxDent>.01f)break;
  }
  printf("%d %s: %.3f m, %d fragments\n",k,titles[k],s.maxDent,s.pieceCount());fflush(stdout);
  check(s.origin().y()<12&&s.maxDent>.01f&&s.pieceCount()>0,"deformation and separation in unpowered free fall");
  ++n;
 }
 check(n==38,"entire fleet");
}
static void levelsAndLift(){
 Play g;Plan p;p.preset(33);p.zone=8;g.start(p,false,20);
 auto& s=*g.sim;auto& lift=s.space->lift;
 auto surface=[&](V at){
  V from=at+2*Y,to=at-Y;
  btCollisionWorld::ClosestRayResultCallback hit(from,to);hit.m_collisionFilterMask=1;
  s.world.rayTest(from,to,hit);
  check(hit.hasHit()&&abs(hit.m_hitPointWorld.y()-at.y())<.05f,"level accessible at stated elevation");
 };
 for(int i=0;i<=20;i++)surface(Heights::spawn(i));
 for(int i=1;i<=8;i++)surface({690,10.f*i,24});
 check(lift.callFloor({666,65.6f,63})==13&&lift.callFloor({666,.6f,96})==0,"call lift at either entrance");
 check(lift.callFloor({666,0,81})==-1&&lift.callFloor({641,35,23})==-1,"ride and normal driving do not call lift");
 auto* cargo=g.place(g.single(Crate),pos({670,.04,81}));
 for(int t=0;t<2200;t++){
  if(t==100)lift.command(16);
  g.advance({});
  check(abs(lift.speed)<6.01&&g.onLift(),"continuous ride");
 }
 check(lift.height==80&&cargo->origin().y()>80&&s.pieceCount()==0,"car and freight delivered");
 lift.command(lift.callFloor({666,65.6f,63}));
 for(int i=0;i<640;i++)g.advance({});
 check(lift.ready(13)&&g.onLift()&&abs(cargo->origin().y()-65)<2,"descend to selected deck");
}
static void cascadeCourse(){
 Play g;Plan p;p.preset(33);p.zone=8;g.start(p,false,18);
 for(int i=0;i<3700&&g.landed<4;i++){
  Controls c;c.gas=g.sim->speed<18;g.advance(c);
 }
 check(g.landed==4,"reach all four successive landing zones");
}
