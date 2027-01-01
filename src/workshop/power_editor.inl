void Editor::powerPanel(UI& u){
 u.lock=false;u.rect(0,0,u.w,u.h,rgb(0x040608,182));
 float w=650,h=480,x=(u.w-w)/2,y=(u.h-h)/2;
 u.card(x,y,w,h);
 u.label("Привод и энергия",x+20,y+15,24);
 if(u.button(x+w-45,y+12,30,30,"×")){menu=0;return;}
 u.label("Топливо  "+num(plan.fuelCapacity())+" л",x+20,y+51,17,lime);
 u.label("АКБ  "+num(plan.batteryCapacity())+" кВт·ч",x+228,y+51,17,lime);
 u.label("Мощность  "+num(plan.power())+" кВт",x+435,y+51,17,lime);
 vector<int> ids;
 for(auto& p:plan.parts)if(motor(p)||(p.forged()&&p.forge.module>=2)||isWheel(p.k)||joint(p.k)||p.k==Battery||p.k==PackXL||p.k==Tank||p.k==TankXL)ids.push_back(p.id);
 int per=8,pages=max(1,((int)ids.size()+per-1)/per);
 powerPage=clamp(powerPage,0,pages-1);
 u.label("Узлы привода и запаса энергии",x+20,y+86,17,muted);
 if(u.button(x+180,y+78,100,29,"Жидкости",false,14)){menu=8;return;}
 if(u.button(x+285,y+78,164,29,"Передача",false,14)){menu=7;return;}
 if(u.button(x+w-180,y+78,160,29,"Электросеть",false,14)){menu=6;wirePage=wireFrom=wireTo=wireListPage=0;return;}
 for(int j=0;j<per&&powerPage*per+j<(int)ids.size();j++){
  auto* p=plan.find(ids[powerPage*per+j]);if(!p)continue;
  float yy=y+115+j*38;
  u.rect(x+16,yy,w-32,34,tile,5);
  u.label("#"+num(p->id)+"  "+(p->forged()?p->forge.name:defs[p->k].name),x+25,yy+7,16,ink,0,255);
  if(auto m=motor(*p)){
   u.label(num(m->kw)+" кВт   /   "+num(m->limit)+" об/мин   /   "+num(m->gears)+" пер.",x+290,yy+7,15,muted,0,320);
  }else if(p->forged()&&p->forge.module>=2){
   const char* role=p->forge.module==2?"Редуктор":p->forge.module==3?"Подвеска":"Крыло";
   u.label(Str(role)+"   /   "+num(p->forge.tune)+" %",x+290,yy+7,15,muted,0,320);
  }else if(isWheel(p->k)){
   if(u.button(x+310,yy+3,295,28,Str("Режим   /   ")+wheelModes[p->mode]+"  >",false,14)){
    checkpoint();p->mode=(p->mode+1)%5;
   }
  }else if(joint(p->k)){
   u.label("Подвижное соединение",x+290,yy+7,15,muted);
  }else u.label("Запас энергии",x+290,yy+7,15,muted);
 }
 if(u.button(x+245,y+h-42,185,28,"Плавучесть")){menu=10;return;}
 if(u.button(x+20,y+h-42,55,28,"<"))powerPage=max(0,powerPage-1);
 u.label(num(powerPage+1)+" / "+num(pages),x+119,y+h-36,15,muted,.5);
 if(u.button(x+157,y+h-42,55,28,">"))powerPage=min(pages-1,powerPage+1);
 if(u.button(x+w-120,y+h-42,100,28,"Готово",true))menu=0;
}

void Editor::electricalPanel(UI& u){
 u.lock=false;u.rect(0,0,u.w,u.h,rgb(0x040608,182));
 float w=680,h=510,x=(u.w-w)/2,y=(u.h-h)/2;
 u.card(x,y,w,h);u.label("Электросеть",x+20,y+15,24);
 if(u.button(x+w-46,y+12,30,30,"×")){menu=5;return;}
 auto& net=plan.electrical;
 if(u.button(x+20,y+50,152,30,net.enabled?"Включена":"Отключена",net.enabled)){
  checkpoint();net.enabled=!net.enabled;
 }
 u.label("Выбери начало и конец связи",x+185,y+57,16,muted);
 u.label("Связей: "+num(net.wires.size()),x+650,y+57,14,lime,1);

 vector<int> ids;
 for(auto& p:plan.parts)ids.push_back(p.id);
 int per=7,pages=max(1,((int)ids.size()+per-1)/per);
 wirePage=clamp(wirePage,0,pages-1);
 for(int j=0;j<per&&wirePage*per+j<(int)ids.size();j++){
  auto* p=plan.find(ids[wirePage*per+j]);if(!p)continue;
  float yy=y+96+j*42;
  Str role=p->k==Battery||p->k==PackXL?"АКБ":motor(*p)?(motor(*p)->cylinders?"Ген.":"Нагрузка"):"Проводник";
  u.label("#"+num(p->id)+"  "+(p->forged()?p->forge.name:defs[p->k].name)+"  /  "+role,x+20,yy+7,15,ink,0,230);
  if(u.button(x+254,yy,77,30,"От",wireFrom==p->id,14))wireFrom=p->id;
  if(u.button(x+335,yy,77,30,"К",wireTo==p->id,14))wireTo=p->id;
 }
 u.label("Связи",x+433,y+96,17,muted);
 int wirePages=max(1,((int)net.wires.size()+6)/7);
 wireListPage=clamp(wireListPage,0,wirePages-1);
 for(int j=0;j<7&&wireListPage*7+j<(int)net.wires.size();j++){
  int index=wireListPage*7+j;
  auto& q=net.wires[index];float yy=y+124+j*38;
  if(u.button(x+430,yy,155,28,"#"+num(q.from)+" → #"+num(q.to)+(q.closed?"  Вкл":"  Выкл"),q.closed,13)){checkpoint();q.closed=!q.closed;}
  if(u.button(x+591,yy,60,28,"Удал.",false,13)){checkpoint();net.wires.erase(net.wires.begin()+index);break;}
 }
 if(u.button(x+430,y+397,45,28,"<"))wireListPage=max(0,wireListPage-1);
 u.label(num(wireListPage+1)+"/"+num(wirePages),x+535,y+403,14,muted,.5);
 if(u.button(x+605,y+397,45,28,">"))wireListPage=min(wirePages-1,wireListPage+1);
 if(u.button(x+20,y+397,55,28,"<"))wirePage=max(0,wirePage-1);
 u.label(num(wirePage+1)+"/"+num(pages),x+118,y+403,15,muted,.5);
 if(u.button(x+158,y+397,55,28,">"))wirePage=min(pages-1,wirePage+1);
 if(u.button(x+20,y+450,245,32,"Соединить #"+num(wireFrom)+" → #"+num(wireTo),true)){
  bool duplicate=false;for(auto& q:net.wires)if((q.from==wireFrom&&q.to==wireTo)||(q.from==wireTo&&q.to==wireFrom))duplicate=true;
  if(wireFrom&&wireTo&&wireFrom!=wireTo&&!duplicate&&net.wires.size()<512){
   checkpoint();net.wires.push_back({wireFrom,wireTo,true});
  }
 }
 if(u.button(x+w-120,y+450,100,32,"Готово",true))menu=5;
}

void Editor::transmissionPanel(UI& u){
 u.lock=false;u.rect(0,0,u.w,u.h,rgb(0x040608,182));
 float w=480,h=300,x=(u.w-w)/2,y=(u.h-h)/2;
 u.card(x,y,w,h);u.label("Механическая передача",x+20,y+15,23);
 if(u.button(x+w-46,y+12,30,30,"×")){menu=5;return;}
 auto& t=plan.transmission;
 auto field=[&](Str name,float& v,float step,float lo,float hi,float yy){
  u.label(name+"  "+str(v,2),x+20,yy+7,17,ink);
  for(int d:{-1,1})if(u.button(x+340+(d>0?55:0),yy,46,30,d>0?"+":"-",false,18)){
   float n=clamp(v+d*step,lo,hi);if(n!=v){checkpoint();v=n;}
  }
 };
 field("Передаточное число",t.ratio,.05f,.25f,4,y+60);
 field("КПД",t.efficiency,.01f,.5f,1,y+110);
 const char* diffs[]={"Штатный","Открытый","LSD","Блокировка"};
 if(u.button(x+20,y+160,w-40,33,Str("Дифференциал   /   ")+diffs[clamp(t.differential,0,3)]+"  >",false,16)){
  checkpoint();t.differential=(t.differential+1)%4;
 }
 if(u.button(x+20,y+h-43,130,30,"Сбросить")){checkpoint();t.ratio=1;t.efficiency=1.f;t.differential=0;}
 if(u.button(x+w-125,y+h-43,105,30,"Готово",true))menu=5;
}

void Editor::fluidPanel(UI& u){
 u.lock=false;u.rect(0,0,u.w,u.h,rgb(0x040608,182));
 float w=680,h=510,x=(u.w-w)/2,y=(u.h-h)/2;
 u.card(x,y,w,h);u.label("Жидкости",x+20,y+15,24);
 if(u.button(x+w-46,y+12,30,30,"×")){menu=5;return;}
 auto& net=plan.fluids;
 if(u.button(x+20,y+50,152,30,net.enabled?"Включена":"Отключена",net.enabled)){
  checkpoint();net.enabled=!net.enabled;
 }
 if(u.button(x+185,y+50,243,30,"Тепловой контур",plan.thermal.enabled)){
  checkpoint();
  plan.thermal.enabled=!plan.thermal.enabled;
 }
 u.label("Связей: "+num(net.hoses.size()),x+650,y+57,14,lime,1);

 vector<int> ids;
 for(auto& p:plan.parts)ids.push_back(p.id);
 int per=7,pages=max(1,((int)ids.size()+per-1)/per);
 wirePage=clamp(wirePage,0,pages-1);
 for(int j=0;j<per&&wirePage*per+j<(int)ids.size();j++){
  auto* p=plan.find(ids[wirePage*per+j]);if(!p)continue;
  float yy=y+96+j*42;
  Str role=p->k==Battery||p->k==PackXL?"АКБ":motor(*p)?(motor(*p)->cylinders?"Ген.":"Нагрузка"):"Проводник";
  u.label("#"+num(p->id)+"  "+(p->forged()?p->forge.name:defs[p->k].name)+"  /  "+role,x+20,yy+7,15,ink,0,230);
  if(u.button(x+254,yy,77,30,"От",wireFrom==p->id,14))wireFrom=p->id;
  if(u.button(x+335,yy,77,30,"К",wireTo==p->id,14))wireTo=p->id;
 }
 u.label("Связи",x+433,y+96,17,muted);
 int wirePages=max(1,((int)net.hoses.size()+6)/7);
 wireListPage=clamp(wireListPage,0,wirePages-1);
 for(int j=0;j<7&&wireListPage*7+j<(int)net.hoses.size();j++){
  int index=wireListPage*7+j;
  auto& q=net.hoses[index];float yy=y+124+j*38;
  if(u.button(x+430,yy,155,28,"#"+num(q.from)+" → #"+num(q.to)+(q.kind?" ОЖ":" Т")+(q.open?" +":" −"),q.open,13)){checkpoint();q.open=!q.open;}
  if(u.button(x+591,yy,60,28,"Удал.",false,13)){checkpoint();net.hoses.erase(net.hoses.begin()+index);break;}
 }
 if(u.button(x+430,y+397,45,28,"<"))wireListPage=max(0,wireListPage-1);
 u.label(num(wireListPage+1)+"/"+num(wirePages),x+535,y+403,14,muted,.5);
 if(u.button(x+605,y+397,45,28,">"))wireListPage=min(wirePages-1,wireListPage+1);
 if(u.button(x+20,y+397,55,28,"<"))wirePage=max(0,wirePage-1);
 u.label(num(wirePage+1)+"/"+num(pages),x+118,y+403,15,muted,.5);
 if(u.button(x+158,y+397,55,28,">"))wirePage=min(pages-1,wirePage+1);
 static int fluidKind=0;
 if(u.button(x+275,y+450,152,32,fluidKind?"Охлаждение":"Топливо",false,14))fluidKind=1-fluidKind;
 if(u.button(x+20,y+450,245,32,"Соединить #"+num(wireFrom)+" → #"+num(wireTo),true)){
  bool duplicate=false;for(auto& q:net.hoses)if(((q.from==wireFrom&&q.to==wireTo)||(q.from==wireTo&&q.to==wireFrom))&&q.kind==fluidKind)duplicate=true;
  if(wireFrom&&wireTo&&wireFrom!=wireTo&&!duplicate&&net.hoses.size()<512){
   checkpoint();net.hoses.push_back({wireFrom,wireTo,fluidKind,true});
  }
 }
 if(u.button(x+w-120,y+450,100,32,"Готово",true))menu=5;
}


void Editor::watercraftPanel(UI& u){
 u.lock=false;u.rect(0,0,u.w,u.h,rgb(0x040608,182));
 float w=480,h=354,x=(u.w-w)/2,y=(u.h-h)/2;
 u.card(x,y,w,h);u.label("Плавучесть",x+20,y+15,24);
 if(u.button(x+w-45,y+12,30,30,"×")){menu=5;return;}
 auto& v=plan.watercraft;
 const char* names[]={"Штатный","Амфибия","Подлодка"};
 if(u.button(x+20,y+60,440,34,Str("Режим   /   ")+names[clamp(v.mode,0,2)]+" >",false,16)){
  checkpoint();v.mode=(v.mode+1)%3;
 }
 auto field=[&](Str name,float& f,float step,float lo,float hi,float yy){
  u.label(name+"  "+str(f,1),x+20,yy+7,17,ink);
  for(int d:{-1,1})if(u.button(x+340+(d>0?55:0),yy,46,30,d>0?"+":"-",false,18)){
   float n=clamp(f+d*step,lo,hi);if(n!=f){checkpoint();f=n;}
  }
 };
 field("Объём, м³",v.displacement,.5f,.1f,100,y+110);
 field("Балласт, л",v.ballast,50,0,100000,y+157);
 u.label("X   Погружение      U   Всплытие      Y   Держать глубину",x+20,y+203,15,muted);
 u.label("[  ]   Цель ±0,5 м      ←  →   Балласт в корму или в нос",x+20,y+232,15,muted);
 u.label("Используйте английскую раскладку.",x+20,y+261,15,muted);
 if(u.button(x+20,y+h-48,263,36,"Испытать в бассейне",true,16)){menu=0;poolTest=true;}
 if(u.button(x+w-125,y+h-43,105,30,"Готово",true))menu=5;
}
