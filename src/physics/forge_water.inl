#include "forge_displacement.inl"
struct WaterCell {
 int id;
 V local;
 bool bow;
 float capacity,rate;
 float litres=0,limit=0,budget=0;
};
vector<WaterCell> trimCells;
map<int,float> compartmentWater;
float transferLps=0,bilgeLps=0,dryMass=-1;
V dryInertia=O;
void prepareBallast(){
 // A central tank (including v2.34 designs) has two internal compartments.
 // Separate tanks pump at their actual positions, even on a shifted blueprint.
 float front=1.e6f,rear=-front;
 for(int id:marineParts){
  const auto& p=*plan.find(id);
  if(p.forge.module==5)compartmentWater[id]=0;
  if(p.forge.module!=6)continue;
  front=min(front,p.p.z());rear=max(rear,p.p.z());
 }
 float middle=.5f*(front+rear);
 float total=0;
 for(int id:marineParts)if(auto p=plan.find(id);p->forge.module==6)total+=p->forge.tune;
 float scale=min(1.f,1000000.f/max(1.f,total));
 for(int id:marineParts){
  const auto& p=*plan.find(id);
  if(p.forge.module!=6)continue;
  float cap=p.forge.tune*scale;
  float rate=p.forge.pump?float(p.forge.pump):max(30.f,cap/6.f);
  if(abs(p.p.z()-middle)<.05f){
   for(int sign:{-1,1})trimCells.push_back({id,p.p+Z*(sign*.5f*p.extent().z()),sign<0,cap*.5f,rate*.5f});
  }else trimCells.push_back({id,p.p,p.p.z()<middle,cap,rate});
 }
}
void pumpBallast(Controls c,float dt,float& available,V velocity,float fullL){
 auto& hull=links.at(0);
 float gravity=space->gravity;
 float powerPerLitre=max(1.f/35.f,gravity*(2.f+waterDepth)/700.f);
 float maxLitres=max(0.f,available)*dt/powerPerLitre;
 float totalBudget=0;
 usableBallastLitres=ballastLitres=0;
 for(auto& cell:trimCells){
  float health=sat(condition(cell.id));
  cell.limit=cell.capacity*health;
  cell.budget=cell.rate*health*dt;
  cell.litres=min(cell.litres,cell.limit);
  usableBallastLitres+=cell.limit;
  ballastLitres+=cell.litres;
  totalBudget+=cell.budget;
 }
 // Bilge pumps share the installed flow and power budget with ballast.
 // Hold U after draining to direct all of it to leaking compartments.
 float budget=min(maxLitres,totalBudget);
 float bilge=c.lift>0?min(floodLitres,budget*(ballastLitres>0?.25f:1.f)):0;
 if(bilge>0){
  for(auto& [id,water]:compartmentWater)water*=max(0.f,1.f-bilge/floodLitres);
  floodLitres=max(0.f,floodLitres-bilge);
 }
 bilgeLps=bilge/dt;
 budget-=bilge;
 for(auto& cell:trimCells)cell.budget*=budget/max(1.e-8f,totalBudget);
 neutralBallastLitres=fullL-hull.mass-floodLitres;
 if(c.down>0||c.lift>0||available<=0||usableBallastLitres<=0||!space->waterEnabled||!WorldPhysics::pool(origin()))depthHold=false;
 // A controller requests tank volume, never a force or a change to the pose.
 // Lower pump authority reduces feedback bandwidth to avoid limit cycling.
 float request=clamp(c.down-c.lift,-1.f,1.f)*budget;
 if(depthHold){
  float m=hull.mass+ballastLitres+floodLitres;
  float rate=budget/dt;
  float omega=clamp(cbrtf(.75f*gravity*rate/max(.01f,m)),.055f,.75f);
  float acceleration=omega*omega*(depthTarget-waterDepth)+1.8f*omega*velocity.y();
  float correction=clamp(m*acceleration/max(.1f,gravity),-rate/omega,rate/omega);
  float target=clamp(neutralBallastLitres+correction,0.f,usableBallastLitres);
  request=clamp(target-ballastLitres,-budget,budget);
 }
 if(immersion<=0)request=min(0.f,request);
 // A transfer is limited by both ends of the hose. Scale proportionally
 // so neither the tank order nor the number of mounted tanks biases a side.
 auto possible=[&](bool fill,int side){
  float sum=0;
  for(auto& cell:trimCells)if(side<0||cell.bow==side)
   sum+=min(cell.budget,fill?cell.limit-cell.litres:cell.litres);
  return sum;
 };
 auto distribute=[&](bool fill,int side,float amount){
  float ratio=sat(amount/max(1.e-8f,possible(fill,side)));
  for(auto& cell:trimCells)if(side<0||cell.bow==side){
   float move=ratio*min(cell.budget,fill?cell.limit-cell.litres:cell.litres);
   cell.litres=clamp(cell.litres+(fill?move:-move),0.f,cell.limit);
   cell.budget=max(0.f,cell.budget-move);
  }
 };
 // Automatic levelling yields to the pilot until depth hold is rearmed.
 // Predict the attitude one roll-off time ahead and reserve flow for depth.
 if(c.trim!=0)manualTrim=true;
 if(depthHold&&!manualTrim&&immersion>.98f&&budget>0){
  float rate=(base().getBasis().transpose()*hull.body->getAngularVelocity()).x()*RAD2DEG;
  float predicted=trimDegrees+1.5f*rate;
  float spare=.62f*sat(1.f-abs(request)/budget);
  if(abs(predicted)>.12f)c.trim=clamp(predicted*.12f,-spare,spare);
 }
 float transfer=0;
 if(c.trim!=0&&budget>0){
  bool forward=c.trim>0;
  float sign=forward?1.f:-1.f;
  float bow=0,bowCapacity=0;
  for(auto& cell:trimCells)if(cell.bow){bow+=cell.litres;bowCapacity+=cell.limit;}
  float bias=bow-ballastLitres*bowCapacity/usableBallastLitres;
  float limit=max(0.f,.44f*usableBallastLitres-sign*bias);
  float angleLimit=sat((15.f+sign*trimDegrees)/4.f);
  transfer=min({possible(true,forward),possible(false,!forward),limit})*sat(abs(c.trim))*angleLimit;
  distribute(true,forward,transfer);distribute(false,!forward,transfer);
  transferLps=sign*transfer/dt;
 }
 float delta=min(abs(request),possible(request>0,-1));
 distribute(request>0,-1,delta);
 pumpLps=copysignf(delta/dt,request);
 float pumpPower=min(available,powerPerLitre*(delta+2.f*transfer+bilge)/dt);
 waterPowerKW+=pumpPower;available-=pumpPower;
 // The dry reference frame stays fixed for the contact solver and visuals.
 // Added mass and diagonal inertia enter Bullet. An off-centre weight adds
 // its moment only, since gravity already acts on the entire moving mass.
 V moment=O,extraInertia=O;
 auto load=[&](V position,float kg){
  V arm=position-hull.com;moment+=arm*kg;
  extraInertia+=(ONE*arm.length2()-arm*arm)*kg;
 };
 bowLitres=sternLitres=0;
 for(auto& cell:trimCells){
  (cell.bow?bowLitres:sternLitres)+=cell.litres;
  load(cell.local,cell.litres);
 }
 ballastLitres=bowLitres+sternLitres;
 for(auto& [id,water]:compartmentWater)if(water>0)load(plan.find(id)->massCenter(),water);
 if(dryMass!=hull.mass){
  dryMass=hull.mass;dryInertia=sectionInertia(0,hull);
 }
 hull.body->setMassProps(dryMass+ballastLitres+floodLitres,dryInertia+extraInertia);
 hull.body->updateInertiaTensor();
 hull.body->applyTorque((base().getBasis()*moment).cross(-Y*gravity));
}
void marineStep(Controls c,float dt){
 auto b=links.at(0).body;
 wetVolume=immersion=waterDepth=propellerThrust=transferLps=bilgeLps=pumpLps=0;
 if(b->isStaticOrKinematicObject()||links[0].retired||dt<=0){depthHold=false;return;}
 V center=b->getCenterOfMassPosition(),velocity=b->getLinearVelocity();
 auto root=base();auto basis=root.getBasis();auto inv=basis.transpose();
 float gravity=space->gravity,time=space->climate.time;
 trimDegrees=asinf(clamp(-(basis*Z).y(),-1.f,1.f))*RAD2DEG;
 bool pool=space->waterEnabled&&WorldPhysics::pool(center);
 if(pool)waterDepth=max(0.f,WorldPhysics::waterHeight(center,time)-center.y());
 WetVolume water,propellers;
 float capacity=0,props=0,planes=0,disk=0;
 float shaft=power();
 floodLitres=0;
 for(int id:marineParts){
  const auto& p=*plan.find(id);
  const auto& s=p.forge;
  if(broken.count(id)){
   if(s.module==5)compartmentWater[id]=0;
   continue;
  }
  T t=root*p.local();V d=p.size(),point=t.getOrigin();
  bool inside=space->waterEnabled&&WorldPhysics::pool(point);
  float level=inside?WorldPhysics::waterHeight(point,time):0;
  if(s.module==5){
   float full=Forge::displacement(p);capacity+=full;
   auto& leaked=compartmentWater[id];
   if(inside){
    auto section=submergedHull(p,t,level);
    water.merge(section);
    float wet=sat(section.volume/max(full,1.e-10f));
    if(wet>0){
     V pressure=section.moment/section.volume;
     V relative=b->getVelocityInLocalPoint(pressure-center)-WorldPhysics::waterCurrent(pressure,time);
     V area=V(d.y()*d.z(),d.x()*d.z(),d.x()*d.y()*.24f)*wet;
     waterDrag(b,pressure,relative,t.getBasis(),area,sat(full/plan.watercraft.displacement),dt);
     // A damaged sealed compartment floods independently. The leak scales
     // with pressure head. Holes created in KPL already remove the seal.
     float voidL=max(0.f,1000.f*(full-p.boxVolume*p.scale.x()*p.scale.y()*p.scale.z()));
     float damage=max(0.f,1.f-condition(id)-.04f);
     float breach=.0018f*damage*powf(full,2.f/3.f);
     float head=max(0.f,level-pressure.y());
     leaked=min(voidL,leaked+dt*620.f*breach*sqrtf(2.f*gravity*head)*wet);
    }
   }
   floodLitres+=leaked;
  }else if(inside&&(s.module==7||s.module==8)){
   float extent=(t.getBasis().absolute()*d).y()*.5f;
   float wet=WorldPhysics::submerged(point.y()-extent,point.y()+extent,level);
   float effect=wet*condition(id)*(s.tune*.01f);
   if(s.module==7){
    props+=effect;disk+=effect*d.x()*d.y()*PI*.25f;
    if(effect>0){
     propellers.add(point,effect);
     if(shaft>0)rotorPhase[id]=remainderf(rotorPhase[id]+dt*c.gas*sat(effect)*35.f,2*PI);
    }
   }else{
    // Opposite deflections fore and aft generate a pitching couple.
    float area=d.x()*d.z()*abs((quatRotate(p.q,Y)).y());
    planes+=effect*area*abs(p.p.z()-links.at(0).com.z());
   }
  }
 }
 if(capacity>0)immersion=sat(water.volume/capacity);
 wetVolume=water.volume;
 pumpBallast(c,dt,shaft,velocity,1000.f*capacity);
 floodFraction=capacity>0?sat(.001f*floodLitres/capacity):0;
 if(water.volume<=0){buoyancyCenter=center;return;}
 b->activate(true);
 float mass=1.f/b->getInvMass();
 buoyancyCenter=water.moment/water.volume;
 b->applyForce(Y*min(1000.f*gravity*wetVolume,mass*gravity*3.f),buoyancyCenter-center);
 V v=inv*(velocity-WorldPhysics::waterCurrent(center,time));
 b->applyCentralForce(basis*(-v*min(.18f*immersion,.5f/dt)*mass));
 V omega=inv*b->getAngularVelocity(),invI=b->getInvInertiaDiagLocal(),torque=O;
 for(int i=0;i<3;i++)if(invI[i]>0)torque[i]=-omega[i]*min(4.5f*immersion,.5f/dt)/invI[i];
 // An immersed screw is limited independently by disk area and shaft power.
 float watts=1000.f*shaft*sat(props)*sat(abs(c.gas));
 if(watts>0&&disk>0){
  float thrust=min({cbrtf(2000.f*disk*watts*watts),watts/max(1.f,abs(v.z())),mass*4.5f});
  propellerThrust=copysignf(thrust,c.gas);
  b->applyForce(basis*(-Z*propellerThrust),propellers.moment/props-center);
  waterPowerKW+=watts*.001f;
 }
 float flow=min(1.f,abs(v.z())*.35f+abs(propellerThrust)/max(1.f,mass*6));
 if(invI.y()>0)torque[1]+=c.turn*flow*immersion*2.7f/invI.y();
 if(invI.x()>0&&planes>0){
  // Dynamic pressure of the local stream plus the actuator-disk inflow.
  // Limit commanded angular acceleration when several planes share a wake.
  float wake=disk>0?abs(propellerThrust)/(2000.f*disk):0;
  torque[0]+=c.tilt*min(3.6f/invI.x(),550.f*planes*(v.z()*v.z()+wake));
 }
 b->applyTorque(basis*torque);
}
