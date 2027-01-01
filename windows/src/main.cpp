#include "lab/runner.hpp"
#include "lab/panel.hpp"
#include <iostream>
namespace fs=std::filesystem;
int main(int argc,char** argv){
 try{
  bool preview=argc>1&&Str(argv[1])=="--gallery";
  fs::path exportDir=fs::current_path();
  fs::path home=fs::canonical(argv[0]).parent_path();
  if(fs::exists(home/"../Resources/assets"))fs::current_path(home/"../Resources");
  else if(fs::exists(home/"assets"))fs::current_path(home);
  if(argc>1&&(Str(argv[1])=="--lab"||Str(argv[1])=="--bench"||Str(argv[1])=="--reference"||Str(argv[1])=="--rig"||Str(argv[1])=="--aero"||Str(argv[1])=="--compare"||Str(argv[1])=="--dummy"||Str(argv[1])=="--bridge"))return Lab::run(argc,argv,exportDir);
#ifdef _WIN32
  const char* appdata=getenv("LOCALAPPDATA");
  auto saves=preview?exportDir/"preview-only":fs::path(appdata?appdata:".")/"Kinetika";
#else
  auto saves=preview?exportDir/"preview-only":fs::path(getenv("HOME"))/"Library"/"Application Support"/"Kinetika";
#endif
  if(!preview)fs::create_directories(saves);
  SetConfigFlags(FLAG_MSAA_4X_HINT|FLAG_WINDOW_RESIZABLE|(preview?FLAG_WINDOW_HIDDEN:FLAG_VSYNC_HINT));
  InitWindow(1280,760,"KINETIKA 2.36   /   Мастерская");
  SetExitKey(KEY_NULL);SetWindowMinSize(850,536);
  if(preview)if(const char* dims=getenv("KINETIKA_GALLERY_SIZE")){
   int width=0,height=0;
   if(sscanf(dims,"%dx%d",&width,&height)==2&&width>=850&&width<=3840&&height>=536&&height<=2160)
    SetWindowSize(width,height);
  }
  if(!preview){
   int w=GetMonitorWidth(0),h=GetMonitorHeight(0);
   int a=min(1560,w-56),b=min(950,h-103);SetWindowSize(a,b);SetWindowPosition((w-a)/2,(h-b)/2+7);
  }
  SetTargetFPS(preview?240:60);
  UI ui;Renderer renderer;Editor editor;Play play;EngineSound sound;
  Lab::PanelUI lab;lab.root=saves/"Lab";lab.binary=home/"Kinetika";
#ifdef _WIN32
  lab.binary=home/"Kinetika.exe";
#endif
  if(!preview)play.settings.wind=4;
  ui.init();renderer.init();renderer.makeVehicleIcons();play.geometry=renderer.models;editor.init(saves.string());if(!preview){sound.init();installPad();}
  auto launch=[&](bool crash=false,bool pool=false){
   if(editor.plan.parts.empty()){editor.note("Добавьте детали перед запуском");return;}
   if(!preview)editor.writeDraft();
   editor.cancel();
   play.scenario=editor.scenario;
   if(crash)play.crashTest(editor.plan);else play.start(editor.plan,false,0,pool);
   play.camera(.1);if(!preview)DisableCursor();
  };
  int frame=preview&&argc>2?atoi(argv[2]):0;bool focused=true;
  while(!WindowShouldClose()){
   if(!preview&&IsWindowFocused()!=focused){focused=IsWindowFocused();SetTargetFPS(focused?60:12);}
   ui.refresh();float dt=min(.08f,GetFrameTime());bool run=false;

   if(preview){
    if(frame==1)editor.menu=1;
    if(frame==2){editor.menu=0;editor.plan.preset(6);editor.resetView();editor.science=true;}
    if(frame==3){launch();for(int i=0;i<820;i++){Controls c;c.gas=1;play.sim->step(c,1.f/120);}play.camera(.1);}
    if(frame==4){editor.plan.preset(5);launch();for(int i=0;i<450;i++){Controls c;c.gas=c.boost=1;play.sim->step(c,1.f/120);}play.look=.58;play.camera(.1);}
    if(frame==5){editor.plan.preset(8);launch();for(int i=0;i<830;i++){Controls c;c.gas=i<662;play.sim->step(c,1.f/120);}play.look=1.94;play.arm=6.9;play.camera(.1);}
    if(frame==6){play.sim.reset();editor.science=false;editor.plan.preset(7);editor.resetView();editor.setTool(Rocket);}
    if(frame==7){editor.menu=2;}
    if(frame==8){editor.menu=0;editor.plan.preset(9);editor.cancel();editor.tab=0;editor.resetView();}
    if(frame==9){launch();for(int i=0;i<610;i++){Controls c;c.gas=1;play.advance(c);}play.camera(.1);}
    if(frame==10){editor.plan.preset(8);play.crashTest(editor.plan);for(int i=0;i<260&&!play.paused;i++)play.advance({});play.camera(.1);}
    if(frame==11){
     for(auto& p:editor.plan.parts)if(p.k==Crumple)p.k=Honeycomb;
     play.crashTest(editor.plan);for(int i=0;i<260&&!play.paused;i++)play.advance({});
     play.sim->stress=true;play.camera(.1);
    }
    if(frame==12){play.review.seek(play.sim,0);play.camera(.1);}
    if(frame==13){play.review.seek(play.sim,int(play.review.frames.size())-89);play.camera(.1);}
    if(frame==14){
     play.sim.reset();editor.resetView();editor.tab=4;
     for(auto& p:editor.plan.parts)if(p.k==Honeycomb)editor.select(p.id);
    }
    if(frame==15){editor.plan.preset(10);editor.cancel();editor.tab=5;editor.resetView();}
    if(frame==16){editor.plan.preset(11);editor.cancel();editor.tab=5;editor.resetView();}
    if(frame==17){launch();for(int i=0;i<620;i++){Controls c;c.fly=1;play.advance(c);}play.look=.7;play.camera(.1);}
    if(frame==18){editor.plan.preset(6);launch();for(int i=0;i<4390;i++){Controls c;c.gas=1;play.advance(c);}play.camera(.1);}
    if(frame==19){for(int i=0;i<3200;i++){Controls c;c.gas=1;play.advance(c);}play.camera(.1);}
    if(frame==20){play.look=1.2;play.camera(.1);}
    if(frame>=21&&frame<=26){
     play.sim.reset();editor.cancel();editor.science=false;editor.plan.preset(frame-9);editor.resetView();
    }
    if(frame>=27&&frame<=31){
     int k=frame-15;
     editor.plan.preset(k);launch();
     for(int i=0;i<(k==16?225:k==14?309:386);i++){
      Controls c;c.gas=k!=14&&k!=16;c.turn=(k==12||k==13)&&i>218?.55f:0;
      c.tilt=k==14&&i>113;c.boost=k==16;
      play.advance(c);
     }
     if(k==16)play.tilt=.23f;
     if(k==14)play.look=.56f;
     play.camera(.3);
    }
    if(frame==32){
     editor.plan.preset(17);play.crashTest(editor.plan);
     for(int i=0;i<220&&!play.paused;i++)play.advance({});
     play.review.seek(play.sim,60);play.arm=6.9;play.look=1.65;play.camera(.1);
    }
    if(frame==33||frame==34){
     editor.plan.preset(frame==33?12:15);launch();play.look=1.68f;play.tilt=-.18f;play.camera(.1);
    }
    if(frame==35){editor.plan.preset(12);launch();play.inside=true;play.camera(.1);}
    if(frame==36){editor.plan.preset(15);launch();play.camera(.1);}
    if(frame>=37&&frame<43){
     play.sim.reset();editor.cancel();editor.science=false;editor.plan.preset(frame-19);editor.resetView();
    }
    if(frame==43){editor.plan.preset(14);launch();for(int i=0;i<347;i++){Controls c;c.tilt=i>=119;play.advance(c);}play.look=-1.38f;play.arm=10.4f;play.camera(.3);}
    if(frame==44){editor.plan.preset(18);launch();for(int i=0;i<275;i++){Controls c;c.boost=1;c.roll=i>201;play.advance(c);}play.look=.75f;play.tilt=.34f;play.camera(.3);}
    if(frame==45||frame==46||frame==47||frame==48){
     play.sim.reset();editor.cancel();editor.science=false;editor.menu=0;editor.tab=5;
     editor.plan.preset(frame%2?24:22);editor.resetView();
     if(frame>=47)editor.yaw=.85;
    }
    if(frame==49||frame==50){
     editor.plan.preset(frame%2?24:22);launch();
     for(int i=0;i<195;i++){Controls c;c.gas=1;play.advance(c);}
     play.look=2.29f;play.tilt=-.142f;play.camera(.2);
    }
    if(frame>=51&&frame<=54){
     editor.plan.preset(frame%2?24:22);editor.plan.zone=2;play.speedIndex=2;play.crashTest(editor.plan);
     for(int i=0;i<250&&!play.paused;i++)play.advance({});
     if(frame<=52)play.review.seek(play.sim,int(play.review.frames.size())-86);
     play.look=1.38f;play.arm=6.43f;play.tilt=-.011;play.camera(.13);
    }
    if(frame>=55&&frame<=59){
     play.sim.reset();editor.menu=0;editor.cancel();editor.science=false;editor.tab=5;
     editor.plan.preset(frame%2?25:26);editor.resetView();
     if(frame>=57)editor.yaw=.85;
     if(frame==59)editor.menu=1;
    }
    if(frame>=60&&frame<=63){
     editor.menu=0;editor.plan.preset(frame%2?26:25);launch();
     for(int i=0;i<226;i++){Controls c;c.gas=1;play.advance(c);}
     play.look=frame<62?2.36f:.84f;play.tilt=-.124f;play.camera(.2);
    }
    if(frame==64||frame==65){
     editor.plan.preset(frame==64?24:22);launch();
     play.look=2.29;play.tilt=-.069;play.arm=5.84;
     for(int i=0;i<80;i++)play.advance({});
     auto& s=*play.sim;s.stress=true;
     if(frame==65)s.inspect=s.equipment[DesertWheel][1];
     int j=frame==64?SoftBody::index(4,2,0):SoftBody::ring(2,2,4);
     s.pull={s.inspect,j,s.nodePoint(s.inspect,j)+V(.283,.46,-.135)};
     for(int i=0;i<14;i++)play.advance({});
     play.camera(.3);
    }
    if(frame>=66&&frame<=69){
     int presets[]={24,22,25,26};
     editor.plan.preset(presets[frame-66]);launch();play.inside=true;play.camera(.2);
    }
    if(frame==70||frame==71){
     editor.plan.preset(frame==70?24:26);editor.plan.zone=2;play.speedIndex=2;play.crashTest(editor.plan);
     for(int i=0;i<240&&!play.paused;i++)play.advance({});
     play.review.seek(play.sim,int(play.review.frames.size())-80);
     play.look=1.33;play.tilt=.039;play.arm=6.9;play.sim->stress=frame==70;play.camera(.2);
    }
    if(frame>=72&&frame<88){
     int presets[]={24,24,24,24,22,25,26,8,24,24,24,24,24,26,24,24};
     int i=frame-72;
     play.pattern=i==8?1:i==9?2:i==10||i==11?3:0;
     editor.plan.preset(presets[i]);editor.plan.zone=2;
     play.speedIndex=i==12?4:i==3||i==6||i==7||i==11?3:2;
     play.crashTest(editor.plan);
     for(int j=0;j<270&&!play.paused;j++)play.advance({});
     int back=i==0?105:i==1?85:i==13?78:i==14?1:66;
     play.review.seek(play.sim,int(play.review.frames.size())-back);
     play.look=i==9?-1.42f:i==10?1.98f:i==11?2.22f:1.45f;
     play.tilt=i>=8&&i<12?.24f:-.056f;play.arm=i==7?7.4f:6.4f;
     play.sim->stress=play.showFrame=i==15;play.camera(.2);
    }
    if(frame==88){play.sim.reset();editor.menu=0;editor.plan.preset(24);editor.tab=5;editor.resetView();play.speedIndex=3;}
    if(frame>=89&&frame<105){
     struct Snapshot {int model,mode,back;float angle,tilt,arm;bool grid=false;};
     constexpr Snapshot shots[]={
      {16,0,66,1.35,.04,10.6},{16,4,74,1.12,.11,10.4},{16,5,77,1.19,.05,10.4},
      {18,0,71,1.34,.04,10.5},{18,4,68,1.25,.04,10.5},{18,5,69,1.17,.08,10.5},
      {12,0,65,1.39,-.06,12.1},{13,0,65,1.39,-.08,14.4},{15,0,65,1.48,-.08,15.2},
      {23,0,56,1.28,.01,13.2},{14,0,73,1.4,-.08,11.4},{2,0,66,1.37,.04,9.8},
      {6,1,69,-1.7,-.02,8.7},{11,0,60,1.31,.04,8.1},
      {13,0,77,1.45,-.04,18.f,true},{18,5,82,1.22,.13,10.f,true}};
     auto shot=shots[frame-89];
     editor.plan.preset(shot.model);play.pattern=shot.mode;play.speedIndex=3;
     play.crashTest(editor.plan);
     for(int i=0;i<320&&!play.paused;i++)play.advance({});
     if(!play.paused)throw runtime_error("missed impact "+num(shot.model));
     play.review.seek(play.sim,int(play.review.frames.size())-shot.back);
     play.look=shot.angle;play.tilt=shot.tilt;play.arm=shot.arm;
     play.showFrame=play.sim->stress=shot.grid;play.camera(.2);
    }
    if(frame>=105&&frame<=116){
     bool drive=frame>110;int k=27+(frame-105)%6;
     editor.plan.preset(k);play.start(editor.plan);
     for(int i=0;i<(drive?814:80);i++){
      Controls c;
      c.fly=(k==29||k==30)&&i>60&&i<640;c.gas=i>60&&(k<=28||k>=31||i>480);
      c.slew=i>470&&i<520;c.tilt=i>585&&i<602;play.advance(c);
     }
     play.look=drive?-2.01f:2.33f;play.tilt=drive?-.192f:.046f;
     play.arm=k==27?10.3f:k==28?11.2f:k==29?11.f:k==30?13.5f:k==31?7.4f:8.9f;
     play.camera(.2);
    }
    if(frame>=117&&frame<=124){
     int k=frame==121?29:frame==122?32:frame==123?28:frame==124?13:24;
     int gun=frame==117?0:frame==118||frame==121?1:2;
     editor.plan.preset(k);play.start(editor.plan);
     for(int i=0;i<85;i++)play.advance({});
     play.walk();play.kit.selected=gun;
     V eye=play.sim->base()*V(k==29?5.9f:k==28?7.2f:k==13?7.54f:4.74f,1.628f,k==13?-5.18f:-2.93f);
     V aim=play.sim->base()*V(0,k==29?2.774f:k==28?1.513f:k==32?1.311f:k==13?1.406f:.682f,k==13?-1.052f:-.764f);
     play.player->setWorldTransform(pos(eye-Y*.731f));
     V delta=(aim-eye).normalized();play.look=atan2f(-delta.x(),-delta.z());play.tilt=asinf(delta.y());
     int ticks=frame==117?6:frame==118?34:frame==119?0:frame==120?42:frame==121?55:frame==122?49:frame==123?54:69;
     play.kit.trigger=true;play.kit.held=gun==1;
     for(int i=0;i<ticks;i++)play.advance({});
     auto& s=*play.sim;
     printf("SHOT %d model %d part %d marks %zu impacts %d broken %zu dent %.3f links %d\n",frame,k,s.struck,s.scars.size(),s.detonations,s.broken.size(),s.maxDent,s.ruptures);
     play.camera(.1);
    }
    if(frame==125||frame==126){
     editor.plan.preset(32);play.start(editor.plan);
     for(int i=0;i<120;i++)play.advance({});
     play.kit.trigger=true;
     for(int i=0;i<(frame==125?4:64);i++)play.advance({});
     play.kit.aiming=frame==126;play.camera(.1);
     printf("TANK %d impacts %d\n",frame,play.sim->detonations);
    }
    if(frame>=127&&frame<133){
     editor.plan.preset(frame-100);play.speedIndex=3;play.pattern=0;play.crashTest(editor.plan);
     for(int i=0;i<320&&!play.paused;i++)play.advance({});
     if(!play.paused)throw runtime_error("hangar crash "+num(frame));
     play.review.seek(play.sim,int(play.review.frames.size())-68);
     play.look=1.36;play.tilt=-.039f;play.arm=frame==130?13.5f:10.4f;play.camera(.2f);
    }
    if(frame==133){play.sim.reset();editor.menu=1;editor.plan.preset(27);editor.tab=5;editor.resetView();}
    if(frame==134||frame==135){
     play.sim.reset();editor.menu=0;editor.plan.preset(frame==134?30:32);editor.tab=5;editor.resetView();
    }
    if(frame==136||frame==137){
     editor.plan.preset(32);play.start(editor.plan);
     for(int i=0;i<120;i++)play.advance({});
     play.kit.trigger=true;
     for(int i=0;i<(frame==136?19:35);i++)play.advance({});
     play.kit.aiming=true;play.camera(.1);
    }
    if(frame>=138&&frame<=140){
     editor.plan.preset(24);play.start(editor.plan);
     for(int i=0;i<60;i++)play.advance({});
     play.walk();play.kit.selected=frame-138;play.kit.aiming=true;
     for(int i=0;i<45;i++)play.advance({});
     play.scan();play.camera(.1);
    }
    if(frame>=141&&frame<156){
     int k=std::array<int,15>{24,24,24,0,13,16,18,24,27,28,29,30,31,32,14}[frame-141];
     editor.plan.preset(k);play.speedIndex=4;play.pattern=k==18?5:0;play.crashTest(editor.plan);
     for(int i=0;i<330&&!play.paused;i++)play.advance({});
     if(!play.paused)throw runtime_error("total failure review "+num(k));
     auto& s=*play.sim;
     printf("BREAK %d model %d pieces %d fractured %zu broken %zu retained %.2f\n",frame,k,s.pieceCount(),s.fragments.size(),s.broken.size(),s.links[0].mass);
     int back=frame==141?96:frame==142?81:frame==143?58:frame==148?68:74;
     play.review.seek(play.sim,int(play.review.frames.size())-back);
     play.look=1.38f;play.tilt=frame==148?.21f:.022f;
     play.arm=k==24?8.2f:k==0?8.9f:k==13||k==14?15.7f:k==30?14.1f:11.78f;
     if(frame==148){play.sim->stress=true;play.showFrame=false;play.sim->inspect=play.sim->equipment[Mono][0];}
     play.camera(.2f);
    }
    if(frame>=156&&frame<178){
     int k=frame<162?33+frame-156:frame==164?34:frame==165?35:33;
     editor.plan.preset(k);editor.menu=0;editor.tab=5;editor.resetView();
     if(frame<163){play.clearMap();play.sim.reset();if(frame==162)editor.menu=1;}
     else{
      if(frame==166||frame==167||frame==168)editor.plan.zone=8;
      play.start(editor.plan);
      auto& c=play.sim->space->climate;c=Climate{};
      if(frame>=163&&frame<=165){
       c.hour=frame==163?13:frame==164?18:0;c.weather=frame==165?1:0;c.wind=frame==165?13:0;
       for(int i=0;i<470;i++){
        Controls input;input.gas=i>=60;input.turn=i>=360&&i<422;input.hand=i>=377&&i<410;
        play.advance(input);
       }
       play.arm=5.9;play.look=frame==165?.49f:2.33f;play.tilt=-.086f;play.camera(.17f);
      }else if(frame==166||frame==167){
       for(int i=0;i<50;i++)play.advance({});
       play.camera(.2f);if(frame==167)play.cam={rv(V(567,43,117)),rv(V(630,5,35)),rv(Y),57,CAMERA_PERSPECTIVE};
      }else if(frame==168){
       play.camera(.2f);play.openMap();
      }else if(frame>=169&&frame<=171){
       for(int j=0;j<5;j++){
        Plan p;p.preset(34+j);play.place(p,pos({837.f+6.5f*j,.04f,77},Q(Y,2.52)));
       }
       for(int j=0;j<3;j++)play.place(play.single(j==1?Cushion:Crate),pos({840.f+3*j,.034,85}));
       for(int j=0;j<37;j++)play.advance({});
       play.cam={rv(V(853,5,100)),rv(V(850,1,80)),rv(Y),58,CAMERA_PERSPECTIVE};
       if(frame==170){play.openMap();play.mapMode=2;play.mapCamera();play.brush.preset(28);play.objectName=titles[28];play.cursor=V(859,0,94);play.validDrop=true;}
       if(frame==171){c.weather=4;c.hour=17.33;c.wind=5;}
      }else if(frame>=172&&frame<=174){
       for(int i=0;i<75;i++)play.advance({});
       play.walk();play.kit.selected=frame-169;play.camera(.1);
      }else if(frame==175){
       c.weather=2;c.wind=13;c.hour=18;play.camera(.1);
      }else if(frame==176){
       c.weather=3;play.camera(.1);
      }else if(frame==177){
       play.camera(.1);play.openMap();play.mapTab=1;play.mapPage=6;
      }
     }
    }
    if(frame>=178&&frame<188){
     int k=frame==179?33:frame==180?28:frame==181?29:frame==182?16:frame==183?31:frame==184?34:27;
     editor.plan.preset(k);editor.menu=0;play.start(editor.plan);
     auto& c=play.sim->space->climate;
     c=Climate{};c.wind=frame==181?15:frame==186?0:12;
     c.weather=frame==181?1:0;c.hour=frame==181?17.44f:13;
     for(int i=0;i<(frame==180?694:frame==181?454:frame==182?364:frame==185?730:80);i++){
      Controls in;in.gas=k==28||frame==185;in.fly=k==29;in.boost=k==16;
      play.advance(in);
     }
     if(frame==184){play.walk();play.kit.selected=4;play.kit.aiming=true;play.kit.zoom=1;}
     if(frame==180||frame==181||frame==182||frame==185){play.look=frame==181?1.38f:frame==182?.973f:2.31f;play.tilt=frame==182?.04f:-.117f;}
     play.camera(.18f);
     if(frame==178){play.openMap();play.mapMode=3;}
     if(frame==179)play.openMap();
     if(frame==186||frame==187)play.cam={rv(V(139,4.7f,149)),rv(V(145.5,6.27,142)),rv(Y),43,CAMERA_PERSPECTIVE};
    }
    if(frame>=188&&frame<200){
     constexpr int sites[]={0,16,19,7,20,17,18,21,21,0,9,20};
     int site=sites[frame-188];
     editor.plan.preset(frame==196?28:frame==195?24:33);
     editor.plan.zone=8;editor.menu=0;play.start(editor.plan,false,site);
     auto& air=play.sim->space->climate;
     air=Climate{};air.wind=4;
     if(frame==194)air.hour=17.55f;
     int ticks=frame==192?791:frame==195?527:frame==196?609:frame==194?414:frame==197?469:80;
     for(int i=0;i<ticks;i++){
      if(frame==192&&i==80)play.sim->space->lift.command(16);
      Controls in;in.gas=(frame==194||frame==197)&&play.sim->speed<19;
      play.advance(in);
     }
     play.camera(.18f);
     if(frame==188)play.cam={rv(V(555,102,211)),rv(V(645,36,49)),rv(Y),49,CAMERA_PERSPECTIVE};
     if(frame==189||frame==199){play.openMap();play.mapMode=4;}
     if(frame==193)play.cam={rv(V(748,99,104)),rv(V(698,62,20)),rv(Y),58,CAMERA_PERSPECTIVE};
     if(frame==198){play.openMap();play.mapMode=2;play.focus=play.sim->origin();play.brush.preset(37);play.objectName=titles[37];play.mapCamera();}
    }
    if(frame>=200){
     play.sim.reset();editor.menu=0;editor.plan.preset(24);editor.resetView();
     lab.open=frame<203;lab.mode=frame<203?(frame-200)%3:0;
     if(frame>=204&&frame<=213){
      const int menus[]={1,11,9,3,5,4,6,7,8,10};
      editor.menu=menus[frame-204];
      if(frame==209){
       auto& p=editor.plan.parts.front();p.material=5;editor.selection=p.id;
      }
     }
     if(frame>=214&&frame<=218){const int modes[]={5,4,6,7,8};lab.open=true;lab.mode=modes[frame-214];}
    }
    ui.click=false;
   }else if(play.sim){
    if(!play.input(dt,editor)){EngineSound::quiet();play.keepSettings();play.review=CrashReview{};play.clearMap();play.sim.reset();EnableCursor();SetMousePosition(GetScreenWidth()/2,GetScreenHeight()/2);}
   }else{
    if(lab.open){
     if(IsKeyPressed(KEY_ESCAPE)||IsKeyPressed(KEY_F4))lab.open=false;
    }else if(!editor.menu&&IsKeyPressed(KEY_F4)){
     lab.open=true;editor.cancel();
    }else{
     editor.pad=readPad();editor.input(ui,renderer,dt);
     if(!editor.menu&&(IsKeyPressed(KEY_ENTER)||IsKeyPressed(KEY_TAB)))launch();
    }
   }
   lab.poll();BeginDrawing();ClearBackground(bg);
   if(play.sim){
    if(!preview&&!play.help){

     if(IsKeyPressed(KEY_Y))renderer.showFPS=!renderer.showFPS;
    }
    renderer.sectionTop=play.mapCutoff();
    renderer.scene(play.cam,play.sim->plan,play.sim.get(),0,nullptr,play.sim->visualBase().getOrigin());
    if(play.mapMode==2)play.ghost(renderer);else play.drawEffects(renderer);play.hud(ui,editor,&renderer);
    if(!preview&&!play.mapMode&&!play.help&&renderer.showFPS){
     float baseX=(play.seat&&play.sim->count(Bore))?ui.w/2-145:ui.w-550;
     float baseY=(play.seat&&play.sim->count(Bore))?72:18;

     ui.card(baseX,baseY,290,38);
     ui.label(num(GetRenderWidth())+" × "+num(GetRenderHeight()),baseX+18,baseY+9,15,ink);
     ui.label(num(GetFPS())+" FPS",baseX+271,baseY+8,17,lime,1);
    }
   }else{
    renderer.sectionTop=10000;
    editor.updateCamera(ui);
    renderer.scene(editor.camera,editor.plan,nullptr,editor.selection,editor.ghost?&editor.brush:nullptr,
                   editor.target,editor.placementCopies,editor.placementGrowth);
    bool click=ui.click;if(lab.open)ui.click=false;
    editor.testSpeed=play.speeds[play.speedIndex];run=editor.draw(ui,renderer);
    if(editor.showLab){editor.showLab=false;lab.open=true;click=false;editor.cancel();}
    if(lab.open){ui.click=click;lab.draw(ui,editor.plan);run=false;}
    if(!preview)SetMouseCursor(ui.hot?MOUSE_CURSOR_POINTING_HAND:editor.tool>=0?MOUSE_CURSOR_CROSSHAIR:MOUSE_CURSOR_DEFAULT);
   }
   if(preview){
    rlDrawRenderBatchActive();Image image=LoadImageFromScreen();
    ExportImage(image,(exportDir/("test"+num(frame)+".png")).string().c_str());UnloadImage(image);
   }
   if(run)launch(editor.quickTest,editor.poolTest);
   if(!preview)enablePad(!play.sim&&!editor.menu&&!lab.open);
   EndDrawing();
   if(preview){
    int stop=220;
    if(const char* limit=getenv("KINETIKA_GALLERY_STOP"))stop=atoi(limit);
    if(++frame>=stop)break;
   }
  }
  if(!preview){uninstallPad();editor.writeDraft();}
  renderer.close();if(!preview)sound.close();CloseWindow();return 0;
 }catch(const exception& e){cerr<<e.what()<<endl;return 1;}
}
