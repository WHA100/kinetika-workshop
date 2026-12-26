// Deliver a real swept shot through an exported face of every part, including
// the last member of a section. No direct writes to the damage model.
static void materialMatrix(){
 struct Data{float p[3],n[3];unsigned char rgba[4];};
 int passed=0,totalPieces=0;
 for(int k=0;k<Count;k++){
  printf("Testing %s ... ",defs[k].file);fflush(stdout);
  Plan p;p.preset(4);
  if(joint(k))p.add(Plate,{0,.17,0});
  int id=p.add(k,{0,4,0});
  Simulation s(p);
  // Suspend the specimen above the ground so an impact from above
  // cannot bury a thin sheet in the ground plane before the next shot.
  for(auto& [key,link]:s.links){
   link.body->translate(Y*4);s.world.updateSingleAabb(link.body);
  }
  for(auto& [key,l]:s.pads)for(auto* node:l.nodes){
   node->translate(Y*4);s.world.updateSingleAabb(node);
  }
  auto& a=*s.plan.find(id);
  auto& g=s.links.at(a.group());
  array<Mesh,Count> model{};
  vector<float> vertices;
  ifstream f("assets/"+Str(defs[k].file)+".mesh",ios::binary);
  Data d;
  while(f.read(reinterpret_cast<char*>(&d),sizeof(d)))vertices.insert(vertices.end(),d.p,d.p+3);
  check(!vertices.empty(),"source mesh");
  model[k].vertices=vertices.data();model[k].vertexCount=int(vertices.size()/3);
  s.geometry=model.data();
  auto read=[](const float* p){return V(p[0],p[1],p[2]);};
  V at=O,dir=Y;float biggest=0;
  Cut cut=Cut::layout(k);
  vector<int> populated(cut.count());
  for(int j=0;j<int(vertices.size());j+=9){
   auto v=vertices.data()+j;
   V x=read(v),y=read(v+3),z=read(v+6);
   V n=(y-x).cross(z-x),mid=(x+y+z)/3;
   populated[cut.cell(mid/a.size())]++;
   float area=n.length();
   if(area>biggest&&mid.y()>-a.size().y()*.25f){
    biggest=area;dir=-n/area;at=mid;
   }
  }
  check(biggest>0,"visible upper surface");
  int empty=count(populated.begin(),populated.end(),0);
  check(!empty,"every piece contains actual rendered triangles");
  bool torn=false;
  for(int shot=0;shot<6&&!torn;shot++){
   auto t=s.surfacePose(a);
   V heading=t.getBasis()*dir;
   V point=t*at;
   if(k==Cushion){point=s.pads.at(id).nodes[25]->getCenterOfMassPosition();heading=-Y;}
   else point+=t.getBasis()*s.soft.at(id).displacement(at);
   V origin=point-heading*(shot?.56f:.04f);
   auto h=s.traceShot(origin,heading,2);
   if(h.id!=id){
    origin=t.getOrigin()+Y*(a.size().y()+.64f);heading=-Y;
    h=s.traceShot(origin,heading,a.size().length()+2);
   }
   if(h.id!=id){
    printf("No hit id %d at %.2f %.2f %.2f, y %.2f, deflect %.3f ",h.id,point.x(),point.y(),point.z(),t.getOrigin().y(),s.soft.at(id).deflection);
    break;
   }
   s.shoot(origin,heading,2);
   for(int n=0;n<10&&!s.missiles.empty();n++)s.step({},1.f/120);
   check(s.missiles.empty()&&s.detonations==shot+1,"swept collision");
   torn=k==Cushion?s.pads.at(id).torn:s.fragments.count(id)>0;
  }
  printf("%d shots, %d pieces\n",s.detonations,s.pieceCount());fflush(stdout);
  if(!torn){printf("FAILED %s\n",defs[k].file);continue;}
  check(s.pieceCount()>=2&&s.ruptures>0&&s.condition(id)==0,"visible fracture and equipment shutdown");
  if(k==Cushion){
   auto& pad=s.pads.at(id);
   check(pad.fractures>0&&isfinite(pad.strain),"pad tear");
  }else{
   check(s.soft.at(id).fractures>0&&s.soft.at(id).deflection>0,"deformed before separation");
   check(g.retired&&g.mass==0&&!g.body->isInWorld(),"no invisible collider after last member");
   float sum=0;
   for(auto& q:s.fragments.at(id)){
    check(q.body->isInWorld()&&q.body->getInvMass()>0,"dynamic debris");
    sum+=1.f/q.body->getInvMass();
   }
   check(abs(sum-a.mass())<max(.005f,a.mass()*.00001f),"all fragment mass accounted for");
   if(joint(k))check(g.torn&&!g.motor->isEnabled(),"release constraint");
  }
  for(int i=0;i<35;i++)s.step({},1.f/120);
  for(auto& b:s.bodies)check(isfinite(b->getCenterOfMassPosition().length2())&&isfinite(b->getLinearVelocity().length2()),"finite debris and parent");
  passed++;totalPieces+=s.pieceCount();
 }
 printf("%d/%d parts separated into %d pieces\n",passed,Count,totalPieces);fflush(stdout);
 check(passed==Count,"all catalog entries must tear under repeated hits");
}
static void secondarySuite(){
 Plan p;p.preset(24);p.zone=2;
 Simulation s(p);finishHit(s,100);
 int id=0;
 for(auto& a:p.parts)if(isWheel(a.k)&&s.broken.count(a.id)&&!s.fragments.count(a.id))id=a.id;
 check(id!=0,"initial wheel release");
 Body* tire=s.broken.at(id);
 auto mass=[&](){
  float m=s.links.at(0).mass;
  for(auto& [part,b]:s.broken){
   if(s.fragments.count(part))for(auto& frag:s.fragments.at(part))m+=1.f/frag.body->getInvMass();
   else m+=1.f/b->getInvMass();
  }
  return m;
 };
 float saved=mass();
 V point=tire->getCenterOfMassPosition();
 s.shoot(point+Y*.72f,-Y,2);
 for(int i=0;i<6;i++)s.step({},1.f/120);
 printf("tire %d position %.1f %.1f %.1f, %d blast on %d, %d pieces, dose %.2f, mass %.2f -> %.2f, distance %.2f\n",id,point.x(),point.y(),point.z(),s.detonations,s.struck,int(s.fragments.count(id)),s.loadDose[id],saved,mass(),(point-s.origin()).length());fflush(stdout);
 check(s.fragments.count(id)&&!tire->isInWorld()&&abs(mass()-saved)<.01f,"secondary fragmentation does not subtract mass twice");
 check(s.fragments.at(id).size()==4,"four wheel sectors");
 auto& skin=s.soft.at(id);
 int node=SoftBody::ring(2,2,1);
 int piece=Cut::layout(s.plan.find(id)->k).cell(skin.nodes[node].start/skin.dim);
 auto* carrier=s.fragments.at(id).at(piece).body;
 auto before=skin.nodes[node].v;
 s.pull={id,node,s.nodePoint(id,node)+Y*.45f};
 s.applyPull(1.f/120);
 check((skin.nodes[node].v-before).length()>.001f&&carrier->getTotalForce().length()>0,"local deformation of an isolated wheel fragment");
 for(auto& q:s.fragments.at(id))if(q.body!=carrier)check(q.body->getTotalForce().length()==0,"no drag force across a severed beam");
 s.pull={};
 Plan q;q.preset(24);Play g;g.speedIndex=4;g.crashTest(q);
 for(int i=0;i<300&&!g.paused;i++)g.advance({});
 auto n=g.sim->pieceCount();
 check(g.sim->links.at(0).retired&&n>8&&!g.sim->driveCount&&!g.sim->power(),"complete support failure");
 g.review.seek(g.sim,0);check(!g.sim->pieceCount(),"rewind complete failure");
 g.review.seek(g.sim,g.review.frames.size()-1);
 check(g.sim->pieceCount()==n,"all debris restored");
 g.review.finish(g.sim);
 for(int i=0;i<190;i++)g.advance({});
 check(isfinite(g.sim->origin().length2()),"post-crash camera anchor");
}

static void wreckMassSuite(){
 int tested=0;
 for(int k=0;k<int(size(titles));k++){
  Plan p;p.preset(k);if(p.parts.empty())continue;p.zone=2;
  Simulation s(p);check(s.startTest(200),"high speed impact");
  for(int n=0;n<380;n++){
   s.step({},1.f/120);
   check(isfinite(s.origin().length2()),"finite camera position");
  }
  float m=0,maxv=0;int left=0;
  for(auto& [key,link]:s.links){m+=link.mass;if(!link.retired)left++;}
  for(auto& [id,pad]:s.pads)m+=pad.mass*Lattice::N;
  for(auto& [id,b]:s.broken){
   if(s.fragments.count(id))for(auto& part:s.fragments.at(id))m+=1.f/part.body->getInvMass();
   else m+=1.f/b->getInvMass();
  }
  for(auto& b:s.bodies)if(b->isInWorld()){
   check(isfinite(b->getWorldTransform().getOrigin().length2()+b->getLinearVelocity().length2()+b->getAngularVelocity().length2()),"finite motion");
   maxv=max(maxv,b->getLinearVelocity().length());
  }
  printf("%02d count %d sections %d mass error %.6f%% v %.0f\n",k,s.pieceCount(),left,100*abs(m-p.mass())/p.mass(),maxv);fflush(stdout);
  check(s.bench.done&&abs(m-p.mass())<=.0001f*p.mass(),"whole vehicle and debris mass");
  tested++;
 }
 printf("Passed %d\n",tested);
}

