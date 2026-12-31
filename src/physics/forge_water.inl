// Hydrostatics and local drag for sealed KPL modules. A cylinder is
// integrated in axial slices. Each waterline cuts a circular segment in
// the unscaled local cross section, even when the axis is tilted.
struct WetVolume{
 float volume=0;
 V moment=O;
 void add(V position,float litresM3){
  volume+=litresM3;moment+=position*litresM3;
 }
};
static WetVolume submergedHull(const Part& p,T t,float level){
 WetVolume wet;
 const auto& s=p.forge;V d=p.size();
 float capacity=Forge::displacement(p);
 const auto& axes=t.getBasis();
 V extent=axes.absolute()*(d*.5f);
 if(level<=t.getOrigin().y()-extent.y())return wet;
 if(level>=t.getOrigin().y()+extent.y()){
  V centroid=p.boxCenter*p.scale;
  if(s.ops.empty()&&(s.shape==0||s.shape==1||s.shape==3||s.shape==7))centroid=s.shape==7?Z*(-3.f*d.z()/28.f):O;
  wet.add(t*centroid,capacity);return wet;
 }
 constexpr int slices=24;
 V rx=axes.getColumn(0)*(d.x()*.5f),ry=axes.getColumn(1)*(d.y()*.5f);
 float radial=hypotf(rx.y(),ry.y());
 bool rounded=s.ops.empty()&&(s.shape==0||s.shape==3||s.shape==7);
 float weights[slices],sum=0;
 for(int i=0;i<slices;i++){
  float u=(i+.5f)/slices;
  weights[i]=!rounded?1:s.shape==7?1-.5f*u:s.shape==3&&u>.17f&&u<.83f?.62f:1;
  sum+=weights[i]*weights[i];
 }
 for(int i=0;i<slices;i++){
  float factor=weights[i],dv=capacity*factor*factor/sum;
  V at=t*(Z*(d.z()*((i+.5f)/slices-.5f)));
  if(rounded&&radial*factor>.00001f){
   float h=clamp((level-at.y())/(radial*factor),-1.f,1.f);
   float chord=sqrtf(max(0.f,1-h*h));
   float area=asinf(h)+PI*.5f+h*chord;
   if(area>1.e-6f){
    V up=(rx*rx.y()+ry*ry.y())*(factor/radial);
    wet.add(at-up*(2.f*chord*chord*chord/(3.f*area)),dv*(area/PI));
   }
  }else{
   // Rectangular sections use strips along whichever axis is more upright.
   V vertical=rx,lateral=ry;
   if(abs(ry.y())>abs(rx.y()))swap(vertical,lateral);
   if(vertical.y()<0)vertical=-vertical;
   if(vertical.y()<.00001f){
    float dz=d.z()/(2*slices);
    wet.add(at,WorldPhysics::submerged(at.y()-dz,at.y()+dz,level)*dv);
   }else for(int j=0;j<8;j++){
    V p0=at+lateral*((j+.5f)*.25f-1);
    float f=sat((level-p0.y()+vertical.y())/(2*vertical.y()));
    wet.add(p0-vertical*(1-f),dv*f/8.f);
   }
  }
 }
 return wet;
}
void marineStep(Controls c,float dt){
 auto b=links.at(0).body;
 wetVolume=immersion=waterDepth=propellerThrust=0;
 if(b->isStaticOrKinematicObject()||links[0].retired)return;
 V center=b->getCenterOfMassPosition(),velocity=b->getLinearVelocity();
 float mass=1.f/b->getInvMass(),gravity=space->gravity;
 bool pool=space->waterEnabled&&WorldPhysics::pool(center);
 float level=pool?WorldPhysics::waterHeight(center,space->climate.time):0.f;
 if(pool)waterDepth=max(0.f,level-center.y());
 WetVolume water;
 float capacity=0,tanks=0,damage=0,props=0,planes=0,disk=0;
 V dragArea=O;
 for(int id:marineParts){
  const auto& p=*plan.find(id);
  if(broken.count(id))continue;
  const auto& s=p.forge;T t=base()*p.local();V d=p.size();
  if(s.module==6){tanks+=s.tune*condition(id);continue;}
  if(s.module==5){
   float full=Forge::displacement(p);capacity+=full;
   if(!pool)continue;
   auto section=submergedHull(p,t,level);
   water.moment+=section.moment;water.volume+=section.volume;
   damage+=full*(1-condition(id));
   // Projected areas in the craft frame. A slender hull has lower
   // resistance along the keel than in sway or heave.
   V bounds=btMatrix3x3(p.q).absolute()*d;
   dragArea+=V(bounds.y()*bounds.z(),bounds.x()*bounds.z(),bounds.x()*bounds.y()*.24f);
  }else if(pool){
   float extent=(t.getBasis().absolute()*d).y()*.5f;
   float wet=WorldPhysics::submerged(t.getOrigin().y()-extent,t.getOrigin().y()+extent,level);
   float effect=wet*condition(id)*(s.tune*.01f);
   if(s.module==7){
    props+=effect;disk+=effect*d.x()*d.y()*PI*.25f;
    if(effect>0&&power()>0)
     rotorPhase[id]=remainderf(rotorPhase[id]+dt*c.gas*sat(effect)*35.f,2*PI);
   }
   if(s.module==8)planes+=effect;
  }
 }
 if(capacity>0)immersion=sat(water.volume/capacity);
 if(immersion>0)floodFraction=sat(floodFraction+max(0.f,damage/capacity-.04f)*immersion*dt*.12f);
 wetVolume=water.volume*(1-floodFraction);
 float available=power();
 float pump=clamp(c.down-c.lift,-1.f,1.f);
 float tank=min(tanks,plan.watercraft.ballast);
 ballastLitres=min(ballastLitres,tank);
 if(available>0&&tank>0&&pump!=0&&(immersion>0||pump<0)){
  float previous=ballastLitres;
  ballastLitres=clamp(previous+pump*min(max(30.f,tank/6.f),available*35.f)*dt,0.f,tank);
  waterPowerKW=min(available,abs(ballastLitres-previous)/max(.001f,dt)/35.f);
  available-=waterPowerKW;
 }
 b->applyCentralForce(-Y*(ballastLitres*gravity));
 if(!pool||water.volume<=0)return;
 b->activate(true);
 b->applyForce(Y*min(1000.f*gravity*wetVolume,mass*gravity*3.f),water.moment/water.volume-center);
 auto basis=base().getBasis();auto inv=basis.transpose();
 V v=inv*velocity;
 V drag=O;
 for(int i=0;i<3;i++){
  float resistance=immersion*(430.f*dragArea[i]*abs(v[i])+.18f*mass);
  drag[i]=-v[i]*min(resistance,.7f*mass/max(dt,.00001f));
 }
 b->applyCentralForce(basis*drag);
 V omega=inv*b->getAngularVelocity(),invI=b->getInvInertiaDiagLocal(),torque=O;
 for(int i=0;i<3;i++)if(invI[i]>0)torque[i]=-omega[i]*min(4.5f*immersion,.5f/dt)/invI[i];
 // A stalled screw is limited by its wetted disk. At speed the available
 // shaft power limits force. No water at the propeller means no thrust.
 float watts=1000.f*available*sat(props)*sat(abs(c.gas));
 if(watts>0&&disk>0){
  float thrust=min({cbrtf(2000.f*disk*watts*watts),watts/max(1.f,abs(v.z())),mass*4.5f});
  propellerThrust=copysignf(thrust,c.gas);
  b->applyCentralForce(basis*(-Z*propellerThrust));
  waterPowerKW+=watts*.001f;
 }
 float flow=min(1.f,abs(v.z())*.35f+abs(propellerThrust)/max(1.f,mass*6));
 if(invI.y()>0)torque[1]+=c.turn*flow*immersion*2.7f/invI.y();
 if(invI.x()>0)torque[0]+=c.tilt*sat(planes)*flow*2.2f/invI.x();
 b->applyTorque(basis*torque);
}
