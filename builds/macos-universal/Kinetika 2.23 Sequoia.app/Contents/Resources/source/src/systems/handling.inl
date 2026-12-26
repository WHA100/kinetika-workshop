// Use the chassis's own steering geometry. The wheels on the inside of a
// turn describe smaller arcs. A trailer has its own axle reference.
int steeringMode=0;
float steeringAngle(const Part& a,const Link& g)const{
 if(a.k==RailWheel||g.axles<1)return 0;
 bool front=steerable(a);
 bool rear=!a.parent&&!front&&a.mode!=3&&a.p.z()>=g.frontLine;
 if(!front&&!rear)return 0;
 float low=sat((19.f-abs(speed))/12.f);
 if(steeringMode==2&&!a.parent&&a.mode!=3)return steer*(front?1.f:low); // parallel parking
 float ratio=steeringMode==1&&!a.parent?.61f*low:0;
 if(!front&&!ratio)return 0;
 float length=max(.3f,g.rear-g.fore);
 float center=(g.rear+ratio*g.fore)/(1+ratio);
 float curvature=tanf(steer)*(1+ratio)/length;
 float angle=atan2f((center-a.p.z())*curvature,max(.46f,1+a.p.x()*curvature));
 if(length<=.31f)return front?steer:0;
 return drift()?clamp(angle,-1.11f,1.11f):clamp(angle,-.91f,.91f);
}
float articulation() {
 float peak=0;
 for(auto& a:plan.parts)if(coupling(a.k)){
  V d=base(a.parent).getBasis().transpose()*base(a.id).getBasis()*Z;
  peak=max(peak,abs(atan2f(d.x(),d.z())));
 }
 return peak*RAD2DEG;
}
void createLattice(Part& a,V offset){
 auto& l=pads.try_emplace(a.id,a).first->second;
 auto& link=links.at(a.group());
 auto sh=make<btSphereShape>(l.radius);
 for(int i=0;i<Lattice::N;i++){
  V p=a.local()*l.local[i];
  Body* node=l.nodes[i]=create(sh,l.mass,pos(p+offset),8);
  node->setUserIndex2(a.id);
  node->setAngularFactor(0);node->setFriction(.67f);node->setRestitution(.03f);
  node->setActivationState(DISABLE_DEACTIVATION);
  node->setCcdMotionThreshold(l.radius*.65f);node->setCcdSweptSphereRadius(l.radius*.8f);
  if(a.mode%2==0&&link.mass>0&&i>=Lattice::N-Lattice::nx*Lattice::ny){
   auto pin=new btPoint2PointConstraint(*link.body,*node,p-link.com,O);
   l.pins.push_back(pin);joints.emplace_back(pin);world.addConstraint(pin,true);
  }
 }
 l.previous=l.positions();
}

void releasePins(Lattice& l){
 for(auto* pin:l.pins)if(pin->isEnabled()){
  world.removeConstraint(pin);pin->setEnabled(false);
 }
}
void tearPad(int id,Lattice& l){
 releasePins(l);l.split(true);wear[id]=1;
 // Release tension across the seam with equal opposing impulses.
 for(int i=0;i<Lattice::N;i+=Lattice::nx){
  V axis=l.nodes[i+5]->getCenterOfMassPosition()-l.nodes[i]->getCenterOfMassPosition();
  if(axis.length2()<1.e-7f)continue;
  axis.normalize();
  for(int j=0;j<6;j++)l.nodes[i+j]->applyCentralImpulse(axis*(l.mass*(j<3?-2.3f:2.3f)));
 }
}
