int landed=0;
V observer()const{return player?player->getCenterOfMassPosition():sim->links.at(0).body->getCenterOfMassPosition();}
bool onLift()const{return sim->space->lift.aboard(observer());}
void visit(Editor& ed,int destination){
 bool preserve=sim->plan.zone==8||sim->plan.zone==9;
 auto copy=std::move(layout);
 ed.plan.zone=8;start(ed.plan,false,destination);
 if(preserve)for(auto& o:copy)place(std::move(o.model),o.transform);
 closeMap();camera(.2f);
}
void floorPanel(UI& u,Editor& ed){
 float x=u.w*.5f-455,y=u.h*.5f-294;
 u.rect(0,0,u.w,u.h,rgb(0x040a11,155));u.card(x,y,910,588);
 x+=28;y+=23;
 u.label("Высотный полигон",x,y,28,ink);
 if(u.button(x+554,y,138,36,"F1   Карта")){mapMode=1;return;}
 if(u.button(x+702,y,152,36,"F3    К игре",true)){closeMap();return;}
 u.ln(x,y+58,x+854,y+58,lineC);
 auto& lift=sim->space->lift;
 bool ride=onLift();
 u.label(ride?"ЛИФТ    /    ВЫБЕРИТЕ ЭТАЖ":"ПАРКИНГ    /    ВЫБЕРИТЕ СТАРТ",x,y+82,15,accent);
 u.label("17 уровней     /     80 м",x+380,y+82,15,muted,1);
 for(int i=1;i<=16;i++){
  float a=x+((i-1)%4)*97,b=y+126+(3-(i-1)/4)*74;
  bool current=ride?lift.target==i:site==i;
  u.rect(a,b,88,64,u.hover(a,b,88,64)?over:tile,7);
  u.rect(a,b+3,4,58,rgb(Heights::colour(i)),2);
  if(current)u.stroke(a,b,88,64,lime,7);
  u.label(num(i+1),a+46,b+6,25,current?lime:ink,.5);
  u.label(num(i*5)+" м",a+46,b+39,14,muted,.5);
  if(u.hit(a,b,88,64)){
   if(ride){lift.command(i);closeMap();}else visit(ed,i);
   return;
  }
 }
 if(u.button(x,y+423,379,40,ride?"1     Вернуться на землю":"1     Въезд с улицы")){
  if(ride){lift.command(0);closeMap();}else visit(ed,0);
  return;
 }
 u.ln(x+407,y+83,x+407,y+464,lineC);
 u.label("ДРУГИЕ ТОЧКИ СТАРТА",x+436,y+82,15,accent);
 const char* text[]={"Восемь мостов и полоса препятствий","Четыре прыжка между платформами","Разгон по крыше и вылет с высоты 80 м","Заезжайте на платформу и выберите этаж","Испытание свободным падением с 80 м"};
 for(int i=0;i<5;i++){
  float a=x+436,b=y+126+69*i;
  u.rect(a,b,418,60,u.hover(a,b,418,60)?over:tile,8);
  u.label(Heights::title(17+i),a+16,b+9,17,ink);
  u.label(text[i],a+16,b+33,14,muted,0,361);
  u.arrow(a+393,b+30,1,accent);
  if(u.hit(a,b,418,60)){visit(ed,i+17);return;}
 }
 u.ln(x,y+484,x+854,y+484,lineC);
 u.label(ride?"Кнопки этажей отправляют лифт вместе с грузом. U и O меняют этаж по одному.":"Въезд по пандусам слева. За каждыми двумя подъёмами развернитесь на соседнюю полосу.",x,y+500,15,lime);
 u.label("Новая точка старта запускает сборку из мастерской заново. При смене полигона расстановка сбрасывается.",x,y+527,14,muted,0,850);
}
void heightHUD(UI& u){
 if(sim->stress||sim->bench.running||sim->bench.done||mapMode)return;
 V p=observer();
 if(sim->plan.zone!=8&&(sim->plan.zone!=9||!Heights::nearby(p)))return;
 auto& lift=sim->space->lift;
 float x=19,y=u.h-177;
 Str info="F3   Этажи и испытания",hint="Слева пандусы, справа грузовой лифт";
 if(onLift()){
  info="Лифт    →    этаж "+num(1+lift.target);
  hint="U   Вверх     O   Вниз     F3   Выбрать этаж";
 }else if(int floor=lift.callFloor(p);floor>=0){
  bool ready=lift.ready(floor);
  info=ready?"Лифт на месте":lift.target==floor?"Лифт в пути":"Грузовой лифт";
  hint=ready?"Заезжайте и нажмите F3 для выбора этажа":lift.target==floor?"Дождитесь зелёного сигнала у края":"U   Вызвать лифт на этаж "+num(1+floor);
 }else if(site==21){
  info="Сброс с 80 м    /    "+num(sim->pieceCount())+" обломков";
  hint="R   Повторить      B   Замедлить      F3   Этажи";
 }else if(abs(p.x()-649)<17&&p.z()<-22){
  info="Каскад    /    посадки    "+num(landed)+" из 4";
  hint="Держитесь синей полосы     F3   Новый старт";
 }else if(Heights::east(p)){
  info="Восточная башня    /    "+num(min(9,1+int(max(0.f,p.y())/10)))+" из 9";
  hint="Мост на парковку в центре      F3   Этажи";
 }else if(Heights::garage(p)||p.y()>3){
  int i=Heights::floorIndex(p);
  info=Str("Паркинг    /    ")+num(i+1)+" из 17";
  hint="F3   Этажи     Мосты через каждые 10 м";
 }
 u.card(x,y,348,76);
 u.label(info,x+17,y+13,16,lime,0,223);
 u.label(str(max(0.f,p.y()))+" м",x+331,y+13,16,ink,1);
 u.label(hint,x+17,y+40,14,muted,0,310);
 u.rect(x+17,y+63,314,3,lineC);
 if(p.y()>.1f)u.rect(x+17,y+63,314*sat(p.y()/80.f),3,accent);
}
void checkLandings(){
 if(!sim->space->lift.deck||!seat||landed==4)return;
 for(auto& [key,w]:sim->wheels){
  if(w.load<30||sim->broken.count(key))continue;
  float z=-42.f-landed*79;
  if(abs(w.patch.x()-649.25f)<9&&w.patch.z()<=z&&w.patch.z()>z-59&&abs(w.patch.y()-(64.f-landed*16.f+Heights::landing(z-w.patch.z())))<1.8f){
   ++landed;break;
  }
 }
}
