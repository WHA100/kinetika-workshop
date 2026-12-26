static void sharedSuite(){
 Play w;Plan p;p.preset(33);w.start(p);
 auto* home=w.sim.get();
 V start=home->start;
 Plan guest;guest.preset(34);
 auto* coupe=w.place(guest,pos(start+X*6));
 check(coupe->ground==home->ground&&coupe->world.residents.size()==2,"one world");
 for(int i=0;i<80;i++)w.advance({});
 w.walk();
 // The exit point is next to the original passenger door. Step across
 // the gap until the other driver's door is closer.
 w.player->setWorldTransform(pos(start+V(4.2,1.02,0)));
 w.scan();check(w.nearby&&w.closestSeat==coupe,"nearest assembled car");
 w.enter(w.nearby);
 check(w.sim.get()==coupe&&home->power()!=coupe->power(),"own power");
 Controls c;c.gas=1;
 for(int i=0;i<185;i++)w.advance(c);
 check(w.sim->speed>5&&abs(home->speed)<1,"independent controls");
 w.resetMap(p);
 check(w.layout.size()==1&&w.sim->world.residents.size()==2,"reset restores placement");
 w.undoPlacement();
 check(w.layout.empty()&&w.sim->world.residents.size()==1,"undo");
 auto* s=w.place(guest,pos(start-Z*13,Q(Y,PI)));
 for(int i=0;i<320;i++)w.advance({});
 check(s->asleep,"parked car sleeps");
 w.sim->links.at(0).body->setLinearVelocity(-Z*44.f);
 for(int i=0;i<95;i++)w.advance({});
 printf("collision %.3f m vs %.3f m, %d and %d pieces\n",w.sim->maxDent,s->maxDent,w.sim->pieceCount(),s->pieceCount());
 check(!s->asleep&&w.sim->maxDent>.01&&s->maxDent>.01,"damage on both vehicles");
 check(s->pieceCount()&&w.sim->pieceCount(),"both cars shed components");
 w.start(p);
 for(int k=0;k<Count;k++){
  auto* item=w.place(w.single(k),pos(start+X*9+Y*2));
  for(int j=0;j<3;j++)w.advance({});
  check(item->nodesCount()&&isfinite(item->origin().y()),"place all standalone parts");
  w.undoPlacement();
 }
 for(int j=0;j<44;j++)w.place(w.single(Block),pos(start+X*(6.f+j*1.7f)+Y*2));
 for(int i=0;i<5;i++)w.advance({});
 check(w.sim->world.residents.size()==45&&w.others.back()->origin().y()<2.272,"simultaneous independent parts");
}
static void driftSuite(){
 for(int k:{33,34,35}){
  Play g;Plan p;p.preset(k);g.start(p);
  for(int i=0;i<510;i++){
   Controls c;c.gas=i>=60;c.turn=i>=360&&i<422;c.hand=i>=377&&i<410;
   g.advance(c);
  }
  printf("drift %d score %f\n",k,g.sim->bestChain);
  check(g.sim->bestChain>15&&g.sim->speed>10&&!g.tracks.empty()&&g.sim->broken.empty(),"controlled slide");
 }
 Plan p;p.preset(33);p.zone=8;Simulation parking(p);
 bool mid=false,roof=false;
 for(int i=0;i<2600;i++){
  Controls c;c.gas=parking.speed<10;
  parking.step(c,1.f/120);
  V a=parking.base().getOrigin();
  if(a.z()<50&&a.z()>45&&abs(a.y()-5)<.51)mid=true;
  if(a.z()<-4&&abs(a.y()-10)<.51){roof=true;break;}
 }
 printf("garage at %.3f %.3f %.3f\n",parking.origin().x(),parking.origin().y(),parking.origin().z());
 check(mid&&roof&&parking.broken.empty(),"drive up two consecutive ramps");
}
static void climateSuite(){
 Climate c;check(c.sun()>.99&&c.grip(O)==1,"day");
 c.hour=23.99;c.step(2);
 check(c.hour<1&&c.sun()<.01,"midnight");
 c.cycle=false;float h=c.hour;c.step(45);check(c.hour==h,"hold clock");
 c.weather=2;
 check(c.grip(O)<.8&&c.grip({621,2,6})==1,"weather and shelter");
 Plan p;p.preset(33);
 float v[3];
 for(int j=0;j<3;j++){
  Simulation s(p);s.space->climate.weather=j==1?1:j==2?4:0;
  Controls gas;gas.gas=1;
  for(int i=0;i<250;i++)s.step(gas,1.f/120);
  v[j]=s.speed;
 }
 printf("dry %.1f wet %.1f snow %.1f\n",v[0],v[1],v[2]);
 check(v[0]>v[1]&&v[1]>v[2],"wet traction");
 Play game;game.start(p);game.sim->space->climate.wind=24;
 auto* cargo=game.place(game.single(Crate),pos(game.sim->start+V(7,15,0)));
 float x=cargo->origin().x();for(int j=0;j<90;j++)game.advance({});
 check(cargo->origin().x()>x+.21f,"crosswind moves airborne load");
}
static void newGunSuite(){
 for(int type:{3,4,5}){
  Play g;Plan p;p.preset(33);g.start(p);
  auto* s=g.place(p,pos(g.sim->start+X*11));
  for(int n=0;n<60;n++)g.advance({});
  g.walk();g.kit.selected=type;
  V delta=s->base()*V(0,.63f,0)-g.eyePoint();
  g.look=atan2f(-delta.x(),-delta.z());g.tilt=asinf(delta.normalized().y());
  g.kit.trigger=true;g.silent=true;
  for(int n=0;n<95;n++)g.advance({});
  check(g.kit.rounds[type]==Play::Loadout::capacity[type]-1,"single shot");
  printf("weapon %d hit %d scars %zu\n",type,s->struck,s->scars.size());
  check(s->struck&&!s->scars.empty()&&g.sim->scars.empty(),"damage belongs to second vehicle");
 }
}
