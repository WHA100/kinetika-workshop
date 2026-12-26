// Display and select the actual solver nodes. Plane through the grabbed point
// is held at constant camera depth. Moving the pointer exerts a spring force.
struct Projection {
 V origin,fw,right,up;
 float w,h,f;
 Projection(Camera3D camera,float width,float height):w(width),h(height){
  origin=vec(camera.position);fw=(vec(camera.target)-origin).normalized();
  right=fw.cross(vec(camera.up)).normalized();up=right.cross(fw);
  f=.5f*h/tanf(.5f*DEG2RAD*camera.fovy);
 }
 Vector2 project(V p)const{
  V d=p-origin;float z=d.dot(fw);
  if(z<.08f)return {-1.e5f,-1.e5f};
  return {w*.5f+f*d.dot(right)/z,h*.5f-f*d.dot(up)/z};
 }
 V point(Vector2 p,float depth)const{
  return origin+depth*(fw+right*((p.x-w*.5f)/f)-up*((p.y-h*.5f)/f));
 }
};
float grabDepth=0;
V grabOffset=O;
bool inspectorCursor=false;
void cyclePart(int dir){
 auto& parts=sim->plan.parts;
 int n=int(parts.size());
 for(int i=0;i<n;++i)if(parts[i].id==sim->inspect){
  sim->inspect=parts[(i+dir+n)%n].id;sim->pull={};break;
 }
}
void selectNode(const Projection& camera,Vector2 pointer,bool allowForce){
 float best=1.e6f;
 int part=0,node=0;
 for(auto& a:sim->plan.parts){
  bool pad=a.k==Cushion;
  T t=sim->surfacePose(a,true);
  int count=pad?Lattice::N:SoftBody::N;
  auto* body=pad?nullptr:&sim->soft.at(a.id);
  for(int j=0;j<count;j++){
   V p=pad||sim->fragments.count(a.id)?sim->nodePoint(a.id,j,true):t*body->nodes[j].point();
   auto screen=camera.project(p);
   float dist=Vector2Distance(pointer,screen)*750.f/camera.h;
   float z=(p-camera.origin).dot(camera.fw);
   if(dist>39.f||z<.08f)continue;
   // An exact hit on a displayed node also allows internal parts to be pulled.
   float score=dist+min(60.f,z)*2.f-(a.id==sim->inspect&&dist<9.f?85.f:0.f);
   if(score<best){best=score;part=a.id;node=j;}
  }
 }
 if(!part)return;
 sim->inspect=part;
 if(!allowForce)return;
 V p=sim->nodePoint(part,node);
 grabDepth=(p-camera.origin).dot(camera.fw);
 grabOffset=p-camera.point(pointer,grabDepth);
 sim->pull={part,node,p};
}
void cursorMode(bool enabled){
 if(enabled==inspectorCursor)return;
 inspectorCursor=enabled;
 if(enabled){EnableCursor();SetMousePosition(GetScreenWidth()/2,GetScreenHeight()/2);}
 else DisableCursor();
}
void inspectInput(bool reviewing){
 bool active=sim->stress&&!inside;
 cursorMode(active);
 if(!active||!IsWindowFocused()){sim->pull={};return;}
 if(showFrame&&sim->hasFrames()){sim->pull={};return;}
 if(IsKeyPressed(KEY_LEFT_BRACKET))cyclePart(-1);
 if(IsKeyPressed(KEY_RIGHT_BRACKET))cyclePart(1);
 if(cam.fovy<=0)return;
 Projection view(cam,GetScreenWidth(),GetScreenHeight());
 auto mouse=GetMousePosition();
 bool orbit=IsMouseButtonDown(1)||IsKeyDown(KEY_LEFT_SHIFT);
 bool enabled=!reviewing&&!sim->bench.running&&!paused;
 if(IsMouseButtonPressed(0)&&!orbit)selectNode(view,mouse,enabled);
 if(orbit||!enabled||!IsMouseButtonDown(0))sim->pull={};
 if(sim->pull.id)sim->pull.target=view.point(mouse,grabDepth)+grabOffset;
}
void chassisView(UI& u){
 Projection view(cam,u.w,u.h);
 int count=0,beams=0;float compression=0;
 for(auto& [id,f]:sim->frames)if(f.enabled){
 count++;beams+=f.bonds.size()-f.fractured;
 compression=max(compression,f.shortening);
 T base=sim->visualBase(id);
 array<Vector2,Chassis::N> xy;
 for(int i=0;i<Chassis::N;i++)xy[i]=view.project(base*f.nodes[i].x);
 for(auto& b:f.bonds){
  int d=b.b-b.a;
  // Hide the shear diagonals when intact so the load paths stay legible.
  if(d!=1&&d!=Chassis::W&&d!=Chassis::W*Chassis::H)continue;
  auto p=xy[b.a],q=xy[b.b];
  if(p.x<0||q.x<0||p.y<0||q.y<0||p.x>u.w||q.x>u.w||p.y>u.h||q.y>u.h)continue;
  float strain=(f.nodes[b.a].x-f.nodes[b.b].x).length()/b.length-1;
  if(b.snapped){
   u.dot(p.x,p.y,3.8,accent);u.dot(q.x,q.y,3.8,accent);
   continue;
  }
  Color color=strain<-.12f?rgb(0xff6726):strain>.12f?rgb(0xffdf74):rgb(0x71ffe4,180);
  u.ln(p.x,p.y,q.x,q.y,rgb(0x101419,163),2.8);
  u.ln(p.x,p.y,q.x,q.y,color,1.35);
 }
 for(auto p:xy)if(p.x>0&&p.x<u.w&&p.y>0&&p.y<u.h)u.dot(p.x,p.y,1.7,ink);
 }
 float x=u.w-275,y=87;
 u.card(x,y,256,234);
 u.label("СИЛОВОЙ КАРКАС",x+17,y+14,15,lime);
 u.label(num(count*Chassis::N)+" узл.",x+238,y+14,14,muted,1);
 u.label("Связей в каркасе",x+17,y+47,15,muted);
 u.label(num(beams),x+238,y+47,16,ink,1);
 u.label("Разорвано",x+17,y+72,15,muted);
 u.label(num(sim->structuralBreaks()),x+238,y+72,16,accent,1);
 u.label(count>1?"Разорвано шарниров":"Сокращение длины",x+17,y+97,15,muted);
 u.label(count>1?num(sim->jointsLost()):str(compression*100)+" см",x+238,y+97,15,ink,1);
 u.ln(x+17,y+128,x+239,y+128,lineC);
 u.label("Сжатие",x+17,y+140,14,accent);
 u.label("Растяжение",x+238,y+140,14,rgb(0xffdf74),1);
 u.label("F    Узлы отдельной детали",x+17,y+175,15,lime);
 u.label("Shift + ЛКМ   Вращать камеру",x+17,y+201,14,muted);
}
void nodeView(UI& u){
 if(showFrame&&sim->hasFrames()&&!inside){chassisView(u);return;}
 int id=sim->inspect;
 auto* part=sim->plan.find(id);if(!part||inside)return;
 bool pad=part->k==Cushion;
 auto& pull=sim->pull;
 Projection view(cam,u.w,u.h);
 array<Vector2,SoftBody::N> pixels;
 array<V,SoftBody::N> nodes;
 int pieces=pad?(sim->pads.at(id).torn?2:0):sim->fragments.count(id)?sim->fragments.at(id).size():0;
 int fractures=pad?sim->pads.at(id).fractures:sim->soft.at(id).fractures;
 int count=pad?Lattice::N:SoftBody::N;
 float strain=0,amount=0;
 for(int i=0;i<count;i++){
  nodes[i]=sim->nodePoint(id,i,true);
  pixels[i]=view.project(nodes[i]);
 }
 auto link=[&](int a,int b,float rest){
  auto p=pixels[a],q=pixels[b];
  if(p.x<0||q.x<0||p.y<0||q.y<0||p.x>u.w||q.x>u.w||p.y>u.h||q.y>u.h)return;
  float x=(nodes[a]-nodes[b]).length()/rest-1;
  Color c=x<-.10f?rgb(0xff793e,225):x>.10f?rgb(0xffdf79,225):rgb(0x84fbe6,136);
  u.ln(p.x,p.y,q.x,q.y,rgb(0x08151f,169),2.6f);
  u.ln(p.x,p.y,q.x,q.y,c,1.3f);
 };
 if(pad){
  auto& block=sim->pads.at(id);strain=block.strain;
  for(auto& e:block.edges){
   if(block.torn&&e.crosses())continue;
   int i=abs(e.j-e.i);if(i==1||i==Lattice::nx||i==Lattice::nx*Lattice::ny)link(e.i,e.j,e.rest);
  }
 }else{
  auto& body=sim->soft.at(id);strain=body.strain;amount=body.deflection;
  for(auto& e:body.beams)if(e.edge&&!e.snapped)link(e.a,e.b,e.initial);
 }
 for(int i=0;i<count;i++){
  auto p=pixels[i];if(p.x<0||p.x>u.w||p.y<0||p.y>u.h)continue;
  bool active=(pull.id==id&&pull.index==i)||Vector2Distance(p,{u.mx,u.my})<7.f;
  u.dot(p.x,p.y,active?6:3.3,bg);u.dot(p.x,p.y,active?4:1.9,active?accent:ink);
 }
 if(pull.id==id){
  auto p=pixels[pull.index],q=view.project(pull.target);
  if(p.x>0&&q.x>0){
   u.ln(p.x,p.y,q.x,q.y,accent,2.4f);
   u.dot(q.x,q.y,6,accent);u.dot(q.x,q.y,3,bg);
  }
 }
 float x=u.w-275,y=87;
 u.card(x,y,256,sim->hasFrames()?318:293);
 u.label("N    УЗЛЫ И СВЯЗИ",x+17,y+14,14,lime);
 u.label(num(sim->plan.parts.size())+" дет.",x+238,y+14,14,muted,1);
 u.label(num(sim->nodesCount())+" узл.",x+17,y+38,16);
 u.label(num(sim->beamCount())+" связей",x+238,y+38,15,ink,1);
 u.ln(x+17,y+67,x+239,y+67,lineC);
 u.label(defs[part->k].name,x+17,y+78,19,ink,0,164);
 u.label("#"+num(id),x+238,y+80,15,muted,1);
 u.label("Деформация",x+17,y+110,15,muted);
 u.label(str(strain*100,2)+" %",x+238,y+110,15,lime,1);
 u.label(pad?"Пик деформации":"Смещение",x+17,y+133,15,muted);
 u.label(pad?str(sim->pads.at(id).peak*100)+" %":str(amount*100,2)+" см",x+238,y+133,15,ink,1);
 u.label(pull.id?"Усилие":"Разорвано связей",x+17,y+156,15,muted);
 u.label(pull.id?str(pull.force,0)+" Н":num(fractures),x+238,y+156,15,accent,1);
 u.rect(x+17,y+184,222,4,lineC);u.rect(x+17,y+184,222*sat(strain*4),4,accent);
 u.label("[  ]   Сменить деталь",x+17,y+199,14,ink);
 u.label(paused||sim->bench.running?"Клик   Выбрать узел":"ЛКМ   Потянуть за узел",x+17,y+219,14,lime);
 u.label("Shift + ЛКМ   Вращать камеру",x+17,y+239,14,muted);
 u.label(pieces?"Обломков     "+num(pieces):sim->broken.count(id)?"Деталь оторвана":sim->condition(id)<.995f?"Остаток прочности     "+num(int(sim->condition(id)*100))+"%":"Без повреждений",x+17,y+262,15,pieces||sim->broken.count(id)?accent:ink);
 if(sim->hasFrames())u.label("F    Показать каркас целиком",x+17,y+286,14,lime);
}
