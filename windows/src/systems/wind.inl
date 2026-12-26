// Drag on a box projected on each of its own axes. Resolve crossflow
// independently of forward speed so a fast jet does not get the same
// wind impulse as a stationary container. Ignore empty carrier shells.
V stream(Body* b,V offset)const{
 return b->getVelocityInLocalPoint(offset)-space->climate.at(b->getCenterOfMassPosition()+offset);
}
void windForces(){
 const auto& weather=space->climate;
 bool windy=weather.gust()>.0001f;
 auto* primaryBody=links.at(0).body;
 auto resist=[&](Body* b,int category){
  if(!b->isInWorld()||b->isStaticOrKinematicObject()||!b->getInvMass())return;
  bool assembly=category==2||category==targetCategory;
  bool main=b==primaryBody;
  if(!windy&&!main)return;
  V center=b->getCenterOfMassPosition(),wind=weather.at(center);
  V vel=b->getLinearVelocity(),relative=wind-vel;
  float drag=count(Mono)?.36f:count(RodFrame)?.71f:count(DesertFrame)?.82f:count(IonFrame)?.43f:count(Nose)?.41f:.63f;
  if(main&&!plan.parts.empty()&&!plan.parts.front().detached){
   // Preserve the model's calibrated drag coefficient at zero wind.
   b->applyCentralForce(relative*(drag*relative.length()*weather.airDensity(0)/1.225f));
  }
  if(wind.length2()<.000001f)return;
  V lo,hi;
  b->getCollisionShape()->getAabb(pos(),lo,hi);
  V d=hi-lo;
  auto axes=b->getWorldTransform().getBasis();
  V local=axes.transpose()*relative;
  V face(d.y()*d.z(),d.z()*d.x(),d.x()*d.y());
  float rho=.5f*weather.airDensity(center.y());
  // A lattice's many spheres screen one another. A rotor disk is
  // mostly open air. Keep the cross section tied to the surviving hull.
  float exposure=category==8?.48f:category==4?.72f:1.f;
  if(assembly&&main&&!plan.parts.empty()&&!plan.parts.front().detached){
   exposure=count(MainRotor)?.123f:airborneDesign?.25f:.54f;
   if(count(Bell))exposure=.48f;
  }
  auto pressure=[&](V v){return v*v.absolute()*face;};
  V force=pressure(local);
  if(assembly&&main&&!plan.parts.empty()&&!plan.parts.front().detached){
   // The carrier already has bulk drag. Account only for the change
   // in directional loading, with lift and fin torques handled in flight.
   force-=pressure(axes.transpose()*-vel);
   if(!count(Bell))force.setZ(force.z()*.21f);
   else force.setY(force.y()*.21f);
  }
  force=axes*force*(rho*exposure);
  float limit=(assembly?38.f:92.f)/b->getInvMass();
  if(force.length2()>limit*limit)force*=limit/force.length();
  if(!b->isActive()){
   if(force.length()*b->getInvMass()<.72f)return;
   b->activate();
  }
  V arm=assembly?axes*((lo+hi)*.065f):O;
  b->applyForce(force,arm);
 };
 if(!windy){resist(primaryBody,2);return;}
 // Each resident owns precisely its own links, flexible nodes and
 // fragments. Only the original resident owns the range props.
 for(auto& owned:bodies){
  auto* b=owned.get();auto* proxy=b->getBroadphaseHandle();
  if(proxy&&!b->isStaticOrKinematicObject())resist(b,proxy->m_collisionFilterGroup);
 }
}
