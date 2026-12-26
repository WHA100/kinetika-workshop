struct Loadout {
 int selected=0;
 static constexpr int capacity[]={12,30,1,7,5,4};
 static constexpr float interval[]={.205f,.087f,1.22f,.69f,.95f,1.1f,1.48f};
 static constexpr float reload[]={.92f,1.31f,1.98f,1.79f,1.68f,2.1f};
 int rounds[6]={12,30,1,7,5,4};
 float delay=0,cannonDelay=0,loading=0,kick=0,flash=0,zoom=0,shake=0;
 bool aiming=false,trigger=false,held=false;
 void select(int type){
  if(type==selected)return;
  loading=0;selected=type;delay=max(delay,.16f);trigger=false;
 }
 void refill(){
  if(!loading&&rounds[selected]<capacity[selected])loading=reload[selected];
 }
} kit;
const Mesh* geometry=nullptr;
Part* cannon(){
 for(int id:sim->equipment[Bore]){
  auto a=sim->plan.find(id);
  if(sim->connected(a->group())&&sim->condition(id)>.08f)return a;
 }
 return nullptr;
}
T barrel(Part& a,bool visual=false){
 return sim->pose(a,visual)*pos(-Z*(a.size().z()*.5f+.045f));
}
V eyePoint(){return player->getCenterOfMassPosition()+Y*(.731f+.026f*sinf(walkPhase));}
void armTick(float dt){
 auto& k=kit;
 k.delay=max(0.f,k.delay-dt);k.cannonDelay=max(0.f,k.cannonDelay-dt);
 k.kick=max(0.f,k.kick-dt*6.8f);k.flash=max(0.f,k.flash-dt);
 k.shake=max(0.f,k.shake-dt*3.f);
 k.zoom=approach(k.zoom,k.aiming?1.f:0.f,dt*7.5f);
 if(k.loading>0){
  k.loading=max(0.f,k.loading-dt);
  if(!k.loading)k.rounds[k.selected]=k.capacity[k.selected];
 }
 if(sim->blastSound){
  k.shake=1;
  if(!silent)EngineSound::boom=1;
  sim->blastSound=0;
 }
 bool fire=k.trigger||(!seat&&k.selected==1&&k.held);
 k.trigger=false;
 if(!fire||(seat?k.cannonDelay>0:(k.delay>0||k.loading>0))||sim->stress||sim->bench.running||paused||help)return;
 int type=seat?3:k.selected;
 if(seat){
  Part* gun=cannon();if(!gun)return;
  T t=barrel(*gun);
  V dir=t.getBasis()*-Z;
  sim->shoot(t.getOrigin(),dir,type);
  auto b=sim->links.at(gun->group()).body;
  b->applyImpulse(-dir*(gun->mass()*4.1f),t.getOrigin()-b->getCenterOfMassPosition());
  k.shake=.52f;
 }else{
  if(!k.rounds[type]){k.refill();return;}
  V dir=direction();
  if(type==1&&k.kick>.01f){
   float spread=(1-.78f*k.zoom)*.009f;
   dir+=(dir.cross(Y)*sim->jitter()+Y*sim->jitter())*spread;
  }
  sim->shoot(eyePoint(),dir,type>=3?type+1:type);
  if(!--k.rounds[type])k.refill();
 }
 k.flash=.06f;k.kick=1;(seat?k.cannonDelay:k.delay)=Loadout::interval[seat?6:type];
 if(!silent)EngineSound::shot=type+1;
}
void drawEffects(Renderer& r){
 atmosphere();
 for(auto* sim:this->sim->world.residents)if(!sim->missiles.empty()||!sim->flecks.empty()||(seat&&kit.flash)){
  BeginMode3D(cam);
  for(auto& m:sim->missiles){
   if(!Simulation::rounds[m.type].blast){
    float size=m.type==7?.008f:.015f;
    DrawCylinderEx(rv(m.p),rv(m.p-m.v*.004f),size,.002f,5,rgb(0xffda73,208));
    continue;
   }
   V tail=m.p-m.v.normalized()*.58f;
   DrawCylinderEx(rv(m.p),rv(tail),.048f,.072f,10,rgb(0x424e59));
   DrawCylinderEx(rv(tail),rv(tail-m.v.normalized()*.43f),.087f,.006f,9,rgb(0xffaf3a));
  }
  if(sim==this->sim.get()&&seat&&kit.flash)if(auto p=cannon()){
   auto t=barrel(*p,true);
   DrawCylinderEx(rv(t.getOrigin()),rv(t*(-Z*1.46f)),.44f,.042f,9,rgb(0xffce44,225));
   DrawSphereEx(rv(t.getOrigin()),.342f,7,9,rgb(0xfffcd3,250));
  }
  rlDrawRenderBatchActive();rlDisableDepthMask();
  for(auto& f:sim->flecks){
   if(!f.kind){
    Color c=rgb(f.life>.12f?0xffbe49:0xff7432,int(255*sat(f.life*13)));
    DrawCylinderEx(rv(f.p),rv(f.p-f.v*.032f),f.r,.002f,4,c);
   }else if(f.kind==3){
    DrawSphereEx(rv(f.p),f.r,5,8,rgb(0xb9c0c6,int(47*sat(f.life*2.f))));
   }else if(f.kind==1){
    DrawSphereEx(rv(f.p),f.r,5,7,rgb(0x646565,int(94*sat(f.life*2.7f))));
   }else{
    DrawSphereEx(rv(f.p),f.r,7,11,rgb(0xff7714,int(220*sat(f.life*6))));
    DrawSphereEx(rv(f.p),f.r*.73f,7,11,rgb(0xffec6c,int(255*sat(f.life*7))));
   }
  }
  rlDrawRenderBatchActive();rlEnableDepthMask();EndMode3D();
 }
 if(seat||sim->stress||help||mapMode||(kit.selected==4&&kit.zoom>.92f))return;
 int type=kit.selected;
 Camera3D c={rv(O),rv(-Z),rv(Y),67,CAMERA_PERSPECTIVE};
 float z=kit.zoom,drop=sinf(PI*kit.loading/Loadout::reload[type]);
 float bob=.006f*sinf(walkPhase);
 V p(type==0?.161f:type==2?.265f:.203f,type==0?-.147f:-.176f,type==0?-.471f:-.347f);
 p=p.lerp(V(type==2?.109f:0.f,type==0?-.067f:type==2?-.217f:type==3?-.069f:-.102f,-.351f),z);
 p+=V(bob,-drop*.23f+.024f*kit.kick+bob,.071f*kit.kick);
 Q aim=Q(Y,.17f*(1-z))*Q(X,.078f*(1-z)+kit.kick*.101f-drop*.39f)*Q(Z,drop*.58f);
 // A small camera-space pass gives a fixed field of view to the arms.
 float scale=.24f;
 BeginMode3D(c);r.setup(c,2);
 for(auto mesh:r.hands[type])r.draw(mesh,pos(p*scale,aim),ONE*scale,type==2?0x647447:type==3?0xab6030:type==4?0x286a83:type==5?0xe9a51f:0xe16829,0);
 if(kit.flash){
  V end=p+quatRotate(aim,-Z*(type==0?.29f:type==1?.666f:type==5?.562f:.92f));
  V d=quatRotate(aim,-Z);
  DrawCylinderEx(rv(end*scale),rv((end+d*.233f)*scale),.061f*scale,.005f*scale,9,rgb(0xffba39,242));
  DrawSphereEx(rv(end*scale),.046f*scale,6,9,rgb(0xfff5bb));
 }
 EndMode3D();
}
void reticle(UI& u,float x,float y){
 float gap=6+kit.kick*9;
 for(int s:{-1,1})for(int d:{-1,1}){
  float a=s<0?d:0,b=s>0?d:0;
  auto line=[&](Color color,float width){u.ln(x+gap*a,y+gap*b,x+(gap+9)*a,y+(gap+9)*b,color,width);};
  line(bg,3.8);line(ink,1.65f);
  if(any_of(sim->world.residents.begin(),sim->world.residents.end(),[](auto* s){return s->markTime>1.317f;}))u.ln(x+s*9,y+d*9,x+s*16,y+d*16,accent,2.4);
 }
 u.dot(x,y,2,bg);u.dot(x,y,1.23f,ink);
}
void weaponHUD(UI& u){
 if(sim->stress||sim->bench.running||(sim->bench.done&&paused))return;
 if(!seat){
  static constexpr const char* names[]={"Пистолет","Автомат","РПГ","Дробовик","Винтовка","Гранатомёт"};
  int k=kit.selected;
  if(k==4&&kit.zoom>.92f){
   float x=u.w*.5f,y=u.h*.5f,r=y*.84f;
   DrawRing({x*u.unit,y*u.unit},r*u.unit,u.w*u.unit,0,360,144,rgb(0x000409,222));
   u.ln(x-r,y,x+r,y,bg,1.6f);u.ln(x,y-r,x,y+r,bg,1.6f);
   for(int j=1;j<6;j++)u.ln(x-9,y+19*j,x+9,y+19*j,bg);
   u.dot(x,y,2,accent);
  }else reticle(u,u.w/2,u.h/2);
  float x=u.w-275,y=u.h-115;
  u.card(x,y,256,96);
  u.label(num(k+1)+"   "+names[k],x+17,y+12,21,ink);
  u.label(num(kit.rounds[k])+" / "+num(Loadout::capacity[k]),x+238,y+12,21,kit.loading?accent:lime,1);
  u.rect(x+18,y+47,220,4,lineC);
  float fill=kit.loading?1-kit.loading/Loadout::reload[k]:float(kit.rounds[k])/Loadout::capacity[k];
  if(fill>0)u.rect(x+18,y+47,220*fill,4,kit.loading?accent:lime);
  u.label(kit.loading?"Перезарядка":"1–6     Сменить оружие",x+18,y+62,15,muted);
 }else if(sim->count(Bore)){
  Part* gun=cannon();
  if(gun){
   T t=barrel(*gun,true);
   Simulation::Missile model{t.getOrigin(),(t.getBasis()*-Z)*Simulation::rounds[3].speed,3};
   for(int i=0;i<82;i++)model.p+=sim->flightSegment(model,1.f/120);
   Vector2 p=Projection(cam,u.w,u.h).project(model.p);
   if(p.x>28&&p.x<u.w-28&&p.y>28&&p.y<u.h-28)reticle(u,p.x,p.y);
  }
  u.card(u.w-484,24,212,42);
  u.label(!gun?"Орудие выведено из строя":kit.cannonDelay?"Перезарядка   "+str(kit.cannonDelay)+" с":"Орудие готово",u.w-378,36,16,gun&&!kit.cannonDelay?lime:accent,.5);
 }
 Simulation* marked=nullptr;
 for(auto* s:sim->world.residents)if(s->struck&&s->markTime>0&&(!marked||s->markTime>marked->markTime))marked=s;
 if(auto* sim=marked){
  int id=sim->struck;Part* part=sim->plan.find(id);
  bool torn=sim->broken.count(id)||(part->k==Cushion&&sim->pads.at(id).torn)||(part->group()>0&&!sim->connected(part->group()));
  float health=sim->condition(id);
  Str label=sim->fragments.count(id)?"Обломки":torn?"Отрыв":health<.01f?"Разрушено":num(int(health*100))+"%";
  float x=u.w/2,y=u.h*.72f;
  u.card(x-137,y,274,42);u.label(defs[part->k].name,x-121,y+11,16,ink,0,151);
  u.label(label,x+121,y+11,16,health<.4f||torn?accent:lime,1,86);
 }
}
