void Editor::forgePanel(UI& u){
 u.lock=false;
 auto& f=forge;auto& s=f.spec;
 auto& lib=partLibrary;
 using F=ForgeState;
 const float x=(u.w-1136)*.5f,y=(u.h-680)*.5f;
 u.rect(0,0,u.w,u.h,rgb(0x040608,205));u.card(x,y,1136,680);
 auto btn=[&](float a,float b,float w,float h,const Str& text,bool primary=false,bool enabled=true,int size=15){
  if(enabled)return u.button(x+a,y+b,w,h,text,primary,size);
  u.stroke(x+a,y+b,w,h,lineC,7);u.label(text,x+a+w*.5f,y+b+(h-size)*.46f,size,muted,.5f,w-10);return false;
 };
 auto label=[&](const Str& text,float a,float b,int size=15,Color c=ink,float align=0,float maxW=1000){
  u.label(text,x+a,y+b,size,c,align,maxW);
 };
 auto line=[&](float a,float b,float w){u.ln(x+a,y+b,x+a+w,y+b,lineC);};
 bool down=IsMouseButtonDown(MOUSE_BUTTON_LEFT);
 if(f.held&&(!down||u.click)){f.commit(f.snapshot);f.held=false;}
 if(!down)f.drag=-1;
 ForgeSpec before=s;
 bool ctrl=IsKeyDown(KEY_LEFT_CONTROL)||IsKeyDown(KEY_RIGHT_CONTROL)||IsKeyDown(KEY_LEFT_SUPER)||IsKeyDown(KEY_RIGHT_SUPER);
 bool shift=IsKeyDown(KEY_LEFT_SHIFT)||IsKeyDown(KEY_RIGHT_SHIFT);
 label("PART",20,21,24,ink);label("FORGE",87,21,24,accent);
 const char* tabs[]={"Параметры","Операции","Двигатель","Коллекция","Код KPL","Уроки KPL"};
 int order[]={F::Language,F::Design,F::Operations,F::Engine,F::Collection,F::Help};
 int left[]={179,303,432,546,669,797};
 int widths[]={117,122,107,116,121,125};
 for(int j=0;j<6;++j){
  int i=order[j];
  if(!btn(left[j],15,widths[j],36,tabs[i],f.tab==i,!f.dirty||i==F::Help||i==F::Language||i==F::Collection))continue;
  if(i==F::Engine&&s.shape!=8){
   if(!s.ops.empty())f.snapshot=s;
   s.shape=8;s.module=1;s.name="Мотор V8";s.layout=1;s.material=2;f.name.set(s.name);Forge::normalize(s);
  }else if(i==F::Design&&s.shape==8){
   s.shape=0;s.module=0;s.name="Гильза";f.name.set(s.name);
  }
  f.tab=i;f.focus=false;f.message.clear();f.drag=-1;lib.confirm=0;
  if(i==F::Collection){lib.refresh(folder);f.page=0;}
  if(i==F::Language)f.openCode();
  u.click=false;
 }
 if(btn(935,15,126,36,"Своя форма")){
  editComposite=0;menu=13;lib.reset();return;
 }

 if(btn(1077,15,38,36,"×",false,true,22)){menu=0;return;}
 line(20,64,1096);
 if(f.tab==F::Help){forgeHelp(u,x,y);return;}
 if(f.tab==F::Collection){forgeShelf(u,x,y);return;}
 if(f.tab==F::Language){forgeCode(u,x,y);return;}
 const bool opTab=f.tab==F::Operations;
 if(btn(334,80,99,31,"Отмена",false,!f.past.empty())||(ctrl&&IsKeyPressed(KEY_Z)&&!shift)){
  f.restore(false);return;
 }
 if(btn(439,80,99,31,"Повтор",false,!f.future.empty())||(ctrl&&((shift&&IsKeyPressed(KEY_Z))||IsKeyPressed(KEY_Y)))){
  f.restore(true);return;
 }
 label("Тяните для вращения   /   Колесо — зум",811,88,14,muted,1,256);
 int field=0;
 auto slider=[&](int top,const Str& title,int& number,int low,int high,Str unit=" мм",int precision=0,int step=1){
  int id=field++;const float left=x+57,span=216,yy=y+top+34;
  if(btn(20,top+21,28,26,"−",false,true,16))number-=step;
  if(btn(282,top+21,28,26,"+",false,true,16))number+=step;
  if(u.hit(left-8,yy-12,span+16,24))f.drag=id;
  bool curved=low>=0&&high>1000&&step==1;
  if(f.drag==id){
   float t=clamp((u.mx-left)/span,0.f,1.f);
   if(curved)t*=t;
   if(low<0){float v=2*t-1;t=.5f+.5f*v*v*v;}
   number=low+int(roundf((high-low)*t/step))*step;
  }
  number=clamp(number,low,high);
  float t=float(number-low)/max(1,high-low);
  if(curved)t=sqrtf(t);
  if(low<0)t=.5f+.5f*cbrtf(t*2-1);
  label(title,20,top,15,ink,0,182);
  label((precision?str(number/(precision==1?10.f:100.f),precision):num(number))+unit,310,top,15,lime,1,110);
  u.rect(left,yy-2,span,4,lineC,2);
  if(t>0)u.rect(left,yy-2,span*t,4,accent,2);
  u.dot(left+span*t,yy,7,f.drag==id?ink:accent);
 };
 auto toggle=[&](int a,int b,int w,const Str& name,bool& active){
  if(u.hit(x+a,y+b,w,32))active=!active;
  u.rect(x+a,y+b+6,32,19,active?accent:lineC,10);
  u.dot(x+a+(active?22:10),y+b+15.5f,6.6f,active?bg:ink);
  label(name,a+40,b+7,15,active?ink:muted,0,w-42);
 };
 if(opTab){
  label("Операции",20,83,20);label(num(s.ops.size())+" из 8",310,87,15,muted,1);
  if(!Forge::supportsOps(s.shape)){
   label("Выберите простую форму",20,144,17);
   label("на вкладке «Конструктор».",20,170,16,muted);
  }else{
   for(int i=0;i<2;++i)if(btn(20+i*148,118,142,34,i?"+ Нарастить":"− Вырезать",false,s.ops.size()<8)){
    ForgeOp op;op.subtract=!i;op.axis=0;
    op.width=op.height=max(4,min(s.height,s.length)/3);
    op.length=min(3000,s.width+12);
    if(i){op.shape=1;op.length=max(6,s.width/2);op.x=s.width/2;}
    s.ops.push_back(op);f.operation=int(s.ops.size())-1;
   }
   if(s.ops.empty()){
    label("Ось X проходит поперёк детали.",20,184,15,muted);
    label("Нажмите «Вырезать» для отверстия.",20,211,15,muted,0,290);
    label("Или нарастите блок на поверхности.",20,238,15,muted,0,290);
   }else{
    f.operation=clamp(f.operation,0,int(s.ops.size())-1);
    for(int i=0;i<int(s.ops.size());++i)if(btn(20+37*i,163,32,28,num(i+1),f.operation==i))f.operation=i;
    auto& o=s.ops[f.operation];
    if(btn(20,201,138,29,o.subtract?"Вырезать":"Нарастить"))o.subtract=!o.subtract;
    if(btn(165,201,145,29,o.shape?"Блок  >":"Цилиндр  >"))o.shape=1-o.shape;
    label("Ось",20,248,15,muted);
    for(int i=0;i<3;i++)if(btn(73+46*i,240,40,29,Str(1,"XYZ"[i]),o.axis==i))o.axis=i;
    if(btn(215,240,95,29,"Удалить")){
     s.ops.erase(s.ops.begin()+f.operation);
    }else{
     slider(281,o.shape?"Ширина":"Диаметр",o.width,2,3000);
     if(o.shape)slider(334,"Высота",o.height,2,3000);
     slider(387,"Длина",o.length,2,3000);
     slider(440,"Сдвиг X",o.x,-3000,3000);
     slider(493,"Сдвиг Y",o.y,-3000,3000);
     slider(546,"Сдвиг Z",o.z,-3000,3000);
    }
   }
  }
 }else if(s.shape==8){
  label("Схема двигателя",20,83,20);
  const char* layouts[]={"Рядный","V","Оппозит"};
  for(int i=0;i<3;i++)if(btn(20+98*i,119,94,34,layouts[i],s.layout==i))s.layout=i;
  slider(170,"Цилиндры",s.cylinders,1,16,"");
  slider(230,"Диаметр поршня",s.bore,35,160);
  slider(290,"Ход",s.stroke,30,200);
  slider(350,"Степень сжатия",s.compression,60,200," : 1",1);
  slider(410,"Обороты",s.rpm,2000,12000," об/мин",0,100);
  slider(470,"Наддув",s.boost,0,250," бар",2);
  if(btn(20,546,290,41,"Заменить мотор в сборке")){
   Plan next=plan;
   if(Forge::replaceEngine(next,s)){checkpoint();plan=std::move(next);cancel();menu=0;note("Двигатель заменён");return;}
   f.message="В сборке нет ДВС. Используйте «К размещению».";
  }
 }else{
  label("Форма",20,83,20);
  const char* shapes[]={"Цилиндр","Блок","Уголок","Фланец","Колено","Вырез","Рёбра","Переход","Поршень"};
  for(int i=0;i<9;i++){
   int shape=i==8?9:i;
   if(btn(20+98*(i%3),116+38*(i/3),94,32,shapes[i],s.shape==shape)){
    s.shape=shape;
    if(shape==9){s.width=86;s.length=55;s.wall=5;s.hollow=false;}
    if(f.name.value=="Гильза 86"||f.name.value=="Гильза"||any_of(begin(shapes),end(shapes),[&](const char* n){return f.name.value==n;}))
     f.name.set(shapes[i]);
   }
  }
  bool rect=s.shape==1||s.shape==2||s.shape==5||s.shape==6;
  slider(243,"Длина",s.length,20,Forge::maxLength(s));
  slider(301,rect?"Ширина":"Диаметр",s.width,20,3000);
  if(rect)slider(359,"Высота",s.height,20,3000);
  if(Forge::supportsHollow(s.shape))toggle(20,rect?416:360,285,"Полая конструкция",s.hollow);
  if(s.hollow||!Forge::supportsHollow(s.shape))
   slider(s.shape==6?437:rect?456:402,"Толщина стенки",s.wall,1,Forge::maxWall(s));
  if(s.shape==6)slider(497,"Число рёбер",s.count,2,12,"");
  if(s.module>=2)slider(548,s.module==6?"Ёмкость":"Настройка модуля",s.tune,s.module==6?1:30,Forge::maxTune(s),s.module==6?" л":" %");
 }
 label("Имя детали",834,83,17);
 auto previousName=f.name.value;
 f.name.draw(u,x+834,y+112,282,37,false,f.focus);
 s.name=PartLibrary::trimmed(f.name.value);
 label("Материал",834,167,17);
 const char* materials[]={"Сталь","Алюминий","Полимер","Стекло"};
 for(int i=0;i<4;i++)if(btn(834+144*(i%2),195+39*(i/2),138,33,materials[i],s.material==i+1))s.material=i+1;
 if(s.shape!=8){
  const char* modules[]={"Без модуля","ДВС","Редуктор","Подвеска","Крыло","Корпус","Цистерна","Винт","Руль глубины"};
  if(btn(834,284,282,32,Str("Модуль   /   ")+modules[s.module]+"   >"))s.module=s.module==8?0:max(2,s.module+1);
 }
 if(before!=s){
  Forge::normalize(s);
  Str reason;
  if(!Forge::revise(before,s,reason)){
   s=before;f.drag=-1;f.name.set(s.name);f.message=reason;
   if(s.shape!=8&&f.tab==F::Engine)f.tab=F::Design;
  }
  f.dirty=false;
 }
 f.refresh();
 if(before!=s||previousName!=f.name.value){lib.confirm=0;f.message.clear();}
 if(before!=s&&!f.held){if(down){f.held=true;f.snapshot=before;}else f.commit(before);}
 auto& p=f.sample;
 forgeView(u,x+333,y+123,479,408);
 toggle(333,550,135,"Узлы",f.nodes);toggle(473,550,146,"Каркас",f.wire);toggle(621,550,191,"Крепления",f.mounts);
 if(s.shape==8){
  auto stats=Forge::engine(s);
  label(str(stats.liters,2)+" л   /   "+str(stats.kw,0)+" кВт   /   "+str(stats.nm,0)+" Н·м",834,292,18,lime,0,280);
 }
 line(834,332,282);
 label("Расчётная масса",834,350,16,muted);
 label(p.forged()?str(p.mass(),p.mass()<1?4:2)+" кг":"—",834,376,29,lime,0,276);
 label("Плотность",834,424,15,muted);
 label(str(materialDensity(s.material),0)+" кг/м³",1116,424,16,ink,1);
 if(p.forged()){
  auto& g=*p.forgeGeometry;
  label("Физические узлы",834,451,15,muted);label(num(g.nodes.size()),1116,451,16,accent,1);
  label("Крепления",834,478,15,muted);label(num(g.mounts.size()),1116,478,16,lime,1);
  label("Габариты, мм",834,505,15,muted);
  label(str(p.size().x()*1000,0)+" × "+str(p.size().y()*1000,0)+" × "+str(p.size().z()*1000,0),1116,505,15,ink,1,169);
  if(Forge::resolution(p)>0)label("Шаг сетки до "+str(Forge::resolution(p),2)+" мм",834,535,15,muted);
 }
 line(20,602,1096);
 if(btn(20,620,165,40,"Копировать KPL",false,p.forged())){SetClipboardText((s.source.empty()?Forge::compact(s):s.source).c_str());f.message="KPL скопирован";}
 if(btn(195,620,188,40,lib.confirm?"Заменить файл?":"Сохранить .kpart",false,p.forged())){
  lib.name=f.name.value;
  lib.saveForge(folder,s,lib.confirm!=0);f.message=lib.message;
 }
 label(f.message.empty()?(f.editId?"Изменение детали № "+num(f.editId):"Откройте «Уроки KPL» для примеров"):f.message,405,632,15,f.message.empty()?muted:lime,0,473);
 if(!f.editId&&s.pattern.count){
  if(btn(899,617,217,46,"К расстановке",true,p.forged(),17))f.openCode();
 }else if(btn(899,617,217,46,f.editId?"Применить":"К размещению",true,p.forged()&&(f.editId||plan.parts.size()<250),17)){
  if(auto* prev=plan.find(f.editId)){
   checkpoint();Part next=p;next.id=prev->id;next.q=prev->q;next.p=prev->p;next.paint=prev->paint;next.parent=prev->parent;
   keepAbove(next);*prev=next;select(next.id);
  }else{setTool(p.k);brush=p;}
  menu=0;f.editId=0;
 }
}
