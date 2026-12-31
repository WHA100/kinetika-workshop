#pragma once
#include "base.hpp"
#include "forge_spec.hpp"
const int paints[]={0xff5414,0xffbc22,0x1ac4ae,0x3886ff,0xd73142,0xe3e6e5,0x363b45,0x914adc};
enum K {Frame,Tire,Seat,Engine,Electric,Battery,Tank,Cage,Hood,Panel,Bumper,Dash,Lights,Beam,Plate,Block,Anchor,Rotor,Hinge,Ram,Fan,Fork,Spring,Cone,Rocket,Jet,BoostTank,Wing,Stabilizer,Spoiler,Fin,Lift,Gyro,Airbrake,Skid,Nose,Crumple,Guard,Armor,Fender,Roof,TailLamp,Cargo,Truss,Strut,Ballast,Drum,Thruster,Trail,Slick,Honeycomb,Pusher,V8,Twin,LongWing,HeavyLift,Sand,Kart,Duct,MicroJet,Canard,Flaps,RaceFrame,Splitter,TankXL,PackXL,Tubes,Channel,Bracket,Beacon,Crate,Rack,TruckFrame,TruckCab,Diesel,TruckTire,RailWheel,Hitch,Drawbar,Deck,Freight,Cistern,Tipper,Stack,Bell,Stage,Cap,Outrigger,Cushion,Bogie,SideRail,Mudguards,VaneFin,Mono,VelaNose,VelaTail,VelaDoors,VelaGlass,Forged,DesertFrame,DesertCage,DesertPanels,LongTravel,DesertWheel,DesertRear,V12,Turbo4,Flux,Blower,IonFrame,IonWing,IonTail,RodFrame,RodCab,RodGrille,DragWheel,Swift,Skylance,SweepL,SweepR,Kite,TailBoom,Condor,MainRotor,TailRotor,Bastion,Treads,Citadel,Bore,DriftFrame,Scoop,DriftRear,DriftDoors,SedanGlass,CoupeGlass,WagonGlass,Parcel,Transit,GeneratedBeam,GeneratedSheet,GeneratedBlock,GeneratedRod,GeneratedTriangle,GeneratedTube,GeneratedComposite,Count};
struct Def {const char* file;const char* name;V size;float kg;int tab;const char* tip;};
const Def defs[]={
 {"frame","Рама",{1.62,.23,3.65},162,0,"Основа шасси"},
 {"tire","Колесо",{.54,.974,.974},27,0,"Независимая подвеска"},
 {"seat","Кресло",{.64,.94,.68},18,0,"Вход в кабину по E"},
 {"engine","ДВС V6",{.76,.68,1.02},168,1,"250 кВт   /   нужен бак"},
 {"electric","Электромотор",{1.08,.7,.63},72,1,"185 кВт   /   нужна АКБ"},
 {"battery","Аккумулятор",{1.2,.42,.70},96,1,"18 кВт·ч"},
 {"tank","Топливный бак",{1.04,.56,.54},39,1,"35 л бензина"},
 {"cage","Каркас",{1.52,1.39,2.1},37,0,"Защита кабины"},
 {"hood","Капот",{1.49,.44,1.13},19,0,"Фары и решётка"},
 {"panel","Борт",{.115,.49,1.71},9,0,"Боковая защита"},
 {"bumper","Бампер",{1.81,.23,.29},21,0,"Принимает удары"},
 {"dash","Руль и приборы",{1.33,.4,.35},11,0,"Панель водителя"},
 {"lightbar","Блок фар",{1.25,.15,.18},4,0,"18 светодиодов"},
 {"beam","Балка",{.21,.21,1.96},20,2,"Длина 1,96 м"},
 {"plate","Платформа",{.98,.12,.98},24,2,"Плоский настил"},
 {"block","Блок",{.5,.5,.5},44,2,"Противовес"},
 {"anchor","Фундамент",{1.33,.29,1.33},230,2,"Фиксирует базу"},
 {"rotor","Ротор",{.72,.38,.72},48,2,"J / L    Вращение"},
 {"hinge","Шарнир",{.61,.51,.51},33,2,"I / K    Наклон"},
 {"ram","Цилиндр",{.36,.93,.36},45,2,"U / O    Ход 1,4 м"},
 {"fan","Вентилятор",{1.15,.37,1.15},19,1,"F    Тяга 2,8 кН"},
 {"fork","Вилы",{1.2,.70,1.38},34,2,"Для захвата грузов"},
 {"spring","Амортизатор",{.27,.65,.27},6,0,"Повышает жёсткость"},
 {"cone","Конус",{.53,.78,.53},3,2,"Маркер"},
 {"rocket","Ускоритель",{.56,.56,1.58},44,3,"Shift   /   8,5 кН   /   12 с"},
 {"jet","Турбина",{.74,.74,1.58},61,3,"W   /   5,6 кН   /   нужен бак"},
 {"boosttank","Запас тяги",{1,.55,.46},22,3,"Ещё 20 с для ускорителя"},
 {"wing","Крыло",{3.30,.18,1.42},32,3,"Несущая площадь 4,69 м²"},
 {"stabilizer","Хвостовое крыло",{2.92,.1,.61},15,3,"Тангаж   /   вверх и вниз"},
 {"spoiler","Антикрыло",{1.91,.25,.42},9,0,"Прижимная сила на скорости"},
 {"fin","Киль",{.21,.98,1.29},13,3,"Курсовая устойчивость"},
 {"lift","Подъёмный винт",{1.61,.46,1.61},29,3,"F   /   3,8 кН   /   нужен мотор"},
 {"gyro","Гироскоп",{.44,.26,.42},8,3,"V   /   стабилизация и висение"},
 {"airbrake","Аэротормоз",{1.24,.15,.7},13,3,"Пробел   /   тормоз в воздухе"},
 {"skid","Лыжа",{.294,.32,2.72},18,0,"Малое трение о землю"},
 {"nose","Обтекатель",{1.46,.47,1.42},21,4,"Снижает сопротивление"},
 {"crumple","Краш-бокс",{1.52,.41,.61},27,4,"Сминаемый блок"},
 {"guard","Кенгурятник",{1.92,.61,.31},28,4,"Защита передка"},
 {"armor","Бронеплита",{1.21,.12,.83},72,4,"Повышенная жёсткость"},
 {"fender","Крыло колеса",{.524,.5,1.44},6,4,"Защита колеса"},
 {"roof","Крыша",{1.68,.17,1.32},18,4,"Защита сверху"},
 {"taillamp","Стоп-сигналы",{1.59,.18,.21},5,4,"Загораются при торможении"},
 {"cargo","Кузов",{1.51,.61,1.51},64,4,"Грузовая платформа"},
 {"truss","Ферма",{.42,.42,3.8},34,2,"Пролёт 3,8 м"},
 {"strut","Тяга",{.206,.206,1.81},9,2,"Лёгкая распорка"},
 {"ballast","Балласт",{.81,.44,.54},145,2,"Смещает центр масс"},
 {"drum","Бочка",{.68,.86,.68},54,2,"Деформируемая ёмкость"},
 {"thruster","МикроРД",{.45,.78,.45},12,3,"F   /   2,1 кН   /   нужна АКБ"},
 {"trail","Шина 4×4",{.59,1.12,1.12},34,0,"Колесо для грунта и кочек"},
 {"slick","Слик",{.65,.974,.974},24,0,"Колесо для сухого асфальта"},
 {"honeycomb","Соты",{1.51,.445,.64},15,4,"Алюминиевый поглотитель"},
 {"pusher","Электровинт",{1.48,1.48,.44},28,3,"W   /   3,2 кН   /   нужна АКБ"},
 {"v8","ДВС V8",{1.14,.76,1.20},212,1,"460 кВт   /   нужен бак"},
 {"twin","Двойной ЭД",{1.22,.75,.91},119,1,"380 кВт   /   нужна АКБ"},
 {"longwing","Крыло XL",{4.6,.6,1.38},41,3,"Площадь 6,35 м²"},
 {"heavylift","Винт XL",{2.17,.47,2.17},48,3,"F   /   5,8 кН   /   нужен мотор"},
 {"sand","Песчаная шина",{.71,1.16,1.16},39,0,"Широкий грунтозацеп"},
 {"kart","Картинговая",{.414,.676,.676},11,0,"Компактное колесо для асфальта"},
 {"duct","Импеллер",{1.3,1.3,.47},36,3,"W   /   4,1 кН   /   нужна АКБ"},
 {"microjet","Микротурбина",{.5,.5,1.12},25,3,"W   /   2,7 кН   /   нужен бак"},
 {"canard","Переднее крыло",{2.24,.11,.5},11,3,"Тангаж   /   ставьте спереди"},
 {"flaps","Закрылок",{1.45,.1,.45},6,3,"Q   /   подъём и сопротивление"},
 {"raceframe","Спортрама",{1.63,.24,3.65},94,0,"Облегчённая рама"},
 {"splitter","Сплиттер",{1.98,.42,.55},8,0,"Прижим передней оси"},
 {"tankxl","Бак XL",{1.35,.67,1.15},75,1,"70 л бензина"},
 {"packxl","Батарея XL",{1.32,.62,1.04},171,1,"36 кВт·ч"},
 {"tubes","Демпфер",{1.52,.41,.62},34,4,"Трубчатый поглотитель удара"},
 {"channel","Швеллер",{.30,.18,2.40},17,2,"Открытый профиль 2,4 м"},
 {"bracket","Уголок",{.5,.52,.52},7,2,"Крепёж под прямым углом"},
 {"beacon","Маячок",{.38,.29,.38},2,4,"Проблесковый свет на полигоне"},
 {"crate","Контейнер",{1.18,.69,.85},58,4,"Сминаемый груз 58 кг"},
 {"rack","Багажник",{1.46,.25,1.56},15,4,"Корзина на крышу"},
 {"truckframe","Рама XL",{1.64,.42,6.6},1060,0,"Лонжероны длиной 6,6 м"},
 {"truckcab","Кабина",{2.54,2.77,2.35},655,0,"Для водителя добавьте кресло"},
 {"diesel","Турбодизель",{1.38,1.14,1.75},972,1,"830 кВт   /   нужен бак"},
 {"trucktire","Шина XL",{.62,1.25,1.25},106,0,"Грузовое колесо"},
 {"railwheel","ЖД-колесо",{.39,.96,.96},156,0,"Колея 1,52 м   /   путь 7"},
 {"hitch","Седло",{.87,.36,.83},108,2,"Поворот полуприцепа"},
 {"drawbar","Сцепка",{.64,.396,1.86},89,2,"Соединяет два вагона"},
 {"deck","Платформа XL",{2.6,.46,7.36},1060,2,"Основа прицепа и вагона"},
 {"freight","Контейнер XL",{2.44,2.49,6.68},1840,4,"Гофрированный грузовой модуль"},
 {"cistern","Цистерна",{2.42,2.51,5.97},2430,4,"Перевозка тяжёлых грузов"},
 {"tipper","Самосвал",{2.73,1.47,4.22},1040,4,"Кузов с открытым задним бортом"},
 {"stack","Выхлоп XL",{.36,2.65,.36},24,4,"Вертикальная труба"},
 {"bell","РД-36",{1.21,1.23,1.21},213,3,"Shift   /   вверх   /   36 кН"},
 {"stage","Бак РД",{1.68,3.22,1.68},521,3,"Ещё 24 с для одного РД-36"},
 {"cap","Конус РД",{1.66,2.02,1.66},91,3,"Головной обтекатель"},
 {"outrigger","Опора РД",{1.24,2.19,.57},35,3,"Опора для посадки"},
 {"cushion","Эластоблок",{1.74,.81,1.08},132,4,"Мягкое тело   /   72 узла"},
 {"bogie","Рама тележки",{2.32,.56,2.21},218,0,"Пара осей с базой 1,38 м"},
 {"siderail","Боковой отбойник",{2.45,.62,2.85},67,4,"Защита бортов прицепа"},
 {"mudguards","Брызговики XL",{2.84,.89,2.92},28,4,"Для пары задних осей"},
 {"vanefin","Лопасть РД",{.18,1.69,1.14},12,3,"Стабилизирует носитель"},
 {"monocoque","Монокок",{1.99,.23,4.52},184,0,"Низкое шасси суперкара"},
 {"velanose","Нос Vela",{2.07,.72,1.64},41,4,"Капот с арками и оптикой"},
 {"velatail","Корма Vela",{2.07,.78,1.70},53,4,"Задний диффузор и фонари"},
 {"veladoors","Пороги Vela",{2.02,.68,1.86},43,4,"Воздухозаборники и двери"},
 {"velaglass","Купол Vela",{1.82,.58,2.63},47,4,"Панорамное остекление"},
 {"forged","Ковка R21",{.424,.716,.716},18,0,"Низкий профиль для трека"},
 {"desertframe","Рама Baja",{1.72,.728,3.90},112,0,"Пространственная рама багги"},
 {"desertcage","Дуги Baja",{1.4,1.45,3.15},37,0,"Защитная клетка с оптикой"},
 {"desertpanels","Нос Baja",{1.47,.67,2.57},16,4,"Узкий нос и боковины"},
 {"longtravel","Рычаги Baja",{2.47,.88,.62},35,0,"Длинноходная подвеска"},
 {"desertwheel","Колесо Baja",{.59,1.12,1.12},31,0,"Грунтозацепы для бездорожья"},
 {"desertrear","Выпуск Baja",{1.26,.68,.89},21,4,"Двойной выпуск с радиатором"},
 {"v12","V12 GT",{1.09,.655,1.34},251,1,"670 кВт   /   9 200 об/мин"},
 {"turbo4","I4 Турбо",{.84,.76,.92},132,1,"355 кВт   /   турбонаддув"},
 {"flux","Flux 360",{.94,.45,.56},67,1,"360 кВт   /   нужна АКБ"},
 {"blower","V8 Компрессор",{1.21,1.15,1.24},283,1,"910 кВт   /   драг-рейсинг"},
 {"ionframe","Корпус Ion",{1.78,1.01,4.76},174,0,"Одноместный электроболид"},
 {"ionwing","Крыло Ion",{2.32,.32,.71},14,4,"Прижим передней оси"},
 {"iontail","Антикрыло Ion",{1.92,.86,.54},18,4,"Прижим задней оси"},
 {"rodframe","Рама хот-рода",{1.27,.39,4.21},181,0,"Рама и пороги драгстера"},
 {"rodcab","Кабина хот-рода",{1.52,1.21,2.01},212,4,"Низкая крыша и кузов купе"},
 {"rodgrille","Радиатор хот-рода",{1.31,.88,.34},29,4,"Решётка с хромированными фарами"},
 {"dragwheel","Драг-слик",{.695,1.12,1.12},34,0,"Широкая задняя шина"},
 {"swift","Фюзеляж Стриж",{1.26,1.46,6.6},163,3,"Винтовой самолёт"},
 {"skylance","Фюзеляж Пика",{2.48,1.56,8.6},297,3,"Реактивный самолёт"},
 {"sweep_l","Стрела Л",{3.7,.25,3.72},59,3,"Левая консоль крыла"},
 {"sweep_r","Стрела П",{3.7,.25,3.72},59,3,"Правая консоль крыла"},
 {"kite","Кабина Коршун",{1.96,1.86,4.14},204,3,"Лёгкий вертолёт"},
 {"tailboom","Хвостовая балка",{1.46,2.06,4.0},32,3,"Крепление рулевого винта"},
 {"condor","Корпус Кондор",{2.34,2.68,9.24},703,3,"Транспортный вертолёт"},
 {"rotor4","Несущий винт",{8.74,.68,8.74},82,3,"F / X    Коллективная тяга"},
 {"rotor_tail","Рулевой винт",{1.67,.218,1.67},2,3,"Разверните по оси X"},
 {"bastion","Бронекорпус",{3.42,1.16,5.9},2030,0,"Шасси танка"},
 {"treads","Гусеница",{.64,1,5.4},189,0,"Отдельный привод борта"},
 {"citadel","Башня",{2.62,1.04,3.42},735,4,"Крепится к ротору"},
 {"bore","Орудие",{.56,.56,3.89},156,4,"ЛКМ    Выстрел из кабины"},
 {"d_floor","Дрифт-шасси",{1.78,.212,4.36},228,0,"Большой выворот и ручник"},
 {"d_scoop","Капот RS",{2.08,.788,1.37},51,4,"Впуск, оптика и бампер"},
 {"d_boot","Багажник RS",{2.08,.724,1.41},58,4,"Фонари и четыре патрубка"},
 {"d_side","Двери RS",{2.31,.86,2.05},81,4,"Арки, пороги и зеркала"},
 {"d_glass0","Крыша RS",{1.92,.61,2.71},46,4,"Седан с боковыми стойками"},
 {"d_glass1","Крыша S8",{1.92,.61,2.71},32,4,"Короткое купе"},
 {"d_glass2","Крыша EV",{1.92,.61,2.71},59,4,"Удлинённый универсал"},
 {"parcel","Будка фургона",{2.38,2.17,4.13},412,4,"Грузовой отсек с дверями"},
 {"transit","Секция автобуса",{2.38,2.17,4.13},479,4,"Модуль салона с окнами"},
 {"","Балка",{.16f,.16f,1.20f},0,2,"Прямоугольное сечение"},
 {"","Лист",{.80f,.05f,.80f},0,2,"Сплошной лист"},
 {"","Блок",{.28f,.28f,.28f},0,2,"Сплошная заготовка"},
 {"","Стержень",{.16f,.16f,1.20f},0,2,"Сплошное округлое сечение"},
 {"","Треугольный профиль",{.24f,.24f,1.20f},0,2,"Сплошная треугольная призма"},
 {"","Прямоугольная труба",{.24f,.24f,1.20f},0,2,"Полое сечение со сквозным каналом"},
 {"","Составная деталь",{.20f,.20f,.40f},0,2,"Собственные форма и материал"}
};
static_assert(size(defs)==Count);
inline bool generatedPart(int kind){return kind>=GeneratedBeam&&kind<=GeneratedComposite;}
inline bool generatedSection(int kind){return kind==GeneratedRod||kind==GeneratedTriangle;}
inline constexpr int rodSides=24;
inline float sectionAreaFraction(int kind){
 if(kind==GeneratedRod)return rodSides*sinf(2.f*PI/rodSides)/8.f;
 return kind==GeneratedTriangle?.5f:1.f;
}
inline V sectionCentroid(int kind,V dim){return kind==GeneratedTriangle?V(0,-dim.y()/6.f,0):O;}
bool coupling(int k){return k==Hitch||k==Drawbar;}
bool joint(int k){return k==Rotor||k==Hinge||k==Ram||coupling(k);}
struct MaterialProfile {
 float density=7850,stiffness=1.56f,yield=.073f,friction=.7f;
 float thermal=45,electrical=1.e7f;
};
inline bool validMaterial(const MaterialProfile& m){
 return isfinite(m.density)&&m.density>=100&&m.density<=25000&&
 isfinite(m.stiffness)&&m.stiffness>=.02f&&m.stiffness<=5&&
 isfinite(m.yield)&&m.yield>=.005f&&m.yield<=.8f&&
 isfinite(m.friction)&&m.friction>=.05f&&m.friction<=2&&
 isfinite(m.thermal)&&m.thermal>=0&&m.thermal<=500&&
 isfinite(m.electrical)&&m.electrical>=0&&m.electrical<=1.e8f;
}
struct PartBox {V center=O,size=V(.20f,.20f,.40f);};

struct Part {
 int k=Frame,id=0,parent=0,paint=0;
 V p=O; Q q=Q::getIdentity();V scale=ONE;
 int mode=0;
 T local()const{return pos(p,q);}
 V baseSize()const{return k==GeneratedComposite&&(forged()||!boxes.empty())?boxBounds:defs[k].size;}
 V size()const{return baseSize()*scale;}
 V extent()const{return btMatrix3x3(q).absolute()*size()*.5f;}
 V massCenter()const{
  if(k==GeneratedComposite&&(forged()||!boxes.empty()))return local()*(boxCenter*scale);
  return generatedSection(k)?local()*sectionCentroid(k,size()):p;
 }
 int material=0; // 0 original, 1 steel, 2 aluminium, 3 rubber, 4 glass, 5 custom
 int materialKind()const{return generatedPart(k)&&!material?1:material;}
 float mass()const;
 bool detached=false;
 MaterialProfile custom;
 float tubeWall=.01f;
 static constexpr int maxBoxes=8;
 vector<PartBox> boxes;
 V boxBounds=O,boxCenter=O;
 float boxVolume=0;
 ForgeSpec forge;
 shared_ptr<const Forge::Geometry> forgeGeometry;
 bool forged()const{return k==GeneratedComposite&&bool(forgeGeometry);}
 bool setBoxes(vector<PartBox> next);
 bool validTubeWall()const{return isfinite(tubeWall)&&tubeWall>=.001f&&2.f*tubeWall<=min(size().x(),size().y())-.002f;}
 int group()const{return !detached&&joint(k)?id:parent;}
};
inline bool Part::setBoxes(vector<PartBox> next){
 if(k!=GeneratedComposite||next.empty()||next.size()>maxBoxes)return false;
 V lo=ONE*20.f,hi=-lo;
 for(const auto& box:next){
  if(!(box.center.length2()<=144.f))return false;
  for(int axis=0;axis<3;++axis)if(!(box.size[axis]>=.019999f&&box.size[axis]<=3.f))return false;
  lo.setMin(box.center-box.size*.5f);
  hi.setMax(box.center+box.size*.5f);
 }
 V bounds=hi-lo;
 if(bounds[bounds.maxAxis()]>6.f)return false;

 constexpr float touch=.00005f;
 array<unsigned,maxBoxes> neighbors{};
 for(size_t i=0;i<next.size();++i)for(size_t j=i+1;j<next.size();++j){
  V penetration=(next[i].size+next[j].size)*.5f-(next[i].center-next[j].center).absolute();
  if(penetration[penetration.minAxis()]>touch)return false;
  for(int axis=0;axis<3;++axis)if(abs(penetration[axis])<=touch
     &&penetration[(axis+1)%3]>touch&&penetration[(axis+2)%3]>touch){
   neighbors[i]|=1u<<j;
   neighbors[j]|=1u<<i;
  }
 }
 unsigned connected=1;
 for(size_t pass=1;pass<next.size();++pass)
  for(size_t i=0;i<next.size();++i)if(connected&(1u<<i))connected|=neighbors[i];
 if(connected!=((1u<<next.size())-1u))return false;

 float volume=0;
 V center=O,origin=(lo+hi)*.5f;
 for(auto& box:next){
  box.center-=origin;
  float fraction=box.size.x()*box.size.y()*box.size.z();
  volume+=fraction;
  center+=box.center*fraction;
 }
 boxes=std::move(next);boxBounds=bounds;boxCenter=center/volume;boxVolume=volume;
 return true;
}
inline bool isWheel(int k);
// Effective densities in kg/m^3. Original component masses describe assemblies
// with voids; changing material preserves their effective material volume.
inline float materialDensity(int m){
 constexpr float density[]={0,7850,2700,1100,2500};
 return m>=1&&m<=4?density[m]:0;
}
inline float originalDensity(int k){
 if(isWheel(k)&&k!=RailWheel)return 1100;
 if(k==VelaGlass||k==Lights)return 2500;
 if(k==Honeycomb||k==Crumple)return 2700;
 return 7850;
}
#include "forge.hpp"
inline float Part::mass()const{
 if(forged())return forgeGeometry->kg*scale.x()*scale.y()*scale.z();
 if(generatedPart(k)){
  V d=size();
  float density=material==5?custom.density:materialDensity(materialKind());
  if(k==GeneratedComposite&&!boxes.empty())return boxVolume*scale.x()*scale.y()*scale.z()*density;
  if(k==GeneratedTube){
   float t=tubeWall;
   return 2.f*t*(d.x()+d.y()-2.f*t)*d.z()*density;
  }
  return d.x()*d.y()*d.z()*density*sectionAreaFraction(k);
 }
 float ratio=material==5?custom.density/originalDensity(k):material?materialDensity(material)/originalDensity(k):1.f;
 return defs[k].kg*scale.x()*scale.y()*scale.z()*ratio;
}
const char* titles[]={"Рейд  /  V6","Электрокар","Манипулятор","Погрузчик","Новый проект","Ракетный спринт","Крылатый GT","Квадрокар","Краш-тест","Трофи 4×4","Кольцевой V8","Грузовой дрон","Тягач 6×6","Автопоезд","Самосвал 8×8","Товарный поезд","Ракета «Зенит»","Мягкий бампер","Ракета «Трио»","Турботягач","ЖД-платформа","Конвертоплан","Багги Baja I4","Автокран","Vela V12","Болид Ion E","Хот-род V8","Стриж  /  винтовой","Пика  /  реактивный","Коршун  /  вертолёт","Кондор  /  тандем","Рысь  /  лёгкий танк","Бастион  /  танк","Aster RS  /  дрифт","S8  /  дрифт V8","Volt  /  дрифт EV","Титан 6×6","Фургон Турбо","Электробус"};
const char* zones[]={"Автодром","Взлётная полоса","Краш-центр","Мегатрамплин","Бездорожье","Кольцевая","Железная дорога","Грузовой двор","Паркинг","Дрифт-парк"};
inline bool isWheel(int k){return k==Tire||k==Trail||k==Slick||k==Sand||k==Kart||k==TruckTire||k==RailWheel||k==Forged||k==DesertWheel||k==DragWheel;}
inline bool gasJet(int k){return k==Jet||k==MicroJet;}
inline bool eProp(int k){return k==Pusher||k==Duct;}
inline bool rotorLift(int k){return k==Lift||k==HeavyLift||k==Fan||k==MainRotor;}
inline bool wing(int k){return k==Wing||k==LongWing||k==SweepL||k==SweepR;}
inline bool rearMotor(int k){return k==Rocket||gasJet(k)||eProp(k);}
inline bool absorber(int k){return k==Crumple||k==Honeycomb||k==Tubes;}
inline bool booster(int k){return rearMotor(k)||rotorLift(k)||k==Thruster||k==Bell;}
inline float rating(int k){return k==MainRotor?15800:k==Bell?36000:k==HeavyLift?5800:k==Duct?4100:k==MicroJet?2700:k==Rocket?8500:k==Jet?5600:k==Pusher?3200:k==Lift?3800:k==Thruster?2100:k==Fan?2800:0;}
inline float gain(int mode){return mode==1?.5f:mode==2?1.5f:mode==3?-1.f:1.f;}
inline V thrustAxis(int k){return rearMotor(k)?-Z:Y;}
inline V spawnPoint(int zone){if(zone==8)return V(600,0,124);if(zone==9)return V(850,0,93);if(zone==7)return V(73,0,142);if(zone==6)return V(368,0,90);if(zone==5)return V(-327,0,-10);return V(zone==1?130:zone==2?-94:zone==3?-205:zone==4?234:0,0,zone==1?160:zone==3?90:0);}
const char* wheelModes[]={"Авто","Ведущее","Рулевое","Свободное","Руль + тяга"};
// Peak shaft power, rev limit, wheel speed at the top of first and
// last gear (m/s), launch force per kW, number of gears, firing frequency.
#include "forge_engine.hpp"
#include <optional>
struct Motor {int kind,kw,limit;float first,top,pull;int gears,cylinders;const char* name;
 int forgeId=0;float boostBar=0,peak=.71f;};
constexpr Motor engines[]={
 {Engine,250,7100,17,75,31,6,6,"V6"},
 {Turbo4,355,7700,13,65,35,5,4,"I4 Turbo"},
 {V8,460,7450,21,89,29,6,8,"V8"},
 {V12,670,9200,26,111,25,7,12,"V12 GT"},
 {Blower,910,8200,33,125,26,4,8,"V8 SC"},
 {Diesel,830,3250,9,54,49,8,6,"Дизель"},
 {Electric,185,12600,74,74,43,1,0,"ЭД"},
 {Twin,380,14800,88,88,42,1,0,"ЭД ×2"},
 {Flux,360,18200,101,101,49,1,0,"Flux"}
};
const Motor* motor(int k){for(auto& m:engines)if(m.kind==k)return &m;return nullptr;}
inline optional<Motor> motor(const Part& p){
 if(auto m=motor(p.k))return *m;
 if(!p.forged()||p.forge.module!=1)return nullopt;
 const auto& f=p.forge;auto rating=Forge::engine(f);
 float first=clamp(f.rpm*.00235f,7.f,28.f);
 float top=clamp(first*4.85f,38.f,138.f);
 float peak=clamp(.69f+.18f*(1.f-float(f.stroke)/f.bore),.48f,.83f);
 return Motor{GeneratedComposite,max(1,int(roundf(rating.kw))),f.rpm,first,top,
    1020.f/first,f.rpm<5000?7:6,f.cylinders,f.name.c_str(),p.id,f.boost*.01f,peak};
}
int swapMotor(int kind){
 int i=0;while(i<size(engines)&&engines[i].kind!=kind)i++;
 if(i==size(engines))return kind;
 int j=i;do{j=(j+1)%size(engines);}while(bool(engines[i].cylinders)!=bool(engines[j].cylinders));
 return engines[j].kind;
}
#include "logic_graph.hpp"
struct ElectricalWire {int from=0,to=0;bool closed=true;};
struct ElectricalPlan {bool enabled=false;vector<ElectricalWire> wires;};
struct TransmissionPlan {float ratio=1,efficiency=1;int differential=0;};
struct FluidHose {int from=0,to=0,kind=0;bool open=true;};
struct FluidPlan {bool enabled=false;vector<FluidHose> hoses;};
struct WatercraftPlan {int mode=0;float displacement=3,ballast=800;};
struct SimulationConstants {float gravity=9.81f,stiffness=1,damping=1;};
struct HydraulicPlan {
 bool enabled=false;int pumpId=0,reservoirId=0;
 float pressureMPa=16,flowLmin=30,boreMm=80;
};
struct PneumaticPlan {
 bool enabled=false;int compressorId=0,receiverId=0;
 float maxMPa=.8f,flowLmin=120,boreMm=50,volumeL=50;
};
struct ThermalPlan {
 bool enabled=false;int radiatorId=0;
 float flowLmin=30,conductanceKWK=.35f;
};
struct Plan{
 vector<Part> parts;int next=1,design=0,zone=0;
 Logic::LogicGraph logic;ElectricalPlan electrical;TransmissionPlan transmission;FluidPlan fluids;WatercraftPlan watercraft;SimulationConstants constants;HydraulicPlan hydraulics;PneumaticPlan pneumatics;ThermalPlan thermal;float airshipVolume=0;bool maglev=false,walker=false,fatigue=false;Str loadError;
 V center()const{V c=O;for(auto& a:parts)c+=a.p*a.mass();return c/max(1.f,mass());}
 V force()const{V f=O;for(auto& a:parts)if(booster(a.k))f+=quatRotate(a.q,thrustAxis(a.k))*rating(a.k)*gain(a.mode);return f;}
 float span()const{float r=0;for(auto& a:parts)r=max(r,abs(a.p.x())+a.extent().x());return r;}
 bool vertical()const{return count(Fan)||count(Lift)||count(HeavyLift)||count(MainRotor)||count(Thruster);}
 bool aviation()const{return count(Bell)||count(Wing)||count(LongWing)||count(SweepL)||count(SweepR)||vertical()||count(Jet)||count(MicroJet)||count(Pusher)||count(Duct);}
 int fuelCapacity()const{return 35*count(Tank)+70*count(TankXL);}
 int batteryCapacity()const{return 18*count(Battery)+36*count(PackXL);}
 int mount(int k,int color=0){
  V c=center();float z=c.z();for(auto& a:parts)if(!isWheel(a.k)&&!rearMotor(a.k))z=max(z,a.p.z()+a.extent().z());
  // Find the closest free slot on the rear rail, even with mixed engine types.
  float x=c.x(),y=max(eProp(k)?1.05f:.62f,c.y());
  for(int n=0;n<501;n++){
   x=c.x()+(n%2?1:-1)*((n+1)/2)*(defs[k].size.x()+.055f);
   bool free=true;
   for(auto& a:parts)if(rearMotor(a.k)&&abs(x-a.p.x())<a.extent().x()+defs[k].size.x()*.5f+.025f)free=false;
   if(free)break;
  }
  return add(k,{x,y,z+defs[k].size.z()*.5f-(eProp(k)?.06f:.18f)},color);
 }
 int add(int k,V p,int color=0,int parent=0,Q q=Q::getIdentity(),V sc=ONE){
  parts.push_back({k,next++,parent,color,p,q,sc});return next-1;
 }
 const Part* find(int id)const{for(auto& a:parts)if(a.id==id)return &a;return nullptr;}
 Part* find(int id){for(auto& a:parts)if(a.id==id)return &a;return nullptr;}
 int count(int k)const{int n=0;for(auto& a:parts)n+=a.k==k;return n;}
 float mass()const{float m=0;for(auto& a:parts)m+=a.mass();return m;}
 int shaft(bool electric)const{
  int total=0;
  for(const auto& part:parts)if(auto m=motor(part);m&&(m->cylinders==0)==electric)total+=m->kw;
  return total;
 }
 int power()const{return (fuelCapacity()?shaft(false):0)+(batteryCapacity()?shaft(true):0);}
 optional<Motor> mainMotor()const{
  optional<Motor> best;
  for(const auto& part:parts)if(auto m=motor(part);m&&(!best||m->kw>best->kw))best=m;
  return best;
 }
 bool canLink(int id,int to){
  for(int n=0;n<=(int)parts.size();n++){
   if(!to)return true;
   auto a=find(to);if(!a||!joint(a->k)||id==to)return false;
   to=a->parent;
  }return false;
 }
 void remove(int id){
  Part* p=find(id);if(!p)return;
  for(auto& a:parts)if(a.parent==id)a.parent=p->parent;
  parts.erase(remove_if(parts.begin(),parts.end(),[&](Part& a){return a.id==id;}),parts.end());
 }
 #include "fleet.inl"
 #include "hangar.inl"
 #include "drift.inl"
 // Editable transport demonstrations using the regular part catalog.
 void transportPreset(int kind){
  *this=Plan();design=4;zone=8;
  if(kind==1||kind==2){
   add(Cistern,{0,1.45f,0},3,0,Q::getIdentity(),{.72f,.60f,.70f});
   add(Seat,{0,1.50f,-.5f},6);
   add(Electric,{0,.70f,1.6f},6);
   add(Battery,{0,.72f,.3f},6);
   if(kind==1)for(int z:{-1,1})for(int x:{-1,1})add(Tire,{x*1.04f,.49f,z*1.55f},6);
   watercraft.mode=kind;watercraft.ballast=kind==2?450.f:0.f;
   watercraft.displacement=(mass()*1.08f+watercraft.ballast*.5f)/1000.f;
  }else if(kind==3){
   add(Frame,{0,.5f,0},3);add(Seat,{0,1,0},6);
   add(Electric,{0,.8f,1.4f},6);add(Battery,{0,.6f,.2f},6);
   add(Pusher,{0,.8f,2.f},6);
   airshipVolume=mass()/1.04f*1.08f;
  }else if(kind==4){
   add(Frame,{0,.7f,0},3);add(Seat,{0,1.1f,0},6);
   add(Electric,{0,.7f,1.f},6);add(Battery,{0,.7f,-.6f},6);
   maglev=true;
  }else if(kind==5){
   add(Frame,{0,1.65f,0},3);add(Seat,{0,2.1f,0},6);
   add(Electric,{0,1.7f,.5f},6);add(Battery,{0,1.6f,-.6f},6);
   for(int z:{-1,1})for(int x:{-1,1}){
    int h=add(Hinge,{x*.75f,1.55f,z*1.15f},6);
    add(Strut,{x*.75f,.8f,z*1.15f},6,h);
   }
   walker=true;
  }
 }
 void preset(int t){
  *this=Plan();design=t;
  if(t==4)return;
  if(t==25){
   zone=5;
   add(IonFrame,{0,.595,-.135},2);
   add(IonWing,{0,.25,-2.246},2);add(IonTail,{0,.765,1.997},2);
   for(int z:{-1,1}){
    for(int s:{-1,1})add(Forged,{1.037f*s,.366f,z*1.472f},2,0,Q::getIdentity(),{z>0?1.32f:1.04f,1.018,1.018});
    add(Flux,{0,.379f,z*1.38f},2,0,Q::getIdentity(),{.91f,.875f,.97f});
   }
   add(Seat,{0,.548,.164},6,0,Q(X,.25),{.88,.865,.93});
   add(Dash,{0,.527,-.369},6,0,Q::getIdentity(),{.64,.77,.71});
   add(PackXL,{0,.32,.041},6,0,Q::getIdentity(),{1,.54,1.49});return;
  }
  if(t==26){
   zone=1;
   add(RodFrame,{0,.428,-.04},4);add(RodCab,{0,1.038,.78},4);
   add(RodGrille,{0,.817,-1.979},4);add(Blower,{0,.859,-1.033},4);
   add(Tank,{0,.747,1.466},6);
   for(int s:{-1,1}){
    add(Forged,{s*.92f,.386,-1.59},4,0,Q::getIdentity(),{.81,1.073,1.073});parts.back().mode=2;
    add(DragWheel,{s*1.026f,.562,1.29},4);parts.back().mode=1;
    add(Seat,{s*.322f,1.017,.586},6);
   }
   add(Dash,{-.235,1.125,.133},6,0,Q::getIdentity(),{.95,1,1});
   return;
  }
  if(t==24){
   zone=5;
   add(Mono,{0,.26,.02},1);
   add(VelaNose,{0,.53,-1.597},1);
   add(VelaTail,{0,.538,1.629},1);
   add(VelaDoors,{0,.55,0},1);
   add(VelaGlass,{0,.959,.204},1);
   for(int s:{-1,1})for(int z:{-1,1})add(Forged,{s*.853f,.36f,z*1.396f},6);
   for(int s:{-1,1})add(Seat,{s*.338f,.663,.26},6,0,Q(X,.136),{.83,.863,.89});
   add(Dash,{-.12,.616,-.371},6,0,Q::getIdentity(),{.859,.703,.811});
   add(V12,{0,.56,1.393},6,0,Q::getIdentity(),{1,.869,1});
   add(Tank,{0,.411,-1.346},6,0,Q::getIdentity(),{1,.51,1.03});
   return;
  }
  if(t>=33){series(t);return;}
  if(t>=27){hangar(t);return;}
  if(t>=12){fleet(t);return;}
  if(t==10){
   preset(0);design=10;zone=5;
   for(auto& a:parts){
    a.paint=7;
    if(a.k==Engine){a.k=V8;a.p=V(0,1.18,1.25);}
    if(a.k==Frame)a.k=RaceFrame;
    if(a.k==Tire){a.k=Slick;a.p.setX(a.p.x()*1.04f);}
   }
   add(Splitter,{0,.386,-1.98},7);add(Spoiler,{0,1.91,1.52},7);
   add(Roof,{0,2.11,0},6);add(TailLamp,{0,1.02,1.94},7);
   for(int s:{-1,1})for(int z:{-1,1})add(Fender,{s*1.14f,1.077f,z*1.27f},7,0,Q::getIdentity(),{1.18,1,1});
   return;
  }
  if(t==11){
   preset(7);design=11;
   for(auto& a:parts){
    a.paint=1;
    if(a.k==Electric){a.k=Twin;a.p=V(0,1.174,1.35);}
    if(a.k==Battery){a.k=PackXL;a.p=V(0,.944,-1.25);}
    if(a.k==Lift){a.k=HeavyLift;a.p.setX(a.p.x()*1.13f);}
    if(a.k==Truss)a.scale.setZ(1.14f);
   }
   add(Rack,{0,2.26,0},6);add(Crate,{0,2.525,0},1);
   add(Beacon,{0,2.993,0},1);return;
  }
  if(t==9){
   preset(0);design=9;zone=5;
   for(auto& a:parts){
    a.paint=1;
    if(a.k==Tire){a.k=Trail;a.p.setX(a.p.x()*1.04f);}
   }
   add(Roof,{0,2.13,0},6);
   add(Guard,{0,.73,-2.14},6);add(TailLamp,{0,.90,1.88},1);
   for(int s:{-1,1})for(int z:{-1,1})add(Fender,{s*1.14f,1.15f,z*1.27f},1);
   add(Lights,{0,2.265,-.48},1);
   return;
  }
  if(t>=5){
   preset(t==5||t==7?1:0);design=t;zone=t==8?2:1;
   int color=t==5?4:t==6?3:t==7?2:1;
   for(auto& a:parts)a.paint=color;
   if(t==5){
    add(BoostTank,{0,1.56,1.32},color);
    add(TailLamp,{0,1.30,1.81},color);
    add(Spoiler,{0,1.98,1.37},color);
    mount(Rocket,color);
    for(int s:{-1,1})for(int z:{-1,1})add(Fender,{s*1.1f,1.064f,z*1.27f},color);
   }
   if(t==6){
    add(Gyro,{.509,1.326,-.531},color);
    for(int s:{-1,1}){
     add(Wing,{s*2.35f,1.22f,.09},color);
     add(Jet,{s*1.91f,.785,0},color);
     add(Fin,{s*.639f,1.953,1.836},color);
    }
    add(Stabilizer,{0,1.593,1.994},color);
    add(Airbrake,{0,2.106,.198},color);
   }
   if(t==7){
    add(Gyro,{0,1.394,-.54},color);
    for(int z:{-1,1}){
     add(Truss,{0,1.331f,z*1.234f},color,0,Q(Y,PI/2));
     for(int s:{-1,1})add(Lift,{s*2.36f,1.39f,z*1.234f},color);
    }
   }
   if(t==8){
    add(Crumple,{0,.687,-2.262},color);
    add(Guard,{0,.746,-2.631},color);
    add(Roof,{0,2.131,0},color);add(TailLamp,{0,.91,1.843},color);
    for(int s:{-1,1})add(Fender,{s*1.1f,1.064,-1.27},color);
   }
   return;
  }
  if(t==2){
   add(Anchor,{0,.145,0});add(Battery,{0,.47,0});add(Electric,{0,.961,0});
   int r=add(Rotor,{0,1.53,0},1);
   add(Block,{0,1.94,0},6,r);add(Seat,{.61,2.18,.16},1,r);
   int h=add(Hinge,{0,2.36,0},1,r);
   add(Beam,{0,2.36,-1.34},1,h,Q::getIdentity(),{1.4,1.4,1.5});
   add(Block,{0,2.36,-2.73},6,h);
   add(Beam,{0,2.36,.81},1,h);add(Block,{0,2.36,1.56},6,h,Q::getIdentity(),{1.5,1.6,1.3});
   add(Fork,{0,2.01,-3.33},1,h);return;
  }
  int c=t==0?0:t==1?2:1;
  add(Frame,{0,.64,0},c);
  for(int s:{-1,1})for(int z:{-1,1}){
   add(Tire,{1.097f*s,.49,1.27f*z},c);
   add(Spring,{.839f*s,.695,1.27f*z},c,0,Q(Z,.155f*s));
  }
  add(Seat,{0,1.2,.17},c);add(Dash,{0,1.084,-.56},c);
  add(Cage,{0,1.364,.02},c);add(Lights,{0,1.916,-.46},c);
  for(int s:{-1,1})add(Panel,{s*.782f,.964,0},c);
  add(Bumper,{0,.674,1.876},c,0,Q(Y,PI));
  add(Bumper,{0,.642,-1.87},c);
  if(!t){add(Engine,{0,1.101,1.315});add(Tank,{0,.824,-1.22});}
  else {add(Electric,{0,1.097,1.304},c);add(Battery,{0,.963,-1.209},c);}
  add(Hood,{0,1.022,-1.27},c);
  if(t==3){
   for(int s:{-1,1})add(Beam,{.69f*s,1.396,-2.04},6,0,Q(X,PI/2));
   int r=add(Ram,{0,1.024,-2.144},c);
   add(Fork,{0,.405,-2.951},c,r);
   add(Beam,{0,.69,-2.276},c,r,Q(Y,PI/2),{1,1,.75});
   add(Block,{0,1.606,1.37},6,0,Q::getIdentity(),{2,1.1,1});
  }
 }
   // Logic template builders: resolve Plan part ids, then delegate to the
  // graph builders. False (graph untouched) without a Dash/observable part.
  bool speedLimiterTemplate(){
   int owner=0;
   for(auto& pa:parts)if(pa.k==Dash){owner=pa.id;break;}
   if(!owner)return false;
   return Logic::buildSpeedLimiter(logic,owner);
  }
  bool faultSignalTemplate(){
   int owner=0,observed=0;
   for(auto& pa:parts)if(pa.k==Dash&&!owner)owner=pa.id;
   for(auto& pa:parts)if(motor(pa)){observed=pa.id;break;}
   if(!observed)for(auto& pa:parts)if(pa.id!=owner){observed=pa.id;break;}
   if(!observed)return false;
   return Logic::buildFaultSignal(logic,owner,observed);
  }
  bool save(const Str& path)const{
  ofstream f(path+".tmp");f.precision(8);
   bool hasLogic=!logic.empty(),hasMaterial=false;
   bool hasElectrical=electrical.enabled||!electrical.wires.empty()||transmission.ratio!=1||transmission.efficiency!=1||transmission.differential!=0||fluids.enabled||!fluids.hoses.empty()||watercraft.mode!=0||airshipVolume>0||maglev||walker||fatigue||hydraulics.enabled||pneumatics.enabled||thermal.enabled||constants.gravity!=9.81f||constants.stiffness!=1||constants.damping!=1;
   for(auto& a:parts){
    if(a.material)hasMaterial=true;
    if(a.forged()||a.k==GeneratedTube||(a.k==GeneratedComposite&&!a.boxes.empty()))hasElectrical=true;
   }
   if(hasLogic||hasMaterial||hasElectrical)f<<(hasElectrical?"KINETIKA6 ":hasMaterial?"KINETIKA5 ":"KINETIKA4 ")<<design<<" "<<parts.size()<<" "<<zone<<" "<<logic.version<<' '<<(logic.enabled?1:0)<<" "<<logic.ownerId<<" "<<logic.nextBlockId<<' '<<logic.blocks.size()<<" "<<logic.wires.size()<<"\n";
   else f<<"KINETIKA3 "<<design<<" "<<parts.size()<<" "<<zone<<"\n";
  for(auto& a:parts)f<<a.id<<" "<<a.k<<" "<<a.parent<<" "<<a.paint<<" "<<a.mode<<" "<<a.p.x()<<" "<<a.p.y()<<" "<<a.p.z()<<" "<<a.q.x()<<" "<<a.q.y()<<" "<<a.q.z()<<" "<<a.q.w()<<" "<<a.scale.x()<<" "<<a.scale.y()<<" "<<a.scale.z()<<"\n";
     if(hasElectrical){f<<"E "<<int(electrical.enabled)<<"\n";for(auto& w:electrical.wires)f<<"J "<<w.from<<" "<<w.to<<" "<<int(w.closed)<<"\n";
      f<<"D "<<transmission.ratio<<" "<<transmission.efficiency<<" "<<transmission.differential<<"\n";
      f<<"F "<<int(fluids.enabled)<<"\n";
      f<<"R "<<watercraft.mode<<" "<<watercraft.displacement<<" "<<watercraft.ballast<<"\n";
      f<<"G "<<airshipVolume<<"\n";
      f<<"V "<<int(maglev)<<"\n";
      f<<"L "<<int(walker)<<"\n";
      f<<"Q "<<int(fatigue)<<"\n";
      f<<"Z "<<constants.gravity<<" "<<constants.stiffness<<" "<<constants.damping<<"\n";
      f<<"Y "<<int(hydraulics.enabled)<<" "<<hydraulics.pumpId<<" "<<hydraulics.reservoirId<<" "<<hydraulics.pressureMPa<<" "<<hydraulics.flowLmin<<" "<<hydraulics.boreMm<<"\n";
      f<<"N "<<int(pneumatics.enabled)<<" "<<pneumatics.compressorId<<" "<<pneumatics.receiverId<<" "<<pneumatics.maxMPa<<" "<<pneumatics.flowLmin<<" "<<pneumatics.boreMm<<" "<<pneumatics.volumeL<<"\n";
      f<<"A "<<int(thermal.enabled)<<" "<<thermal.radiatorId<<" "<<thermal.flowLmin<<" "<<thermal.conductanceKWK<<"\n";
      for(auto& h:fluids.hoses)f<<"H "<<h.from<<" "<<h.to<<" "<<h.kind<<" "<<int(h.open)<<"\n";
      for(const auto& part:parts){
       if(part.forged()){
        Str recipe=Forge::encode(part.forge);
        // A length-delimited K2 record escapes line breaks for the text
        // stream. Comments and CRLF survive a round trip on both platforms.
        Str wire;
        for(char c:recipe){
         if(c=='\n')wire+="%0A";else if(c=='\r')wire+="%0D";
         else if(c=='%')wire+="%25";else wire+=c;
        }
        f<<"K2 "<<part.id<<" "<<wire.size()<<" "<<wire<<"\n";
       }
       if(part.k==GeneratedTube)f<<"U "<<part.id<<" "<<part.tubeWall<<"\n";
       if(part.k==GeneratedComposite&&!part.boxes.empty()){
        f<<"P "<<part.id<<" "<<part.boxes.size();
        for(const auto& box:part.boxes)f<<" "<<box.center.x()<<" "<<box.center.y()<<" "<<box.center.z()
          <<" "<<box.size.x()<<" "<<box.size.y()<<" "<<box.size.z();
        f<<"\n";
       }
      }}
     if(hasMaterial)for(auto& a:parts)if(a.material){
      f<<"M "<<a.id<<" "<<a.material;
      if(a.material==5){
       const auto& m=a.custom;
       f<<" "<<m.density<<" "<<m.stiffness<<" "<<m.yield<<" "<<m.friction<<" "<<m.thermal<<" "<<m.electrical;
      }
      f<<"\n";
     }
     if(hasLogic){
    char buf[160];
    for(auto& bl:logic.blocks){
     snprintf(buf,sizeof(buf),"B %d %d %.9g %.9g %d %.9g %.9g %.9g %.9g %.9g\n",bl.id,bl.kind,bl.x,bl.y,bl.part,bl.a,bl.b,bl.c,bl.e,bl.f);
     f<<buf;}
    for(auto& w:logic.wires)f<<"W "<<w.from<<" "<<w.fromPort<<" "<<w.to<<" "<<w.toPort<<"\n";
   }
   f.close();
   if(!f)return false;
   std::error_code ec;
   std::filesystem::rename(path+".tmp",path,ec);
   return !ec;
 }
  bool load(const Str& path){
   loadError.clear();
   Plan b;ifstream f(path);int n;Str magic;
   auto fail=[&](const char* why){loadError=why;return false;};
   if(!(f>>magic>>b.design>>n))return fail("Файл чертежа повреждён или пуст");
   bool is6=(magic=="KINETIKA6");
   bool is5=(magic=="KINETIKA5"||is6);
   bool is4=(magic=="KINETIKA4"||is5);
   if(magic!="KINETIKA2"&&magic!="KINETIKA3"&&!is4)return fail("Неизвестный формат чертежа");
   if(b.design<0||b.design>=size(titles)||n<0||n>250)return fail("Файл чертежа повреждён");
   int logicVersion=0,logicEnabled=0,nblocks=0,nwires=0;
   if(magic=="KINETIKA3"||is4){
    if(!(f>>b.zone)||b.zone<0||b.zone>=size(zones))return fail("Файл чертежа повреждён");
   }
   if(is4){
    if(!(f>>logicVersion>>logicEnabled>>b.logic.ownerId>>b.logic.nextBlockId>>nblocks>>nwires))
     return fail("Файл чертежа повреждён");
    if(logicVersion!=1||(logicEnabled!=0&&logicEnabled!=1)||
       nblocks<0||nblocks>Logic::MaxBlocks||nwires<0||nwires>Logic::MaxWires||
       b.logic.ownerId<0||b.logic.ownerId>1000000||b.logic.nextBlockId<1||b.logic.nextBlockId>1000001)
     return fail("Файл чертежа повреждён");
    b.logic.version=logicVersion;b.logic.enabled=logicEnabled!=0;
   }
   for(int i=0;i<n;++i){
    Part a;
    if(!(f>>a.id>>a.k>>a.parent>>a.paint>>a.mode>>a.p[0]>>a.p[1]>>a.p[2]>>a.q[0]>>a.q[1]>>a.q[2]>>a.q[3]>>a.scale[0]>>a.scale[1]>>a.scale[2]))
     return fail("Файл чертежа повреждён");
    if(a.id<=0||a.id>1000000||b.find(a.id)||a.k<0||a.k>=Count||a.paint<0||a.paint>7||a.mode<0||a.mode>4||!(a.p.length()<500&&abs(a.q.length()-1)<.01&&a.scale[a.scale.minAxis()]>=.24&&a.scale[a.scale.maxAxis()]<=4.01))
     return fail("Файл чертежа повреждён");
    a.q.normalize();b.parts.push_back(a);b.next=max(b.next,a.id+1);
   }
   for(auto& pa:b.parts)if(!b.canLink(pa.id,pa.parent))return fail("Файл чертежа повреждён");
   if(is4){
    Str tok;bool over=false,gotElectrical=false,gotDrive=false,gotFluids=false,gotWater=false,gotGas=false,gotMaglev=false,gotConstants=false,gotWalker=false,gotHydraulics=false,gotPneumatics=false,gotFatigue=false,gotThermal=false;set<int> materialIds,tubeIds,compositeIds;set<pair<int,int>> wirePairs;set<pair<int,pair<int,int>>> hosePairs;
    while(f>>tok){
     if((tok=="K"||tok=="K2")&&is6){
      int id,length;
      if(!(f>>id>>length)||length<=0||length>49152||!compositeIds.insert(id).second||f.get()!=' ')
       return fail("Повреждён заголовок KPL");
      auto* part=b.find(id);Str recipe(length,' '),error;ForgeSpec spec;
      if(!part||part->k!=GeneratedComposite||!f.read(recipe.data(),length))return fail("Повреждён заголовок KPL");
      if(tok=="K2"){
       Str source;
       for(size_t j=0;j<recipe.size();++j){
        if(recipe[j]!='%'){source+=recipe[j];continue;}
        Str code=recipe.substr(j,3);
        if(code=="%0A")source+='\n';else if(code=="%0D")source+='\r';else if(code=="%25")source+='%';
        else return fail("Повреждён текст KPL");
        j+=2;
       }
       recipe=std::move(source);
      }
      if(!Forge::decode(recipe,spec,error))
       return fail("Недопустимый рецепт KPL");
      Part rebuilt=Forge::make(spec);
      if(!rebuilt.forged()||(materialIds.count(id)&&part->material!=rebuilt.material))return fail("Проверьте материал KPL");
      rebuilt.id=id;rebuilt.p=part->p;rebuilt.q=part->q;rebuilt.parent=part->parent;
      rebuilt.scale=part->scale;rebuilt.mode=part->mode;rebuilt.paint=part->paint;
      *part=std::move(rebuilt);
     }else if(tok=="P"&&is6){
      int id,count;
      if(!(f>>id>>count)||count<1||count>Part::maxBoxes||!compositeIds.insert(id).second)
       return fail("Файл чертежа повреждён");
      auto* part=b.find(id);
      if(!part||part->k!=GeneratedComposite)return fail("Файл чертежа повреждён");
      vector<PartBox> boxes(count);
      for(auto& box:boxes)if(!(f>>box.center[0]>>box.center[1]>>box.center[2]>>box.size[0]>>box.size[1]>>box.size[2]))
       return fail("Файл чертежа повреждён");
      if(!part->setBoxes(std::move(boxes)))return fail("Недопустимая форма составной детали");
     }else if(tok=="U"&&is6){
      int id;float wall;
      if(!(f>>id>>wall)||!tubeIds.insert(id).second)return fail("Файл чертежа повреждён");
      auto* part=b.find(id);
      if(!part||part->k!=GeneratedTube)return fail("Файл чертежа повреждён");
      part->tubeWall=wall;
      if(!part->validTubeWall())return fail("Недопустимая толщина стенки трубы");
     }else if(tok=="A"&&is6){
      int on;auto& a=b.thermal;
      if(gotThermal||!(f>>on>>a.radiatorId>>a.flowLmin>>a.conductanceKWK)||on<0||on>1||a.radiatorId<0||
       !(a.flowLmin>=.1f&&a.flowLmin<=500&&a.conductanceKWK>=.001f&&a.conductanceKWK<=100))
       return fail("Файл чертежа повреждён");
      a.enabled=on;gotThermal=true;
     }else if(tok=="Q"&&is6){
      int on;if(gotFatigue||!(f>>on)||on<0||on>1)return fail("Файл чертежа повреждён");
      b.fatigue=on;gotFatigue=true;
     }else if(tok=="N"&&is6){
      int on;auto& n=b.pneumatics;
      if(gotPneumatics||!(f>>on>>n.compressorId>>n.receiverId>>n.maxMPa>>n.flowLmin>>n.boreMm>>n.volumeL)||on<0||on>1||
       n.compressorId<0||n.receiverId<0||!(n.maxMPa>=.1f&&n.maxMPa<=2&&n.flowLmin>=1&&n.flowLmin<=3000&&n.boreMm>=10&&n.boreMm<=500&&n.volumeL>=1&&n.volumeL<=10000))
       return fail("Файл чертежа повреждён");
      n.enabled=on;gotPneumatics=true;
     }else if(tok=="Y"&&is6){
      int on;auto& h=b.hydraulics;
      if(gotHydraulics||!(f>>on>>h.pumpId>>h.reservoirId>>h.pressureMPa>>h.flowLmin>>h.boreMm)||on<0||on>1||
       h.pumpId<0||h.reservoirId<0||!(h.pressureMPa>=.1f&&h.pressureMPa<=35&&h.flowLmin>=.1f&&h.flowLmin<=500&&h.boreMm>=10&&h.boreMm<=500))
       return fail("Файл чертежа повреждён");
      h.enabled=on;gotHydraulics=true;
     }else if(tok=="L"&&is6){
      int on;if(gotWalker||!(f>>on)||on<0||on>1)return fail("Файл чертежа повреждён");
      b.walker=on;gotWalker=true;
     }else if(tok=="Z"&&is6){
      auto& c=b.constants;
      if(gotConstants||!(f>>c.gravity>>c.stiffness>>c.damping)||!(c.gravity>=1&&c.gravity<=20&&c.stiffness>=.25f&&c.stiffness<=4&&c.damping>=0&&c.damping<=4))return fail("Файл чертежа повреждён");
      gotConstants=true;
     }else if(tok=="V"&&is6){
      int on;if(gotMaglev||!(f>>on)||on<0||on>1)return fail("Файл чертежа повреждён");
      b.maglev=on;gotMaglev=true;
     }else if(tok=="G"&&is6){
      if(gotGas||!(f>>b.airshipVolume)||!(b.airshipVolume>=0&&b.airshipVolume<=1000000))return fail("Файл чертежа повреждён");
      gotGas=true;
     }else if(tok=="R"&&is6){
      auto& w=b.watercraft;
      if(gotWater||!(f>>w.mode>>w.displacement>>w.ballast)||w.mode<0||w.mode>2||
       !(w.displacement>=.1f&&w.displacement<=10000&&w.ballast>=0&&w.ballast<=1000000))
       return fail("Файл чертежа повреждён");
      gotWater=true;
     }else if(tok=="F"&&is6){
      int on;if(gotFluids||!(f>>on)||on<0||on>1)return fail("Файл чертежа повреждён");
      b.fluids.enabled=on;gotFluids=true;
     }else if(tok=="H"&&is6){
      FluidHose h;int open;
      if(!(f>>h.from>>h.to>>h.kind>>open)||h.kind<0||h.kind>3||open<0||open>1||h.from==h.to||
       !b.find(h.from)||!b.find(h.to)||b.fluids.hoses.size()>=512||
       !hosePairs.insert({h.kind,minmax(h.from,h.to)}).second)return fail("Файл чертежа повреждён");
      h.open=open;b.fluids.hoses.push_back(h);
     }else if(tok=="D"&&is6){
      auto& d=b.transmission;
      if(gotDrive||!(f>>d.ratio>>d.efficiency>>d.differential)||!(d.ratio>=.25f&&d.ratio<=4&&d.efficiency>=.5f&&d.efficiency<=1&&d.differential>=0&&d.differential<=3))return fail("Файл чертежа повреждён");
      gotDrive=true;
     }else if(tok=="E"&&is6){
      int enabled;if(gotElectrical||!(f>>enabled)||enabled<0||enabled>1)return fail("Файл чертежа повреждён");
      b.electrical.enabled=enabled;gotElectrical=true;
     }else if(tok=="J"&&is6){
      ElectricalWire w;int closed;
      if(!(f>>w.from>>w.to>>closed)||closed<0||closed>1||w.from==w.to||!b.find(w.from)||!b.find(w.to)||
       b.electrical.wires.size()>=512||!wirePairs.insert(minmax(w.from,w.to)).second)return fail("Файл чертежа повреждён");
      w.closed=closed;b.electrical.wires.push_back(w);
     }else if(tok=="M"&&is5){
      int id,m;
      if(!(f>>id>>m)||m<1||m>5||!b.find(id)||!materialIds.insert(id).second)
       return fail("Файл чертежа повреждён");
      if(b.find(id)->forged()&&b.find(id)->forge.material!=m)return fail("Материал не совпадает с KPL");
      b.find(id)->material=m;
      if(m==5){
       auto& c=b.find(id)->custom;
       if(!(f>>c.density>>c.stiffness>>c.yield>>c.friction>>c.thermal>>c.electrical)||!validMaterial(c))
        return fail("Файл чертежа повреждён");
      }
     }else if(tok=="B"){
      Logic::LogicBlock bl;
      if(!(f>>bl.id>>bl.kind>>bl.x>>bl.y>>bl.part>>bl.a>>bl.b>>bl.c>>bl.e>>bl.f))
       return fail("Файл чертежа повреждён");
      b.logic.blocks.push_back(bl);
      if((int)b.logic.blocks.size()>nblocks){over=true;break;}
     }else if(tok=="W"){
      Logic::LogicWire w;
      if(!(f>>w.from>>w.fromPort>>w.to>>w.toPort))return fail("Файл чертежа повреждён");
      b.logic.wires.push_back(w);
      if((int)b.logic.wires.size()>nwires){over=true;break;}
     }else return fail("Файл чертежа повреждён");
    }
    if(over||!f.eof()||(int)b.logic.blocks.size()!=nblocks||(int)b.logic.wires.size()!=nwires||
       !Logic::checkLogicFile(b.logic))return fail("Файл чертежа повреждён");
    b.logic.normalizeIds();
   }else{
    // KINETIKA2/3 carry no logic: empty graph, enabled, no owner.
    b.logic=Logic::LogicGraph();
   }
   for(const auto& part:b.parts)if(part.k==GeneratedTube&&!part.validTubeWall())
    return fail("Недопустимая толщина стенки трубы");
   *this=b;return true;
  }
};
namespace Forge {
// A designated hull includes sealed air in the displaced volume. Open
// profiles and user cuts have no implied seal. Their solid alone displaces.
inline float displacement(const Part& p){
 if(!p.forged())return 0;
 auto& s=p.forge;V d=p.size();
 float box=d.x()*d.y()*d.z();
 if(s.module==5&&s.ops.empty()){
  if(s.shape==0)return box*sectionAreaFraction(GeneratedRod);
  if(s.shape==1)return box;
  if(s.shape==7)return box*sectionAreaFraction(GeneratedRod)*7.f/12.f;
  if(s.shape==3)return box*sectionAreaFraction(GeneratedRod)*(.34f+.66f*.62f*.62f);
 }
 return p.boxVolume*p.scale.x()*p.scale.y()*p.scale.z();
}
inline bool configureWater(Plan& plan){
 float hull=0,capacity=0;
 for(auto& p:plan.parts)if(p.forged()&&!p.group()){
  if(p.forge.module==5)hull+=displacement(p);
  if(p.forge.module==6)capacity+=p.forge.tune;
 }
 if(hull<=0)return false;
 plan.watercraft={2,clamp(hull,.1f,10000.f),min(capacity,1000000.f)};
 return true;
}
}
