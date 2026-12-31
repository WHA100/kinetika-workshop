static void forgePhysics(){
 auto temp=fs::temp_directory_path()/("kinetika-forge-"+to_string(chrono::steady_clock::now().time_since_epoch().count()));
 fs::create_directories(temp);
 Str error;
 auto checkRays=[&](Part p,V center,V wall,V axis){
  Plan plan;plan.preset(4);p.id=plan.next++;p.p=Y;plan.parts.push_back(p);
  Simulation sim(plan);
  auto ray=[&](V at){
   T t=sim.pose(p);
   V from=t*(at-axis*.25f),to=t*(at+axis*.25f);
   btCollisionWorld::ClosestRayResultCallback hit(from,to);sim.world.rayTest(from,to,hit);
   return hit.m_collisionObject==sim.links.at(0).body;
  };
  check(!ray(center)&&ray(wall),"open channel with a solid wall in Bullet");
  auto& skin=sim.soft.at(p.id);
  auto sites=Forge::nodes(p);
  check(sites.size()==90&&skin.beams.size()>100,"generated physics network");
  for(int j=0;j<90;j++)check(skin.nodes[j].start==sites[j],"preview nodes match physical sites");
  check((Procedural::localInertia(p,p.mass())*sim.links.at(0).body->getInvInertiaDiagLocal()-ONE).length()<.001f,
        "actual inertia reaches Bullet");
 };
 for(int k=0;k<10;k++){
  ForgeSpec s;s.name="Секция "+to_string(k);s.shape=k;s.hollow=Forge::supportsHollow(k);Forge::normalize(s);
  Part p=Forge::make(s);ForgeSpec parsed;
  check(p.forged()&&p.mass()>0&&isfinite(p.mass())&&!Forge::mesh(p).empty()&&!Forge::mounts(p).empty(),"shape rebuild");
  check(Forge::decode(Forge::encode(s),parsed,error)&&s==parsed,"KPL roundtrip");
  if(k==0||k==3||k==7)checkRays(p,O,X*.041f,Z);
 }
 ForgeSpec box;box.name="Профиль 120";box.shape=1;box.width=120;box.height=80;box.length=200;box.wall=8;box.hollow=true;
 auto shell=Forge::make(box);
 float expected=.2f*(.12f*.08f-.104f*.064f)*7850;
 check(abs(shell.mass()-expected)<.0001f,"tube excludes hollow core");
 checkRays(shell,O,X*.056f,Z);
 box.ops.push_back({0,0,0,0,0,30,30,180,true});
 auto cut=Forge::make(box);
 check(cut.forged()&&cut.mass()<shell.mass()&&Forge::resolution(cut)>0,"transverse subtraction reduces mass");
 checkRays(cut,O,Z*.07f,X);
 auto extra=box;extra.ops.push_back({1,2,0,44,0,40,16,75,false});
 auto joined=Forge::make(extra);
 check(joined.forged()&&joined.mass()>cut.mass(),"box union adds material only outside existing solid");
 auto detached=extra;detached.ops.back().y=250;
 check(!Forge::make(detached).forged(),"disconnected CSG rejected");
 auto empty=box;empty.ops[0]={1,2,0,0,0,400,400,400,true};
 check(!Forge::make(empty).forged(),"empty CSG rejected");
 const Str piston=R"KPL(part "Piston_86" {
    material aluminum
    geometry {
        cylinder(radius: 43, height: 55)
        subtract cylinder(radius: 38, height: 45)
        subtract ring(radius: 43, depth: 2)
        subtract hole(axis: X, diameter: 22)
    }
    physics {
        type: deformable
        resolution: 5mm
        mass: auto
        strength: auto
        thermal: true
    }
    connector "wrist_pin" {
        type: revolute
        axis: X
    }
})KPL";
 ForgeSpec spec;
 check(Forge::decode(piston,spec,error),"Piston_86 recipe");
 Part p=Forge::make(spec);
 check(p.forged()&&p.forge.material==2&&p.forge.width==86&&p.forge.length==55,"piston parameters");
 auto anchors=Forge::mounts(p);
 check(anchors.size()==3&&(anchors[1]-anchors[0]).normalized().dot(X)>.999f,"wrist pin axis");
 checkRays(p,(anchors[0]+anchors[1])*.5f,Z*.019f,X);
 auto file=temp/"test.kpart";
 check(Forge::write(file,extra,error),"write kpart");
 ForgeSpec restored;
 check(Forge::read(file,restored,error)&&restored==extra,"read editable kpart");
 restored.ops[0].width=45;
 Part modified=Forge::make(restored);
 check(modified.mass()<joined.mass(),"edit reopened cut");
 Plan plan;plan.preset(4);p.id=1;modified.id=2;modified.p=X*.25f;modified.scale=V(.9f,.8f,1.1f);
 plan.parts={p,modified};plan.next=3;
 auto path=(temp/"test.kin").string();
 check(plan.save(path),"save embedded recipes");
 fs::remove(file);Plan loaded;
 check(loaded.load(path)&&loaded.parts.size()==2&&loaded.parts[0].forge==spec&&loaded.parts[1].forge==restored&&
       abs(loaded.mass()-plan.mass())<1.e-5f,"rebuild without external kpart");
 ForgeSpec reopened=loaded.parts[1].forge;reopened.wall=6;
 check(Forge::make(reopened).mass()<modified.mass(),"edit embedded recipe");
 Str text=Forge::encode(extra),bad=text;bad.replace(bad.find("width 120"),9,"width -1");
 for(const auto& invalid:{bad,text+" garbage",text.substr(0,text.size()-1),Str(9000,'A'),Forge::encode(empty)})
  check(!Forge::decode(invalid,restored,error)&&restored==loaded.parts[1].forge,"invalid KPL must preserve current recipe");
 ofstream(path,ios::app)<<"K 1 8000 invalid\n";
 check(!loaded.load(path)&&loaded.parts[0].forge==spec,"invalid embedded recipe must preserve scene");
 printf("Forge tube %.6f kg, cut %.6f kg at %.3f mm, union %.6f kg, Piston_86 %.6f kg, hulls %zu\n",
        shell.mass(),cut.mass(),Forge::resolution(cut),joined.mass(),p.mass(),p.forgeGeometry->hulls.size());
 fs::remove_all(temp);
}
