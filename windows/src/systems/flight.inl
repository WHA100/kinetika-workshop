// Surface forces use local velocities including angular velocity.
// Body axes are X right, Y up, Z aft.
float flight(const Controls& c,float dt){
 auto& core=links[0];auto b=core.body;
 auto axes=base().getBasis();V up=axes*Y,vel=b->getLinearVelocity(),omega=axes.transpose()*b->getAngularVelocity();
 float used=0,flow=0,jetUse=0,maxLift=0,bellLift=0;bool powered=power()>0;
 bool stabilized=available(Gyro)>.25f&&(powered||available(Bell)>.02f)&&assist;
 float rho=space->climate.airDensity(origin().y());
 flapAngle=approach(flapAngle,flaps?.48f:0.f,dt*1.36f);
 aeroLift=liftForce=boostForce=0;
 for(auto& a:plan.parts){
  if(a.k==Bell)bellLift+=rating(Bell)*thrustFactor(a)*quatRotate(a.q,Y).y();
  bool enabled=a.k==Thruster?energy>0:powered;
  if(enabled&&(rotorLift(a.k)||a.k==Thruster))maxLift+=max(0.f,rating(a.k)*thrustFactor(a));
 }
 float collective=c.fly;
 if(hover&&stabilized&&maxLift>0){
  float target=6*c.fly-4*c.down;
  collective=sat((space->gravity+clamp((target-vel.y())*2.35f,-6.f,6.f))*totalMass/maxLift/max(.45f,up.y()));
 }
 for(auto& a:plan.parts){
  if(broken.count(a.id)||!connected(a.group())){output[a.id]=0;continue;}
  int k=a.k;
  if(k==TailRotor){
   rotorPhase[a.id]=remainderf(rotorPhase[a.id]+dt*collective*condition(a.id)*83.f,2*PI);
   continue;
  }
  if(k==IonWing||k==IonTail){
   auto t=pose(a);Body* axle=links[a.group()].body;
   V rel=t.getOrigin()-axle->getCenterOfMassPosition();
   float u=max(0.f,-stream(axle,rel).dot(t.getBasis()*Z));
   float q=.5f*rho*u*u*a.size().x()*a.size().z()*condition(a.id);
   axle->applyForce(t.getBasis()*(Z*.135f-Y*(k==IonWing?.90f:1.40f))*q,rel);
   continue;
  }
  if(k==VaneFin){
   T t=pose(a);Body* body=links[a.group()].body;
   V rel=t.getOrigin()-body->getCenterOfMassPosition(),normal=t.getBasis()*X;
   V v=stream(body,rel);
   body->applyForce(-normal*(rho*a.size().y()*a.size().z()*.73f*v.dot(normal)*min(v.length(),240.f)*condition(a.id)),rel);
   continue;
  }
  bool forgedWing=a.forged()&&a.forge.module==4;
  if(!(forgedWing||booster(k)||wing(k)||k==Canard||k==Flaps||k==Splitter||k==Fin||k==Stabilizer||k==Spoiler||k==Airbrake))continue;
  Body* body=links[a.group()].body;
  T t=pose(a);V rel=t.getOrigin()-body->getCenterOfMassPosition();
  // The left high wing is a mirrored mesh. Its aerodynamic chord
  // still faces forward with the other wing.
  if(k==LongWing&&count(Swift)&&a.p.x()<0)t*=pos(O,Q(Y,PI));
  V local=t.getBasis().transpose()*stream(body,rel);
  float health=condition(a.id);
  if(booster(k)){
   float input=(k==Rocket||k==Bell)?(burn>0?c.boost:0):gasJet(k)?(litres>0?max(0.f,c.gas):0):eProp(k)?(energy>0?max(0.f,c.gas):0):((k==Thruster?energy>0:powered)?collective:0);
   if(k==Bell&&stabilized&&burn>0&&(c.fly||c.down)){
    float vTarget=-1.6f*c.down;
    float acceleration=max(0.f,space->gravity+(vTarget-vel.y())*2.8f);
    float support=sat(acceleration*totalMass/(max(1.f,bellLift)*max(.42f,up.y())));
    input+=(1-input)*support*sat(c.fly+c.down);
   }
   auto& level=output[a.id];
   level=approach(level,input,dt*(gasJet(k)?1.28f:12.f));
   if(((k==Rocket||k==Bell)&&burn<=0)||(gasJet(k)&&litres<=0)||((k==Thruster||eProp(k))&&energy<=0))level=0;
   float f=rating(k)*thrustFactor(a)*level;
   if(gasJet(k)&&fullTank)f*=sat(1.6f*(available(Tank)+available(TankXL)));
   if((eProp(k)||k==Thruster)&&capacity)f*=sat(1.6f*(available(Battery)+available(PackXL)));
   if(eProp(k)||rotorLift(k))
    rotorPhase[a.id]=remainderf(rotorPhase[a.id]+dt*level*thrustFactor(a)*46.f,2*PI);
   V axis=thrustAxis(k);
   if(k==Bell){
    // Gimbal torque acts at the nozzle, even with the gyro switched off.
    axis=V(.12f*c.roll,1,.12f*c.pitch).normalized();
   }
   body->applyForce(t.getBasis()*axis*f,rel);
   if(eProp(k)){
    energy=max(0.f,energy-dt*abs(f)*(.034f+abs(local.z())*.001f)/3300.f);
    boostForce+=f;
   }else if(k==Bell){flow+=abs(f)/rating(Bell);liftForce+=f;}
   else if(k==Rocket){flow+=abs(f)/8500;boostForce+=f;}
   else if(gasJet(k)){jetUse+=abs(f)*.000067f;boostForce+=f;}
   else{
    liftForce+=f;
    if(k==Thruster)energy=max(0.f,energy-dt*abs(f)*.021f/3300);
    else used+=abs(f)*.0145f;
   }
   continue;
  }
  float fwd=-local.z(),vertical=k==Fin?local.x():local.y();
  float speed2=min(65000.f,vertical*vertical+fwd*fwd);
  if(speed2<.16)continue;
  float area=k==Fin?a.size().y()*a.size().z():a.size().x()*a.size().z();
  if(k==SweepL||k==SweepR)area*=.566f;
  float pressure=.5f*rho*speed2*area*health;
  if(k==Airbrake){
   if(braking)body->applyForce(-(t.getBasis()*local.normalized())*(pressure*1.74f*max(c.hand,c.brake)),rel);
   continue;
  }
  float incidence=forgedWing?.123f:wing(k)?(count(Swift)?.162f:.123f):k==Spoiler?-.151f:k==Splitter?-.115f:0;
  if(k==Canard)incidence+=.165f*c.pitch;
  if(k==Flaps)incidence+=flapAngle*.62f;
  if(k==Stabilizer)incidence-=.18f*c.pitch;
  if(k==Fin)incidence+=.12f*c.turn;
  if(forgedWing||wing(k))incidence+=.054f*c.roll*(a.p.x()<0?-1.f:1.f);
  auto coeff=Aero::coefficients(fwd,vertical,incidence,k==Flaps?flapAngle*.51f:0.f);
  float cl=coeff.cl,cd=coeff.cd;
  if(forgedWing){float gain=a.forge.tune*.01f;cl*=gain;cd+=.038f*cl*cl;}
  if((forgedWing||wing(k))&&fwd>0){
   V point=t.getOrigin();
   float span=max(.5f,a.size().x()),range=span*2;
   btCollisionWorld::ClosestRayResultCallback surface(point,point-Y*range);
   surface.m_collisionFilterMask=1;
   world.rayTest(point,point-Y*range,surface);
   float height=surface.hasHit()?range*surface.m_closestHitFraction:range;
   if(WorldPhysics::pool(point))height=min(height,max(0.f,point.y()-WorldPhysics::waterHeight(point,space->climate.time)));
   float effect=sat(1.f-height/range);
   cl*=1.f+.25f*effect*effect;
   cd*=1.f-.12f*effect*effect;
  }
  V normal=k==Fin?X:Y;
  V force=pressure*((normal*fwd+Z*vertical)*cl-(normal*vertical-Z*fwd)*cd)/sqrtf(max(.16f,vertical*vertical+fwd*fwd));
  V worldForce=t.getBasis()*force;
  aeroLift+=worldForce.y();body->applyForce(worldForce,rel);
 }
 burn=max(0.f,burn-flow*dt);
 litres=max(0.f,litres-jetUse*dt);
 if(stabilized&&!b->isStaticObject()&&(maxLift>0||airborneDesign)){
  // Limited attitude controller. No direct position or velocity changes.
  V attitude=axes.transpose()*Y;
  float pitch=c.pitch*(count(Bell)?-.37f:.39f);
  if(maxLift>0&&collective>.02f)pitch-=c.gas*.24f;
  bool plane=count(Skylance)||count(Swift);
  float airSpeed=abs(stream(b,O).dot(axes*Z));
  if(plane)pitch=pitch*1.35f+.105f*sat((airSpeed-18)/13);
  float roll=c.roll*(count(Bell)?.37f:.58f)+c.turn*.19f;
  float pitchNow=asinf(clamp(-attitude.z(),-1.f,1.f));
  float rollNow=atan2f(attitude.x(),attitude.y());
  float tail=count(TailRotor)?min(available(TailRotor),available(TailBoom)):1.f;
  float yaw=c.turn*.82f*tail+(1-tail)*collective*2.45f;
  V target((pitch-pitchNow)*4,yaw,(roll-rollNow)*4);
  V accel=(target-omega)*8.f;
  V torque=b->getInvInertiaTensorWorld().inverse()*(axes*accel);
  float limit=(plane?max(11500.f,stream(b,O).length2()*18.f):count(MainRotor)?26500.f*sat(available(MainRotor)/count(MainRotor)):count(Bell)?37500.f:min(16500.f,4200.f+vel.length()*191.f))*min(1.f,available(Gyro));
  if(torque.length()>limit)torque=torque.normalized()*limit;
  b->applyTorque(torque);used+=torque.length()*.0012f;
 }
 return used;
}
