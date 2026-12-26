static void nodeCatalog(){
 Plan p;p.preset(4);p.zone=7;
 // Build every catalog entry. Use a single static base and clear space
 // between parts so one load cannot masquerade as another part's response.
 for(int i=0;i<Count;i++)p.add(i,V((i%12)*11.f,6.f,(i/12)*11.f));
 Simulation s(p);
 check(s.soft.size()+s.pads.size()==Count&&s.pads.size()==1,"full catalog from tick zero");
 check(s.nodesCount()==(Count-1)*90+72,"solver population");
 int tested=0;
 for(auto& a:p.parts){
  if(a.k==Cushion)continue; // independent world nodes in the cargo suite
  auto& skin=s.soft.at(a.id);
  check(skin.beams.size()>3*skin.N&&abs(skin.mass*skin.N-a.mass())<.01f,"nodal mass and connectivity");
  int index=skin.wheel?SoftBody::ring(2,2,0):0;
  auto initial=skin.nodes[index].x;
  s.pull={a.id,index,s.nodePoint(a.id,index)+X*.03f};
  s.applyPull(1.f/120);skin.solve(1.f/120,O);
  float amount=(skin.nodes[index].x-initial).length();
  check(amount>.00005f&&skin.strain>0,"local force has to move a real node");
  for(int n=0;n<100;n++)skin.solve(1.f/120,O);
  check((skin.nodes[index].x-initial).length()<amount*.08f,"small pull springs back");
  tested++;
 }
 printf("%d carrier lattices, %zu free/contact lattice, %d nodes, %d links\n",tested,s.pads.size(),s.nodesCount(),s.beamCount());
}
static void dragNodes(){
 Plan p;p.preset(24);Play g;g.start(p);
 for(int n=0;n<100;n++)g.advance({});
 auto& s=*g.sim;
 g.look=2.28;g.camera(.25);
 Play::Projection view(g.cam,1280,760);
 int id=s.equipment[VelaNose][0],j=SoftBody::index(4,2,0);
 auto point=s.nodePoint(id,j);
 g.selectNode(view,view.project(point),true);
 check(s.pull.id==id&&s.pull.index==j,"pointer resolves displayed lattice node");
 V here=s.origin();
 s.pull.target+=V(.29,.49,-.13);
 for(int n=0;n<30;n++)g.advance({});
 auto& skin=s.soft.at(id);
 printf("Pull %.1f N: displacement %.1f cm, plastic %.1f cm, carrier displacement %.2f mm\n",s.pull.force,skin.deflection*100,skin.plastic*100,(s.origin()-here).length()*1000);
 check(s.pull.force>0&&skin.plastic>.025f&&s.hulls.count(id)&&(s.origin()-here).length()>.0001f,"coupled shape and force");
 s.pull={};for(int n=0;n<240;n++)g.advance({});
 check(s.permanent(id)>.015f&&skin.deflection>.014f,"large pull leaves a set");
 auto first=s.inspect;g.cyclePart(1);check(s.inspect!=first,"part selector");g.cyclePart(-1);check(s.inspect==first,"reverse part selector");
 float elastic[2];
 for(int i:{0,1}){
  Part a;a.k=i?Armor:Honeycomb;
  SoftBody b(a);b.nodes[0].v=X*1.1f;b.solve(1.f/120,O);elastic[i]=b.deflection;
 }
 check(elastic[0]>elastic[1],"material compliance");
}
static void motorsSuite(){
 for(auto& m:engines){
  Plan p;p.preset(4);p.add(m.kind,{0,1,0});p.add(m.cylinders?Tank:Battery,{0,2,0});
  Simulation s(p);check(s.power()==m.kw&&p.power()==m.kw,"engine ratings must match the editor");
  float launch=s.transmission(0,1,.01f),maxSpeed=s.transmission(m.top*1.09f,1,.01f);
  check(launch>0&&maxSpeed==0&&s.primary==m.kind,"force and rev limit");
  int id=s.equipment[m.kind][0];s.wear[id]=.5f;check(s.power()==m.kw*.5f,"damage changes power");
  s.energy=s.litres=0;check(s.power()==0&&s.transmission(0,1,.01f)==0,"empty source");
  int k=m.kind;for(int n=0;n<(m.cylinders?6:3);n++)k=swapMotor(k);
  check(k==m.kind,"engine swap cycle");
 }
 for(int d:{24,22,25,26}){
  Plan p;p.preset(d);p.zone=1;Simulation s(p);
  float maxDeflection=0;
  for(int n=0;n<2400&&!s.sprint.done;n++){
   Controls c;c.gas=1;s.step(c,1.f/120);
   auto& tyre=s.soft.at(s.wheels.begin()->first);
   maxDeflection=max(maxDeflection,tyre.deflection);
  }
  printf("Preset %d  %d kW  0-100 %.2f s  402 m %.2f s  trap %.1f km/h  gear %d  tyre %.1f mm\n",d,p.power(),s.sprint.split,s.sprint.elapsed,s.sprint.trap,s.gear,maxDeflection*1000);
  check(s.sprint.done&&s.sprint.split>1&&s.sprint.split<6&&s.sprint.trap>145,"complete runway");
  check(!s.dentCount()&&maxDeflection>.002f,"tyres flex without taking damage");
  check(d==25?s.gear==1&&s.energy<p.batteryCapacity():s.gear>1&&s.litres<p.fuelCapacity(),"transmission and consumption");
  if(d==26)check(s.driveCount==2,"rear-wheel drive");
  if(d==22)check(s.turbo>.5f,"boost builds under load");
 }
}
static void garageCrashes(){
 for(int d:{24,22,25,26}){
  Plan p;p.preset(d);p.zone=2;
  for(int i=0;i<4;i++){
   Play game;game.speedIndex=i;game.crashTest(p);
   for(int n=0;n<320&&!game.paused;n++)game.advance({});
   auto& s=*game.sim;
   printf("Preset %d at %.1f km/h: %d bent, %d ruptures, %.1f cm residual\n",d,s.bench.entry,s.dentCount(),s.ruptures,s.bench.residual*100);
   check(s.bench.done&&abs(s.bench.entry-game.speeds[i])<.15f,"bench contact and speed");
   check(s.dentCount()&&s.bench.residual>.003f,"front impact deformation");
   for(auto& [key,skin]:s.soft)for(auto& node:skin.nodes)
    check(isfinite(node.v.length2())&&isfinite(node.x.length2()),"finite crash nodes");
   auto& r=game.review;auto original=s.dentCount();int broken=s.ruptures;
   r.seek(game.sim,0);check(game.sim->dentCount()==0&&!game.sim->ruptures,"rewind wear");
   r.seek(game.sim,int(r.frames.size())-1);
   check(game.sim->dentCount()==original&&game.sim->ruptures==broken,"scrub permanent set");
   r.finish(game.sim);
  }
 }
}
