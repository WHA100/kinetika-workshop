// A physical cell is a closed mesh with outward winding. Clip each triangle
// to the waterline and sum signed tetrahedra about a point in that plane.
// The missing cap therefore contributes zero to both volume and moment.
// Keep the integration origin near the part even when the map is kilometres wide.
struct WetVolume{
 float volume=0;
 V moment=O;
 void add(V position,float cubicMetres){
  volume+=cubicMetres;moment+=position*cubicMetres;
 }
 void merge(const WetVolume& w){volume+=w.volume;moment+=w.moment;}
};
static WetVolume clipWater(const vector<V>& mesh,V scale,T pose,float level,float full){
 V surface=pose.getOrigin();surface.setY(level);
 V offset=pose.getOrigin()-surface;
 double volume=0,first[3]{};
 for(size_t i=0;i<mesh.size();i+=3){
  V triangle[3],cut[4];int n=0;
  for(int j=0;j<3;j++)triangle[j]=pose.getBasis()*(mesh[i+j]*scale)+offset;
  for(int j=0;j<3;j++){
   V a=triangle[j],b=triangle[(j+1)%3];
   bool wet=a.y()<0;
   if(wet)cut[n++]=a;
   if(wet!=(b.y()<0))cut[n++]=a.lerp(b,a.y()/(a.y()-b.y()));
  }
  for(int j=2;j<n;j++){
   const V &a=cut[0],&b=cut[j-1],&c=cut[j];
   double v=a.dot(b.cross(c))/6.;
   volume+=v;
   for(int axis=0;axis<3;axis++)first[axis]+=v*(a[axis]+b[axis]+c[axis])*.25;
  }
 }
 WetVolume result;
 if(volume>1.e-10){
  V local(float(first[0]/volume),float(first[1]/volume),float(first[2]/volume));
  result.add(surface+local,min(full,float(volume)));
 }
 return result;
}
// Unit envelopes close air-filled spaces only in designated sealed shapes.
// The remaining KPL solids use the actual mesh, including cut-outs.
static const vector<V>& waterEnvelope(int shape){
 static const auto envelopes=[]{
  array<vector<V>,8> result;
  for(int k:{0,1,2,3,7}){
   Forge::Builder b;
   if(k==2){
    vector<V> left,right;
    for(int j=0;j<3;j++){
     V xy=Procedural::sectionPoint(GeneratedTriangle,j);
     left.push_back(xy-Z*.5f);right.push_back(xy+Z*.5f);
    }
    b.cell(left,right);
   }else{
    ForgeSpec s;s.shape=k;s.width=s.height=s.length=1000;
    Forge::construct(b,s);
   }
   result[k]=std::move(b.g.triangles);
  }
  return result;
 }();
 return envelopes[shape];
}
static WetVolume submergedHull(const Part& p,T t,float level){
 WetVolume wet;
 const auto& s=p.forge;V d=p.size();
 float full=Forge::displacement(p);
 float extent=(t.getBasis().absolute()*d).y()*.5f;
 if(level<=t.getOrigin().y()-extent)return wet;
 bool sealed=s.module==5&&s.ops.empty()&&(s.shape==0||s.shape==1||s.shape==3||s.shape==7);
 if(level>=t.getOrigin().y()+extent){
  V centroid=sealed?(s.shape==7?Z*(-3.f*d.z()/28.f):O):p.boxCenter*p.scale;
  wet.add(t*centroid,full);return wet;
 }
 return sealed?clipWater(waterEnvelope(s.shape),d,t,level,full):
               clipWater(p.forgeGeometry->triangles,p.scale,t,level,full);
}
static WetVolume immersedSolid(const Part& p,T t,float level,float& full){
 if(p.forged()){full=Forge::displacement(p);return submergedHull(p,t,level);}
 WetVolume sum;full=0;
 auto section=[&](V d,T pose,int shape,float factor){
  float volume=d.x()*d.y()*d.z()*factor;
  full+=volume;
  float h=(pose.getBasis().absolute()*d).y()*.5f;
  if(level<=pose.getOrigin().y()-h)return;
  if(level>=pose.getOrigin().y()+h){
   sum.add(pose*(shape==2?-Y*(d.y()/6.f):O),volume);
  }else{
   float fraction=shape==1?factor:1.f;
   auto wet=clipWater(waterEnvelope(shape),d,pose,level,volume/fraction);
   wet.volume*=fraction;wet.moment*=fraction;sum.merge(wet);
  }
 };
 if(Procedural::compoundProfile(p.k)){
  Procedural::eachBox(p,[&](const PartBox& b){section(b.size,t*pos(b.center),1,1);});
 }else if(generatedPart(p.k)){
  section(p.size(),t,p.k==GeneratedRod?0:p.k==GeneratedTriangle?2:1,sectionAreaFraction(p.k));
 }else{
  // Stock open assemblies displace the volume of their material. Pneumatic
  // tyres and sealed stock tanks have trapped air. Their contours are proxies.
  V d=p.size();
  float solid=p.mass()/((p.material==5?p.custom.density:p.material?materialDensity(p.material):originalDensity(p.k))*d.x()*d.y()*d.z());
  float fill=isWheel(p.k)&&p.k!=RailWheel?.47f:p.k==Tank||p.k==TankXL||p.k==Drum?.65f:sat(solid);
  section(d,t,1,max(1.e-6f,fill));
 }
 return sum;
}
// A rigid section receives a force for each wetted part. Limit the impulse
// at the force point by its effective mass, shared by all contributing parts.
static void waterDrag(Body* b,V position,V relative,const btMatrix3x3& axes,V area,float share,float dt){
 V v=axes.transpose()*relative;
 V drag=O;
 for(int k=0;k<3;k++)drag[k]=-v[k]*abs(v[k])*area[k]*430.f;
 float magnitude=drag.length();
 if(magnitude<1.e-7f)return;
 V unit=axes*(drag/magnitude);
 V arm=position-b->getCenterOfMassPosition();
 V axis=arm.cross(unit);
 float inverse=b->getInvMass()+axis.dot(b->getInvInertiaTensorWorld()*axis);
 float limit=.65f*share*max(0.f,-unit.dot(relative))/max(inverse*dt,1.e-10f);
 b->applyForce(unit*min(limit,magnitude),arm);
}
bool ordinaryWater(Body* b,float dt){
 if(links.at(0).body==b&&plan.watercraft.mode)return marineHull;
 auto link=find_if(links.begin(),links.end(),[&](const auto& pair){return pair.second.body==b;});
 auto loose=looseContacts.find(b);
 if(link==links.end()&&(loose==looseContacts.end()||loose->second.second!=-1))return false;
 float mass=1.f/b->getInvMass(),time=space->climate.time;
 V center=b->getCenterOfMassPosition();
 WetVolume water;
 auto apply=[&](const Part& p,T pose){
  V point=pose.getOrigin();
  if(!WorldPhysics::pool(point))return;
  float full=0;
  auto wet=immersedSolid(p,pose,WorldPhysics::waterHeight(point,time),full);
  if(wet.volume<=0||full<=0)return;
  water.merge(wet);
  V d=p.size(),pressure=wet.moment/wet.volume;
  V relative=b->getVelocityInLocalPoint(pressure-center)-WorldPhysics::waterCurrent(pressure,time);
  float areaFactor=sat(wet.volume/full);
  V area=V(d.y()*d.z(),d.x()*d.z(),d.x()*d.y())*areaFactor;
  waterDrag(b,pressure,relative,pose.getBasis(),area,sat(p.mass()/mass),dt);
 };
 if(link!=links.end()){
  T root=base(link->first);
  for(auto& p:plan.parts)if(p.group()==link->first&&p.k!=Cushion&&!broken.count(p.id))apply(p,root*p.local());
 }else if(auto p=plan.find(loose->second.first))apply(*p,b->getWorldTransform());
 if(water.volume>0){
  V pressure=water.moment/water.volume;
  b->applyForce(Y*(space->gravity*min(1000.f*water.volume,3.f*mass)),pressure-center);
  b->activate(true);
  if(links.at(0).body==b){
   buoyancyCenter=pressure;wetVolume=water.volume;
   waterDepth=max(0.f,WorldPhysics::waterHeight(center,time)-center.y());
  }
 }
 return true;
}
