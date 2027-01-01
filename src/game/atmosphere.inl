// Short-lived screw wash, updated on simulation ticks so the trail holds
// position when time is paused. It advects with the same current as the hull.
struct WashDrop {V point,velocity; float life,radius;};
vector<WashDrop> wash;
unsigned washSeed=1931;
void waterFX(){
 if(wash.empty()&&(!sim->marineHull||abs(sim->propellerThrust)<1))return;
 const float time=sim->space->climate.time,dt=1.f/120;
 for(auto& d:wash){
  d.life-=dt;
  V drift=WorldPhysics::waterCurrent(d.point,time)+Y*.64f;
  d.velocity+=(drift-d.velocity)*(dt*1.65f);
  d.point+=d.velocity*dt;
  if(!WorldPhysics::pool(d.point)||d.point.y()>WorldPhysics::waterHeight(d.point,time))d.life=0;
 }
 erase_if(wash,[](const auto& d){return d.life<=0;});
 if(sim->tick%3||abs(sim->propellerThrust)<1)return;
 auto rand01=[&](){washSeed=1664525u*washSeed+1013904223u;return (washSeed>>8)/16777216.f;};
 for(int id:sim->marineParts){
  if(wash.size()>=250)break;
  const auto* p=sim->plan.find(id);
  if(!p||p->forge.module!=7||sim->broken.count(id))continue;
  auto t=sim->base()*p->local();
  const float angle=2*PI*rand01(),sign=sim->propellerThrust<0?-1.f:1.f;
  V radial=t.getBasis()*V(sinf(angle),cosf(angle),0);
  V axial=sim->base().getBasis()*Z*sign;
  V point=t.getOrigin()+radial*(p->size().x()*(.13f+.27f*rand01()))+axial*.08f;
  if(!WorldPhysics::pool(point)||point.y()>WorldPhysics::waterHeight(point,time))continue;
  float speed=clamp(sqrtf(abs(sim->propellerThrust)*.004f),.2f,9.f);
  V velocity=axial*(speed*(.64f+.36f*rand01()))+radial*.62f;
  wash.push_back({point,velocity,.62f+.6f*rand01(),.009f+.025f*rand01()});
 }
}
void drawWash(){
 if(wash.empty())return;
 V normal=(vec(cam.position)-vec(cam.target)).normalized();
 V right=vec(cam.up).cross(normal).normalized(),up=normal.cross(right);
 for(auto& d:wash){
  float r=d.radius*sat(d.life*5.f);
  V a=d.point,b=a+right*r,c=a+up*r;
  auto tone=rgb(0xd0ffff,int(165*sat(d.life*2)));
  DrawTriangle3D(rv(a-up*r),rv(b),rv(c),tone);
  DrawTriangle3D(rv(c),rv(a-right*r),rv(a-up*r),tone);
  DrawLine3D(rv(c),rv(b),rgb(0xffffff,190));
 }
}
struct Streak {V a,b;float t;};
vector<Streak> tracks;
map<int,V> previousPatch;
unsigned smokeSeed=435;
void tireFX(){
 if(!sim->drift()||sim->bench.running)return;
 if(sim->tick%4)return;
 auto& c=sim->space->climate;
 for(auto& [id,w]:sim->wheels){
  if(w.load<1||w.slip<2.8f||sim->broken.count(id)){previousPatch.erase(id);continue;}
  V p=w.patch+Y*.017f;
  if(previousPatch.count(id)&&(previousPatch[id]-p).length2()<4)
   tracks.push_back({previousPatch[id],p,c.time});
  previousPatch[id]=p;
  if(w.slip>4){
   smokeSeed=1664525u*smokeSeed+1013904223u;
   float f=(smokeSeed>>16)/65536.f;
   V velocity=Y*(.64f+f)+X*(f-.5f)+sim->links[0].body->getLinearVelocity()*.07f;
   sim->flecks.push_back({p+Y*.092f,velocity,.49f+.56f*f,.19f,3});
  }
 }
 erase_if(tracks,[&](auto& t){return c.time-t.t>22.f;});
}
// Tapered fabric with a fixed mouth and a trailing hem. At low speed
// gravity takes over and the tail hangs below the swivel.
void windsock(V top,const Climate& c){
 V axis=c.direction(),side=axis.cross(Y);
 float speed=c.at(top).length(),lift=1-expf(-speed*.206f);
 V center=top+axis*.68f;
 DrawCylinderEx(rv(top),rv(center),.036f,.031f,7,rgb(0x687789));
 constexpr int slices=14;
 array<V,slices> before{},next{};
 for(int j=0;j<=7;++j){
  float t=j/7.f;
  float flutter=lift*t*sinf(7.7f*c.time-4*t+top.z());
  float pitch=-(1-lift)*1.48f*(.81f+.25f*t)+flutter*.115f;
  V along=axis*cosf(pitch)+Y*sinf(pitch);
  if(j)center+=(along+side*(flutter*.14f))*.524f;
  V normal=side.cross(along);
  for(int k=0;k<slices;k++){
   float a=2*PI*k/slices;
   next[k]=center+(side*cosf(a)+normal*sinf(a))*(.456f-.275f*t);
  }
  if(j)for(int k=0;k<slices;k++){
   int h=(k+1)%slices;
   float light=(.52f+.48f*c.sun())*(.78f+.21f*sinf(2*PI*(k+.5f)/slices));
   auto tone=j%2?rgb(0xff5118):rgb(0xfff9e3);
   Color col={(unsigned char)(tone.r*light),(unsigned char)(tone.g*light),(unsigned char)(tone.b*light),255};
   DrawTriangle3D(rv(before[k]),rv(before[h]),rv(next[h]),col);
   DrawTriangle3D(rv(next[h]),rv(next[k]),rv(before[k]),col);
  }
  before=next;
 }
}
void atmosphere(){
 auto& c=sim->space->climate;
 bool snow=c.weather==4;
 bool falling=snow||c.weather==1||c.weather==2;
 bool flags=sim->plan.zone==1||sim->plan.zone==8||sim->plan.zone==9;
 if(tracks.empty()&&!falling&&!flags)return;
 BeginMode3D(cam);
 if(flags){
  rlDisableBackfaceCulling();
  for(auto& o:sim->props)if(o.kind==41&&(o.t.getOrigin()-vec(cam.position)).length2()<180*180)
   windsock(o.t.getOrigin()+Y*3.34f,c);
  rlDrawRenderBatchActive();rlEnableBackfaceCulling();
 }
 rlDrawRenderBatchActive();rlDisableDepthMask();
 drawWash();
 for(auto& mark:tracks){
  V side=(mark.b-mark.a).cross(Y);
  if(side.length2()<.00001f)continue;
  side.normalize();side*=.115f;
  auto col=rgb(0x17181c,int(132*sat(1-(c.time-mark.t)/22.f)));
  DrawTriangle3D(rv(mark.a-side),rv(mark.a+side),rv(mark.b+side),col);
  DrawTriangle3D(rv(mark.a-side),rv(mark.b+side),rv(mark.b-side),col);
 }
 if(falling&&mapMode!=2){
  V eye=vec(cam.position);
  V center=eye+(vec(cam.target)-eye).normalized()*6;
  V drift=c.flow()*c.heightFactor(eye.y());
  V motion=c.advection*(snow?.44f:.68f)-Y*((snow?3.5f:22.f)*c.time);
  V flow=drift*(snow?.44f:.68f)-Y*(snow?3.5f:22.f);
  int count=snow?840:c.weather==2?2350:1330;
  unsigned seed=13827;
  auto rnd=[&](){seed=1664525u*seed+1013904223u;return (seed>>8)/16777216.f;};
  for(int j=0;j<count;j++){
   V p=V(rnd()*30,rnd()*16,rnd()*30)+motion-center;
   p-=V(floorf(p.x()/30+.5)*30,floorf(p.y()/16+.5)*16,floorf(p.z()/30+.5)*30);
   p+=center;
   if(p.y()<.01||c.indoors(p)||(p-eye).length2()<.32f)continue;
   if(WorldPhysics::pool(p)&&p.y()<WorldPhysics::waterHeight(p,c.time))continue;
   if(snow){
    p+=X*(.72f*sinf(j+c.time));
    DrawLine3D(rv(p),rv(p+Y*.055f),rgb(0xf1fbff,212));
    DrawLine3D(rv(p),rv(p+X*.043f),rgb(0xe4f6ff,171));
   }else DrawLine3D(rv(p),rv(p-flow*.019f),rgb(0xc0e0ff,c.weather==2?116:96));
  }
 }
 rlDrawRenderBatchActive();rlEnableDepthMask();EndMode3D();
}
