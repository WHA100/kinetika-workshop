#pragma once
#include "ui.hpp"
#include "trackpad.hpp"
#include "scenario.hpp"
#include "part_library.hpp"
#include "composite_history.hpp"
#include "composite_tools.hpp"
#include "preview_handles.hpp"
#include "forge_state.hpp"
struct Editor {
 bool quickTest=false,poolTest=false;int testSpeed=140;
 bool showLab=false;bool science=false;Plan plan;vector<Plan> past,future;int selection=0,tab=0,slot=1,menu=0;
 int logicSel=0,logicFrom=0,logicPort=0,logicPage=0;float logicScroll=0,logicPan=0;int logicDrag=0;float logicDX=0,logicDY=0;
 void logicPanel(UI& u);
 void materialPanel(UI& u);
 ForgeState forge;
 void forgePanel(UI& u);
 void forgeView(UI& u,float x,float y,float width,float height);
 void forgeShelf(UI& u,float x,float y);
 void forgeHelp(UI& u,float x,float y);
 void forgeCode(UI& u,float x,float y);
 void installForgeRow();
 void compositePanel(UI& u);
 PartLibrary partLibrary;
 void openPartLibrary();
 bool drawLibrary(UI& u);
 void partPreview(UI& u,float x,float y,float width,float height,
                  Part& part,const vector<PartBox>& draft={},int selected=-1,
                  const vector<PartBox>* mirrorPreview=nullptr);
 float previewAngle=.43f,previewTilt=.28f;
 bool previewRotating=false,showMassCenter=false;
 PreviewHandles handles;
 int previewDragField=-1,appliedMirror=-1;
 float previewDragStart=0,previewDragValue=0;
 float dragPreviewValue(UI& u,int field,float x,float y,float width,float value,float step);
 vector<PartBox> compositeDraft={PartBox{}};
 CompositeHistory compositeHistory;
 MaterialProfile compositeMaterial;
 int compositeSelection=0,editComposite=0;
 int placementCopies=1,placementGrowth=0;
 Scenarios::Scenario scenario;
 void scenarioPanel(UI& u);
 void powerPanel(UI& u);
 void electricalPanel(UI& u);
 void transmissionPanel(UI& u);
 void fluidPanel(UI& u);
 void watercraftPanel(UI& u);
 void transportPanel(UI& u);
 int wireFrom=0,wireTo=0,wirePage=0,wireListPage=0;
 int powerPage=0;
 bool dimensionsMetres=false;
 int tool=-1;Part brush;bool ghost=false,drag=false,orbit=false,moved=false,mirror=false;
 float yaw=2.286,pitch=.34,dist=9.16,grid=.1,listTop=0,scroll=0;
 V target=Y*1.02,startP=O;Vector2 mouseDown{};
 Str status,folder;float timeLeft=0;Camera3D camera{};
 void note(Str s){status=s;timeLeft=2.35;}
 void resetView(){
  target=Y*1.02;dist=9.16;yaw=2.286;pitch=.34;
  if(plan.count(TruckFrame)){
   float far=3.5f;
   for(auto& a:plan.parts)far=max(far,a.p.z()+a.extent().z());
   target=V(0,1.97,(far-3.5f)*.5f);
   dist=(far+3.5f)*1.97f+3.f;yaw=2.31f;pitch=.342f;
  }
  if(plan.design==22){dist=10.63f;pitch=.296;target=Y*.959;}
  if(plan.design==25){dist=10.63f;pitch=.342f;target=Y*.514f-Z*.1f;yaw=2.414f;}
  if(plan.design==26){dist=10.41f;pitch=.275f;target=Y*.85f;}
  if(plan.design>=33&&plan.design<=35){dist=10.14f;pitch=.246f;target=Y*.674f;yaw=2.39f;}
  if(plan.design==24){dist=9.94f;pitch=.287f;target=Y*.623f;yaw=2.303f;}
  if(plan.design>=27&&plan.design<=32){
   target=V(0,plan.count(Condor)?1.78f:1.393f,plan.count(Kite)?1.07f:plan.count(Bore)?-.747f:0);
   dist=plan.count(Condor)?23.7f:plan.count(Bore)?(plan.design==31?13.5f:16.5f):20.f;
   pitch=plan.count(Bore)?.29f:.366f;
  }
  if(plan.design==21){dist=17.6f;pitch=.47f;}
  if(plan.count(Bell)){target=Y*3.19f;dist=17.78f;yaw=2.523f;pitch=.21f;}
  if(plan.design==17){target-=Z*.5;dist=11.2f;}
  if(plan.design==2){target=Y*1.62-Z*.61;dist=11.8;}
  if(plan.design==5){yaw=.887;dist=11.42;target+=Z*.37;}
  if(plan.design==6){dist=14.75;yaw=2.49;pitch=.458;}
  if(plan.design==7||plan.design==11){dist=plan.design==11?16.25:13.98;pitch=.57;}
  if(plan.design==8){dist=10;target-=Z*.4;}
  if(plan.design==3){target-=Z*.69;dist=11.8;}
  if(plan.watercraft.mode==2){dist=15.6f;target=Y*1.35f;}
 }
 void init(Str path){folder=path;scenario.load(folder+"/scenario.kin");plan.preset(33);tab=5;resetView();}
 void cancel(){selection=0;tool=-1;drag=orbit=ghost=false;}
 bool pending=false;
 float quiet=0;
 int replaceSlot=0;
 Str draftPath()const{return folder+"/draft.kin";}
 void modified(){pending=true;quiet=.65f;replaceSlot=0;}
 void writeDraft(){
  if(!pending)return;
  if(plan.save(draftPath()))pending=false;
  else{quiet=10;note("Ошибка записи черновика");}
 }
 void switchPlan(Plan nextPlan){
  writeDraft();
  checkpoint();pending=false;plan=std::move(nextPlan);
  cancel();listTop=scroll=0;resetView();menu=0;
 }
 void checkpoint(){modified();if(past.size()>=80)past.erase(past.begin());past.push_back(plan);future.clear();}
 void undo(bool redo){
  auto& into=redo?past:future;auto& from=redo?future:past;
  if(from.empty())return;
  modified();into.push_back(plan);plan=from.back();from.pop_back();cancel();listTop=0;
 }
 Str path(int index){return folder+"/build"+num(index)+".kin";}
 void save(){
  if(replaceSlot!=slot&&filesystem::exists(path(slot))){
   menu=1;replaceSlot=slot;return;
  }
  replaceSlot=0;
  if(plan.save(path(slot))){note("Сохранено в слот "+num(slot));menu=0;}
  else note("Ошибка записи");
 }
 void load(){
  Plan p;if(!p.load(path(slot))){note("Слот пуст или повреждён");return;}
  switchPlan(std::move(p));note("Загружен слот "+num(slot));
 }
 void select(int id){cancel();selection=id;}
 void setTool(int k){cancel();tool=k;brush=Part();brush.k=k;placementCopies=1;placementGrowth=0;}
 V snapped(V p){for(int i=0;i<3;i++)p[i]=clamp(roundf(p[i]/grid)*grid,-60.f,60.f);return p;}
 void rotate(Part& a,int axis,float step=PI/2){
  if(isWheel(a.k)&&axis!=1)return;
  a.q=(Q(axis==0?X:axis==1?Y:Z,step)*a.q).normalized();
 }
 void keepAbove(Part& a){a.p.setY(max(a.p.y(),a.extent().y()));}
 void remove(){if(selection){checkpoint();plan.remove(selection);cancel();}}
 void copyPart(bool across=false){
  auto a=plan.find(selection);if(!a)return;
  Part b=*a;if(across){b.p.setX(-b.p.x());b.q=Q(b.q.x(),-b.q.y(),-b.q.z(),b.q.w());place(b,false);}else{setTool(b.k);brush=b;}
 }
 void place(Part b,bool sym,int copies=1,int growthCm=0){
  if((generatedPart(b.k)||copies!=1||growthCm!=0)&&!Procedural::validRow(b,copies,growthCm)){
   note("Недопустимые параметры партии");return;
  }
  bool reflected=copies==1&&sym&&abs(b.p.x())>.03f;
  if(plan.parts.size()+copies+reflected>250){note("Лимит сборки 250 деталей");return;}
  checkpoint();
  auto put=[&](Part part){part.id=plan.next++;keepAbove(part);plan.parts.push_back(part);return part.id;};
  int last=0;
  for(int index=0;index<copies;++index)last=put(Procedural::rowPart(b,index,copies,growthCm));
  if(reflected){b.p.setX(-b.p.x());b.q=Q(b.q.x(),-b.q.y(),-b.q.z(),b.q.w());last=put(b);}
  if(!IsKeyDown(KEY_LEFT_SHIFT))select(last);
 }
 void updateCamera(UI& u){
  V f=V(sinf(yaw)*cosf(pitch),sinf(pitch),cosf(yaw)*cosf(pitch));
  float fit=clamp(u.h*.89f/(u.w-556),.93f,1.65f);
  camera={rv(target+f*dist*fit),rv(target),rv(Y),36,0};
 }
 int pick(Renderer& r,Ray ray,V& at,V& normal){
  int id=0;float best=1.e6;
  for(auto& a:plan.parts){
   V e=a.extent()+ONE*.05;
   if(!GetRayCollisionBox(ray,{rv(a.p-e),rv(a.p+e)}).hit)continue;
   Q q=a.q;Matrix m=MatrixMultiply(MatrixScale(a.scale.x(),a.scale.y(),a.scale.z()),QuaternionToMatrix({q.x(),q.y(),q.z(),q.w()}));
   m.m12=a.p.x();m.m13=a.p.y();m.m14=a.p.z();
   RayCollision hit{};
   if(a.forged())hit=GetRayCollisionMesh(ray,r.forgeModel(a).picking,m);
   else if(Procedural::compoundProfile(a.k)){
    T local=a.local(),inv=local.inverse();
    Ray localRay={rv(inv*vec(ray.position)),rv(inv.getBasis()*vec(ray.direction))};
    Procedural::eachBox(a,[&](const PartBox& box){
     V half=box.size*.5f;
     auto sample=GetRayCollisionBox(localRay,{rv(box.center-half),rv(box.center+half)});
     if(sample.hit&&(!hit.hit||sample.distance<hit.distance))hit=sample;
    });
    if(hit.hit){
     hit.point=rv(local*vec(hit.point));
     hit.normal=rv(local.getBasis()*vec(hit.normal));
    }
   }else hit=GetRayCollisionMesh(ray,r.models[a.k],m);
   if(hit.hit&&hit.distance<best){best=hit.distance;at=vec(hit.point);normal=vec(hit.normal);id=a.id;}
  }return id;
 }
 PadInput pad{};
 bool panTool=false;
 int scrollRegion=0;
 float catalogDelta=0,installedDelta=0;
 bool overViews(UI& u)const{return u.hover(u.w/2-191,u.h-116,382,48);}
 void gestures(UI& u,bool shift){
  catalogDelta=installedDelta=0;
  bool scene=u.hover(265,68,u.w-539,u.h-133)&&!overViews(u);
  int region=u.hover(15,199,242,u.h-308)?1:u.hover(u.w-264,310,250,u.h-374)?2:scene?3:0;
  if(pad.began||!pad.momentum)scrollRegion=region;
  if(region!=scrollRegion)return;
  if(region==1){catalogDelta=pad.dy/u.unit;return;}
  if(region==2){installedDelta=pad.dy/(36*u.unit);return;}
  if(!scene||pad.momentum||drag||orbit)return;
  if(pad.smart){resetView();return;}
  if(pad.zoom!=0)dist=clamp(dist*expf(-pad.zoom*1.35f),1.2f,60.f);
  yaw+=pad.rotation*DEG2RAD;
  if(shift||pad.shift||panTool){
   V right(cosf(yaw),0,-sinf(yaw));
   V up=Y*cosf(pitch)-V(sinf(yaw),0,cosf(yaw))*sinf(pitch);
   float fit=clamp(u.h*.89f/(u.w-556),.93f,1.65f);
   target-=(right*pad.dx+up*pad.dy)*(.65f*dist*fit/(u.h*u.unit));
  }else{
   yaw-=pad.dx*.006f;
   pitch=clamp(pitch-pad.dy*.005f,.045f,1.52f);
  }
 }
 void input(UI& u,Renderer& r,float dt){
  timeLeft-=dt;ghost=false;catalogDelta=installedDelta=0;
  if(pending&&!drag&&(quiet-=dt)<=0)writeDraft();
  if(!menu)replaceSlot=0;
  if(menu==13&&partLibrary.open)return;
  bool cmd=IsKeyDown(KEY_LEFT_SUPER)||IsKeyDown(KEY_LEFT_CONTROL)||IsKeyDown(KEY_RIGHT_SUPER);
  bool shift=IsKeyDown(KEY_LEFT_SHIFT)||IsKeyDown(KEY_RIGHT_SHIFT);
  if(IsKeyPressed(KEY_ESCAPE)){if(menu==12&&forge.snippets)forge.snippets=false;else if(menu)menu=0;else cancel();return;}
  if(menu==12)return;
  if(IsKeyPressed(KEY_H))menu=menu?0:2;
  if(menu)return;
  if(cmd&&IsKeyPressed(KEY_S)){save();return;}
  if(cmd&&IsKeyPressed(KEY_O))load();
  if(IsKeyPressed(KEY_Z))undo(shift);
  if(IsKeyPressed(KEY_Y))undo(true);
  if(IsKeyPressed(KEY_BACKSPACE)||IsKeyPressed(KEY_DELETE))remove();
  if(IsKeyPressed(KEY_D))copyPart();
  if(IsKeyPressed(KEY_N))science=!science;
  if(IsKeyPressed(KEY_M))mirror=!mirror;
  if(IsKeyPressed(KEY_G))grid=grid>.05?.025:.1;
  if(IsKeyPressed(KEY_F)){if(auto a=plan.find(selection)){target=a->p;dist=max(3.2f,a->size().length()*1.69f);}else resetView();}
  Part* selected=plan.find(selection);Part* editable=tool>=0?&brush:selected;
  if(editable){
   if(IsKeyPressed(KEY_R)){
    if(tool<0)checkpoint();rotate(*editable,1,shift?PI/12:PI/2);if(selected)keepAbove(*selected);
   }
   if(IsKeyPressed(KEY_T)){if(tool<0)checkpoint();rotate(*editable,0,shift?PI/12:PI/2);if(selected)keepAbove(*selected);}
  }
  if(selected&&!cmd){
   auto rep=[](int k){return IsKeyPressed(k)||IsKeyPressedRepeat(k);};
   V v=V(rep(KEY_RIGHT)-rep(KEY_LEFT),rep(KEY_E)-rep(KEY_Q),rep(KEY_DOWN)-rep(KEY_UP));
   if(v.length2()){checkpoint();selected->p+=v*grid;keepAbove(*selected);}
  }
  gestures(u,shift);
  bool free=u.hover(265,68,u.w-539,u.h-133)&&!overViews(u);
  Vector2 md=GetMouseDelta();float wheel=GetMouseWheelMove();
  if(free&&wheel!=0)dist=clamp(dist*expf(-.097f*wheel),1.2f,60.f);
  if(!IsMouseButtonDown(0))orbit=drag=false;
  if((IsMouseButtonDown(1)&&free)||orbit){
   yaw-=md.x*.007;pitch=clamp(pitch+md.y*.006f,.045f,1.52f);
  }
  if(free&&(IsMouseButtonDown(2)||(IsKeyDown(KEY_SPACE)&&IsMouseButtonDown(0)))){
   target-=V(cosf(yaw),0,-sinf(yaw))*md.x*.001f*dist;target+=Y*md.y*.001f*dist;drag=orbit=false;
  }
  updateCamera(u);
  if(!free||IsKeyDown(KEY_SPACE)||orbit)return;
  Ray ray=GetScreenToWorldRay(GetMousePosition(),camera);
  if(drag&&selected){
   auto m=GetMousePosition();float x=m.x-mouseDown.x,y=m.y-mouseDown.y;
   if(!moved&&x*x+y*y>25){checkpoint();moved=true;}
   if(moved){
    V dx=V(cosf(yaw),0,-sinf(yaw)),dz=V(sinf(yaw),0,cosf(yaw));
    float mul=.65f*(vec(camera.position)-startP).length()/GetScreenHeight();
    selected->p=startP+snapped((shift?-Y*y:dx*x+dz*(y/max(.32f,sinf(pitch))))*mul);
    keepAbove(*selected);
   }return;
  }
  if(tool<0&&!u.click)return;
  V p=O,n=Y;int id=pick(r,ray,p,n);
  if(tool>=0){
   V e=brush.extent();V a=O;int i=n.absolute().maxAxis();a[i]=n[i]>0?1:-1;
   if(!id){
    if(ray.direction.y>=-.008)return;
    p=vec(ray.position)-vec(ray.direction)*(ray.position.y/ray.direction.y);
    a=Y;
   }
   if(p.length()>60)return;
   brush.p=snapped(p+a*e);
   if(!id)brush.p.setY(tool==TruckFrame?.966f:(tool==Frame||tool==RaceFrame)?.64f:e.y());
   if(isWheel(brush.k)){
    brush.p.setY(e.y()+.004);
    if(auto b=plan.find(id);b&&(b->k==Frame||b->k==RaceFrame||b->k==TruckFrame)){
     brush.p.setX((p.x()>b->p.x()?1.f:-1.f)*(b->extent().x()+e.x()+.016f)+b->p.x());
    }
   }
   if(brush.id==0)brush.parent=id?plan.find(id)->group():0;
   keepAbove(brush);ghost=true;
   if(u.click)place(brush,mirror,placementCopies,placementGrowth);
  }else if(u.click){
   select(id);
   if(id){drag=true;moved=false;startP=plan.find(id)->p;mouseDown=GetMousePosition();}
   else orbit=true;
  }
 }
 bool draw(UI& u,Renderer& r);
 void inspector(UI& u,Renderer& r,float x,float y);
 void dialog(UI& u);
};
void Editor::inspector(UI& u,Renderer& r,float x,float y){
 float h=u.h-y-64;
 u.card(x,y,250,h);x+=15;y+=14;
 auto a=tool>=0?&brush:plan.find(selection);
 if(!a){
  u.label("Сборка",x,y,21);
  u.label(num(plan.parts.size())+" шт.",x+220,y+4,15,muted,1);
  y+=42;
  u.label("МАССА",x,y,12,muted);u.label(plan.count(Bell)?"ТЯГА":"МОЩНОСТЬ",x+109,y,12,muted);
  u.label(str(plan.mass(),0)+" кг",x,y+18,24,ink);u.label(plan.count(Bell)?str(plan.force().y()/1000,1)+" кН":num(plan.power())+" кВт",x+109,y+18,24,ink);
  y+=60;u.ln(x,y,x+220,y,lineC);
  y+=16;
  Str report="Готово к запуску";bool ok=true;
  if(!plan.parts.size())report="Добавьте первую деталь";
  else if((plan.shaft(false)||plan.count(Jet)||plan.count(MicroJet))&&!plan.fuelCapacity())report="Нужен топливный бак";
  else if((plan.shaft(true)||plan.count(Pusher)||plan.count(Duct)||plan.count(Thruster))&&!plan.batteryCapacity())report="Нужен аккумулятор";
  else if(!plan.power()&&!plan.count(Bell)&&!plan.count(Rocket)&&!plan.count(Jet)&&!plan.count(MicroJet)&&!plan.count(Duct)&&!plan.count(Pusher)&&!plan.count(Thruster))report="Без тяги";
  else if(!plan.count(Seat))report="Управление с земли";
  else if(plan.count(Anchor))report="Закреплено на месте";
  ok=report=="Готово к запуску"||plan.count(Anchor);
  u.dot(x+5,y+9,4,ok?lime:accent);if(ok&&plan.mainMotor())report=Str(plan.mainMotor()->name)+"    /    "+num(int(plan.power()*1.35962f+.5f))+" л.с.";
  u.label(report,x+18,y,15,ok?lime:accent,0,202);
  y+=34;
  if(u.button(x,y,220,31,Str(zones[plan.zone])+"    >",false,15)){checkpoint();plan.zone=(plan.zone+1)%size(zones);}
  y+=38;
  if(u.button(x,y,220,31,"N    Центр масс и тяга",science,14))science=!science;
  y+=47;
  u.label("УСТАНОВЛЕНО",x,y,12,muted);
  int rows=int((u.h-83-y-28)/36);
  listTop-=installedDelta;
  if(u.hover(x,y,220,u.h-y))listTop-=GetMouseWheelMove();
  if(u.button(x+164,y-5,25,24,"-",false,16))listTop-=rows;
  if(u.button(x+195,y-5,25,24,"+",false,16))listTop+=rows;
  listTop=clamp(listTop,0.f,max(0.f,float(plan.parts.size())-rows));y+=28;
  for(int i=0;i<rows&&i+int(listTop)<(int)plan.parts.size();i++){
   auto& b=plan.parts[i+int(listTop)];
   if(u.hover(x-5,y,230,35))u.rect(x-5,y,230,35,over,5);
   u.icon(r,b.k,x+18,y+17,42);u.label(b.forged()?b.forge.name:Str(defs[b.k].name),x+45,y+9,15,ink,0,140);
   u.label("#"+num(b.id),x+216,y+10,13,muted,1);
   if(u.hit(x,y,220,35))select(b.id);y+=36;
  }
  return;
 }
 bool placing=tool>=0;
 u.label(placing?"УСТАНОВКА":"ДЕТАЛЬ    /    "+num(a->id),x,y+4,13,accent);
 if(u.button(x+191,y-3,29,27,"×",false,21)){cancel();return;}
 y+=36;
 if(!placing&&(motor(a->k)||absorber(a->k)||(isWheel(a->k)&&a->k!=RailWheel))){
  int next=motor(a->k)?swapMotor(a->k):a->k==DragWheel?Forged:a->k==Forged?Slick:a->k==DesertWheel?Sand:a->k==Trail?Slick:a->k==Slick?Sand:a->k==Sand?Kart:a->k==Kart?TruckTire:a->k==TruckTire?Tire:a->k==Tire?Trail:a->k==Crumple?Honeycomb:a->k==Honeycomb?Tubes:Crumple;
  u.label(defs[a->k].name,x,y,21,ink,0,124);
  if(u.button(x+129,y,91,25,isWheel(a->k)?"Все шины >":"Замена >",false,13)){
   checkpoint();
   if(isWheel(a->k)){
    for(auto& p:plan.parts)if(isWheel(p.k)&&p.k!=RailWheel){p.k=next;keepAbove(p);}
   }else if(motor(a->k)){
    a->k=next;keepAbove(*a);
   }else a->k=next;
   note(Str("Установлено   /   ")+defs[next].name);
  }
 }else u.label(a->forged()?a->forge.name:defs[a->k].name,x,y,23,ink,0,220);
 y+=30;
 u.label(a->forged()?"KINETIKA   /   Part Forge":defs[a->k].tip,x,y,15,muted,0,219);y+=27;
 u.label(str(a->mass())+" кг",x,y,14);u.label("Шаг "+str(grid,grid>.05?1:3)+" м",x+220,y,14,muted,1);y+=30;
 u.ln(x,y,x+220,y,lineC);y+=14;
 auto edit=[&](){if(!placing)checkpoint();};
 if(!placing){
  u.label("ПОЛОЖЕНИЕ   /   М",x,y,12,muted);
  if(u.button(x+126,y-3,94,22,dimensionsMetres?"Размер, м":"Масштаб",false,12))dimensionsMetres=!dimensionsMetres;
  y+=24;
  for(int i=0;i<3;i++){
   u.label(Str(1,"XYZ"[i]),x,y+5,16,i==0?rgb(0xff855d):i==1?lime:rgb(0x75b4fa));
   for(int s:{-1,1}){
    if(u.button(x+18+(s==1)*76,y,25,27,s>0?"+":"-",false,16)){edit();a->p[i]+=s*grid;keepAbove(*a);}
    if(u.button(x+128+(s==1)*67,y,25,27,s>0?"+":"-",false,16)){
     edit();
     float base=a->baseSize()[i];
     float delta=dimensionsMetres&&base>0?.1f/base:.1f;
     a->scale[i]=clamp(a->scale[i]+delta*s,.3f,4.f);
     if(a->k==GeneratedTube&&!a->validTubeWall())
      a->tubeWall=min(a->tubeWall,.5f*(min(a->size().x(),a->size().y())-.0021f));
     if(isWheel(a->k))a->scale=ONE*a->scale[i];keepAbove(*a);
    }
   }
   u.label(str(a->p[i],2),x+68,y+6,14,ink,.5,46);
   u.label(dimensionsMetres?str(a->size()[i],2):str(a->scale[i]),x+174,y+6,14,ink,.5);y+=33;
  }
 }else{
  u.icon(r,a->k,x+110,y+45,140);y+=103;
  u.label(placementCopies>1?"Нажмите для размещения ряда":"Нажмите на место установки",x+110,y,15,ink,.5);y+=26;
 }
 y+=4;u.label("ПОВОРОТ",x,y,12,muted);y+=21;
 for(int i=0;i<3;i++)if(u.button(x+i*75,y,69,30,Str(1,"XYZ"[i])+"  90°",false,14)){edit();rotate(*a,i);keepAbove(*a);}
 y+=43;u.label("ЦВЕТ",x,y,12,muted);y+=25;
 for(int j=0;j<8;j++){
  float xx=x+11+j*28.2f;
  if(j==a->paint)u.dot(xx,y+5,12,ink);
  u.dot(xx,y+5,10,rgb(paints[j]));
  if(u.hit(xx-12,y-8,25,26)){edit();a->paint=j;}
 }
 y+=28;
 if(placing){
  if(placementCopies>1)u.label("Ряд по X   /   "+num(placementCopies)+" деталей",x,y+8,15,muted);
  else if(u.button(x,y,220,32,mirror?"Зеркало включено":"Зеркало выключено",mirror))mirror=!mirror;
  if(rearMotor(tool)&&plan.parts.size()<250&&plan.parts.size()>0){
   if(u.button(x,y+40,220,34,"Поставить сзади",true,15)){
    checkpoint();int id=plan.mount(tool,a->paint);select(id);resetView();yaw=.85;dist=max(10.3f,dist);
   }
   u.label("Или укажите точку мышью",x,y+86,14,muted);
  }else{
   u.label("Shift   Серия деталей",x,y+46,14,muted);u.label("Esc     Отмена",x,y+68,14,muted);
  }
  return;
 }
 if(u.button(x,y,220,30,a->parent?"Крепление   /   #"+num(a->parent)+"   >":"Крепление   /   база   >",false,14)){
  vector<int> groups={0};for(auto& b:plan.parts)if(joint(b.k)&&plan.canLink(a->id,b.id))groups.push_back(b.id);
  if(groups.size()==1)note("Добавьте подвижный узел или сцепку");
  else{auto it=find(groups.begin(),groups.end(),a->parent);edit();a->parent=groups[(it-groups.begin()+1)%groups.size()];}
 }
 y+=36;
 if(a->forged()){
  if(u.button(x,y,220,32,"Изменить в Part Forge",true,15)){
   forge.start(a->id,&a->forge);menu=12;u.click=false;
  }
  y+=35;
 }else{
 const char* materials[]={"Штатный","Сталь","Алюминий","Резина","Стекло","Свой"};
 if(u.button(x,y,a->material==5&&!placing?150:220,28,Str("Материал   /   ")+materials[a->material]+"  >",false,14)){
  edit();a->material=(a->material+1)%6;
 }
 if(a->material==5&&!placing&&u.button(x+155,y,65,28,"Правка",false,13))menu=4;
 y+=34;
 if(a->k==GeneratedComposite&&u.button(x,y,220,30,"Изменить форму",false,14)){
  compositeHistory={};
  partLibrary.reset();
  compositeDraft.clear();
  Procedural::eachBox(*a,[&](const PartBox& box){compositeDraft.push_back(box);});
  compositeMaterial=a->material==5?a->custom:MaterialProfile{};
  if(a->material>=1&&a->material<=4)compositeMaterial=CompositeTools::materialPreset(a->material);
  compositeSelection=0;editComposite=a->id;menu=13;
 }
 }
 if(booster(a->k)){
  if(u.button(x,y,220,30,"Тяга   /   "+str(gain(a->mode)*rating(a->k)*.001f,2)+" кН   >",false,14)){edit();a->mode=(a->mode+1)%4;}
 }
 if(coupling(a->k)){
  const char* angles[]={a->k==Hitch?"72°":"60°","21°","Фиксатор"};
  if(u.button(x,y,220,30,Str("Поворот   /   ")+angles[a->mode%3]+"   >",false,14)){edit();a->mode=(a->mode+1)%3;}
 }else if(a->k==Cushion){
  if(u.button(x,y,220,30,a->mode%2?"Свободный груз   >":"Закреплён сзади   >",false,14)){edit();a->mode=1-a->mode%2;}
 }else if(isWheel(a->k)||joint(a->k)){
  const char* joints[]={"Обычный","Реверс","Автомат"};
  if(u.button(x,y,220,30,Str("Режим   /   ")+(isWheel(a->k)?wheelModes[a->mode]:joints[a->mode%3])+"   >",false,14)){edit();a->mode=(a->mode+1)%(isWheel(a->k)?5:3);}
 }
 y=u.h-111;
 if(u.button(x,y,93,32,"Копия",false,14))copyPart();
 if(u.button(x+99,y,59,32,"Отраз.",false,13))copyPart(true);
 if(u.button(x+164,y,56,32,"Убрать",false,13))remove();
}
void Editor::dialog(UI& u){
 if(menu==3){logicPanel(u);return;}
 if(menu==4){materialPanel(u);return;}
 if(menu==5){powerPanel(u);return;}
 if(menu==6){electricalPanel(u);return;}
 if(menu==7){transmissionPanel(u);return;}
 if(menu==8){fluidPanel(u);return;}
 if(menu==9){scenarioPanel(u);return;}
 if(menu==10){watercraftPanel(u);return;}
 if(menu==11){transportPanel(u);return;}
 if(menu==12){forgePanel(u);return;}
 if(menu==13){compositePanel(u);return;}
 u.lock=false;u.rect(0,0,u.w,u.h,rgb(0x040608,182));
 float w=menu==1?1029:784,h=menu==1?597:652,x=(u.w-w)/2,y=(u.h-h)/2;
 u.card(x,y,w,h);
 if(u.button(x+w-50,y+16,33,32,"×",false,22)||(!u.hover(x,y,w,h)&&u.click)){menu=0;return;}
 u.label(menu==1?"Проекты":menu==3?"Логика":"Управление",x+25,y+21,25);
 x+=25;y+=75;
 if(menu==1){
  Plan draft;
  if(draft.load(draftPath())){
   if(u.button(x+217,y-55,500,32,Str("Открыть черновик    /    ")+titles[draft.design]+"    /    "+num(draft.parts.size())+" шт.",false,15)){
    switchPlan(std::move(draft));note("Черновик открыт");return;
   }
  }
  u.label("НОВЫЕ СБОРКИ",x,y,13,accent);u.label("ТЕХНИКА И СПОРТ",x+217,y,13,accent);u.label("МАСТЕРСКАЯ",x+434,y,13,accent);
  u.label("МОИ СОХРАНЕНИЯ",x+681,y,13,accent);
  constexpr int projects[]={33,34,35,36,37,38,27,28,29,30,31,32,24,22,25,26,21,12,13,14,15,16,18,17,20,19,23,11,10,5,6,7,9,8,0,1,2,3,4};
  static_assert(size(projects)==size(titles));
  for(int j=0;j<size(projects);j++){
   int i=projects[j];
   if(u.button(x+(j/13)*217,y+27+(j%13)*30,201,27,titles[i],plan.design==i,16)){
    Plan next;next.preset(i);switchPlan(std::move(next));tab=i>=12?5:i==10?1:i==11?3:i>=5?(i==8?4:i==9?0:3):i==2?2:0;return;
   }
  }
  for(int i=0;i<5;i++){
   Plan p;bool filled=p.load(path(i+1));auto yy=y+30+i*43;
   if(u.button(x+681,yy,288,36,num(i+1)+"     "+(filled?Str(titles[p.design])+"   /   "+num(p.parts.size())+" шт.":"Свободно"),slot==i+1,15)){slot=i+1;replaceSlot=0;}
  }
  if(u.button(x+681,y+250,138,33,replaceSlot?"Заменить №"+num(slot)+"?":"Сохранить",replaceSlot))save();
  if(u.button(x+830,y+250,139,33,"Открыть"))load();
  u.label("E    Выйти     1–6    Выбор оружия",x+681,y+314,15,lime);
  u.label("F1   Карта      F2   Ветер      F3   Этажи",x+681,y+340,14,muted);
  if(u.button(x+681,y+371,140,36,"Транспорт",false,14)){menu=11;return;}
  if(u.button(x+828,y+371,141,36,"Сценарий",false,14)){menu=9;return;}
  u.label("ТОЧКА СТАРТА",x,y+427,13,accent);
  for(int i=0;i<size(zones);i++)if(u.button(x+i*98,y+454,93,35,zones[i],plan.zone==i,13)){checkpoint();plan.zone=i;}
  u.label(replaceSlot?"Нажмите «Заменить» для подтверждения":"Черновик сохраняется отдельно",x+969,y+427,13,replaceSlot?accent:muted,1);
 }else{
  const char* left[][2]={{"ЛКМ","Выбрать или поставить деталь"},{"ЛКМ + движение","Переместить по плоскости"},{"Shift + движение","Изменить высоту"},{"ПКМ / фон","Вращать камеру"},{"Пробел + ЛКМ","Сдвинуть камеру"},{"Стрелки   Q E","Подвинуть   /   вниз и вверх"},{"R   T   + Shift","Повернуть на 90° или 15°"},{"M   G","Зеркало   /   шаг сетки"},{"D   Backspace","Копия   /   удалить"},{"Z   Y   F","Отмена   /   повтор   /   фокус"},{"Cmd+S   Cmd+O","Записать   /   открыть слот"}};
  const char* right[][2]={{"Tab   Enter","Сборка и полигон"},{"W A S D","Ходьба или вождение"},{"E   C","Сесть или выйти   /   камера"},{"Пробел","Прыжок или тормоз"},{"J   L","Повернуть ротор"},{"I   K","Наклонить шарнир"},{"U   O","Выдвинуть или убрать шток"},{"F","Тяга вентилятора"},{"P   B","Пауза   /   замедление"},{"R   Esc","Сброс   /   в мастерскую"},{"H   M","Справка   /   звук"}};
  for(int j=0;j<2;j++){
   float xx=x+369*j;u.label(j?"ПОЛИГОН":"МАСТЕРСКАЯ",xx,y,14,accent);
   for(int i=0;i<11;i++){auto row=j?right[i]:left[i];u.label(row[0],xx,y+31+i*30,14,ink);u.label(row[1],xx+114,y+31+i*30,14,muted,0,210);}
  }
  u.label("Тачпад    Два пальца — обзор, с Shift — сдвиг. Щипок — масштаб. Двойное касание двумя пальцами — весь вид.",x,y+523,15,ink,0,730);
  u.label("Пешком    1–6   Оружие     ЛКМ   Огонь     ПКМ   Прицел     R   Зарядить     Shift + R   Сброс",x,y+380,16,lime,0,730);
  u.label("Shift   Ускоритель      F / X   Набор и снижение      V   Помощь гироскопа      Стрелки   Тангаж и крен",x,y+409,15,ink);
  u.label("Танк    J / L   Башня      I / K   Ствол      ЛКМ   Огонь      ПКМ   Прицел      A / D   Разворот",x,y+436,15,muted);
  u.label("G   Руление      N   Узлы      ЛКМ   Тянуть      [  ]   Деталь      F1   Карта      F2   Ветер и руль",x,y+463,15,muted);
  u.label("T   Краш-тест     Z   Скорость     Q   Преграда     Пробел   Повтор     ← →   По кадрам     P   Продолжить",x,y+491,15,lime);
 }
}
#include "logic_editor.inl"
#include "material_editor.inl"
#include "part_preview.inl"
#include "forge_view.inl"
#include "forge_shelf.inl"
#include "forge_code.inl"
#include "forge_panel.inl"
#include "part_library_panel.inl"
#include "composite_panel.inl"
#include "power_editor.inl"
#include "scenario_editor.inl"
#include "transport_editor.inl"
bool Editor::draw(UI& u,Renderer& r){
 bool run=false;quickTest=poolTest=false;u.lock=menu;
 u.rect(0,0,u.w,62,bg);u.rect(0,61,u.w,1,lineC);
 u.logo(22,18);
 if(u.button(192,13,108,36,"Проекты")){writeDraft();menu=1;u.click=false;}
 if(u.button(307,13,123,36,"Сохранить")){save();u.click=false;}
 if(u.button(437,13,121,36,"F4   Физика",false,15)){showLab=true;u.click=false;}
 if(u.button(565,13,94,36,"Логика",false,15)){menu=3;u.click=false;}
 if(u.button(665,13,100,36,"Привод",false,15)){menu=5;powerPage=0;u.click=false;}

 if(u.w>1400)u.label(titles[plan.design],(765+u.w-373)*.5f,19,19,ink,.5,u.w-1148);
 if(u.button(u.w-373,13,75,36,"Отмена",false,14))undo(false);
 if(u.button(u.w-292,13,78,36,"Повтор",false,14))undo(true);
 if(u.button(u.w-207,13,36,36,"?",false,19)){menu=2;u.click=false;}
 if(u.button(u.w-159,11,142,40,"   Запуск",true,18))run=true;
 float t=u.w-130;
 u.ln(t,25,t,37,bg,2);for(int i=1;i<10;i++)u.ln(t+i,25+i*.61,t+i,37-i*.61,bg);
 float x=15,y=78;
 u.card(x,y,242,u.h-y-64);
 u.label("Детали",x+14,y+13,21);
 if(u.button(x+102,y+9,128,32,"Part Forge",true,15)){forge.start();partLibrary.confirm=0;menu=12;u.click=false;}
 const char* tabs[]={"Шасси","Привод","Узлы","Полёт","Кузов","Новое"};
 for(int i=0;i<3;i++)if(u.button(x+12+i*74,y+51,69,32,tabs[i],i==tab,14)){tab=i;scroll=0;}
 for(int i=3;i<6;i++)if(u.button(x+12+(i-3)*74,y+88,69,31,tabs[i],i==tab,14)){tab=i;scroll=0;}
 y+=132;
 vector<int> ids;for(int k=0;k<Count;k++)if(!generatedPart(k)&&(defs[k].tab==tab||(tab==5&&k>=Mono)))ids.push_back(k);
 if(tab==5)std::rotate(ids.begin(),find(ids.begin(),ids.end(),DriftFrame),ids.end());
 float bottom=u.h-113,step=105;
 float maxScroll=max(0.f,float((ids.size()+1)/2)*step-(bottom-y));
 scroll=clamp(scroll-catalogDelta-(u.hover(x,y,242,bottom-y)?GetMouseWheelMove()*37:0.f),0.f,maxScroll);
 BeginScissorMode(x*u.unit,y*u.unit,242*u.unit,(bottom-y)*u.unit);
 for(int i=0;i<ids.size();i++){
  int k=ids[i];float a=x+12+(i%2)*112,b=y+(i/2)*step-scroll;
  if(b>bottom||b+97<y)continue;
  bool active=tool==k,hover=u.hover(a,b,105,98)&&u.my>y&&u.my<bottom;
  u.rect(a,b,105,98,active?rgb(0x553124):hover?over:tile,8);
  if(active)u.stroke(a,b,105,98,accent,8);
  u.icon(r,k,a+52,b+37,93);
  u.label(defs[k].name,a+52,b+73,14,active?accent:ink,.5,98);
  if(hover&&u.hit(a,b,105,98)){if(active)cancel();else setTool(k);}
 }
 EndScissorMode();
 if(maxScroll>0)u.rect(x+233,y+scroll/maxScroll*(bottom-y-60),3,60,muted,1);
 if(u.button(x+12,bottom+4,103,33,grid>.05?"Шаг 10 см":"Шаг 2,5 см",false,14))grid=grid>.05?.025:.1;
 if(u.button(x+124,bottom+4,105,33,"Зеркало",mirror,14))mirror=!mirror;
 inspector(u,r,u.w-264,78);
 float mid=u.w/2;
 if(science&&!plan.parts.empty()){
  V center=plan.center(),net=plan.force();
  Vector2 m=GetWorldToScreen(rv(center),camera);
  m.x/=u.unit;m.y/=u.unit;
  if(m.x>265&&m.x<u.w-265){
   u.dot(m.x,m.y,11,bg);u.dot(m.x,m.y,8,accent);u.dot(m.x,m.y,4,ink);
   for(auto& a:plan.parts)if(booster(a.k)){
    V end=a.p+quatRotate(a.q,thrustAxis(a.k))*gain(a.mode)*1.12f;
    auto p=GetWorldToScreen(rv(a.p),camera),q=GetWorldToScreen(rv(end),camera);
    DrawLineEx(p,q,3*u.unit,lime);u.dot(q.x/u.unit,q.y/u.unit,5,lime);
   }
  }
  u.card(mid-216,82,432,66);
  u.label("Центр масс    "+str(center.x(),2)+"    "+str(center.y(),2)+"    "+str(center.z(),2)+" м",mid,91,16,accent,.5);
  u.label("Вверх   "+str(net.y()/1000,2)+" кН     Вес   "+str(plan.mass()*.00981f,2)+" кН     Вперёд   "+str(-net.z()/1000,2)+" кН",mid,119,14,lime,.5,407);
 }
 
 if(u.button(mid-185,u.h-109,87,32,"Обзор",!panTool,14))panTool=false;
 if(u.button(mid-92,u.h-109,87,32,"Сдвиг",panTool,14))panTool=true;
 if(u.button(mid+5,u.h-109,35,32,"-",false,20))dist=min(60.f,dist*1.14f);
 if(u.button(mid+46,u.h-109,98,32,"Весь вид",false,14))resetView();
 if(u.button(mid+150,u.h-109,35,32,"+",false,20))dist=max(1.2f,dist*.87f);
 u.rect(0,u.h-47,u.w,47,bg);u.rect(0,u.h-47,u.w,1,lineC);
 u.label("Тачпад    Два пальца — обзор или сдвиг       Щипок — масштаб       Клик — выбор       H   Справка",20,u.h-31,15,muted);
 if(plan.count(Seat)&&Chassis::compatible(plan)){
  float x=u.w-365,y=u.h-40;
  bool hot=u.hover(x,y,193,33);
  u.rect(x,y,193,33,hot?rgb(0x653a2c):rgb(0x34251f),8);
  u.stroke(x,y,193,33,hot?accent:rgb(0x914624),8);
  for(int j=0;j<3;j++)for(int i=0;i<3;i++)if(!((i+j)%2))u.rect(x+13+i*5,y+9+j*5,5,5,accent);
  u.label("Краш-тест   "+num(testSpeed)+" км/ч",x+107,y+8,15,accent,.5,148);
  if(u.hit(x,y,193,33)){quickTest=run=true;u.click=false;}
 }
 if(u.button(u.w-160,u.h-40,142,33,"В бассейн",false,15))poolTest=true;
 if(timeLeft>0&&!menu){u.card(mid-224,81,448,40);u.label(status,mid,92,16,lime,.5,423);}
 if(menu){dialog(u);if(timeLeft>0&&menu==1)u.label(status,mid,u.h/2+308,16,lime,.5,560);}
 return run||poolTest;
}
