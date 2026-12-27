#pragma once
#include "play.hpp"
#include "benchmark.hpp"
#include "telemetry.hpp"
#include "report.hpp"
#include "rig.hpp"
#include "aero_rig.hpp"
#include "comparison_rig.hpp"
#include "structural_rigs.hpp"
#include "systems_telemetry.hpp"
void* startMovie(const std::filesystem::path::value_type*,int,int);
void pushMovie(void*,const unsigned char*,int,int);
void endMovie(void*,bool);
void finishGPU();
void revealRun(const std::filesystem::path::value_type*);
namespace Lab {
struct Movie{
 fs::path file;
 void* handle=nullptr;
 void write(){
  auto im=LoadImageFromScreen();
  try{
   if(im.format!=PIXELFORMAT_UNCOMPRESSED_R8G8B8A8)ImageFormat(&im,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
   if(!im.data)throw runtime_error("Readback failed");
   if(!handle)handle=startMovie(file.c_str(),im.width,im.height);
   pushMovie(handle,(const unsigned char*)im.data,im.width,im.height);
  }catch(...){UnloadImage(im);throw;}
  UnloadImage(im);
 }
 void close(){if(handle)endMovie(exchange(handle,nullptr),true);}
 ~Movie(){if(handle)endMovie(handle,false);}
};
void plot(UI& u,const vector<float>& history,int first){
 float left=22,bottom=u.h-22;
 u.card(left,bottom-110,436,110);left+=16;
 u.label("Перегрузка",left,bottom-98,16,muted);
 float high=max(1.f,*max_element(history.begin(),history.end()));
 u.label(str(high,1)+" g",left+403,bottom-98,18,accent,1);
 u.ln(left,bottom-16,left+403,bottom-16,lineC);
 auto x=[&](int i){return left+403*i/max(156.f,float(history.size()));};
 for(int i=1;i<history.size();i++)u.ln(x(i-1),bottom-17-52*history[i-1]/high,x(i),bottom-17-52*history[i]/high,accent,2.4f);
 if(first>=0)u.ln(x(first),bottom-74,x(first),bottom-13,lime);
}
bool crash(const fs::path& out,Plan p,int kmh,int pattern,UI& ui,Renderer& r){
 p.zone=2;
 if(!p.count(Seat)||!p.save((out/"assembly.kin").string()))throw runtime_error("Crash test requires a saved design with a seat");
 Play g;g.geometry=r.models;g.silent=true;g.start(p,true);
 g.look=pattern==2?-1.49f:1.49f;g.tilt=-.075f;g.arm=max(7.6f,g.arm);
 if(p.count(Anchor))g.look=1.28f;
 auto& s=*g.sim;
 if(pattern<0||pattern>=g.patternCount()||!s.startTest(kmh,pattern))throw runtime_error("Pattern unavailable for this design");
 Telemetry data(out,s);
 Movie movie{out/"crash.mp4"};
 vector<float> history;
 auto& params=s.world.getSolverInfo();
 auto solver=output(out/"solver.json");
 solver<<"{\n\"version\":\"2.26\",\"dt_s\":0.008333333333333333,\"substeps_chassis\":4,\"sweeps_chassis\":4,\"sweeps_skin\":2,\"sweeps_pad\":5,"
       <<"\"bullet_version\":"<<btGetVersion()<<",\"iterations\":"<<params.m_numIterations<<",\"erp\":"<<params.m_erp<<",\"split_impulse\":"<<int(params.m_splitImpulse)
       <<",\"gravity_mps2\":"<<s.world.getGravity().y()<<",\"wind_mps\":0,\"design\":"<<p.design<<",\"parts\":"<<p.parts.size()
       <<",\"nodes\":"<<s.nodesCount()<<",\"initial_bonds\":"<<s.beamCount()<<",\"speed_kmh\":"<<kmh<<",\"pattern\":"<<pattern
       <<",\"video_fps\":30,\"time_scale\":0.25,\"frame_origin\":0,\"resolution\":["<<GetRenderWidth()<<","<<GetRenderHeight()<<"]}\n";solver.close();
 auto systemsCsv=output(out/"systems.csv");
 auto systemsParts=output(out/"systems_parts.csv");
 SystemsTelemetry systemsData(systemsCsv,systemsParts);
 auto fatigueCsv=output(out/"fatigue.csv");
 fatigueCsv<<"frame,sim_s,kind,id,max_damage,max_half_cycles\n";
 auto logicCsv=output(out/"logic.csv");
 logicCsv<<"frame,time_s,tick,owner_id,block_id,kind,valid,value,bool_value,coeff,active,fault,speed_long_mps,driver_gas,sent_gas,positive_scale\n";
 int total=0;
 for(int i=0;i<350;i++){
  if(i%8==0)status(out,"Краш-тест    /    кадр "+num(i));
  auto step=Clock::now();
  if(i)s.step({},dt);
  double physics=i?elapsed(step):0;
  systemsData.sample(s,i,i/120.f);
  if(s.plan.fatigue){
   for(auto& [id,body]:s.soft)fatigueCsv<<i<<","<<i/120.f<<",part,"<<id<<","<<body.fatigueDamage<<","<<body.fatigueCycles<<"\n";
   for(auto& [id,frame]:s.frames)fatigueCsv<<i<<","<<i/120.f<<",frame,"<<id<<","<<frame.fatigueDamage<<","<<frame.fatigueCycles<<"\n";
  }
  if(!s.plan.logic.empty()){
   auto state=s.logic.snapshot();
   for(auto& b:state.blocks){
    auto v=b.out[0];
    logicCsv<<i<<","<<i/120.f<<","<<state.tick<<","<<state.ownerId<<","<<b.id<<","<<b.kind<<","
      <<int(v.valid)<<","<<(v.valid?v.n:0)<<","<<int(v.valid&&v.b)<<","<<b.coeff<<","<<int(b.active)<<","
      <<int(b.fault)<<","<<state.speedLong<<","<<state.driverGas<<","<<state.sentGas<<","<<state.positiveScale<<"\n";
   }
  }
  data.sample(s,i);
  if(!data.finite){data.log(s,physics,0);break;}
  g.camera(.15f);history.push_back(s.accG);
  auto t=Clock::now();BeginDrawing();ClearBackground(bg);
  r.scene(g.cam,s.plan,&s,0,nullptr,s.visualBase().getOrigin());
  ui.card(22,20,353,74);ui.logo(38,32);ui.label("ЛАБОРАТОРИЯ",355,35,15,lime,1);
  ui.label(Str(Play::patterns[pattern])+"     /     "+num(kmh)+" км/ч     /     ×0,25",40,66,15,muted);
  ui.card(ui.w-316,20,294,74);
  ui.label("Кадр  "+num(i),ui.w-298,33,19,ink);ui.label(str(i/120.f,3)+" с",ui.w-41,33,19,lime,1);
  ui.label(data.first<0?"До контакта":"После контакта    +"+num(int(round(1000*(i-data.first)/120.)))+" мс",ui.w-298,63,15,muted);
  plot(ui,history,data.first);
  ui.card(ui.w-316,ui.h-132,294,110);
  const Str names[]={"Смятие","Разрывы связей","Обломки"};
  const Str values[]={str(s.maxDent*100,1)+" см",num(s.ruptures),num(s.pieceCount())};
  for(int j=0;j<3;j++){
   ui.label(names[j],ui.w-298,ui.h-117+j*30,16,muted);
   ui.label(values[j],ui.w-40,ui.h-117+j*30,17,ink,1);
  }
  rlDrawRenderBatchActive();finishGPU();double render=elapsed(t);
  movie.write();EndDrawing();total++;
  data.log(s,physics,render);
  if(!s.bench.running)break;
 }
 fatigueCsv.close();systemsCsv.close();systemsParts.close();logicCsv.close();movie.close();data.close();
 bool pass=s.bench.done&&data.finite&&data.peakError<.1&&abs(s.bench.entry-kmh)<3;
 auto report=output(out/"crash.json");
 report<<"{\n\"frames\":"<<total<<",\"complete\":"<<int(s.bench.done)<<",\"finite\":"<<int(data.finite)<<",\"pass\":"<<int(pass)
       <<",\"first_contact\":"<<data.first<<",\"entry_kmh\":"<<s.bench.entry<<",\"peak_g\":"<<data.maxG<<",\"peak_g_frame\":"<<data.maxGTick
       <<",\"mass_error_kg\":"<<data.peakError<<",\"max_penetration_m\":"<<data.deep<<",\"penetration_frame\":"<<data.deepTick
       <<",\"fastest_node_mps\":"<<data.fast<<",\"fastest_frame\":"<<data.fastTick<<",\"peak_stress_proxy_Pa\":"<<data.stress
       <<",\"stress_frame\":"<<data.stressTick<<",\"stress_id\":"<<data.stressId<<",\"damage_m\":"<<s.maxDent<<",\"fragments\":"<<s.pieceCount()<<"}\n";
 report.close();
 auto hints=output(out/"flags.csv");
 hints<<"frame,check,value,threshold\n";
 if(data.deep>.05)hints<<data.deepTick<<",manifold_depth_m,"<<data.deep<<",0.05\n";
 if(data.fast>max(90.f,kmh/3.6f*3.f))hints<<data.fastTick<<",node_speed_mps,"<<data.fast<<","<<max(90.f,kmh/3.6f*3.f)<<"\n";
 if(data.peakError>=.1)hints<<data.tick<<",dynamic_mass_drift_kg,"<<data.peakError<<",0.1\n";
 if(!data.finite)hints<<data.tick<<",non_finite,1,0\n";
 if(!s.bench.done)hints<<data.tick<<",incomplete,1,0\n";
 hints.close();
 return pass;
}
int run(int argc,char** argv,fs::path cwd){
 if(argc<3)throw runtime_error("Use --lab DIR [preset or file] [km/h] [pattern], --bench DIR or --reference DIR");
 auto dir=fs::absolute(cwd/argv[2]);
 if(fs::exists(dir)&&!fs::is_empty(dir))throw runtime_error("Output directory must be new or empty");
 fs::create_directories(dir);
 try{
  Str mode=argv[1];
  status(dir,"Эталонные эксперименты");
  bool ok=references(dir);
  if(mode=="--rig"){
   float height=argc>3?stof(argv[3]):10.f,mass=argc>4?stof(argv[4]):10.f;
   ok=dropRig(dir,height,mass)&&ok;
  }
  if(mode=="--dummy")ok=dummyRig(dir,argc>3?stof(argv[3]):2.f)&&ok;
  if(mode=="--bridge")ok=bridgeRig(dir,argc>3?stof(argv[3]):1000.f)&&ok;
  if(mode=="--compare"){
   Plan p;p.preset(33);
   if(argc>3&&!p.load(argv[3]))throw runtime_error("Не удалось открыть профиль стенда");
   ok=comparisonRig(dir,p)&&ok;
  }
  if(mode=="--aero"){
   float speed=argc>3?stof(argv[3]):40,area=argc>4?stof(argv[4]):2;
   float pressure=argc>5?stof(argv[5]):101325,temp=argc>6?stof(argv[6]):20;
   ok=aeroRig(dir,speed,area,pressure,temp)&&ok;
  }
  if(mode!="--reference"&&mode!="--rig"&&mode!="--aero"&&mode!="--compare"&&mode!="--dummy"&&mode!="--bridge"){
   SetConfigFlags(FLAG_MSAA_4X_HINT|FLAG_WINDOW_HIDDEN);
   SetTraceLogLevel(LOG_WARNING);InitWindow(960,540,"Kinetika Lab");SetExitKey(KEY_NULL);
   UI u;Renderer r;u.init();r.init();u.refresh();
   if(mode=="--bench"){
    ok=benchmark(dir,[&](Simulation& s,int total){
     V focus=total==1?s.origin():V(980+min(9,total/2-1)*4.f,0,total<=10?0:total==50?32:64);
     float arm=total==1?11:total==10?32:total==50?79:132;
     Camera3D cam={rv(focus+V(.34,.84,.67)*arm),rv(focus),rv(Y),58,CAMERA_PERSPECTIVE};
     auto t=Clock::now();
     BeginDrawing();ClearBackground(bg);r.scene(cam,s.plan,&s,0,nullptr,focus);
     rlDrawRenderBatchActive();finishGPU();double ms=elapsed(t);EndDrawing();return ms;
    })&&ok;
   }else{
    Str value=argc>3?argv[3]:"24";Plan p;
    if(!value.empty()&&value.find_first_not_of("0123456789")==Str::npos){
     int k=stoi(value);if(k<0||k>=size(titles)||k==4)throw runtime_error("Unknown vehicle");p.preset(k);
    }else if(!p.load((cwd/value).string()))throw runtime_error("Invalid assembly");
    int kmh=argc>4?stoi(argv[4]):140;
    if(kmh<10||kmh>300)throw runtime_error("Speed outside 10..300 km/h");
    ok=crash(dir,p,kmh,argc>5?stoi(argv[5]):0,u,r)&&ok;
   }
   r.close();CloseWindow();
  }
  if(fs::exists("source"))fs::copy("source",dir/"source",fs::copy_options::recursive);
  if(fs::exists("LAB.md"))fs::copy_file("LAB.md",dir/"LAB.md");
  report(dir,ok);
  output(dir/"result.json")<<"{\"version\":\"2.26\",\"mode\":\""<<mode<<"\",\"pass\":"<<int(ok)<<"}\n";
  status(dir,ok?"Готово":"Есть отклонения");
  cout<<dir.string()<<"\n";return ok?0:3;
 }catch(const exception& e){status(dir,"Ошибка записи");output(dir/"error.txt")<<e.what()<<"\n";throw;}
}
}
