// Constraint feedback includes force at the actual hitch or pivot, not
// the impact at the opposite end of the vehicle. Do not count suspension
// preload, a hanging load or normal actuator motion as work to fracture.
void severJoint(int id){
 auto& g=links.at(id);
 if(!g.motor||g.torn)return;
 g.torn=true;wear[id]=1;shock=1;
 world.removeConstraint(g.motor);g.motor->setEnabled(false);
 for(auto* b:{g.body,links.at(g.parent).body}){
  auto* proxy=b->getBroadphaseHandle();if(!proxy)continue;
  proxy->m_collisionFilterMask|=128;
  broad.getOverlappingPairCache()->cleanProxyFromPairs(proxy,&dispatcher);
  world.updateSingleAabb(b);
 }
}
void resolveJoints(float dt){
 for(auto& [id,g]:links)if(id&&g.motor&&!g.torn){
  auto& parent=links.at(g.parent);auto& a=*plan.find(id);
  V impulse=g.feedback.m_appliedForceBodyB*dt;
  float mass=max(1.f,min(parent.mass,g.mass));
  float speed=impulse.length()/mass;
  float limit=coupling(a.k)?320.f:a.k==Ram?94.f:165.f;
  if(speed<.75f&&g.strainWork<limit)continue;
  V point=base(id)*a.p;
  // A slider can legitimately extend. Its perpendicular component is
  // still loaded by shear just like the other joints.
  float excess=max(0.f,speed-.75f);
  g.strainWork+=excess*excess;
  auto transfer=[&](int owner,V j){
   auto& f=frames.at(owner);if(!f.enabled)return;
   T inv=base(owner).inverse();
   V local=inv*point;
   V delta=inv.getBasis()*j/max(1.f,links.at(owner).mass);
   f.strike(local,delta);
   float work=delta.length()*excess*.5f;
   if(work>6)f.compress(local,delta.normalized(),work);
  };
  transfer(id,impulse);transfer(g.parent,-impulse);
  if(g.strainWork<limit)continue;
  severJoint(id);
 }
}
