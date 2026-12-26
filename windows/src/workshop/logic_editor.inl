// Logic editing is data-only. Every committed edit participates in Plan undo/draft.
void Editor::logicPanel(UI& u){
 using namespace Logic;
 u.lock=false;
 u.rect(0,0,u.w,u.h,rgb(0x040608,182));
 float w=min(1000.f,u.w-30),h=min(650.f,u.h-24),x=(u.w-w)/2,y=(u.h-h)/2;
 u.card(x,y,w,h);
 if(u.button(x+w-48,y+12,32,32,"×",false,21)||(!u.hover(x,y,w,h)&&u.click)){
  menu=0;logicFrom=0;return;
 }
 u.label("Логика конструкций",x+18,y+15,24);
 auto& g=plan.logic;
 auto change=[&](){checkpoint();};
 auto owner=[&](){for(auto& p:plan.parts)if(p.k==Dash)return p.id;return 0;};
 float top=y+57;
 if(u.button(x+16,top,145,32,"Ограничитель 60")){
  int id=owner();
  if(id){change();g=LogicGraph();buildSpeedLimiter(g,id);logicSel=logicFrom=logicPage=0;logicScroll=logicPan=0;
   for(int i=0;i<(int)g.blocks.size();i++){g.blocks[i].x=12+(i%2)*180;g.blocks[i].y=12+(i/2)*115;}}
  else note("Нужна приборная панель");
 }
 if(u.button(x+166,top,160,32,"Сигнал поломки")){
  int id=owner(),part=0;
  for(auto& p:plan.parts)if(motor(p.k)){part=p.id;break;}
  if(!part)for(auto& p:plan.parts)if(p.id!=id){part=p.id;break;}
  if(id&&part){change();g=LogicGraph();buildFaultSignal(g,id,part);logicSel=logicFrom=logicPage=0;logicScroll=logicPan=0;
   for(int i=0;i<(int)g.blocks.size();i++){g.blocks[i].x=12+(i%2)*180;g.blocks[i].y=12+(i/2)*115;}}
  else note("Нужны панель и деталь");
 }
 if(u.button(x+331,top,126,32,g.enabled?"Включена":"Отключена",g.enabled)){
  change();g.enabled=!g.enabled;
 }
 if(u.button(x+462,top,96,32,"Отмена"))undo(false);
 if(u.button(x+563,top,96,32,"Повтор"))undo(true);
 u.label("Шаблоны заменяют схему",x+670,top+8,13,muted,0,w-690);
 top+=43;
 // Catalog and page navigation remain usable at the minimum window size.
 float left=x+16,mid=x+215,right=x+w-245,bottom=y+h-52;
 u.label("Блоки",left,top,17);
 int rows=max(3,(int)((bottom-top-28)/27));
 int pages=(KindCount+rows-1)/rows;
 logicPage=clamp(logicPage,0,max(0,pages-1));
 for(int j=0;j<rows&&logicPage*rows+j<KindCount;j++){
  int k=logicPage*rows+j;
  if(u.button(left,top+25+j*27,185,24,info(k).name,false,13)){
   if(g.blocks.size()<MaxBlocks){
    change();if(!g.ownerId)g.ownerId=owner();int id=g.allocId();
    g.blocks.push_back(makeBlock(k,id,owner(),20.f+float(g.blocks.size()%3)*160,20.f+float(g.blocks.size()/3)*105));
    logicSel=id;logicFrom=0;
   }
  }
 }
 if(pages>1){
  if(u.button(left,bottom+1,40,26,"<"))logicPage=max(0,logicPage-1);
  u.label(num(logicPage+1)+"/"+num(pages),left+92,bottom+6,14,muted,.5);
  if(u.button(left+144,bottom+1,40,26,">"))logicPage=min(pages-1,logicPage+1);
 }
 float cw=max(50.f,right-mid-10),cy=top+24,ch=bottom-cy;
 u.label("Схема",mid,top,17);
 u.rect(mid,cy,cw,ch,bg,8);
 // Graph coordinates are saved in logical pixels; scroll pans the viewport.
 if(u.hover(mid,cy,cw,ch)){
  float wheel=GetMouseWheelMove();
  if(IsKeyDown(KEY_LEFT_SHIFT)||IsKeyDown(KEY_RIGHT_SHIFT))logicPan=clamp(logicPan+wheel*64,-5000.f,5000.f);
  else logicScroll=clamp(logicScroll-wheel*32,-5000.f,5000.f);
 }
 if(u.button(mid+cw-79,top-3,79,23,"Разложить",false,12)){
  logicScroll=logicPan=0;
  // Fit template layouts by repositioning into two columns.
  if(!g.blocks.empty()){
   change();
   for(int i=0;i<(int)g.blocks.size();i++){g.blocks[i].x=12+(i%2)*180;g.blocks[i].y=12+(i/2)*115;}
  }
 }
 float ox=mid+8+logicPan,oy=cy+8-logicScroll;
 auto pos=[&](const LogicBlock& b){return Vector2{ox+b.x*.72f,oy+b.y*.72f};};
 BeginScissorMode((int)(mid*u.unit),(int)(cy*u.unit),(int)(cw*u.unit),(int)(ch*u.unit));
 for(auto& q:g.wires){
  auto* a=g.block(q.from);auto* b=g.block(q.to);if(!a||!b)continue;
  auto p=pos(*a),v=pos(*b);
  float x1=p.x+120,y1=p.y+30+q.fromPort*16,x2=v.x,y2=v.y+30+q.toPort*16;
  u.ln(x1,y1,(x1+x2)/2,y1,lime,2);u.ln((x1+x2)/2,y1,(x1+x2)/2,y2,lime,2);u.ln((x1+x2)/2,y2,x2,y2,lime,2);
 }
 if(logicDrag&&IsMouseButtonDown(0)){
  if(auto* b=g.block(logicDrag)){b->x=(u.mx-logicDX-ox)/.72f;b->y=(u.my-logicDY-oy)/.72f;}
 }else logicDrag=0;
 for(auto& b:g.blocks){
  auto p=pos(b);
  bool inside=u.hover(mid,cy,cw,ch);
  u.rect(p.x,p.y,120,67,logicSel==b.id?over:tile,6);
  u.label("#"+num(b.id)+" "+info(b.kind).name,p.x+5,p.y+4,13,ink,0,110);
  if(inside&&u.hit(p.x,p.y+2,120,21)){
   change();logicDrag=b.id;logicSel=b.id;logicDX=u.mx-p.x;logicDY=u.my-p.y;
  }
  for(int port=0;port<info(b.kind).nout;port++){
   float yy=p.y+24+port*16;
   u.rect(p.x+65,yy,53,15,logicFrom==b.id&&logicPort==port?accent:over,3);
   u.label("Вых "+num(port+1),p.x+91,yy,11,ink,.5);
   if(inside&&u.hit(p.x+65,yy,53,15)){logicFrom=b.id;logicPort=port;logicSel=b.id;}
  }
  for(int port=0;port<info(b.kind).nin;port++){
   float yy=p.y+24+port*16;
   u.rect(p.x+2,yy,58,15,over,3);u.label("Вх "+num(port+1),p.x+30,yy,11,ink,.5);
   if(inside&&u.hit(p.x+2,yy,58,15)){
    if(logicFrom&&g.block(logicFrom)&&g.wires.size()<MaxWires){
     change();
     g.wires.erase(std::remove_if(g.wires.begin(),g.wires.end(),[&](const LogicWire& q){return q.to==b.id&&q.toPort==port;}),g.wires.end());
     g.wires.push_back({logicFrom,logicPort,b.id,port});logicFrom=0;
    }
    logicSel=b.id;
   }
  }
 }
 EndScissorMode();
 if(g.blocks.empty())u.label("Выберите шаблон или добавьте блок",mid+10,cy+12,14,muted,0,cw-20);
 u.label("Перетаскивайте заголовки",mid,bottom+5,13,muted,0,cw);
 auto* b=g.block(logicSel);
 u.label("Свойства",right,top,18);
 if(b){
  float yy=top+28;
  u.label("#"+num(b->id)+"  "+info(b->kind).name,right,yy,15,ink,0,225);yy+=27;
  auto adjust=[&](Str name,float& v,float step,float lo,float hi){
   u.label(name+"  "+str(v,2),right,yy,14,muted,0,220);yy+=20;
   if(u.button(right,yy,70,25,"−",false,16)){change();v=clamp(v-step,lo,hi);}
   if(u.button(right+75,yy,70,25,"+",false,16)){change();v=clamp(v+step,lo,hi);}
   yy+=33;
  };
  if(b->kind==ThrAbove){
   float factor=(int)b->e==Speed?3.6f:1.f;
   // Display speed thresholds in km/h.
   float a=b->a*factor,c=b->b*factor;
   adjust((int)b->e==Speed?"Верхний, км/ч":"Верхний",a,1,.01f,SpeedMax*factor);
   if(a!=b->a*factor&&a>c){change();b->a=a/factor;}
   adjust((int)b->e==Speed?"Нижний, км/ч":"Нижний",c,1,0,SpeedMax*factor);
   if(c!=b->b*factor&&c<a){change();b->b=c/factor;}
  }else if(b->kind==ThrBelow||b->kind==Delay||b->kind==NumConst){
   adjust("Параметр",b->a,.1f,0,b->kind==Delay?TimeMax:1000);
  }else if(b->kind==Switch||b->kind==BoolConst){
   if(u.button(right,yy,160,28,b->e?"Включено":"Выключено",b->e!=0)){change();b->e=1-b->e;}
   yy+=34;
  }else if(b->kind==ThrustLimit){
   adjust("Снижение, с",b->a,.05f,0,10);
   adjust("Возврат, с",b->b,.05f,0,10);
  }else if(b->kind==Health){
   u.label("Деталь #"+num(b->part),right,yy,14);yy+=22;
   if(u.button(right,yy,170,26,"Выбрать деталь")){change();auto it=std::find_if(plan.parts.begin(),plan.parts.end(),[&](const Part& p){return p.id==b->part;});if(!plan.parts.empty()){if(it!=plan.parts.end())++it;if(it==plan.parts.end())it=plan.parts.begin();b->part=it->id;}}
   yy+=32;
  }
  if(u.button(right,yy,175,27,"Удалить блок")){
   int id=b->id;change();
   g.wires.erase(std::remove_if(g.wires.begin(),g.wires.end(),[&](const LogicWire& q){return q.from==id||q.to==id;}),g.wires.end());
   g.blocks.erase(std::remove_if(g.blocks.begin(),g.blocks.end(),[&](const LogicBlock& q){return q.id==id;}),g.blocks.end());
   logicSel=logicFrom=0;
  }
 }
 // Display wiring and allow removal of incoming connections for the selection.
 float wy=top+max(150.f,(bottom-top)*.60f);
 u.label("Соединения",right,wy,16);wy+=23;
 for(int i=0;i<(int)g.wires.size()&&wy+22<bottom;i++){
  auto q=g.wires[i];if(q.to!=logicSel&&q.from!=logicSel)continue;
  if(u.button(right,wy,215,22,"#"+num(q.from)+" → #"+num(q.to)+" / "+num(q.toPort+1)+"  ×",false,12)){
   change();g.wires.erase(g.wires.begin()+i);break;
  }
  wy+=24;
 }
 if(u.button(x+w-136,y+h-38,119,28,"Готово",true))menu=0;
 u.label("Выход → вход для соединения. Нажмите связь справа для удаления.",x+16,y+h-31,13,muted,0,w-160);
}
