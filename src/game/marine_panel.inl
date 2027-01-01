// Pool controls belong to the simulation copy. A user can run an unmodified
// road chassis here and then return to the same dry-land setup in the editor.
bool inBasin()const{
 return sim->space->waterEnabled&&WorldPhysics::deepPool(sim->origin());
}
bool hasTanks()const{return sim->marineHull&&sim->plan.watercraft.ballast>0;}
void marineHUD(UI& u){
 const bool tanks=hasTanks(),hull=sim->marineHull;
 const auto center=sim->links[0].body->getCenterOfMassPosition();
 const float depth=max(0.f,WorldPhysics::waterHeight(center,sim->space->climate.time)-center.y());
 const float vy=sim->links[0].body->getLinearVelocity().y();
 const auto capacity=sim->usableBallastLitres;
 const auto neutral=sim->neutralBallastLitres;
 auto row=[&](float y,const Str& name,const Str& text,Color color=ink){
  u.label(name,36,y,15,muted,0,124);u.label(text,293,y,15,color,1,132);
 };
 u.card(19,87,292,tanks?276:157);
 u.label("Глубина",36,101,17,ink);
 u.label(str(depth,2)+" м",293,96,23,lime,1);
 row(131,abs(vy)<.03f?"По вертикали":vy<0?"Погружение":"Всплытие",str(abs(vy),2)+" м/с");
 if(!tanks){
  if(hull)row(158,"Тяга винта",str(sim->propellerThrust*.001f,2)+" кН");
  else row(158,"Плавучесть",sim->plan.watercraft.mode?"По объёму":"По габаритам");
  u.ln(36,184,293,184,lineC);
  u.label(hull?"Надводный ход":"Проба на воде",36,194,16,lime);
  u.label(hull?"Для погружения добавьте ballast":sim->plan.watercraft.mode?"Настройки в меню «Плавучесть»":"Для точной модели добавьте hull",36,216,14,muted,0,256);
  return;
 }
 row(156,"Удержание",sim->depthHold?str(sim->depthTarget,2)+" м":"Выкл.   /   Y",sim->depthHold?lime:ink);
 u.ln(36,183,293,183,lineC);
 const bool sink=neutral<0,light=neutral>capacity;
 const bool danger=sim->ballastLitres>neutral;
 row(194,"Балласт",str(sim->ballastLitres,0)+" / "+str(capacity,0)+" л",danger?accent:ink);
 float denom=max(1.f,capacity);
 u.rect(36,218,257,6,lineC,2);
 float fraction=sat(sim->ballastLitres/denom);
 if(fraction>0)u.rect(36,218,257*fraction,6,danger?accent:lime,2);
 if(!sink&&!light){
  float x=36+257*sat(neutral/denom);u.ln(x,214,x,228,ink,2);
 }
 Str status=sink?"Тонет даже без балласта":light?"Не хватает объёма цистерн":
    "Нейтрально при "+str(neutral,0)+" л";
 if(capacity<=0)status="Нет исправных цистерн";
 u.label(status,36,233,14,sink||light?accent:muted,0,257);
 row(258,"Нос / корма",str(sim->bowLitres,0)+" / "+str(sim->sternLitres,0)+" л");
 row(283,"Дифферент",str(sim->trimDegrees,1)+"°");
 if(abs(sim->transferLps)>.1f)row(308,sim->transferLps>0?"В нос":"В корму",str(abs(sim->transferLps),1)+" л/с",lime);
 else if(sim->bilgeLps>.05f)row(308,"Осушение",str(sim->bilgeLps,1)+" л/с",lime);
 else row(308,"Насос",(sim->pumpLps>.05f?"+":Str(""))+str(sim->pumpLps,1)+" л/с");
 if(sim->floodLitres>1)row(333,"Затопление",str(sim->floodLitres,0)+" л",accent);
 else row(333,"Тяга винта",str(sim->propellerThrust*.001f,2)+" кН");
}
void marineHelp(UI& u){
 const float x=u.w*.5f-338,y=u.h*.5f-218;
 u.rect(0,0,u.w,u.h,rgb(0x040608,160));
 u.card(x,y,676,436);u.label("Испытания на воде",x+26,y+20,24);
 if(u.button(x+612,y+16,40,36,"×")){help=false;if(!inspectorCursor)DisableCursor();}
 int line=0;
 auto row=[&](Str key,Str text){
  float yy=y+77+line++*35;
  u.label(key,x+26,yy,17,lime,0,140);
  u.label(text,x+181,yy,16,ink,0,462);
 };
 row("W / S    A / D","Вперёд и назад, поворот на ходу.");
 row("C    R    Tab","Камера, сброс в бассейн, возврат к сборке.");
 if(hasTanks()){
  row("X / U","Набрать или откачать воду. Отключает удержание.");
  row("Y","Удерживать текущую глубину или перейти на ручное.");
  row("[    ]","На 0,5 м мельче или глубже. Диапазон 0,3–5,5 м.");
  row("←    →","Перекачать воду в корму или в нос.");
  row("I / K","Поднять или опустить нос рулями на ходу.");
  row("Белая метка","Нейтральная плавучесть. Правее метки лодка тонет.");
  row("Течь","Откачайте балласт. Если лодка тонет, нажмите R.");
 }else{
  row("Корпус","Добавьте герметичный модуль hull для плавучести.");
  row("Движение","Для тяги нужны propeller, двигатель и топливо.");
  row("Погружение","Установите цистерны ballast в носу и на корме.");
  row("Пример","В коллекции откройте «Искатель» с двумя баками.");
 }
 u.label("H   Закрыть     /     Английская раскладка",x+26,y+398,15,muted);
}
