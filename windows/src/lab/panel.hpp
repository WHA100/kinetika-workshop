#pragma once
#ifdef _WIN32
#include <windows.h>
#include <process.h>
#include <cstdint>
#else
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>
extern char** environ;
#endif
#include <ctime>
namespace Lab {
// A worker has its own physics world, graphics context and output directory.
// The live workshop, draft and any running replay are never overwritten.
struct PanelUI{
 fs::path binary,root,last;
#ifdef _WIN32
 HANDLE worker=nullptr;
#else
 pid_t worker=0;
#endif
 int speed=3,pattern=0,mode=0;
 float dummyHeight=2,bridgeLoad=1000,rigHeight=10,rigMass=10,aeroSpeed=40,aeroArea=2,aeroPressure=101325,aeroTemp=20;
 bool open=false,failed=false;
 Str statusText="Готов к запуску";
 void poll(){
  if(!worker)return;
  Str s;if(getline(ifstream(last/"progress.txt"),s))statusText=s;
#ifdef _WIN32
  if(WaitForSingleObject(worker,0)==WAIT_TIMEOUT)return;
  DWORD rc=1;GetExitCodeProcess(worker,&rc);CloseHandle(worker);worker=nullptr;
  failed=rc!=0;
#else
  int rc=0;auto state=waitpid(worker,&rc,WNOHANG);
  if(!state)return;
  worker=0;failed=state<0||!WIFEXITED(rc)||WEXITSTATUS(rc)!=0;
#endif
  statusText=failed?"Есть отклонения. Откройте отчёт.":"Готово. Результаты сохранены.";
 }
 void begin(Plan p){
  if(worker)return;
  try{
   fs::create_directories(root);
   auto now=time(nullptr);char stamp[48];strftime(stamp,sizeof stamp,"%Y-%m-%d_%H-%M-%S",localtime(&now));
   auto folder=root/(Str(stamp)+"_"+num(getpid()));
   for(int j=1;!fs::create_directory(folder);j++)folder=root/(Str(stamp)+"_"+num(getpid())+"_"+num(j));
   last=folder/"results";failed=false;
   vector<Str> a={binary.string(),mode==0?"--lab":mode==1?"--bench":mode==2?"--reference":mode==3?"--rig":mode==4?"--aero":mode==6?"--compare":mode==7?"--dummy":"--bridge",last.string()};
   if(mode==0){
    if(!p.count(Seat))throw runtime_error("Сначала установите кресло");
    auto plan=folder/"input.kin";
    if(!p.save(plan.string()))throw runtime_error("Не удалось сохранить чертёж");
    a.insert(a.end(),{plan.string(),num(Play::speeds[speed]),num(pattern)});
   }
   if(mode==7)a.push_back(std::to_string(dummyHeight));
   if(mode==8)a.push_back(std::to_string(bridgeLoad));
   if(mode==6){
    auto plan=folder/"input.kin";
    if(!p.save(plan.string()))throw runtime_error("Не удалось сохранить параметры стенда");
    a.push_back(plan.string());
   }
   if(mode==4)a.insert(a.end(),{std::to_string(aeroSpeed),std::to_string(aeroArea),std::to_string(aeroPressure),std::to_string(aeroTemp)});
   if(mode==3)a.insert(a.end(),{std::to_string(rigHeight),std::to_string(rigMass)});
#ifdef _WIN32
   Str cmd;
   for(auto& part:a){if(!cmd.empty())cmd+=" ";cmd+="\""+part+"\"";}
   STARTUPINFOA si{};si.cb=sizeof(si);PROCESS_INFORMATION pi{};
   if(!CreateProcessA(nullptr,cmd.data(),nullptr,nullptr,FALSE,0,nullptr,nullptr,&si,&pi))throw runtime_error("Не удалось запустить процесс");
   CloseHandle(pi.hThread);worker=pi.hProcess;statusText="Подготовка";
#else
   vector<char*> arg;for(auto& part:a)arg.push_back(part.data());arg.push_back(nullptr);
   pid_t child=0;
   if(posix_spawn(&child,binary.c_str(),nullptr,nullptr,arg.data(),environ))throw runtime_error("Не удалось запустить процесс");
   worker=child;statusText="Подготовка";
#endif
  }catch(const exception& e){statusText=e.what();failed=true;}
 }
 void draw(UI& u,Plan& plan){
  u.lock=false;
  u.rect(0,0,u.w,u.h,rgb(0x040a11,184));
  float x=u.w/2-465,y=u.h/2-274;
  u.card(x,y,930,548);x+=28;y+=22;
  u.label("Лаборатория физики",x,y,29,ink);
  if(u.button(x+718,y,156,37,"F4   Закрыть")){open=false;return;}
  u.ln(x,y+57,x+874,y+57,lineC);
  const char* tabs[]={"Краш-тест","Нагрузочный тест","Эталоны","Стенды","Аэротруба","Константы","Сравнение","Манекен","Мост"};
  for(int j=0;j<9;j++)if(u.button(x+97*j,y+78,92,42,tabs[j],mode==j,13)&&!worker)mode=j;
  float yy=y+148;
  if(mode==0){
   u.label(titles[plan.design],x,yy,23);u.label(num(plan.parts.size())+" деталей",x+871,yy+4,16,lime,1);
   u.label("Скорость удара, км/ч",x,yy+56,17,muted);
   for(int i=0;i<5;i++)if(u.button(x+258+124*i,yy+43,114,42,num(Play::speeds[i]),i==speed)&&!worker)speed=i;
   int count=plan.count(Anchor)?1:plan.count(Bell)?6:4;
   if(pattern>=count)pattern=0;
   u.label("Способ удара",x,yy+110,17,muted);
   float w=620.f/count;
   for(int i=0;i<count;i++)if(u.button(x+258+w*i,yy+99,w-10,42,Play::patterns[i],i==pattern,count==6?13:16)&&!worker)pattern=i;
   u.label("MP4    /    120 шагов в секунду    /    1 кадр на шаг    /    замедление ×0,25",x,yy+169,17,lime);
   u.label("К записи прилагаются чертёж, узлы, силы, деформации, контакты, настройки решателя и код.",x,yy+201,16,muted,0,865);
  }else if(mode==7||mode==8){
   bool dummy=mode==7;
   u.label(dummy?"Падение манекена":"Нагрузка моста",x,yy,23);
   u.label(dummy?"Высота, м":"Сила на каждый средний пролёт, Н",x,yy+58,18,ink);
   float& v=dummy?dummyHeight:bridgeLoad;
   float step=dummy?.5f:500.f,lo=dummy?.1f:1.f,hi=dummy?50.f:100000.f;
   u.label(str(v,1),x+420,yy+58,20,lime);
   for(int d:{-1,1})if(u.button(x+565+(d>0?75:0),yy+50,62,38,d>0?"+":"-",false,20)&&!worker)v=clamp(v+d*step,lo,hi);
   u.label(dummy?"Шарнирная модель. Записывается ускорение головы и скорость.":"Восемь секций с ограниченными шарнирами и порогом разрыва. Записывается прогиб и число связей.",x,yy+123,17,muted,0,850);
  }else if(mode==6){
   u.label("Сравнительные стенды",x,yy,23);
   u.label("Материалы",x,yy+55,19,lime);
   u.label("Четыре образца под одинаковым воздействием. Запись силы, деформации и остаточного смещения.",x+200,yy+55,17,muted,0,670);
   u.label("Подвеска",x,yy+125,19,lime);
   u.label("Падение Aster RS с высоты 0,8 м при трёх значениях жёсткости. Запись нагрузок и хода колёс.",x+200,yy+125,17,muted,0,670);
   u.label("Используются текущие константы физики.",x,yy+203,16,muted);
  }else if(mode==5){
   auto& c=plan.constants;
   u.label("Константы физики",x,yy,23);
   auto field=[&](Str name,float& v,float step,float lo,float hi,float y0){
    u.label(name+"  "+str(v,2),x,y0+7,18,ink);
    for(int d:{-1,1})if(u.button(x+375+(d>0?61:0),y0,49,32,d>0?"+":"-",false,18)&&!worker)v=clamp(v+d*step,lo,hi);
   };
   field("Гравитация, м/с²",c.gravity,.1f,1,20,yy+40);
   field("Жёсткость, коэффициент",c.stiffness,.05f,.25f,4,yy+82);
   field("Демпфирование, коэффициент",c.damping,.1f,0,4,yy+124);
   if(u.button(x+530,yy+40,160,32,"По умолчанию")){c.gravity=9.81f;c.stiffness=1;c.damping=1;}
   static int slot=1;static Str msg;
   auto file=root.parent_path()/"Profiles"/("physics-"+num(slot)+".txt");
   if(u.button(x+530,yy+82,160,32,"Профиль "+num(slot)))slot=slot%3+1;
   if(u.button(x+530,yy+124,160,32,"Сохранить")){
    std::error_code ec;fs::create_directories(file.parent_path(),ec);
    std::ofstream f(file);f<<c.gravity<<" "<<c.stiffness<<" "<<c.damping<<"\n";f.close();
    msg=f?"Профиль сохранён":"Ошибка записи";
   }
   if(u.button(x+530,yy+166,160,32,"Открыть")){
    float g,k,d;std::ifstream f(file);
    if((f>>g>>k>>d)&&std::isfinite(g)&&std::isfinite(k)&&std::isfinite(d)&&g>=1&&g<=20&&k>=.25f&&k<=4&&d>=0&&d<=4){
     c.gravity=g;c.stiffness=k;c.damping=d;msg="Профиль открыт";
    }else msg="Профиль отсутствует или повреждён";
   }
   u.label(msg,x,yy+215,16,lime);
  }else if(mode==4){
   u.label("Аэродинамическая труба",x,yy,23);
   auto field=[&](Str name,float& v,float step,float lo,float hi,float y0){
    u.label(name+"  "+str(v,1),x,y0+7,17,ink,0,350);
    for(int d:{-1,1})if(u.button(x+355+(d>0?60:0),y0,49,32,d>0?"+":"-",false,18)&&!worker)v=clamp(v+d*step,lo,hi);
   };
   field("Скорость, м/с",aeroSpeed,5,1,200,yy+40);
   field("Площадь, м²",aeroArea,.5f,.1f,100,yy+82);
   field("Давление, Па",aeroPressure,1000,10000,150000,yy+124);
   field("Температура, °C",aeroTemp,1,-80,60,yy+166);
   u.label("Угол атаки от −30° до 30°. Расчёт коэффициентов крыла из физического ядра.",x+480,yy+53,16,muted,0,380);
  }else if(mode==3){
   u.label("Свободное падение сферы",x,yy,23);
   auto field=[&](Str name,float& v,float step,float lo,float hi,float y0){
    u.label(name+"  "+str(v,1),x,y0+7,18,ink);
    for(int d:{-1,1})if(u.button(x+435+(d>0?75:0),y0,65,35,d>0?"+":"-",false,19)&&!worker)v=clamp(v+d*step,lo,hi);
   };
   field("Высота, м",rigHeight,1,.1f,500,yy+50);
   field("Масса, кг",rigMass,1,.1f,10000,yy+103);
   u.label("Сравнение времени удара с аналитическим решением при g = 9,81 м/с².",x,yy+165,16,muted,0,870);
   u.label("Результат и траектория сохраняются в rig-result.csv и rig.csv.",x,yy+196,16,lime);
  }else{
   const char* bench[]={"Деформация панелей","От 1 000 до 1 000 000 узлов. Полные блоки по 90 узлов.","Столкновения","1 машина у стены и 10, 50, 100 машин во встречных столкновениях.","Отчёт","Шаг физики, время рендеринга, p95, память процесса и устойчивость."};
   const char* ref[]={"Упругий удар","Сохранение энергии и импульса в изолированной системе.","Свободное падение и подвеска","Сравнение с расчётной траекторией и проверка опорных реакций.","Три удара Vela V12","Контроль скорости, массы и деформации на 64, 140 и 200 км/ч."};
   auto msg=mode==1?bench:ref;
   for(int j=0;j<3;j++){
    float row=yy+80*j;
    u.rect(x,row,874,68,tile,8);u.label(num(j+1),x+21,row+19,22,accent);
    u.label(msg[j*2],x+63,row+9,17);u.label(msg[j*2+1],x+63,row+36,16,muted);
   }
  }
  u.ln(x,y+399,x+874,y+399,lineC);
  u.dot(x+7,y+439,5,failed?accent:lime);
  u.label(statusText,x+24,y+426,18,ink,0,403);
  u.label("Локальная папка Kinetika / Lab. Запуск в отдельном процессе.",x,y+476,14,muted);
  if(!worker&&fs::exists(last/"report.html")&&u.button(x+465,y+469,409,36,"Открыть отчёт",false,15))revealRun((last/"report.html").c_str());
  if(u.button(x+465,y+418,186,45,"Папка отчётов")){
   error_code ec;fs::create_directories(root,ec);
   if(!ec)revealRun(fs::exists(last)?last.c_str():root.c_str());
  }
  if(mode!=5&&u.button(x+662,y+418,212,45,worker?"Идёт расчёт":"Запустить",!worker,17)&&!worker)begin(plan);
 }
};
}
