// Residents keep separate part IDs. Swapping the player's pointer preserves
// all velocities, fuel, projectiles, torn surfaces and the shared world.
vector<unique_ptr<Simulation>> others;
Simulation* closestSeat=nullptr;
struct Placement {Plan model;T transform;Simulation* live;};
vector<Placement> layout;
int mapMode=0,mapPage=0,mapTab=0;
Plan brush;
V focus=O,cursor=O;
float zoom=21,yaw=0,height=0,aimYaw=0,aimHeight=0;
V panSpeed=O;
bool validDrop=false;
Str objectName;
Simulation* place(Plan p,T at){
 if(p.parts.empty())return nullptr;
 p.zone=sim->plan.zone;
 auto s=make_unique<Simulation>(p,false,sim.get(),at);
 auto* result=s.get();
 layout.push_back({std::move(p),at,result});others.push_back(std::move(s));
 return result;
}
Plan single(int kind){
 Plan p;p.design=4;p.add(kind,O,0);p.parts[0].detached=true;return p;
}
void undoPlacement(){
 if(layout.empty()||layout.back().live==sim.get())return;
 auto* victim=layout.back().live;
 erase_if(others,[&](auto& it){return it.get()==victim;});
 layout.pop_back();closestSeat=nullptr;nearby=0;
}
void clearMap(){
 others.clear();layout.clear();mapMode=0;closestSeat=nullptr;
}
void resetMap(Plan& home){
 auto copy=std::move(layout);
 start(home,false,site,poolTrial);
 for(auto& obj:copy)place(std::move(obj.model),obj.transform);
}
void openMap(){
 mapMode=1;sim->pull={};focus=player?player->getCenterOfMassPosition():sim->origin();
 panSpeed=O;yaw=height=aimYaw=aimHeight=0;zoom=22;focus.setY(max(0.f,focus.y()-.72f));
 kit.held=kit.trigger=kit.aiming=false;
}
void closeMap(){
 mapMode=0;camera(.2f);if(!inspectorCursor)DisableCursor();
}
float mapCutoff()const{
 return mapMode==2&&sim->space->lift.deck?Heights::ceiling(focus+Y*.75f)-.51f:10000.f;
}
void mapCamera(){
 cam={rv(focus+V(0,zoom,zoom*.64f)),rv(focus),rv(Y),46,CAMERA_PERSPECTIVE};
}
#include "wind_panel.inl"
#include "heights_panel.inl"
void mapControl(float dt){
 auto key=[](int k){return IsKeyPressed(k)||IsKeyPressedRepeat(k);};
 if(IsKeyPressed(KEY_ESCAPE)||IsMouseButtonPressed(1)){
  if(mapMode>=2){mapMode=1;camera(.2f);}else closeMap();
  return;
 }
 if(mapMode>=3)return;
 if(key(KEY_BACKSPACE))undoPlacement();
 if(mapMode==1){
  float scroll=GetMouseWheelMove();if(abs(scroll)>.1)mapPage+=scroll>0?-1:1;
  return;
 }
 zoom=clamp(zoom*expf(-GetMouseWheelMove()*.117f),4.f,146.f);
 V target=X*(IsKeyDown(KEY_D)-IsKeyDown(KEY_A))+Z*(IsKeyDown(KEY_S)-IsKeyDown(KEY_W));
 if(target.length2()>1)target.normalize();
 target*=zoom*(IsKeyDown(KEY_LEFT_SHIFT)?2.f:.68f);
 panSpeed=panSpeed.lerp(target,-expm1f(-dt*14.f/keyboard.duration()));focus+=panSpeed*dt;
 aimYaw=remainderf(aimYaw+(key(KEY_Q)-key(KEY_E))*PI/12,2*PI);
 aimHeight=clamp(aimHeight+(key(KEY_UP)-key(KEY_DOWN))*.5f,0.f,80.f);
 float f=-expm1f(-dt*26.f/keyboard.duration());
 yaw+=remainderf(aimYaw-yaw,2*PI)*f;height+=(aimHeight-height)*f;
 if(abs(remainderf(aimYaw-yaw,2*PI))<.001f)yaw=aimYaw;
 if(abs(aimHeight-height)<.001f)height=aimHeight;
 mapCamera();
 Ray ray=GetScreenToWorldRay(GetMousePosition(),cam);
 V from=vec(ray.position),to=from+vec(ray.direction)*550;
 float top=mapCutoff();
 if(from.y()>top&&to.y()<top)from=from.lerp(to,(from.y()-top)/(from.y()-to.y()));
 btCollisionWorld::ClosestRayResultCallback hit(from,to);
 hit.m_collisionFilterMask=1|2|16|32|64;sim->world.rayTest(from,to,hit);
 validDrop=hit.hasHit()&&hit.m_hitNormalWorld.y()>.42f;
 if(validDrop){
  cursor=hit.m_hitPointWorld+Y*(height+.035f);
  if(IsMouseButtonPressed(0))place(brush,pos(cursor+Y*(aimHeight-height),Q(Y,aimYaw)));
 }
}
void ghost(Renderer& r){
 if(mapMode!=2||!validDrop)return;
 float low=1e5;
 for(auto& a:brush.parts)low=min(low,a.p.y()-a.extent().y());
 T at=pos(cursor+Y*(.022f-low),Q(Y,yaw));
 BeginMode3D(cam);r.setup(cam,0);
 rlDisableDepthMask();r.scalar("alpha",.45f);
 for(auto& a:brush.parts)r.part(a.k,at*a.local(),a.scale,0x43faca);
 r.scalar("alpha",1);
 V center=cursor+Y*.1f;
 DrawCylinderEx(rv(center),rv(center-quatRotate(Q(Y,yaw),Z*3.f)),.06,.06,7,lime);
 DrawLine3D(rv(cursor),rv(cursor-Y*height),accent);
 rlDrawRenderBatchActive();rlEnableDepthMask();EndMode3D();
}
void mapHUD(UI& u,Editor& ed,Renderer* renderer){
 auto& climate=sim->space->climate;
 if(mapMode==3){windPanel(u);return;}
 if(mapMode==4){floorPanel(u,ed);return;}
 if(mapMode==5){worldPanel(u);return;}
 if(mapMode==2){
  u.card(u.w*.5f-425,20,850,63);
  u.label(objectName,u.w*.5f-404,31,20,lime,0,226);
  u.label("ЛКМ    Добавить      ПКМ    Каталог      F1    К игре      Backspace    Отменить",u.w*.5f+402,33,15,ink,1,578);
  u.label("WASD    Камера      Колесо    Масштаб      Q / E    Поворот      ↑ ↓    Высота    "+str(height)+" м",u.w*.5f-404,58,14,muted);
  u.label("На карте    "+num(layout.size()),u.w*.5f+402,57,15,accent,1);
  return;
 }
 float x=u.w*.5f-515,y=u.h*.5f-321;
 u.rect(0,0,u.w,u.h,rgb(0x040a11,141));u.card(x,y,1030,642);
 x+=26;y+=22;
 u.label("Полигон",x,y,29);u.label("ДОБАВЛЕНО   "+num(layout.size()),x+163,y+10,14,lime);
 if(u.button(x+598,y,207,36,"F3   Высотный полигон")){mapMode=4;return;}
 if(u.button(x+816,y,162,36,"F1   К игре",true,16)){closeMap();return;}
 for(int j=0;j<2;j++)if(u.button(x+j*175,y+54,167,35,j?"Детали   "+num(Count):"Транспорт   "+num(size(titles)-1),mapTab==j,16)){mapTab=j;mapPage=0;}
 auto choose=[&](Plan model,Str name){
  if(model.parts.empty())return;
  panSpeed=O;brush=std::move(model);objectName=name;mapMode=2;validDrop=false;mapCamera();
 };
 if(!ed.plan.parts.empty()&&u.button(x+351,y+54,172,35,"Моя сборка"))choose(ed.plan,"Моя сборка");
 if(!layout.empty()){
  bool active=layout.back().live==sim.get();
  if(u.button(x+538,y+54,189,35,active?"Сначала смените авто":"Удалить последнее",false,14))undoPlacement();
 }
 vector<int> items;
 if(mapTab)for(int i=0;i<Count;i++)items.push_back(i);
 else for(int i=0;i<size(titles);i++){int k=(i+33)%size(titles);if(k!=4)items.push_back(k);}
 constexpr int per=20;
 int pages=(items.size()+per-1)/per;
 mapPage=clamp(mapPage,0,pages-1);
 for(int i=0;i<per&&i+mapPage*per<items.size();i++){
  int k=items[mapPage*per+i];float a=x+(i%4)*184,b=y+108+(i/4)*83;
  Plan sample;if(mapTab)sample=single(k);else sample.preset(k);
  bool overTile=u.hover(a,b,175,75);
  u.rect(a,b,175,75,overTile?over:tile,8);
  if(overTile)u.stroke(a,b,175,75,accent,8);
  if(renderer){
   if(mapTab)u.icon(*renderer,k,a+38,b+26,65);
   else{
    auto icon=renderer->vehicles[k].texture;
    DrawTexturePro(icon,{0,0,192,-116},{(a+6)*u.unit,(b+2)*u.unit,80*u.unit,48*u.unit},{},0,WHITE);
   }
  }
  u.label(mapTab?str(sample.mass(),1)+" кг":num(sample.parts.size())+" дет.",a+161,b+18,13,muted,1,88);
  Str name=mapTab?defs[k].name:titles[k];
  u.label(name,a+12,b+48,15,ink,0,154);
  if(u.hit(a,b,175,75))choose(std::move(sample),name);
 }
 if(u.button(x,y+534,47,32,"←"))mapPage=max(0,mapPage-1);
 u.label(num(mapPage+1)+" / "+num(pages),x+92,y+541,16,ink,.5);
 if(u.button(x+136,y+534,47,32,"→"))mapPage=min(pages-1,mapPage+1);
 u.label("Выберите объект и ставьте его на карту левой кнопкой мыши",x+206,y+542,14,muted);
 float a=x+759;
 u.ln(a-16,y+55,a-16,y+564,lineC);
 u.label("ПОГОДА",a,y+61,14,accent);
 for(int i=0;i<5;i++)if(u.button(a,y+92+i*37,218,31,Climate::names[i],climate.weather==i))climate.weather=i;
 u.label("ВЕТЕР    /    м/с",a,y+287,14,accent);
 u.label(num(climate.degrees())+"°",a+218,y+287,15,lime,1);
 for(int i=0;i<4;i++)if(u.button(a+i*56,y+317,50,31,num(int(Climate::presets[i])),climate.wind==Climate::presets[i]))climate.wind=Climate::presets[i];
 if(u.button(a,y+355,218,35,"F2    Ветер и управление")){mapMode=3;draggingWind=0;}
 u.label("ВРЕМЯ СУТОК",a,y+403,14,accent);
 u.label(climate.stamp(),a+217,y+398,22,ink,1);
 const char* periods[]={"Рассвет","День","Закат","Ночь"};
 for(int i=0;i<4;i++)if(u.button(a+(i%2)*112,y+434+i/2*38,106,32,periods[i]))climate.hour=6.f*((i+1)%4);
 if(u.button(a,y+522,218,42,climate.cycle?"Цикл    /    8 минут":"Время остановлено",climate.cycle))climate.cycle=!climate.cycle;
 u.label("R    Восстановить расстановку      Shift + R    Очистить      Смена полигона или выход сбрасывает добавленные объекты",x,y+586,14,muted);
}
