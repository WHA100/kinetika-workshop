void Editor::installForgeRow(){
 auto& f=forge;
 Plan next=plan;
 if(!Forge::installRow(next,selection,f.sample)){f.message="Проверьте параметры расстановки";return;}
 checkpoint();
 plan=std::move(next);select(plan.parts.back().id);
 const auto& rule=f.spec.pattern;
 note("Установлено "+num(rule.count)+" шт.   /   "+str(rule.count*f.sample.mass(),2)+" кг");
 auto row=Forge::layout(plan,0,Part{});
 target=(row.hi+row.lo)*.5f;dist=clamp((row.hi-row.lo).length()*1.45f,1.3f,60.f);
 menu=0;f.editId=0;
}
void Editor::forgeCode(UI& u,float x,float y){
 auto& f=forge;auto& c=f.code;auto& s=f.spec;auto& p=f.sample;
 auto& lib=partLibrary;
 auto button=[&](int a,int b,int w,int h,Str text,bool enabled=true,bool active=false,int size=15){
  if(enabled)return u.button(x+a,y+b,w,h,text,active,size);
  u.stroke(x+a,y+b,w,h,lineC,7);u.label(text,x+a+w*.5f,y+b+(h-size)*.46f,size,muted,.5f,w-10);return false;
 };
 auto key=[](int k){return IsKeyPressed(k);};
 bool ctrl=IsKeyDown(KEY_LEFT_CONTROL)||IsKeyDown(KEY_RIGHT_CONTROL)||IsKeyDown(KEY_LEFT_SUPER)||IsKeyDown(KEY_RIGHT_SUPER);
 #include "kpl_controls.inl"
 const Str previous=c.doc.text;
 if(button(20,79,98,33,"Отмена",!c.past.empty()))c.restore(false);
 if(button(124,79,98,33,"Повтор",!c.future.empty()))c.restore(true);
 if(button(229,79,141,33,"Копировать KPL")){SetClipboardText(c.doc.text.c_str());f.message="Рецепт скопирован";}
 if(button(377,79,146,33,"Вставить вместо"))c.paste(true);
 if(button(531,79,191,33,"+ Фрагмент кода",true,f.snippets)||(ctrl&&key(KEY_SPACE))){
  f.snippets=!f.snippets;u.click=false;
 }
 if(f.snippets){
  u.rect(x+20,y+125,702,410,bg,9);
  u.label("Вставка в рецепт",x+40,y+145,20);
  if(button(653,138,46,34,"×")){f.snippets=false;return;}
  for(int i=0;i<8;i++){
   float xx=x+40+(i%2)*332,yy=y+190+(i/2)*63;
   if(u.hit(xx,yy,318,55)){
    auto layout=Forge::layout(plan,selection,p);
    int top=int(ceilf((layout.top+p.extent().y())*1000));
    KplInsert::apply(c,s,i,top);f.snippets=false;u.click=false;
   }
   u.rect(xx,yy,318,55,u.hover(xx,yy,318,55)?over:tile,7);
   u.label(KplInsert::names[i],xx+14,yy+7,16,i==6?accent:ink);
   u.label(KplInsert::captions[i],xx+14,yy+30,14,muted);
  }
  u.label("Вырез и выступ — в geometry. Для пары деталей добавьте place.",x+40,y+454,16,ink);
  u.label("«С нуля» заменит весь текст. Для возврата нажмите Ctrl или Cmd + Z.",x+40,y+482,15,muted);
 }else{
  if(c.doc.text==f.checked)variables();
  if(c.doc.text==previous)c.input(u,x+20,y+125,702,codeHeight());
 }
 if(c.doc.text!=previous||c.doc.text!=f.checked)lib.confirm=0;
 f.checkCode();
 if(!f.snippets)c.draw(u,x+20,y+125,702,codeHeight(),f.validCode?0:f.issue);
 const bool ok=f.validCode;
 auto row=Forge::layout(plan,selection,p);
 auto& rule=s.pattern;
 bool arranging=rule.count&&!f.editId;
 Str hintText="Размеры в мм    /    Ctrl или Cmd + Z для отмены";
 if(!f.snippets){
  auto i=c.beginLine(c.doc.caret);
  auto text=c.doc.text.substr(i,c.doc.text.find('\n',i)-i);
  if(text.find("let ")!=Str::npos)hintText="let w = 120    /    формулы  +  −  *  /  ( )";
  if(text.find("place")!=Str::npos)hintText="count 1–16   /   ось X, Y, Z   /   step в мм";
  if(text.find("ballast")!=Str::npos)hintText="litres — объём, pump — расход в л/с";
 }
 if(!ok){
  Str line="Строка "+num(f.issue);
  if(button(20,547,133,33,line+"   ↑"))c.go(c.startOf(f.issue-1));
  u.label(f.error,x+168,y+555,16,accent,0,550);
 }else{
  u.dot(x+29,y+565,5,lime);
  u.label("Код применён",x+44,y+556,16,lime);
  u.label("Строка "+num(c.line()),x+715,y+556,15,muted,1);
  u.label(hintText,x+200,y+557,14,muted,0,386);
 }
 u.label(ok?s.name:"Последняя верная форма",x+742,y+84,20,ok?ink:accent,0,366);
 forgeView(u,x+741,y+125,375,282);
 if(p.forged()){
  auto metric=[&](int row,Str title,Str value,Color tint=ink){
   u.label(title,x+743,y+row,15,muted);
   u.label(value,x+1113,y+row,16,tint,1,218);
  };
  if(arranging){
   metric(424,"Масса группы",str(p.mass()*rule.count,2)+" кг",lime);
   metric(453,"Расстановка",num(rule.count)+" шт.  /  "+Str(1,"XYZ"[rule.axis])+"  /  "+num(rule.step)+" мм");
   metric(482,"Сдвиг XYZ, мм",num(rule.x)+"   "+num(rule.y)+"   "+num(rule.z));
   metric(511,"Опора",row.anchor?"Оси детали #"+num(row.anchor):plan.parts.empty()?"Начало координат":"Центр габаритов");
  }else{
  metric(424,"Масса",str(p.mass(),p.mass()<1?4:2)+" кг",lime);
  metric(453,"Габариты, мм",str(p.size().x()*1000,0)+" × "+str(p.size().y()*1000,0)+" × "+str(p.size().z()*1000,0));
  if(s.shape==8){
   auto motor=Forge::engine(s);
   metric(482,"Мощность",str(motor.kw,0)+" кВт",accent);
   metric(511,"Момент",str(motor.nm,0)+" Н·м");
  }else{
   const char* modules[]={"Без модуля","ДВС","Редуктор","Подвеска","Крыло","Корпус","Цистерна","Винт","Руль глубины"};
   metric(482,"Модуль",modules[s.module]);
   if(s.module==6)metric(511,"Ёмкость",num(s.tune)+" л");
   else metric(511,"Плотность",str(materialDensity(s.material),0)+" кг/м³");
  }
  }
  if(button(742,547,103,34,"Узлы",true,f.nodes))f.nodes=!f.nodes;
  if(button(852,547,113,34,"Каркас",true,f.wire))f.wire=!f.wire;
  if(button(972,547,144,34,"Крепления",true,f.mounts))f.mounts=!f.mounts;
 }
 u.ln(x+20,y+601,x+1116,y+601,lineC);
 if(button(20,617,171,45,lib.confirm?"Заменить файл?":"Сохранить .kpart",ok)||(ok&&ctrl&&key(KEY_S))){
  lib.name=s.name;lib.saveForge(folder,s,lib.confirm!=0);f.message=lib.message;
 }
 if(button(199,617,143,45,"Мои детали")){
  lib.refresh(folder);f.tab=ForgeState::Collection;f.section=3;f.page=0;f.message.clear();return;
 }
 if(!ok&&button(355,617,193,45,"Вернуть рабочий код")){
  c.replace(s.source.empty()?Forge::compact(s):s.source);return;
 }
 Str hint=!c.warning.empty()?c.warning:f.message;
 if(hint.empty())hint=ok?(f.editId?"Изменение детали № "+num(f.editId):"Правки сразу видны на модели"):"Исправьте код перед сохранением";
 if(arranging&&ok&&!row.ready())hint=row.error;
  else if(arranging&&ok&&f.message.empty())hint="Все детали установятся за один шаг";
  int span=s.shape==8&&!f.editId&&!arranging?325:500;
 u.label(hint,x+(ok?357:562),y+631,15,c.warning.empty()&&ok&&(!arranging||row.ready())?muted:accent,0,ok?span:294);
 if(arranging){
  if(button(871,617,245,45,"Установить "+num(rule.count)+" шт.",ok&&row.ready(),true,17))installForgeRow();
  return;
 }
 if(s.shape==8&&!f.editId&&button(693,617,165,45,"Заменить ДВС",ok)){
  Plan next=plan;
  if(Forge::replaceEngine(next,s)){checkpoint();plan=std::move(next);cancel();menu=0;note("Двигатель заменён");return;}
  f.message="В сборке нет ДВС для замены";
 }
 bool allowed=ok&&(f.editId||plan.parts.size()<250);
 if(button(871,617,245,45,f.editId?"Применить к детали":"К размещению",allowed,true,17)){
  if(auto* prev=plan.find(f.editId)){
   checkpoint();Part next=p;next.id=prev->id;next.q=prev->q;next.p=prev->p;next.paint=prev->paint;next.parent=prev->parent;
   next.scale=prev->scale;keepAbove(next);*prev=next;select(next.id);
  }else{setTool(p.k);brush=p;}
  f.editId=0;menu=0;
 }
}
void Editor::forgeHelp(UI& u,float x,float y){
 auto& f=forge;auto& c=f.code;
 for(int i=0;i<4;i++)if(u.button(x+20+237*i,y+79,228,38,num(i+1)+"    "+KplLessons::names[i],f.lesson==i))f.lesson=i;
 u.label("Урок "+num(f.lesson+1)+" из 4",x+1116,y+88,18,lime,1);
 KplText example;example.load(KplLessons::examples[f.lesson]);example.draw(u,x+20,y+133,704,304,0);
 u.label("Попробуйте сами",x+750,y+145,21);
 for(int i=0;i<5;i++)u.label(KplLessons::steps[f.lesson][i],x+750,y+190+i*30,17,i==0?lime:ink,0,363);
 if(u.button(x+750,y+367,176,43,"Открыть в коде",true)){
  c.replace(example.doc.text);f.tab=ForgeState::Language;f.message.clear();partLibrary.confirm=0;return;
 }
 if(u.button(x+935,y+367,179,43,"Скопировать")){
  SetClipboardText(example.doc.text.c_str());f.message="Пример скопирован";
 }
 u.label("Справочник KPL",x+20,y+458,19,ink);
 const char* topic[]={"part и material","geometry","union и subtract","module","Клавиши"};
 const char* tip[]={"Имя в кавычках. Материалы    steel, aluminum, polymer, glass.","Форма и размеры в мм. width — ширина, length — длина, wall — стенка, hollow — полость.","Добавить или вырезать блок либо цилиндр. axis задаёт ось, x, y, z задают смещение.","Для подлодки    hull — корпус, ballast — цистерна, propeller — винт, plane — руль глубины.","Ctrl или Cmd + A, C, V, Z, S    выделить всё, копировать, вставить, отменить, сохранить."};
 for(int i=0;i<5;i++){
  u.label(topic[i],x+20,y+496+i*26,15,lime);
  u.label(tip[i],x+190,y+496+i*26,15,ink,0,915);
 }
 u.label(f.message.empty()?"Чтобы вернуться без замены текста, нажмите «Код KPL».":f.message,x+20,y+638,15,muted);
}
