int draggingWind=0;
void pointer(UI& u,float x,float y,float a,float radius,Color colour){
 float dx=sinf(a),dy=-cosf(a),tx=x+dx*radius,ty=y+dy*radius;
 float width=radius>30?4.f:2.2f;
 u.ln(x-dx*radius*.68f,y-dy*radius*.68f,tx,ty,colour,width);
 for(int s:{-1,1})
  u.ln(tx,ty,tx-(dx*.40f+dy*.28f*s)*radius,ty-(dy*.40f-dx*.28f*s)*radius,colour,width);
}
float viewWind()const{
 V f=vec(cam.target)-vec(cam.position);
 return sim->space->climate.bearing-atan2f(f.x(),-f.z());
}
void windHUD(UI& u){
 auto& c=sim->space->climate;
 V p=player?player->getCenterOfMassPosition():sim->origin();
 float speed=c.at(p).length(),a=viewWind();
 u.card(321,18,291,60);
 u.dot(352,48,20,lineC);u.dot(352,48,18,tile);
 if(speed>.02f)pointer(u,352,48,a,14,lime);else u.dot(352,48,3,muted);
 u.label(c.stamp()+"   "+c.names[c.weather],383,28,15,ink,0,106);
 u.label(speed>.02f?str(speed)+" м/с    "+num(c.degrees())+"°":c.indoors(p)?"Под крышей":"Штиль",596,28,15,lime,1,104);
 u.label("F1   Карта   +"+num(layout.size())+"      F2   Ветер и руль",383,50,14,muted,0,214);
 bool flight=seat&&(sim->airborneDesign||sim->count(Rocket));
 if((!flight&&!kit.aiming))return;
 float side=sinf(a)*speed;
 Str drift=abs(side)<.05f?"0 м/с":(side>0?Str("→  "):Str("←  "))+str(abs(side))+" м/с";
 u.card(321,86,291,flight?68:40);
 u.label("Боковой ветер",337,98,15,muted);u.label(drift,595,98,16,lime,1);
 if(flight){
  float air=sim->stream(sim->links[0].body,O).length();
  u.label("Воздушная скорость",337,123,15,muted);
  u.label(str(air*3.6f,0)+" км/ч",595,123,16,ink,1);
 }
}
void windPanel(UI& u){
 auto& c=sim->space->climate;
 float x=u.w*.5f-455,y=u.h*.5f-293;
 u.rect(0,0,u.w,u.h,rgb(0x040a11,157));u.card(x,y,910,586);
 x+=29;y+=23;
 u.label("Ветер и управление",x,y,28,ink);
 if(u.button(x+551,y,138,36,"F1   Карта")){mapMode=1;return;}
 if(u.button(x+699,y,153,36,"F2   К игре",true)){closeMap();return;}
 u.ln(x,y+58,x+852,y+58,lineC);
 float cx=x+166,cy=y+231;
 float dx=u.mx-cx,dy=u.my-cy,r=hypotf(dx,dy);
 float right=x+379;
 bool dial=r<153,slider=u.hover(right+52,y+121,369,46);
 if(dial||slider)u.hot=true;
 if(u.click)draggingWind=dial?1:slider?2:0;
 if(!IsMouseButtonDown(0))draggingWind=0;
 if(draggingWind==1&&r>10)c.point(atan2f(dx,-dy));
 if(draggingWind==2)c.wind=int(roundf(40*sat((u.mx-right-58)/357)));
 u.dot(cx,cy,122,lineC);u.dot(cx,cy,120,rgb(0x10171c));
 for(int i=0;i<72;i++){
  float t=PI*i/36.f,s=sinf(t),d=-cosf(t);
  float radius=i%9==0?101:i%3==0?107:112;
  u.ln(cx+s*radius,cy+d*radius,cx+s*117,cy+d*117,i%9?lineC:ink,i%9?1.35:2.3);
 }
 const char* names[]={"С","СВ","В","ЮВ","Ю","ЮЗ","З","СЗ"};
 for(int i=0;i<8;i++){
  float t=i*PI/4;
  u.label(names[i],cx+139*sinf(t),cy-139*cosf(t)-9,i%2?13:17,i%2?muted:ink,.5);
 }
 float a=c.bearing;
 for(int i=1;i<=5;i++){
  float b=a+PI;
  float l=20+i*14;
  u.dot(cx+sinf(b)*l,cy-cosf(b)*l,4.4f-.53f*i,rgb(0xf77840,240-i*35));
 }
 u.ln(cx,cy,cx+sinf(a)*78,cy-cosf(a)*78,accent,3.8f);
 for(int i:{-1,1})u.ln(cx+sinf(a)*78,cy-cosf(a)*78,cx+sinf(a+i*.33f)*56,cy-cosf(a+i*.33f)*56,accent,4);
 u.dot(cx,cy,8,accent);u.dot(cx,cy,4,bg);
 u.label("Куда дует     "+num(c.degrees())+"°    "+names[((c.degrees()+22)/45)%8],cx,y+394,18,ink,.5);
 u.label("Щёлкните по компасу, чтобы задать курс",cx,y+423,14,muted,.5,327);
 u.label("СКОРОСТЬ У ЗЕМЛИ",right,y+83,14,accent);
 u.label(num(c.wind)+" м/с",right+473,y+76,24,ink,1);
 if(u.button(right,y+124,40,36,"-",false,20))c.wind=max(0,c.wind-1);
 if(u.button(right+433,y+124,40,36,"+",false,20))c.wind=min(40,c.wind+1);
 float w=357*c.wind/40.f;
 u.rect(right+58,y+139,357,6,lineC,3);
 if(w>.5)u.rect(right+58,y+139,w,6,accent,3);
 u.dot(right+58+w,y+142,9,ink);
 for(int i=0;i<=4;i++)u.label(num(i*10),right+58+i*89.25f,y+164,13,muted,.5);
 u.label("НАПРАВЛЕНИЕ",right,y+209,14,accent);
 if(u.button(right,y+236,230,38,"Меняется",c.variable))c.variable=true;
 if(u.button(right+242,y+236,231,38,"Фиксированное",!c.variable))c.point(c.bearing);
 u.label("ПОРЫВЫ",right,y+303,14,accent);
 const char* gusts[]={"Нет","Обычные","Сильные"};
 for(int j=0;j<3;j++)if(u.button(right+j*161,y+330,151,36,gusts[j],c.gustLevel==j))c.gustLevel=j;
 u.label(c.weather==2&&c.gustLevel?"Гроза добавляет 9 м/с к выбранной скорости":"На высоте ветер усиливается. Под крышей паркинга тихо.",right,y+387,14,muted,0,473);
 u.label("Сейчас у земли    "+str(c.gust())+" м/с",right,y+416,16,lime);
 u.ln(x,y+460,x+852,y+460,lineC);
 if(u.button(x,y+479,307,47,"Атмосфера и температура")){mapMode=5;return;}
 u.label("ОТКЛИК КЛАВИШ",x,y+488,14,accent);
 u.label("Руль, тяга, подъём и механизмы",x,y+511,14,muted);
 for(int j=0;j<3;j++)if(u.button(right+j*161,y+486,151,42,Keyboard::labels[j],keyboard.style==j))keyboard.style=j;
}


void worldPanel(UI& u){
 auto& c=sim->space->climate;
 float x=u.w/2-350,y=u.h/2-280;
 u.rect(0,0,u.w,u.h,rgb(0x040a11,157));u.card(x,y,700,560);
 u.label("Атмосфера",x+22,y+17,27);
 if(u.button(x+530,y+14,148,35,"Назад")){mapMode=3;return;}
 u.label("Погода",x+22,y+65,17,muted);
 for(int j=0;j<5;j++)if(u.button(x+22+j*132,y+92,123,36,c.names[j],c.weather==j))c.weather=j;
 auto adjust=[&](Str name,float& v,float step,float lo,float hi,float yy){
  u.label(name+"  "+str(v,1),x+22,yy+7,19,ink);
  for(int d:{-1,1})if(u.button(x+539+(d>0?68:0),yy,62,36,d>0?"+":"-",false,20))v=clamp(v+d*step,lo,hi);
 };
 adjust("Температура, °C",c.temperatureC,1,-80,60,y+153);
 adjust("Давление, Па",c.pressurePa,1000,10000,150000,y+204);
 u.label("Плотность воздуха  "+str(c.airDensity(0),3)+" кг/м³",x+22,y+262,17,lime);
 u.label("Параметры влияют на сопротивление воздуха и подъёмную силу.",x+22,y+295,16,muted,0,655);
 const char* layers[]={"Выключены","Центр масс","Силы колёс","Температура деталей","Поток воздуха","Узлы механизмов"};
 u.label("Слои лаборатории",x+22,y+321,16,muted);
 if(u.button(x+225,y+313,250,35,layers[labLayer],labLayer!=0))labLayer=(labLayer+1)%6;
 if(labLayer==3){
  auto reading=temperatureReading();
  u.card(x+22,y+354,656,47);
  if(reading.part){
   auto color=reading.weakened()?accent:lime;
   u.label(Str(defs[reading.part->k].name)+" #"+num(reading.part->id),x+34,y+359,16,ink,0,476);
   u.label(str(reading.celsius,1)+" °C",x+666,y+359,17,color,1);
   if(!reading.engine)
    u.label("Жёсткость   "+str(reading.stiffness*100.f,1)+" % от исходной",x+34,y+380,14,color);
  }else{
   u.label("Нет данных о температуре деталей",x+34,y+359,16,ink);
   auto help=sim->plan.thermal.enabled?"Для измерения нужен двигатель.":"Включите «Тепловой контур» в мастерской.";
   u.label(help,x+34,y+380,14,muted);
  }
 }
 static int profileSlot=1;
 static Str profileStatus;
 #ifdef _WIN32
 auto profilePath=std::filesystem::path(getenv("LOCALAPPDATA")?getenv("LOCALAPPDATA"):".")/"Kinetika"/"Profiles"/("climate-"+num(profileSlot)+".txt");
#else
 auto profilePath=std::filesystem::path(getenv("HOME"))/"Library"/"Application Support"/"Kinetika"/"Profiles"/("climate-"+num(profileSlot)+".txt");
#endif
 if(u.button(x+22,y+411,91,32,"Профиль "+num(profileSlot)))profileSlot=profileSlot%3+1;
 if(u.button(x+121,y+411,113,32,"Сохранить"))profileStatus=Profiles::save(profilePath,c)?"Профиль сохранён":"Ошибка записи";
 if(u.button(x+242,y+411,112,32,"Открыть"))profileStatus=Profiles::load(profilePath,c)?"Профиль открыт":"Профиль не найден или повреждён";
 u.label(profileStatus,x+22,y+448,14,muted,0,650);
 if(u.button(x+22,y+507,190,38,"По умолчанию")){c.temperatureC=20;c.pressurePa=101325;c.weather=0;}
 if(u.button(x+508,y+507,170,38,"К игре",true))closeMap();
}
