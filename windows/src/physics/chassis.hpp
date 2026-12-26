#pragma once
#include "assembly.hpp"
#include "grounds.hpp"
#include "fatigue.hpp"

// A co-rotating finite mass lattice shared by the parts of one articulated section.
// Coordinates are local to the moving centre, including during the four
// collision substeps. Only bulk momentum is carried by the Bullet proxy.
struct Chassis {
 static constexpr int W=5,H=3,D=13,N=W*H*D;
 struct Node {
  V ref=O,x=O,v=O,set=O;
  float mass=0,damage=0,load=0;
  bool shell=false;
 };
 struct Bond {
  int a,b;
  float length,rest,k,lambda=0,damage=0;
  bool snapped=false;
 };
 struct Obstacle {T local;V half;bool wall;};
 array<Node,N> nodes{};
 vector<Bond> bonds;
 vector<FatigueCycle> fatigue;
 float fatigueDamage=0;int fatigueCycles=0;
 void enableFatigue(){fatigue.resize(bonds.size());}
 vector<Obstacle> nearby;
 V lo=ONE*1.e5f,hi=-ONE*1.e5f,step=ONE;
 bool enabled=false,active=false,vertical=false,onFloor=false;
 int group=0,axis=2;
 // Keep points and velocities in local body space. The densest grid
 // direction follows the long axis (Y on rockets, Z along a truck).
 V gridAxes(V v)const{
  if(axis==1)return {v.z(),v.x(),v.y()};
  if(axis==0)return {v.z(),v.y(),v.x()};
  return v;
 }
 int fractured=0;
 float maxStrain=0,displacement=0,shortening=0,peak=0,absorb=1;
 V bodyAxes(V v)const{
  if(axis==1)return {v.y(),v.z(),v.x()};
  return gridAxes(v);
 }
 static int index(int i,int j,int k){return (k*H+j)*W+i;}
 // Skin coordinates remain fixed in material space when the chassis folds.
 struct Binding {
  int i;V t;
  template<class F> auto at(const F& value)const{
   auto row=[&](int j){return value(j)*(1-t.x())+value(j+1)*t.x();};
   auto layer=[&](int k){return row(k)*(1-t.y())+row(k+W)*t.y();};
   return layer(i)*(1-t.z())+layer(i+W*H)*t.z();
  }
 };
 Binding bind(V p)const{
  V uv=gridAxes((p-lo)/step);uv.setMax(O);uv.setMin({W-1.0001f,H-1.0001f,D-1.0001f});
  int i=int(uv.x()),j=int(uv.y()),k=int(uv.z());
  return {index(i,j,k),uv-V(i,j,k)};
 }
 V shift(V p)const{
  if(!active)return O;
  return bind(p).at([&](int i){return nodes[i].x-nodes[i].ref;});
 }
 float damage(V p)const{
  return bind(p).at([&](int i){return nodes[i].damage;});
 }
 static bool compatible(const Plan& plan){
  for(auto& a:plan.parts)if(a.k!=Cushion&&!joint(a.k)&&(a.group()||!plan.count(Anchor)))return true;
  return false;
 }
 void make(const Plan& plan,int id){
  group=id;
  if(!id&&plan.count(Anchor))return;
  int members=0;
  bool wheels=false;
  for(auto& a:plan.parts)if(a.group()==group&&a.k!=Cushion){
   members+=a.detached||!joint(a.k);
   wheels|=isWheel(a.k);
   vertical|=a.k==Bell||a.k==Stage;
   V extent=a.extent();
   if(isWheel(a.k))extent.setY(extent.y()*.52f);
   lo.setMin(a.p-extent);hi.setMax(a.p+extent);
  }
  if(!members)return;
  enabled=true;
  V dims=hi-lo;
  if(vertical||dims.y()>max(dims.x(),dims.z()))axis=1;
  else if(!wheels&&dims.x()>dims.z())axis=0;
  step=dims/bodyAxes(V(W-1,H-1,D-1));step.setW(0);
  // A guard transfers load directly to the rails unless a crush box
  // is mounted in series. Accessories at the rear do not soften the nose.
  for(auto& a:plan.parts)if(group==a.group()&&axis==2&&a.p.z()<lo.z()+step.z()*3.2f){
   if(a.k==Guard&&absorb==1)absorb=1.12f;
   if(absorber(a.k)&&abs(quatRotate(a.q,Z).z())>.68f)
    absorb=min(absorb,a.k==Honeycomb?.76f:a.k==Crumple?.90f:.98f);
  }
  for(int z=0;z<D;z++)for(int y=0;y<H;y++)for(int x=0;x<W;x++){
   auto& n=nodes[index(x,y,z)];n.ref=n.x=lo+bodyAxes(V(x,y,z))*step;
   n.mass=.37f;
  }
  distribute(plan,{});
  vector<const Part*> overrides;
  for(auto& p:plan.parts)if(p.material&&p.group()==group)overrides.push_back(&p);
  for(int z=0;z<D;z++)for(int y=0;y<H;y++)for(int x=0;x<W;x++){
   int a=index(x,y,z);
   for(int dz=0;dz<=2;dz++)for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++){
    if((!dz&&dy*W+dx<=0)||(dz==2&&(dx||dy)))continue;
    int i=x+dx,j=y+dy,k=z+dz;
    if(i<0||i>=W||j<0||j>=H||k>=D)continue;
    int b=index(i,j,k);
    float len=(nodes[a].ref-nodes[b].ref).length();
    // Diagonal webs carry shear, longer rails also resist kinking.
    float station=(z+k)*.5f/(D-1);
    float stiffness=station>.326f&&station<.685f?4.1f:station<.24f?absorb:1.f;
    if(vertical)stiffness=station>.39f&&station<.63f?.92f:.53f;
    float scale=dz==2?.43f:(abs(dx)+abs(dy)+dz>1?.62f:1.45f);
    // Apply an explicit material to the structural region it occupies.
    // Original designs retain their authored stiffness when no override exists.
    V midpoint=(nodes[a].ref+nodes[b].ref)*.5f;
    float best=1.e9f,materialScale=1;
    for(auto* entry:overrides){
     const Part& part=*entry;
     V local=quatRotate(part.q.inverse(),midpoint-part.p);
     V half=part.size()*.5f;
     V outside(max(0.f,abs(local.x())-half.x()),max(0.f,abs(local.y())-half.y()),max(0.f,abs(local.z())-half.z()));
     float d=outside.length2();
     if(d<best&&d<.04f){
      best=d;
      materialScale=part.material==1?1.f:part.material==2?.35f:part.material==3?.045f:part.material==4?.88f:part.custom.stiffness/1.56f;
     }
    }
    bonds.push_back({a,b,len,len,stiffness*scale*materialScale});
   }
  }
 }
 // Ground, rolling objects and ramps already gave their net impulse to
 // Bullet. Inject only the differential velocity of their contact patch.
 void strike(V p,V dv){
  if(!enabled||dv.length2()<.14f)return;
  active=true;
  V mean=O;
  float nearest=1.e6f;
  for(auto& n:nodes)if(n.shell)nearest=min(nearest,(n.x-p).length2());
  float norm=0,weight[N];
  for(int i=0;i<N;i++){
   auto& n=nodes[i];
   float r=max(0.f,(n.x-p).length2()-nearest);
   weight[i]=1.f/(1.f+5*r+8*r*r);
   norm+=weight[i]*n.mass;
  }
  for(int i=0;i<N;i++){
   V kick=dv*((weight[i]-norm)*min(3.2f,.74f/max(norm,.01f)));
   if(kick.length2()>900.f)kick*=30.f/kick.length();
   nodes[i].v+=kick;mean+=kick*nodes[i].mass;
  }
  for(auto& n:nodes)n.v-=mean;
 }
 // A short Bullet contact or pin load can do most of its work in a
 // single 120 Hz tick. Carry the corresponding stroke into the finer
 // lattice before relaxation. Work per unit mass / yield acceleration
 // gives the compression in metres. Only the near face is loaded.
 void compress(V point,V normal,float work){
  if(!enabled||work<=6.f)return;
  active=true;
  float depth=min(1.42f,(work-6.f)/(vertical?430.f:560.f));
  float first=1.e6f;
  for(auto& n:nodes)if(n.shell)first=min(first,(n.x-point).dot(normal));
  if(first>2.f)return;
  V mean=O;
  for(auto& n:nodes){
   V d=n.x-point;
   float s=d.dot(normal),t=max(0.f,s-first);
   float radial=max(0.f,d.length2()-s*s);
   float weight=expf(-radial/2.5f-t*t/1.76f);
   V shift=normal*(weight*depth);
   n.x+=shift;mean+=shift*n.mass;
  }
  for(auto& n:nodes)n.x-=mean;
 }
 void distribute(const Plan& plan,const map<int,Body*>& loose){
  for(auto& n:nodes){n.shell=false;n.mass=.37f;}
  // Rasterise part volumes onto the frame. Empty sites carry shear but
  // produce no ghost contacts over the cockpit or beyond a narrow nose.
  for(auto& p:plan.parts)if(p.group()==group&&p.k!=Cushion&&!loose.count(p.id)){
   V e=p.extent();float weights[N],sum=0;
   for(int i=0;i<N;i++){
    auto& node=nodes[i];
    V d=(node.ref-p.p).absolute()-e;d.setMax(O);d=d/step;
    float w=sat(1.f-d.length2());
    weights[i]=w;sum+=w;
    if(d.length2()<.285f)node.shell=true;
   }
   for(int i=0;i<N;i++)nodes[i].mass+=p.mass()*weights[i]/max(sum,.01f);
  }
  float sum=0;for(auto& n:nodes)sum+=n.mass;
  for(auto& n:nodes)n.mass/=sum;
 }
 struct Hit {V j=O,at=O;float impulse=0;bool wall=false;};
 // All external wall impulses below are sums of nodal position projections.
 // The body collider is filtered out of these contacts, so no double impact.
 // During a fast descent let the structural nodes, including the
 // landing feet, resolve the plane before the rigid proxy can rebound.
 // Hand ordinary slow landing and rest back to the contact solver.
 bool useNodesOnFloor(Body* body,T base)const{
  if(!vertical||!enabled)return false;
  float vy=body->getLinearVelocity().y();
  if(onFloor)return vy< -1.5f;
  if(vy> -7.f)return false;
  float limit=.15f-vy/60.f;
  for(auto& n:nodes)if(n.shell&&(base*n.x).y()<limit)return true;
  return false;
 }
 Hit advance(Body* body,T base,V com,const vector<Prop>& props,float dt){
  Hit hit;if(!enabled)return hit;
  auto rot=base.getBasis(),inv=rot.transpose();
  V center=base*((lo+hi)*.5f);
  float range=(hi-lo).length()*.54f+body->getLinearVelocity().length()*dt+1;
  nearby.clear();
  for(auto& p:props)if(p.body->getUserIndex2()==-20){
   V half=p.size*.5f;
   V separation=(p.t.inverse()*center).absolute()-half;separation.setMax(O);
   if(separation.length2()<range*range)nearby.push_back({p.t.inverse()*base,half,p.kind==5});
  }
  if(onFloor){
   V surface(center.x(),-50,center.z());
   nearby.push_back({pos(-surface)*base,{100,50,100},false});
  }
  if(!active&&nearby.empty())return hit;
  constexpr int substeps=4;
  float h=dt/substeps;
  float kg=1.f/body->getInvMass();
  V velocity=inv*body->getLinearVelocity(),omega=inv*body->getAngularVelocity();
  V moved=O,angular=O,turn=O;
  const V initial=velocity;
  auto inertia=body->getInvInertiaDiagLocal()*kg;
  array<V,N> last;
  for(auto& n:nodes)n.load=0;
  for(int sub=0;sub<substeps;sub++){
   float remaining=(substeps-1-sub)*h;
   moved+=(velocity-initial)*h;turn+=angular*h;
   for(int i=0;i<N;i++){
    auto& n=nodes[i];last[i]=n.x;
    n.v*=.969f;
    n.x+=n.v*h;
   }
   V impulse=O,torque=O;
   auto contacts=[&](){
    for(auto& o:nearby){
     auto r=o.local.getBasis();
     V offset=o.local.getOrigin()+r*(moved-initial*remaining);
     V angle=turn-omega*remaining;
     for(auto& n:nodes)if(n.shell){
      V d=n.x-com;
      V x=r*(n.x+angle.cross(d))+offset;
      V depth=o.half-x.absolute();
      int axis=depth.minAxis();if(depth[axis]<=0)continue;
      V normal=r.getRow(axis)*copysignf(1.f,x[axis]);
      float correction=min(.45f,depth[axis]);
      V push=normal*correction;
      n.x+=push;
      float share=correction*n.mass/h;
      impulse+=normal*share;torque+=d.cross(normal)*share;
      hit.j+=normal*share;hit.at+=n.x*share;hit.impulse+=share;
      hit.wall|=o.wall;n.load+=correction/h;
     }
    }
   };
   contacts();
   if(hit.impulse>.0001f)active=true;
   if(!active)continue;
   for(int pass=0;pass<4;pass++){
    for(size_t j=0;j<bonds.size();j++){
     Bond& b=bonds[pass%2?bonds.size()-1-j:j];
     auto& a=nodes[b.a];auto& c=nodes[b.b];
     V d=c.x-a.x;float len=d.length();if(len<.00001f)continue;
     if(b.snapped&&len>.22f*b.length)continue;
     float wa=1.f/(a.mass*N),wc=1.f/(c.mass*N);
     float compliance=b.snapped?.36f:1.f/(h*h*24700.f*b.k);
     if(!pass)b.lambda=0;
     float dl=((b.snapped?.22f*b.length:b.rest)-len-compliance*b.lambda)/(wa+wc+compliance);
     V dx=d*(dl/len);b.lambda+=dl;
     a.x-=dx*wa;c.x+=dx*wc;
    }
    contacts();
   }
   // Remove the rigid modes from the deformation field. Translation and
   // angular impulse are returned to Bullet for drivetrain and suspension.
   V dw=inertia*torque;
   if(dw.length2()>25.f)dw*=5.f/dw.length();
   velocity+=impulse;angular+=dw;moved+=impulse*h;turn+=dw*h;
   for(int i=0;i<N;i++){
    auto& n=nodes[i];
    n.x-=(impulse+dw.cross(n.x-com))*h;
    // Secondary members resist flex below yield and retain a plastic set.
    V bend=n.x-n.ref-n.set;
    float length=bend.length(),limit=.045f+.064f*n.set.length();
    if(length>limit)n.set+=bend*(.55f*(1.f-limit/length));
    n.x-=(n.x-n.ref-n.set)*(.008f);
    V delta=n.x-n.ref;
    if(delta.length2()>3.24f)n.x=n.ref+delta.normalized()*1.8f;
    n.v=(n.x-last[i])/h;
    if(n.v.length2()>6400.f)n.v*=80.f/n.v.length();
   }
   for(auto& b:bonds)if(!b.snapped){
    auto& a=nodes[b.a];auto& c=nodes[b.b];
    float length=(c.x-a.x).length();
    float strain=(length-b.rest)/b.length;
    float change=length/b.length-1;
    if(!fatigue.empty()){
     auto& cycle=fatigue[&b-bonds.data()];
     bool failed=cycle.observe(change,.018f*sqrtf(max(.05f,b.k)));
     fatigueDamage=max(fatigueDamage,cycle.damage);
     fatigueCycles=max(fatigueCycles,cycle.halfCycles);
     if(failed){
      b.snapped=true;fractured++;
      a.damage=max(a.damage,.78f);c.damage=max(c.damage,.78f);
      continue;
     }
    }
    float relative=abs(strain);
    float yield=.034f*sqrtf(b.k)+.014f;
    maxStrain=max(maxStrain,abs(change));
    if(relative>yield){
     b.rest=clamp(b.rest+(strain-copysignf(yield,strain))*.51f*b.length,b.length*.23f,b.length*1.52f);
     b.damage+=max(0.f,relative-yield)*.14f;
     a.damage=max(a.damage,abs(1-b.rest/b.length));c.damage=max(c.damage,abs(1-b.rest/b.length));
    }
    if(change>.32f||change<-.49f||b.damage>.34f){
     b.snapped=true;fractured++;
     a.damage=max(a.damage,.78f);c.damage=max(c.damage,.78f);
    }
   }
  }
  if(hit.impulse>0){
   T t=body->getWorldTransform();
   t.setOrigin(t.getOrigin()+rot*moved);
   if(turn.length2()>1.e-10f)t.setRotation((t.getRotation()*Q(turn.normalized(),turn.length())).normalized());
   body->setCenterOfMassTransform(t);
   body->setLinearVelocity(rot*velocity);
   body->setAngularVelocity(rot*(omega+angular));
   hit.at=base*(hit.at/hit.impulse);
   hit.j=rot*hit.j;
  }
  if(active){
   float minZ=1.e5f,maxZ=-1.e5f;
   displacement=0;
   for(auto& n:nodes)if(n.shell){
    minZ=min(minZ,n.x[axis]);maxZ=max(maxZ,n.x[axis]);
    displacement=max(displacement,(n.x-n.ref).length());
   }
   shortening=max(0.f,hi[axis]-lo[axis]-(maxZ-minZ));peak=max(peak,shortening);
  }
  return hit;
 }
};
