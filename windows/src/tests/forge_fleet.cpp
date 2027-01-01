#include "physics.hpp"
#include "forge_catalog.hpp"
#include "kpl_rows.hpp"
#include <iostream>
#include <set>
namespace fs=std::filesystem;
using Forge::make;
static void check(bool valid,const Str& message){if(!valid)throw runtime_error(message);}
static vector<ForgeSpec> recipes(){
 vector<ForgeSpec> list;
 auto engine=[&](Str name,int n,int layout,int bore,int stroke,int c,int rpm,int boost,int m=2){
  ForgeSpec s;s.name=name;s.material=m;s.module=1;s.shape=8;s.layout=layout;
  s.cylinders=n;s.bore=bore;s.stroke=stroke;s.compression=c;s.rpm=rpm;s.boost=boost;
  Forge::normalize(s);list.push_back(s);
 };
 engine("Сверчок I1",1,0,85,78,134,10600,40);
 engine("Стриж B2",2,2,91,78,120,9300,65);
 engine("Пик I3",3,0,88,84,108,8700,137);
 engine("Искра V4",4,1,79,67,133,11700,75);
 engine("Поток B4",4,2,102,88,109,8300,110);
 engine("Каскад I5",5,0,85,90,103,7900,166);
 engine("Бриз V6",6,1,93,85,116,8600,130);
 engine("Шквал B6",6,2,101,78,114,9400,151);
 engine("Кузнец I6",6,0,132,161,179,3400,187,1);
 engine("Шторм V8",8,1,103,97,96,7600,182);
 engine("Кобра B8",8,2,94,83,115,9200,104);
 engine("Орган I8",8,0,80,74,128,10000,55);
 engine("Кварц V10",10,1,95,71,131,11200,45);
 engine("Рифт B10",10,2,90,82,110,8800,167);
 engine("Пульсар V12",12,1,97,75,124,10200,125);
 engine("Лавина B12",12,2,99,88,110,8600,156);
 engine("Гром V16",16,1,111,105,98,6800,204);
 engine("Горизонт B16",16,2,105,87,104,7800,230);
 auto part=[&](Str name,int shape,int x,int y,int z,int wall,int mat,bool hollow=false,int module=0,int tune=100,int count=6){
  ForgeSpec s;s.name=name;s.shape=shape;s.width=x;s.height=y;s.length=z;s.wall=wall;s.material=mat;
  s.hollow=hollow;s.module=module;s.tune=tune;s.count=count;
  Forge::normalize(s);list.push_back(s);
 };
 part("Хребет 2,8 м",1,820,156,2800,4,2,true); // 18
 part("Лонжерон 3 м",1,170,205,3000,6,2,true);
 part("Траверса 1,9 м",1,1900,160,210,4,2,true);
 part("Киль-уголок",2,145,410,950,9,3);
 part("Обтекатель Игла",7,420,420,1150,5,3,true);
 part("Диффузор Факел",7,280,280,760,4,2,true);
 part("Лёгкая дуга",4,88,88,620,4,2,true);
 part("Окно пилота",5,800,540,54,38,3);
 part("Гребёнка 12",6,640,145,650,6,2,false,0,100,12);
 part("Интеркулер 9",6,990,100,430,8,2,false,0,100,9);
 part("Труба 90",0,90,90,1210,3,2,true);
 part("Сопло Метеор",3,280,280,420,6,2,true);
 part("Редуктор тяговый",3,260,260,240,24,2,true,2,174);
 part("Редуктор спринт",3,210,210,190,17,2,true,2,82);
 part("Редуктор триал",3,312,312,225,12,1,true,2,208);
 part("Стойка трек",0,74,74,370,7,1,true,3,152);
 part("Стойка ралли",0,90,90,480,8,2,true,3,109);
 part("Стойка бархан",0,134,134,670,8,2,true,3,88);
 part("Крыло Стрела",1,2600,59,540,3,3,true,4,195);
 part("Крыло Касатка",1,2100,76,635,4,2,true,4,146);
 part("Крыло Тритон",1,2950,92,740,4,3,true,4,247);
 part("Переднее лезвие",1,1940,57,351,3,3,true,4,84);
 part("Рама прожектора",5,380,360,114,40,2);
 part("Колено впуска",4,152,152,415,5,3,true);
 part("Понтон Тритон",0,446,446,2940,7,3,true);
 part("Балка шестиколёса",1,2540,210,380,6,2,true);
 part("Капот-призма",2,1050,275,960,14,3);
 part("Верхний воздуховод",1,730,254,920,9,3,true);
 part("Соты 8",6,480,340,315,7,2,false,0,100,8);
 part("Перископ",0,115,115,1720,4,1,true);
 part("Piston_86",9,86,86,55,5,2);
 part("Поршень 132",9,132,132,93,9,1);
 part("Коромысло",1,430,94,52,5,2);
 for(int sign:{-1,1}){
  list.back().ops.push_back({0,2,sign*165,0,0,92,92,88,false});
  list.back().ops.push_back({0,2,sign*165,0,0,56,56,96,true});
 }
 part("Опора оси",1,310,95,160,6,2);
 list.back().ops={{1,2,0,95,0,140,130,110,false},{0,2,0,92,0,72,72,170,true}};
 // 52..57, supercharged motors.
 engine("Тайфун I6",6,0,123,128,165,4900,217,1);
 engine("Дрейф B8",8,2,114,97,128,7200,184);
 engine("Спираль V10",10,1,122,84,135,9500,220);
 engine("Полюс V12",12,1,126,116,162,5600,214,1);
 engine("Левиафан B16",16,2,140,110,155,6500,235);
 engine("Гелиос V16",16,1,154,96,164,7300,250);
 // 58..60. Each assembly displaces water only with its sealed hulls.
 part("Корпус Наутилус",0,1500,1500,5400,18,2,true,5);
 part("Корпус Сапфир",0,1050,1050,4300,12,2,true,5);
 part("Корпус Кит",0,2000,2000,6400,25,2,true,5);
 part("Нос Наутилуса",7,1500,1500,1010,7,3,true);
 part("Нос Сапфира",7,1050,1050,910,9,3,true);
 part("Нос Кита",7,2000,2000,1330,12,3,true);
 part("Балласт 1750 л",1,920,650,2950,5,2,true,6,1750);
 part("Балласт 720 л",1,630,460,2500,4,2,true,6,720);
 part("Балласт 2000 л",1,950,740,2900,6,2,true,6,2000);
 // 67..69. Narrow hub with two crossbars and an axial boss.
 for(int i=0;i<3;i++){
  int dia=720+i*100;
  part(Str("Винт ")+num(dia),0,175,175,190,8,2,false,7,100);
  auto& ops=list.back().ops;
  ops={{1,2,0,0,0,dia,78,43,false},{1,2,0,0,0,78,dia,43,false}};
 }
 part("Горизонтальный руль",1,2650,88,510,8,3,true,8,122);
 part("Рубка",1,620,730,1150,18,3,true);
 part("Верхний обтекатель",7,625,625,785,8,3,true);
 part("Плавник",2,84,690,710,12,2);
 part("Иллюминатор",3,350,350,132,13,3,true);
 part("Кольцо корпуса",0,1540,1540,110,23,3,true);
 part("Палуба катамарана",1,2590,185,1730,14,2,true);
 part("Рубка Кита",1,940,1020,1590,22,3,true);
 part("Стойка оптики",0,90,90,1050,6,2,true);
 part("Глубинный прожектор",7,280,280,380,9,3,true);
 part("Рамка винта",0,1040,1040,240,15,2,true);
 part("Усилитель стабилизатора",1,2790,82,910,9,3,true,8,176);
 // 82..84. A solid steel keel doubles as a trim weight.
 part("Киль Наутилуса",1,900,300,2900,9,1);
 part("Киль Сапфира",1,900,228,2800,9,1);
 part("Киль Кита",1,1600,369,2950,9,1);
 // 85..87. Compact power plants for three different wheel and marine loads.
 engine("Барс I4",4,0,96,98,116,5900,95);
 engine("Тайга B6",6,2,112,112,144,6400,164);
 engine("Маяк V8",8,1,118,110,147,5600,140);
 // 88..93. Hulls and removable ballast cells, pump rates in L/s.
 part("Капсула Искателя",0,1440,1440,4700,15,2,true,5);
 part("Модуль 4,1 м",0,1120,1120,4100,12,2,true,5);
 part("Поплавок Бобра",0,750,750,3600,9,3,true,5);
 part("Секция 750 л",1,860,590,1590,5,2,true,6,750);list.back().pump=132;
 part("Секция 400 л",1,730,490,1220,4,2,true,6,400);list.back().pump=72;list.back().pattern={2,2,2400,0,-910,0};
 part("Быстрый бак 250 л",0,530,530,1220,4,2,true,6,250);list.back().pump=95;
 // 94..102. Shafts, stabilisers and low-mounted trim weights.
 for(int i=0;i<2;++i){
  int diameter=i?510:960;
  part(i?"Винт мелководный":"Винт тяговый 960",0,145,145,174,6,2,false,7,i?95:140);
  list.back().ops={{1,2,0,0,0,diameter,90,52,false},{1,2,0,0,0,90,diameter,52,false}};
 }
 part("Короб руля",1,2040,92,425,5,3,true,8,121);
 part("Плоскость 1,4 м",1,1430,76,330,4,2,true,8,98);
 part("Киль Искателя",1,850,308,2600,5,1);
 part("Киль Модуля",1,750,204,2250,5,1);
 part("Кольцо винта 1,1 м",0,1110,1110,260,22,3,true);
 part("Кольцо винта 580",0,580,580,160,17,2,true);
 part("Вал 74",0,74,74,790,5,1,true);
 // 103..109. Observation ports and a cabin with an opening.
 part("Смотровой конус",7,1440,1440,950,10,3,true);
 part("Линза кабины",0,680,680,138,20,4,true);
 part("Оправа кабины",0,808,808,170,54,2,true);
 part("Рубка с проёмом",1,680,640,1040,7,3,true);
 list.back().ops={{1,0,0,74,-54,900,272,624,true}};
 part("Лыжа посадочная",1,94,83,2270,6,2,true);
 part("Перо киля",2,362,105,647,10,3);
 part("Призма 750",7,750,750,620,7,3,true);
 // 110..118. Modules for a scratch-built rolling chassis.
 part("Платформа Луч",1,1080,110,2950,5,2,true);
 part("Распорка 2,3 м",1,2300,105,130,5,2,true);
 part("Кронштейн стойки",1,210,120,178,6,2);
 list.back().ops={{0,0,0,12,0,76,76,260,true}};
 part("Защита оси",2,1120,120,240,6,2);
 part("Стойка турист",0,115,115,524,7,2,true,3,118);
 part("Понижающая пара",3,242,242,210,10,1,true,2,185);
 part("Подножка",6,244,64,1140,6,2,false,0,100,10);
 part("Трапециевидный нос",7,1080,1080,960,6,3,true);
 part("Дуга багажника",4,66,66,490,4,2,true);
 part("Нижняя защита",1,880,42,1970,5,1);
 // Read the same text that the player edits. Retain the compact spelling
 // when it describes all parameters exactly, including defaults.
 for(auto& spec:list){
  ForgeSpec parsed;Str error;
  if(Forge::decode(Forge::compact(spec),parsed,error)&&spec==parsed)spec=std::move(parsed);
 }
 // The kit lesson is itself the source of the two-cell installation.
 const Str lesson=R"kpl(# Выберите корпус «Модуль 4,1 м» в каркасе.
part "Секция 400 л" {
  let halfGap = 1200
  let rate = 72
  material aluminum
  geometry {
    block(width: 730, height: 490, length: 1220,
          hollow: true, wall: 4)
  }
  # Литры и расход одного насоса в л/с.
  module ballast litres 400 pump rate
  # По оси Z баки встанут в носу и на корме.
  place(count: 2, axis: Z, step: halfGap * 2,
        x: 0, y: -910, z: 0)
})kpl";
 ForgeSpec parsed;Str error;
 if(!Forge::decode(lesson,parsed,error))throw runtime_error(error);
 check(parsed==list[92],"lesson and cell differ");list[92]=parsed;
 // Edit the actual author text. All three examples are installed on Nerpa.
 auto lessonPart=[&](const Str& text){
  ForgeSpec s;Str why;
  if(!Forge::decode(text,s,why))throw runtime_error(why);
  check(s.source==text,"lost lesson text");
  list.push_back(std::move(s));
 };
 lessonPart(R"kpl(part "Корпус Нерпы" {
  # Диаметр задаёт сразу ширину и высоту в мм.
  let diameter = 1460
  let lengthMm = 4700
  let wallMm = 16
  material aluminum
  geometry {
    cylinder(width: diameter, height: diameter,
             length: lengthMm, hollow: true, wall: wallMm)
  }
  # Толще стенка — тяжелее лодка.
  module hull
})kpl");
 lessonPart(R"kpl(part "Бак Нерпы" {
  # Один бак. На лодке два независимых насоса.
  let widthMm = 860
  let lengthMm = 1600
  let volume = 750
  let rate = 140
  material aluminum
  geometry {
    block(width: widthMm, height: 590, length: lengthMm,
          hollow: true, wall: 5)
  }
  # Объём в литрах и расход насоса в л/с.
  module ballast litres volume pump rate
})kpl");
 lessonPart(R"kpl(part "Руль Нерпы" {
  # Полный размах равен двум консолям.
  let halfSpan = 1260
  let chord = 480
  let gain = 145
  material polymer
  geometry {
    block(width: 2 * halfSpan, height: 82,
          length: chord, hollow: true, wall: 5)
  }
  module plane tune gain
})kpl");
 return list;
}
static const vector<Str> fleetNames={
 "Наутилус · V12","Сапфир · два корпуса","Кит · B16",
 "Оса · карт B2","Песчаный краб · 6×6","Феникс · два V8","Акула · драгстер V16",
 "Иней · купе B6","Геккон · ралли I5","Скат · крылья V12","Базальт · тягач I6",
 "Горизонт · прототип B16","Смерч · багги V10","Гелиос · V16",
 "Искатель · V8","Модуль · каркас","Бобр · амфибия","Луч · шасси I4","Модуль · готовый","Нерпа · параметры"
};
static Plan vehicle(int i,const vector<ForgeSpec>& all){
 Plan p;const auto I=Q::getIdentity();
 auto add=[&](int index,V pos,int paint,Q q=Q::getIdentity()){
  auto part=make(all.at(index));check(part.forged(),"invalid recipe "+num(index));
  part.p=pos;part.q=q;part.paint=paint;part.id=p.next++;p.parts.push_back(std::move(part));
 };
 auto stock=[&](int preset,int engine){
  p.preset(preset);p.zone=1;
  check(Forge::replaceEngine(p,all.at(engine)),"missing combustion engine "+fleetNames[i]);
 };
 // The first three use individually placed chassis rails, axles and modules.
 auto skeleton=[&](float floor,int color,float spread,float axle,int kind,int axes){
  p.preset(4);p.zone=1;
  add(18,{0,floor,0},color);
  for(int j=0;j<axes;j++){
   float z=axle*(2.f*j/(axes-1)-1);
   add(axes==3?43:20,{0,floor,z},6);
   for(int side:{-1,1}){
    p.add(kind,{spread*side,defs[kind].size.y()*.5f,z},color);
    p.parts.back().mode=j?1:4;
   }
  }
  p.add(Seat,{0,floor+.54f,.05},6);
  p.add(Dash,{0,floor+.52f,-.41},6,0,I,{.58,.65,.7});
  p.add(Tank,{0,floor+.21f,-.95},6,0,I,{.62,.62,.65});
 };
 if(i<3){
  p.preset(4);p.zone=8;
  const float y=1.18f,l=all[58+i].length*.0005f,r=all[58+i].width*.0005f;
  bool twin=i==1;int color=twin?3:i==2?7:1;
  for(float x:twin?vector<float>{-.95f,.95f}:vector<float>{0}){
   add(58+i,{x,y,0},color);
   add(61+i,{x,y,-l-all[61+i].length*.0005f},color,Q(Y,PI));
   add(61+i,{x,y,l+all[61+i].length*.0005f},6);
   float stem=l+all[61+i].length*.001f;
   add(67+i,{x,y,stem+.07f},1);add(80,{x,y,stem+.09f},6);
   add(64+i,{x,y,0},6);
   if(i==2)add(66,{x,y+.32f,0},6);
   for(float sign:{-1.f,1.f}){
    if(i==0)add(75,{x,y,sign*1.72f},6);
    for(float z:{-.91f,-.21f,.49f})add(74,{x+sign*r,y+.04f,z},6,Q(Y,PI/2));
   }
  }
  if(twin)add(76,{0,y+.34f,0},5);
  float top=y+(twin?.45f:r);
  add(i==2?77:71,{0,top+(i==2?.43f:.28f),-.15f},color);
  add(78,{0,top+.88f,.20f},6,Q(X,-PI/2));
  add(79,{0,top+1.4f,.12f},0);
  add(73,{0,top+.14f,l-.61f},color);
  for(float sign:{-1.f,1.f})add(79,{sign*.34f,y,-l-all[61+i].length*.001f},5,Q(Y,PI));
  add(70,{0,y,l-.32f},6);add(81,{0,y,-l+.21f},color);
  add(i==0?55:twin?53:56,{0,y,.76f},6);
  add(82+i,{0,y-(twin?.31f:.45f),0},6);
  p.add(Seat,{0,top-.10f,-.16f},6);
  p.add(TankXL,{0,y,-.87f},6);
  check(Forge::configureWater(p),"no sealed hull");
  return p;
 }
 if(i==18){
  auto kit=vehicle(15,all);
  auto sample=make(all[92]);
  auto anchor=kit.parts.front().id;
  auto row=Forge::layout(kit,anchor,sample);
  check(row.ready(),"cannot install pair: "+row.error);
  check(Forge::installRow(kit,anchor,sample),"cannot install two KPL ballast cells");
  check(Forge::configureWater(kit)&&kit.watercraft.ballast==800,"template ballast");
  return kit;
 }
 if(i==14||i==15||i==19){
  const bool kit=i==15,nerpa=i==19;
  p.preset(4);p.zone=8;
  const int paint=kit?7:nerpa?0:2;const float y=1.16f,l=kit?2.05f:2.35f;
  add(kit?89:nerpa?120:88,{0,y,0},paint);
  add(kit?99:98,{0,y-(kit?.33f:.45f),0},6);
  add(kit?86:87,{0,y,kit?.61f:.85f},6);
  add(kit?95:94,{0,y-.20f,l+.39f},1);add(kit?101:100,{0,y-.20f,l+.39f},6);
  add(102,{0,y-.20f,l+.09f},6);
  add(kit?97:nerpa?122:96,{0,y,l-.39f},6);
  add(nerpa?122:96,{0,y,-l+.34f},paint);
  if(!kit){
   for(int sign:{-1,1}){
    add(nerpa?121:91,{0,y,sign*1.2f},6);
    if(nerpa){
     add(75,{0,y,sign*1.58f},5);
     add(74,{sign*.714f,y,.85f},6,Q(Y,PI/2));
     add(74,{sign*.714f,y,-.85f},6,Q(Y,PI/2));
    }
    add(107,{sign*.53f,y-.71f,0},6);
    add(79,{sign*.56f,y-.13f,-l-.16f},1,Q(Y,PI));
    add(108,{sign*.44f,y+.55f,l-.31f},paint,Q(Z,sign*1.03f));
   }
   add(103,{0,y,-l-.475f},paint,Q(Y,PI));
   add(104,{0,y,-l-1.01f},3);add(105,{0,y,-l-1.f},6);
   add(106,{0,y+.97f,-.08f},paint);
   if(nerpa){
    add(78,{0,y+1.71f,.15f},6,Q(X,-PI/2));
    add(79,{0,y+2.18f,.06f},1,Q(Y,PI));
   }
  }else{
   add(104,{0,y,-l-.07f},3);add(105,{0,y,-l-.07f},6);
   for(float sign:{-1.f,1.f})add(107,{sign*.33f,y-.54f,0},6);
  }
  p.add(Seat,{0,y+(kit?.25f:.67f),-.24f},6);
  p.add(Tank,{0,y,-.87f},6);
  check(Forge::configureWater(p),"no sealed hull");
  return p;
 }
 if(i==16){
  // The pontoons carry the axle bridges. Neither road grip nor propulsion
  // is faked by switching the chassis when it is lowered into the pool.
  p.preset(4);p.zone=1;
  for(float sign:{-1.f,1.f}){
   float x=sign*.83f;
   add(90,{x,.87f,0},2);add(109,{x,.87f,-2.11f},2,Q(Y,PI));
   add(95,{x,.71f,1.98f},1);add(101,{x,.71f,1.98f},6);
   add(116,{x,1.28f,0},6);
   for(float z:{-1.15f,1.15f}){
    p.add(DesertWheel,{sign*1.48f,defs[DesertWheel].size.y()*.5f,z},6);
    p.parts.back().mode=z<0?4:1;
    add(114,{sign*1.19f,.86f,z},1,Q(X,PI/2));
   }
   add(111,{0,1.12f,sign*1.15f},6);
  }
  add(119,{0,.52f,0},6);
  add(110,{0,1.21f,0},2);add(115,{0,.93f,.62f},6);add(86,{0,1.46f,1.07f},6);
  add(25,{0,1.85f,-.55f},6,Q(X,-.2f));add(27,{0,1.39f,-1.23f},1);
  p.add(Seat,{0,1.72f,.08f},1);p.add(Tank,{0,1.41f,-.88f},6);
  check(Forge::configureWater(p),"missing pontoons");
  return p;
 }
 if(i==17){
  p.preset(4);p.zone=1;
  add(110,{0,.55f,0},3);
  for(float side:{-1.f,1.f}){
   add(111,{0,.52f,side*1.08f},6);
   for(float z:{-1.08f,1.08f}){
    p.add(Slick,{side*1.18f,defs[Slick].size.y()*.5f,z},1);
    p.parts.back().mode=z<0?4:1;
    add(112,{side*.91f,.64f,z},3);
    add(114,{side*.91f,.68f,z},6,Q(X,PI/2));
   }
  }
  add(85,{0,.95f,1.03f},1);add(115,{0,.73f,.57f},6);add(113,{0,.57f,-1.36f},3);
  p.add(Seat,{0,1.f,.03f},6);p.add(Tank,{0,.78f,-.86f},6);
  return p;
 }
 i-=3;
 if(i==0){
  skeleton(.38f,1,.92f,1.04f,Kart,2);
  add(1,{0,.70,1.02},0);add(50,{0,.53,1.05},6);add(30,{0,.59,.56},6);
  add(22,{0,.66,-1.69},1,Q(Y,PI));add(25,{0,1.06,-.45},6,Q(X,-.23f));
  for(float x:{-.53f,.53f}){add(33,{x,.58,1},6,Q(X,PI/2));add(28,{x,.57,.53},0);}
 }
 if(i==1){
  skeleton(.77f,2,1.37f,1.46f,DesertWheel,3);
  add(6,{0,1.16,1.05},0);add(51,{0,.93,.62},1);add(32,{0,1,.5},6);
  for(float s:{-1.f,1.f}){
   add(19,{s*.73f,.80,0},2);add(42,{s*.82f,1.12,0},1);
   add(22,{s*.82f,1.12,-2.015},2,Q(Y,PI));add(35,{s*.95f,.95,0},6,Q(X,PI/2));
   add(24,{s*.47f,1.75,0},2,Q(Z,PI/2));add(40,{s*.81f,1.46,-1.17},6);
  }
  add(45,{0,1.91,.12},2);add(27,{0,1.25,-1.02},6,Q(X,PI/2));
 }
 if(i==2){
  skeleton(.56f,0,1.22f,1.23f,Slick,2);
  for(float s:{-1.f,1.f}){
   add(19,{s*.515f,.59,0},0);add(9,{s*.46f,1,1.05},1);
   add(29,{s*.46f,1,1.65},6);add(23,{s*.46f,1,2.24},0,Q(Y,PI));
   add(21,{s*.68f,1.15,1.13},0,s>0?I:Q(Y,PI));add(33,{s*.76f,.72,-1.20},5,Q(X,PI/2));
  }
  add(31,{0,.77,.48},6);add(26,{0,.91,-1.12},6);add(39,{0,.41,-1.57},0,Q(Z,PI));
 }
 if(i==3){
  stock(26,16);add(31,{0,.73,-.22},0);add(26,{0,1.31,-.97},1);
  for(float s:{-1.f,1.f}){add(28,{s*.62f,1.19,-1.26},6,Q(X,PI/2));add(41,{s*.45f,1.37,-.98},4,Q(X,PI/2));}
  add(37,{0,1.31,1.7},4,Q(Z,PI));
 }
 if(i==4){
  stock(34,7);add(31,{0,.49,-.80},6);add(27,{0,.86,-1.54},3);add(39,{0,.31,-2.23},3,Q(Z,PI));
  for(float s:{-1.f,1.f}){add(33,{s*.66f,.5,1.28},3,Q(X,PI/2));add(29,{s*.49f,.52,2.13},3);}
 }
 if(i==5){
  stock(22,5);add(30,{0,.87,.55},1);add(45,{0,1.89,.12},0);add(44,{0,1.04,-1.49},2);
  for(float s:{-1.f,1.f}){add(34,{s*.96f,.86,1.3},0,Q(X,PI/2));add(41,{s*.74f,1.47,1.33},2,Q(X,-PI/2));}
 }
 if(i==6){
  stock(0,14);add(31,{0,.86,.75},6);add(38,{0,2.1,0},3);
  for(float s:{-1.f,1.f}){add(36,{s*2.52f,1.98,.02},5,Q(Y,-.16f*s));add(22,{s*1.49f,2.02,-.26},3,Q(Y,PI));}
  add(25,{0,1.70,-.51},3);add(27,{0,1.49,1.2},6);
 }
 if(i==7){
  stock(36,8);add(32,{0,1.59,-.76},1);add(43,{0,1.42,-3.04},1);
  for(float s:{-1.f,1.f}){add(47,{s*.99f,3.47,-.77},6,Q(X,-PI/2));add(46,{s*.82f,2.95,-3.37},1);add(35,{s*1.15f,1.44,2.3},4,Q(X,PI/2));}
 }
 if(i==8){
  stock(24,17);erase_if(p.parts,[](const Part& a){return a.k==VelaTail;});
  add(31,{0,.55,.72},1);add(36,{0,1.13,1.77},7,Q(Z,PI));
  for(float s:{-1.f,1.f}){add(21,{s*.72f,.87,1.58},7,s>0?I:Q(Y,PI));add(29,{s*.48f,.65,2.02},0);}
 }
 if(i==9){
  stock(10,12);add(31,{0,.89,.77},6);add(45,{0,2.28,-.04},7);add(26,{0,1.28,-1.34},6);
  for(float s:{-1.f,1.f}){add(24,{s*.89f,1.5,.04},0,Q(Z,s*PI/2));add(34,{s*.87f,.88,-1.23},1,Q(X,PI/2));}
 }
 if(i==10){
  stock(36,57);add(31,{0,1.58,-.59},1);
  add(27,{0,2.4,-3.38},1,Q(X,PI/2));
  for(float side:{-1.f,1.f}){
   add(29,{side*.89f,3.8f,-.81f},0,Q(X,PI/2));
   add(47,{side*.89f,2.85f,-.81f},6,Q(X,PI/2));
   add(46,{side*.67f,3.09f,-3.38f},1);
  }
  add(38,{0,2.47f,1.22f},0,Q(Z,PI));
 }
 return p;
}
static void writeFleet(const fs::path& out){
 check(fs::create_directories(out),"choose a new collection directory");
 fs::create_directory(out/"parts");fs::create_directory(out/"vehicles");
 auto all=recipes();
 ofstream index(out/"parts.tsv");
 index<<"Файл\tНазвание\tМасса, кг\tОбъём, л\tМощность, кВт\tМомент, Н·м\n";
 for(int i=0;i<int(all.size());++i){
  auto& r=all[i];Str error;auto path=Forge::recipe(i);
  if(!Forge::write(out/path,r,error))throw runtime_error(r.name+": "+error);
  auto p=make(r);check(p.forged(),"invalid geometry "+r.name);
  index<<path.generic_string()<<"\t"<<r.name<<"\t"<<str(p.mass(),3);
  if(r.module==1){
   auto st=Forge::engine(r);
   index<<"\t"<<str(st.liters,3)<<"\t"<<motor(p)->kw<<"\t"<<str(st.nm,1);
  }
  index<<"\n";
 }
 ofstream names(out/"vehicles.txt");
 ofstream report(out/"vehicles.tsv");
 report<<"Файл\tНазвание\tДеталей\tМасса, кг\tМощность, кВт\tРецепты KPF\n";
 for(int i=0;i<int(fleetNames.size());++i){
  auto p=vehicle(i,all);auto file=Forge::vehiclePath(i);
  check(p.save((out/file).string()),"failed save "+fleetNames[i]);
  names<<fleetNames[i]<<"\n";
  report<<file.generic_string()<<"\t"<<fleetNames[i]<<"\t"<<p.parts.size()<<"\t"<<str(p.mass(),2)<<"\t"<<p.power()<<"\t";
  for(auto& part:p.parts)if(part.forged())report<<part.forge.name<<" / ";
  report<<"\n";
 }
 check(names.good()&&report.good()&&index.good(),"collection write failed");
}
static void runFleet(bool fresh){
 auto all=recipes();
 if(!fresh){
  auto opened=Forge::catalog();
  check(opened==all,"recipe list differs from original");
  check(Forge::vehicles()==fleetNames,"vehicle list differs from original");
 }
 int enginesChecked=0;
 for(auto& s:all){
  auto p=make(s);
  check(p.forged()&&p.mass()>0&&p.forgeGeometry->hulls.size()>0,"recipe geometry "+s.name);
  if(s.module!=1)continue;
  Plan sample;sample.preset(0);
  check(Forge::replaceEngine(sample,s),"engine install");
  Simulation run(sample);
  check(run.power()==sample.power()&&run.power()>0&&run.transmission(0,1,.1f)>0,"no wheel torque "+s.name);
  run.litres=0;check(run.power()==0,"empty tank");
  ++enginesChecked;
 }
 cout<<all.size()<<" recipes, "<<enginesChecked<<" powered engines, "<<fleetNames.size()<<" vehicles"<<endl;
 for(int i=0;i<int(fleetNames.size());++i){
  auto expected=vehicle(i,all);Plan plan;
  if(fresh)plan=expected;
  else check(Forge::buildVehicle(i,plan),"failed to reopen "+fleetNames[i]);
  check(plan.parts.size()==expected.parts.size()&&abs(plan.mass()-expected.mass())<.05f&&
      expected.power()==plan.power()&&plan.power()>0,"vehicle round trip "+fleetNames[i]);
  Simulation run(plan);
  check(run.power()==plan.power(),"unexpected starting power "+fleetNames[i]);
  int count=0,custom=0;
  for(auto& part:plan.parts){
   auto old=expected.find(part.id);
   check(old&&old->k==part.k&&(part.p-old->p).length()<1.e-4f&&part.forge==old->forge,"recipe in plan "+fleetNames[i]);
   if(part.forged())++custom;
   if(auto m=motor(part)){
    check(part.forged(),"unexpected standard motor");++count;
    run.wear[part.id]=1;
    check(run.power()==plan.power()-m->kw,"engine damage "+part.forge.name);
    run.wear.erase(part.id);
   }
  }
  check(count==(i==5?2:1),"motor count");
  V start=run.origin();auto fuel=run.litres;
  if(i==15){
   check(plan.watercraft.ballast==0,"empty kit");
   auto sample=make(fresh?all[92]:Forge::catalog().at(92));
   auto anchor=plan.parts.front().id;
   check(Forge::installRow(plan,anchor,sample)&&Forge::configureWater(plan),"finish kit using saved recipe");
   auto built=vehicle(18,all);
   check(abs(plan.mass()-built.mass())<.05f&&plan.parts.size()==built.parts.size(),"kit state");
   for(auto& part:plan.parts){
    auto old=built.find(part.id);
    check(old&&(part.p-old->p).length()<.001f&&part.forge==old->forge,"kit geometry");
   }
   Controls forward;forward.gas=.5f;
   for(int k=0;k<200;++k)run.step(forward,1.f/120);
   cout<<"Модуль without tanks "<<run.propellerThrust<<" N, "<<start.z()-run.origin().z()<<" m"<<endl;
   check(run.propellerThrust>0&&start.z()-run.origin().z()>.4f,"floating kit");
   continue;
  }
  if(i==19){
   int examples=0;
   for(auto& part:plan.parts)if(part.forged()&&part.forge.name.find("Нерпы")!=Str::npos){
    check(part.forge.source.find("let ")!=Str::npos&&part.forge.source==expected.find(part.id)->forge.source,"parameter source lost");
    ++examples;
   }
   check(examples==5&&plan.watercraft.ballast==1500,"Nerpa equipment");
  }
  if(i<3||i==14||i==18||i==19){
   Controls dive;dive.down=1;
   auto advance=[&](Controls c,int n){for(int k=0;k<n;++k)run.step(c,1.f/120);};
   float dis=run.plan.watercraft.displacement;
   cout<<fleetNames[i]<<" mass "<<plan.mass()<<" kg / "<<dis*1000<<" displaced / "<<plan.watercraft.ballast<<" capacity"<<flush;
   advance({},240);float initial=run.waterDepth;
   advance(dive,720);advance({},65);float maxDepth=run.waterDepth;
   float beforePitch=(run.base().getBasis()*Z).y();
   Controls gas;gas.gas=.5f;gas.turn=.45f;gas.tilt=.55f;
   advance(gas,165);float thrust=run.propellerThrust,move=start.z()-run.origin().z();
   V axis=run.base().getBasis()*Z;
   Controls rise;rise.lift=1;advance(rise,720);advance({},420);
   cout<<" | "<<initial<<" -> "<<maxDepth<<" -> "<<run.waterDepth<<" m, forward "<<move<<" m / "<<thrust<<" N, yaw "<<axis.x()<<", pitch change "<<(axis.y()-beforePitch)<<", wet "<<run.immersion<<endl;
   check(run.marineHull&&maxDepth>initial+1.0f&&run.waterDepth<maxDepth-.8f&&thrust>0&&move>.3f&&abs(axis.x())>.02f&&axis.y()<beforePitch-.02f&&run.litres<fuel,"dive and resurface "+fleetNames[i]);
   continue;
  }
  if(i==16){
   Controls gas;gas.gas=.58f;gas.turn=.5f;
   for(int j=0;j<390;++j)run.step(j<240?Controls{}:gas,1.f/120);
   float thrust=run.propellerThrust,move=start.z()-run.origin().z();
   V axis=run.base().getBasis()*Z;
   cout<<"Бобр afloat "<<run.immersion<<" wet, "<<thrust<<" N, "<<move<<" m, yaw "<<axis.x()<<endl;
   check(thrust>0&&move>.3f&&abs(axis.x())>.02f&&run.immersion>.05f&&run.immersion<1,"amphibious pilot");
   V pad=spawnPoint(1);
   Simulation road(plan,false,nullptr,pos(),0,&pad);
   auto from=road.origin();
   for(int j=0;j<360;++j)road.step(gas,1.f/120);
   cout<<"Бобр land "<<(road.origin()-from).length()<<" m, yaw "<<(road.base().getBasis()*Z).x()<<endl;
   check((road.origin()-from).length()>2.f&&abs((road.base().getBasis()*Z).x())>.04f&&road.litres<fuel,"amphibious road");
   continue;
  }
  Controls drive;drive.gas=1;float lift=0;
  for(int step=0;step<360;++step){
   run.step(drive,1.f/120);lift=max(lift,abs(run.aeroLift));
  }
  auto metres=start.z()-run.origin().z();
  cout<<Forge::code(i)<<" "<<fleetNames[i]<<" | "<<custom<<" KPF | "<<plan.power()<<" kW | "<<str(plan.mass())<<" kg | "<<str(run.speed*3.6f)<<" km/h | "<<str(metres)<<" m | "<<str(fuel-run.litres,4)<<" L | "<<str(lift)<<" N"<<endl;
  check(isfinite(metres)&&metres>1&&run.speed>0&&run.litres<fuel,"failed 3 s acceleration "+fleetNames[i]);
  if(i==9)check(lift>50,"KPF wing force missing");
 }
}
int main(int argc,char** argv){
 try{
  if(argc==3&&Str(argv[1])=="--write")writeFleet(argv[2]);
  else if(argc==1)runFleet(false);
  else if(argc==2&&Str(argv[1])=="--direct")runFleet(true);
  else return 2;
 }catch(const exception& e){cerr<<e.what()<<endl;return 1;}
}
