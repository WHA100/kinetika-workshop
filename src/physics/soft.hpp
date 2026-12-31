#pragma once
#include "assembly.hpp"
#include "fatigue.hpp"

// Co-rotating XPBD. The carrier owns the bulk momentum and inertia. Nodal
// velocities are relative to that carrier, so mass is not added to Bullet twice.
struct SoftBody {
 static constexpr int NX=5, NY=3, NZ=6, N=NX*NY*NZ;
 static constexpr int axial=3, radial=3, sectors=10;
 static_assert(axial*radial*sectors==N);
 struct Node { V start=O,x=O,v=O,rest=O,bend=O;float mount=1;V point()const{return x+bend;} };
 struct Beam {int a,b;float initial,rest,lambda=0;bool snapped=false,edge=false;};
 array<Node,N> nodes{};
 vector<Beam> beams;
 vector<FatigueCycle> fatigue;
 float fatigueDamage=0;int fatigueCycles=0;
 void enableFatigue(){fatigue.resize(beams.size());}
 V dim=ONE;
 bool wheel=false,rubber=false;
 float mass=0,stiffness=1,yield=.055f,hardening=.15f,elasticLimit=.045f,dampingScale=1;
 float thermalResponse=1.f;
 float effectiveStiffness()const{return stiffness*thermalResponse;}
 float transmitted=0;float plastic=0,deflection=0,peak=0,strain=0;
 int fractures=0,revision=0;
 static int index(int x,int y,int z){return (z*NY+y)*NX+x;}
 static int ring(int x,int r,int a){return ((a+sectors)%sectors*radial+r)*axial+x;}
 static float material(int k){
  if(isWheel(k))return k==RailWheel?3.f:k==Forged?1.38f:k==TruckTire?1.32f:k==DesertWheel||k==Sand?.69f:.91f;
  switch(k){
   case Bastion:case Citadel:case Bore:return 3.8f;
   case Treads:return 1.65f;
   case SweepL:case SweepR:case TailBoom:return .74f;
   case Honeycomb:return .235f;
   case Crumple:return .46f;
   case Tubes:case VelaNose:case Hood:case Panel:case Fender:case DesertPanels:case Seat:return .57f;
   case RodGrille:case IonWing:case IonTail:case VelaDoors:case VelaTail:case TailLamp:case Spoiler:case Wing:case LongWing:case Flaps:case Roof:return .76f;
   case VelaGlass:case Lights:return .8f;
   case Frame:case Cage:case Guard:case RaceFrame:case DesertCage:case LongTravel:case TruckCab:return 1.56f;
   case RodFrame:case IonFrame:case TruckFrame:case DesertFrame:case DriftFrame:case Mono:case Bogie:case Hitch:case Drawbar:return 1.91f;
   case Turbo4:case Flux:case Blower:case V12:case Anchor:case Armor:case Ballast:case Diesel:case V8:case Engine:case Twin:case Electric:return 2.58f;
   default:return 1.f;
  }
 }
 #include "forge_nodes.inl"
 explicit SoftBody(const Part& p){
  dim=p.size();mass=max(.001f,p.mass()/N);wheel=isWheel(p.k);rubber=wheel&&p.k!=RailWheel;
  stiffness=material(p.k);
  yield=rubber?.64f:.058f*sqrtf(stiffness);
  hardening=absorber(p.k)?.025f:.14f;
  elasticLimit=rubber?.195f*dim.y():clamp(.035f*sqrtf(stiffness)*dim.length(),.018f,.096f);
  if(absorber(p.k))elasticLimit=.012f;
  if(p.k==VelaGlass)yield=.02f;
  // Calibrated game-scale properties. Geometry and mass are supplied by Part.
  int profile=p.materialKind();
  if(profile){
   rubber=profile==3;
   switch(profile){
    case 1:stiffness=1.56f;yield=.073f;hardening=.14f;break;
    case 2:stiffness=.55f;yield=.048f;hardening=.10f;break;
    case 3:stiffness=.07f;yield=.64f;hardening=.02f;break;
    case 4:stiffness=1.38f;yield=.012f;hardening=.01f;break;
    case 5:stiffness=p.custom.stiffness;yield=p.custom.yield;hardening=.10f;rubber=yield>.4f;break;
   }
   elasticLimit=rubber?.195f*dim.y():clamp(.035f*sqrtf(stiffness)*dim.length(),.018f,.096f);
  }
  if(p.forged()){yield*=p.forge.strength*.01f;stiffness*=p.forge.strength*.01f;forgeNetwork(p);return;}
  auto point=[&](int i,V x,float mount){
   auto& n=nodes[i];n.start=n.x=n.rest=x;n.mount=mount;
  };
  if(wheel){
   for(int a=0;a<sectors;a++)for(int r=0;r<radial;r++)for(int x=0;x<axial;x++){
    float angle=2*PI*a/sectors;
    float radius=.09f+.205f*r;
    point(ring(x,r,a),dim*V(.5f*(x-1),-radius*cosf(angle),-radius*sinf(angle)),r==0?4.f:r==1?1.97f:.44f);
   }
  }else{
   for(int z=0;z<NZ;z++)for(int y=0;y<NY;y++)for(int x=0;x<NX;x++){
    V uv=V(float(x)/(NX-1),float(y)/(NY-1),float(z)/(NZ-1))-ONE*.5f;
    point(index(x,y,z),dim*uv,1.38f-.89f*uv.length2());
   }
  }
  beams.reserve(630);
  int w=wheel?axial:NX,h=NY,d=wheel?sectors:NZ;
  // Face diagonals carry shear. Circumferential links close the tyre seam.
  for(int z=0;z<d;z++)for(int y=0;y<h;y++)for(int x=0;x<w;x++){
   int i=(z*h+y)*w+x;
   for(int dz=0;dz<=1;dz++)for(int dy=-1;dy<=1;dy++)for(int dx=-1;dx<=1;dx++){
    int dist=abs(dx)+abs(dy)+dz;
    if(!dist||dist==3||(!dz&&dy*w+dx<=0))continue;
    int xx=x+dx,yy=y+dy,zz=z+dz;
    if(xx<0||xx>=w||yy<0||yy>=h||(zz>=d&&!wheel))continue;
    int j=((zz%d)*h+yy)*w+xx;
    float length=(nodes[i].start-nodes[j].start).length();
    beams.push_back({i,j,length,length,0,false,dist==1});
   }
  }
 }
 // Spread a local impulse over a finite patch. Its location, direction and
 // velocity come from the contact solver. There is no authored dent shape.
 void impulse(V point,V dv,float radius){
  V bounds=dim*.5f;point.setMax(-bounds);point.setMin(bounds);
  float r2=max(.01f,radius*radius);
  float nearest=1.e10f;
  for(auto& n:nodes)nearest=min(nearest,(n.x-point).length2());
  for(auto& n:nodes){
   float q=max(0.f,(n.x-point).length2()-nearest)/r2;
   float w=1/(1+q);
   n.v+=dv*(w*w);
  }
 }
 // Contact force at the road patch is distributed by angle across adjacent
 // tread sectors. Only the outer ring touches the ground.
 void road(V down,V force,float dt){
  float norm=0,weights[sectors];
  for(int a=0;a<sectors;a++){
   V radialDirection=nodes[ring(1,2,a)].start.normalized();
   weights[a]=sat((down.dot(radialDirection)-.68f)*3.125f);
   norm+=weights[a];
  }
  if(norm<1.e-5f)return;
  for(int a=0;a<sectors;a++)if(weights[a]>0){
   // The rim supports most of the axle load. Integrate the compliant
   // portion at the tread, bounded by the contact patch at full compression.
   V dv=force*(dt*weights[a]/(3*mass*norm)*.27f);
   float maximum=dim.y()*13.f;
   if(dv.length2()>maximum*maximum)dv*=maximum/dv.length();
   for(int x=0;x<3;x++)nodes[ring(x,2,a)].v+=dv;
  }
 }
 float rollingRadius(V down)const{
  float a=atan2f(-down.z(),-down.y())*sectors/(2*PI);
  int i=int(floorf(a));
  auto offset=[&](int sector){
   auto& n=nodes[ring(1,2,sector)];return (n.x-n.start).dot(down);
  };
  float r=dim.y()*.5f;
  return r+clamp(lerp(offset(i),offset(i+1),a-i),-.24f*r,.08f*r);
 }
 // Attachment and beam yield change equilibrium only after actual strain.
 // Solve the implicit mount spring, then two alternating XPBD sweeps.
 void solve(float dt,V inertia){
  array<V,N> previous;
  float k=effectiveStiffness()*(rubber?12800.f:3350.f);
  float currentYield=yield*thermalResponse;
  float damping=expf(-dt*(rubber?53.f:21.f)*dampingScale);
  float compliance=1.f/((rubber?6400.f:1950.f)*effectiveStiffness()*dt*dt);
  float cap=clamp(dim.length()*.34f,.09f,.89f);
  if(rubber)cap=.29f*dim.y();
  for(int i=0;i<N;i++){
   Node& n=nodes[i];previous[i]=n.x;
   V velocity=n.v+inertia;
   if(velocity.length2()>6400.f)velocity*=80.f/velocity.length();
   V delta=(n.x-n.rest+velocity*(dt*damping))/(1.f+dt*dt*k*n.mount);
   n.x=n.rest+delta;
  }
  for(int pass=0;pass<2;pass++)for(int j=0;j<int(beams.size());j++){
   Beam& b=beams[pass?beams.size()-1-j:j];if(b.snapped)continue;
   Node& a=nodes[b.a];Node& c=nodes[b.b];
   V d=c.x-a.x;float l=d.length();if(l<1.e-6f)continue;
   if(!pass)b.lambda=0;
   float dl=(b.rest-l-compliance*b.lambda)/(2+compliance);
   b.lambda+=dl;V dx=d*(dl/l);a.x-=dx;c.x+=dx;
  }
  float sq=0;deflection=plastic=0;
  for(int i=0;i<N;i++){
   Node& n=nodes[i];V x=n.x-n.start;
   float l=x.length();
   if(l>cap){n.x=n.start+x*(cap/l);l=cap;}
   V stretch=n.x-n.rest;
   float limit=elasticLimit*thermalResponse*sqrtf(n.mount)+hardening*(n.rest-n.start).length();
   if(stretch.length2()>limit*limit)
    n.rest+=stretch*((1.f-limit/stretch.length())*(rubber?.05f:.59f));
   n.v=(n.x-previous[i])/dt;
   plastic=max(plastic,(n.rest-n.start).length());
   deflection=max(deflection,l);
  }
  for(auto& b:beams){
   if(b.snapped)continue;
   float length=(nodes[b.a].x-nodes[b.b].x).length();
   float strain=(length-b.rest)/b.initial;
   float total=(length-b.initial)/b.initial;sq+=total*total;
   if(!fatigue.empty()){
    auto& cycle=fatigue[&b-beams.data()];
    bool failed=cycle.observe(total,max(.002f,currentYield*.42f));
    fatigueDamage=max(fatigueDamage,cycle.damage);
    fatigueCycles=max(fatigueCycles,cycle.halfCycles);
    if(failed){b.snapped=true;fractures++;continue;}
   }
   if(!rubber&&((total>.39f+currentYield&&strain>.18f)||(total<-.57f-currentYield&&strain<-.26f))){b.snapped=true;fractures++;continue;}
   // Thin sheet elements model an entire panel and its flexible mounts.
   // Preserve the first 6 mm of recoverable travel even in the shortest cells.
   float elastic=max(currentYield*b.initial,.006f*thermalResponse);
   float extension=length-b.rest;
   if(abs(extension)>elastic)
    b.rest=clamp(b.rest+.32f*(extension-copysignf(elastic,extension)),b.initial*.22f,b.initial*1.76f);
  }
  strain=sqrtf(sq/beams.size());peak=max(peak,deflection);revision++;
 }
 // Sample deformed panel geometry, including the individual walls of a bed.
 V displacement(V p)const{
  if(wheel){
   V r=p/dim;
   float u=clamp(r.x()*2+1,0.f,1.9999f);
   float radius=hypotf(r.y(),r.z());
   float v=clamp((radius-.09f)/.205f,0.f,1.9999f);
   float w=radius<1.e-6f?0.f:fmodf(atan2f(-r.z(),-r.y())*1.59154943f+10,10.f);
   int x=int(u),y=int(v),z=int(w);u-=x;v-=y;w-=z;
   V delta=O;
   for(int i=0;i<8;i++){
    auto& n=nodes[ring(x+(i&1),y+((i>>1)&1),z+(i>>2))];
    delta+=(n.point()-n.start)*((i&1?u:1-u)*(i&2?v:1-v)*(i&4?w:1-w));
   }
   return delta;
  }
  V uv=(p/dim+ONE*.5f)*V(NX-1,NY-1,NZ-1);
  uv.setMax(O);uv.setMin(V(NX-1.0001f,NY-1.0001f,NZ-1.0001f));
  int x=int(uv.x()),y=int(uv.y()),z=int(uv.z());
  float u=uv.x()-x,v=uv.y()-y,w=uv.z()-z;
  V offset=O;
  for(int i=0;i<8;i++){
   auto& n=nodes[index(x+(i&1),y+((i>>1)&1),z+(i>>2))];
   offset+=(n.point()-n.start)*((i&1?u:1-u)*(i&2?v:1-v)*(i&4?w:1-w));
  }return offset;
 }
};
