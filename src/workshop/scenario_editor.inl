void Editor::scenarioPanel(UI& u){
 u.lock=false;u.rect(0,0,u.w,u.h,rgb(0x040608,182));
 float w=550,h=630,x=(u.w-w)/2,y=(u.h-h)/2;
 u.card(x,y,w,h);u.label("Редактор испытания",x+20,y+15,24);
 if(u.button(x+w-46,y+12,30,30,"×")){menu=0;return;}
 if(u.button(x+330,y+15,145,30,scenario.enabled?"Активен":"Выключен",scenario.enabled))scenario.enabled=!scenario.enabled;
 auto field=[&](Str name,float& v,float step,float lo,float hi,float yy){
  u.label(name+"  "+str(v,1),x+20,yy+7,16,ink,0,330);
  for(int d:{-1,1})if(u.button(x+390+(d>0?55:0),yy,45,29,d>0?"+":"-",false,18))
   v=clamp(v+d*step,lo,hi);
 };
 float sx=scenario.startX,sy=scenario.startY,sz=scenario.startZ;
 field("Старт X, м",sx,1,-10000,10000,y+60);
 field("Старт Y, м",sy,1,-1000,10000,y+106);
 field("Старт Z, м",sz,1,-10000,10000,y+152);
 scenario.startX=sx;scenario.startY=sy;scenario.startZ=sz;
 field("Груз, кг",scenario.cargoKg,10,0,100000,y+198);
 field("Лимит времени, с",scenario.timeLimit,5,1,86400,y+244);
 field("Цель X, м",scenario.targetX,5,-10000,10000,y+290);
 field("Цель Z, м",scenario.targetZ,5,-10000,10000,y+336);
 field("Радиус прибытия, м",scenario.radius,1,1,1000,y+382);
 if(u.button(x+20,y+426,230,30,"Цель впереди на 100 м")){
  V p=spawnPoint(plan.zone);scenario.targetX=p.x()+scenario.startX;scenario.targetZ=p.z()+scenario.startZ-100;
 }
 u.label("Seed  "+num(scenario.seed),x+20,y+472,16);
 for(int d:{-1,1})if(u.button(x+390+(d>0?55:0),y+466,45,29,d>0?"+":"-",false,18))
  scenario.seed+=d>0?1u:(scenario.seed?unsigned(-1):0u);
 u.label("Координаты цели отсчитываются от начала мира.",x+20,y+507,14,muted);
 Str path=folder+"/scenario.kin";
 if(u.button(x+20,y+h-73,150,32,"Сохранить",true)){
  note(scenario.save(path)?"Сценарий сохранён":"Ошибка сохранения");
 }
 if(u.button(x+177,y+h-73,150,32,"Загрузить")){
  note(scenario.load(path)?"Сценарий загружен":"Не удалось открыть сценарий");
 }
 if(u.button(x+w-120,y+h-73,100,32,"Готово"))menu=0;
 u.label(status,x+20,y+h-32,14,lime,0,w-40);
}
