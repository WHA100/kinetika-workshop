#include "raylib.h"
static bool pointerDown = false;
static Vector2 pointerDelta{};
static bool smokeMouseDown(int button){return button==MOUSE_BUTTON_LEFT&&pointerDown;}
static Vector2 smokeMouseDelta(){return pointerDelta;}
#define IsMouseButtonDown smokeMouseDown
#define GetMouseDelta smokeMouseDelta
#include <string>
static std::string clipboard;
static const char* readClip(){return clipboard.c_str();}
static void writeClip(const char* s){clipboard=s;}
#define SetClipboardText writeClip
#define GetClipboardText readClip
static int pressedKey=0,unicodeKey=0,modifier=0;
static bool testKey(int key){return pressedKey&&pressedKey==key;}
static bool testDown(int key){return modifier&&modifier==key;}
static int testCharacter(){int c=unicodeKey;unicodeKey=0;return c;}
#define IsKeyPressed testKey
#define IsKeyDown testDown
#define GetCharPressed testCharacter
#include "editor.hpp"
#include <filesystem>
#include <iostream>

int main(int argc,char** argv){
 if(argc!=4)return 2;
 std::filesystem::current_path(argv[1]);
 const std::filesystem::path evidence(argv[2]);
 bool small=std::string(argv[3])=="small";
 SetTraceLogLevel(LOG_WARNING);
 SetConfigFlags(FLAG_MSAA_4X_HINT);
 InitWindow(small?850:1280,small?536:760,"KINETIKA live preview");
 UI ui;
 Renderer renderer;
 ui.init();
 renderer.init();
 renderer.makeVehicleIcons();

 Editor editor;
 const auto profile=evidence/argv[3];std::filesystem::create_directories(profile);
 editor.init(profile.string());
 editor.plan.preset(4);
 editor.tab=2;
 editor.target=V(0,.14f,0);
 editor.dist=2.35f;
 editor.pitch=.53f;
 editor.yaw=2.32f;
 editor.menu=0;
 int highlightedPixels=0;
 Vector2 marker{};
 int markerPixels=0;
 auto frame=[&](float x,float y,bool click=false,const char* image=nullptr) {
  ui.refresh();
  ui.mx=x;ui.my=y;ui.click=click;
  editor.updateCamera(ui);
  BeginDrawing();
  ClearBackground(bg);
  renderer.scene(editor.camera,editor.plan,nullptr,editor.selection,nullptr,editor.target);
  editor.draw(ui,renderer);
  if(image){
   rlDrawRenderBatchActive();
   Image screenshot=LoadImageFromScreen();
   ExportImage(screenshot,(evidence/(std::string(argv[3])+"-"+image)).string().c_str());
   highlightedPixels=markerPixels=0;
   marker={};
   int x0=int(((ui.w-1136)*.5f+348)*screenshot.width/ui.w);
   int y0=int(((ui.h-650)*.5f+126)*screenshot.height/ui.h);
   int x1=x0+int(440*screenshot.width/ui.w),y1=y0+int(375*screenshot.height/ui.h);
   for(int row=y0;row<y1;++row)for(int col=x0;col<x1;++col){
    Color c=GetImageColor(screenshot,col,row);
    if(abs(int(c.r)-96)<3&&abs(int(c.g)-241)<3&&abs(int(c.b)-223)<3){
     ++markerPixels;marker.x+=col;marker.y+=row;
    }
    if(c.r>140&&c.r>2*c.b&&c.r>1.3f*c.g)++highlightedPixels;
   }
   if(markerPixels){marker.x/=markerPixels;marker.y/=markerPixels;}
   UnloadImage(screenshot);
  }
  EndDrawing();
 };
 ui.refresh();
 const float xf=(ui.w-1136)*.5f,yf=(ui.h-680)*.5f;
 auto press=[&](int a,int b){frame(xf+a,yf+b,true);};
 auto photo=[&](const char* name){frame(-1,-1,false,name);};
 // Load the untouched 2.32 fixture through Projects, overwrite only a sandbox
 // copy after explicit confirmation, then save and reopen a second slot.
 const float px=(ui.w-1029)*.5f+25,py=(ui.h-597)*.5f+75;
 auto project=[&](int a,int b){frame(px+a,py+b,true);};
 std::filesystem::copy_file(evidence/"compound-232.kin",editor.path(1));
 frame(236,30,true);project(893,269);
 auto legacy=[&]{return editor.menu==0&&editor.plan.parts.size()==1&&editor.plan.parts.front().boxes.size()==3
  &&abs(editor.plan.parts.front().mass()-257.6f)<.01f&&!editor.plan.parts.front().forged();};
 if(!legacy())return 70;
 frame(361,31,true);
 if(editor.menu!=1||editor.replaceSlot!=1)return 71;
 photo("legacy-confirm.png");project(740,266);if(!legacy())return 72;
 frame(236,30,true);project(793,89);project(740,266);
 if(editor.slot!=2||!std::filesystem::exists(editor.path(2)))return 73;
 editor.plan.preset(33);
 frame(236,30,true);project(893,269);
 if(!legacy())return 74;
 photo("legacy-opened.png");
 std::cout<<argv[3]<<" 2.32 fixture opened, confirmed replacement in isolated slot 1, saved copy and reopened slot 2, three boxes 257.6 kg."<<std::endl;
 editor.plan.preset(4);editor.cancel();editor.dist=2.35f;editor.target=V(0,.14f,0);
 frame(168,101,true);
 if(editor.menu!=12)return 50;
 photo("forge-main.png");
 auto& f=editor.forge;
 auto key=[&](int k,bool cmd=false,int cp=0){
  modifier=cmd?(small?KEY_LEFT_CONTROL:KEY_LEFT_SUPER):0;pressedKey=k;unicodeKey=cp;
  frame(-1,-1);modifier=pressedKey=unicodeKey=0;
 };
 auto& c=f.code;
 if(!f.sample.forged()||!f.validCode){std::cout<<f.error<<std::endl;return 51;}
 if(f.tab!=ForgeState::Language||!f.spec.hollow||f.spec.ops.size()!=1)return 52;
 auto initial=c.doc.text;
 key(KEY_A,true);key(0,false,0x042f);key(0,false,0x0416);key(KEY_LEFT);key(KEY_BACKSPACE);
 if(c.doc.text!="Ж"||c.doc.caret!=0)return 53;
 key(KEY_A,true);clipboard=initial;key(KEY_V,true);
 key(KEY_Z,true);if(c.doc.text!="Ж")return 54;
 key(KEY_Y,true);if(c.doc.text!=initial)return 55;
 auto replaceCode=[&](const std::string& text){clipboard=text;key(KEY_A,true);key(KEY_V,true);};
 replaceCode("# Проверка\npart \"Проба\" {\n material олово\n}");
 photo("forge-error.png");
 if(f.validCode||f.issue!=3){std::cout<<"Issue "<<f.issue<<" "<<f.error<<std::endl;return 56;}
 press(103,632);press(1000,639);
 if(editor.menu!=12||editor.partLibrary.success)return 57;
 key(KEY_Z,true);if(!f.validCode||c.doc.text!=initial)return 58;
 std::string source="# Русский комментарий    с пробелами\n"+initial+"\n";
 replaceCode(source);
 if(!f.validCode||f.spec.source!=source)return 59;
 auto fragment=[&](int i){press(612,97);press(124+332*(i%2),211+63*(i/2));};
 auto longText=std::string("# ")+std::string(402,'x')+"\n";
 for(int i=0;i<32;++i)longText+="# Проверка прокрутки\n";
 replaceCode(longText+source);
 if(!f.validCode||c.top==0)return 80;
 key(KEY_HOME,true);key(KEY_END);
 if(c.left<=0||c.top!=0)return 81;
 key(KEY_Z,true);if(c.doc.text!=source)return 82;
 c.go(source.find("    subtract"));
 press(593,96);photo("forge-snippets.png");press(478,211);photo("forge-union.png");
 if(!f.validCode||f.spec.ops.size()!=2||f.spec.ops.front().subtract||c.doc.text.find("Русский комментарий")==std::string::npos)return 83;
 key(KEY_Z,true);if(c.doc.text!=source)return 84;
 fragment(6);
 if(!f.validCode||f.spec.name!="Новая деталь")return 85;
 for(int i:{0,1,2,3,4,5}){
  fragment(i);
  if(!f.validCode||c.doc.text==KplInsert::blank){std::cout<<"fragment "<<i<<" "<<c.warning<<std::endl;return 86;}
  key(KEY_Z,true);if(c.doc.text!=KplInsert::blank)return 87;
 }
 key(KEY_Z,true);if(c.doc.text!=source)return 88;
 std::cout<<argv[3]<<" UTF-8 selection, cursor insertion, six fragments, blank recipe and two-axis scrolling passed."<<std::endl;
 key(KEY_S,true);photo("forge-saved.png");
 if(!editor.partLibrary.success){std::cout<<f.message<<std::endl;return 60;}
 press(273,635);photo("forge-library.png");press(476,173);photo("forge-kpl.png");
 if(c.doc.text!=source||!f.validCode)return 61;
 press(1007,640);if(!editor.brush.forged())return 62;
 editor.brush.p=V(0,.14f,0);editor.place(editor.brush,false);photo("forge-placed.png");
 if(editor.plan.parts.size()!=1||!editor.plan.parts.front().forged())return 63;
 auto file=(profile/"forge.kin").string();
 if(!editor.plan.save(file)||!editor.plan.load(file)||editor.plan.parts.front().forge.source!=source)return 64;
 frame(ui.w-130,525,true);frame(-1,-1);
 if(editor.menu!=12||c.doc.text!=source)return 65;
 auto revised=source;revised.replace(revised.find("wall: 5"),7,"wall: 8");
 replaceCode(revised);press(1007,640);
 if(editor.plan.parts.front().forge.wall!=8||editor.plan.parts.front().forge.source!=revised)return 66;
 frame(ui.w-130,525,true);press(273,635);press(476,173);frame(-1,-1);
 if(!f.editId||c.doc.text!=source)return 89;
 press(983,635);if(editor.plan.parts.size()!=1||editor.plan.parts.front().forge.source!=source)return 90;
 frame(168,101,true);press(860,30);photo("forge-help.png");
 for(int n=0;n<3;n++){
  press(851,33);press(125+237*n,100);press(978,387);
  if(clipboard!=KplLessons::examples[n])return 67;
  press(813,390);frame(-1,-1);
  if(!f.validCode||f.spec.source!=clipboard){std::cout<<"Lesson "<<n<<" "<<f.error<<std::endl;return 68;}
  photo(n==0?"forge-profile.png":n==1?"forge-engine.png":"forge-hull.png");
 }
 std::cout<<argv[3]<<" UTF-8 comments and cursor, undo, redo, error line, blocked save, .kpart, .kin, edited recipe, three KPL lessons passed."<<std::endl;
 press(365,34);press(157,133);press(487,30);press(72,134);
 photo("forge-ops.png");
 if(f.spec.ops.size()!=1||!f.sample.forged())return 75;
 press(370,95);if(!f.spec.ops.empty())return 76;
 press(475,95);if(f.spec.ops.size()!=1)return 77;
 press(728,33);press(69,96);photo("forge-collection.png");
 press(260,97);photo("forge-engines.png");
 press(427,98);photo("forge-vehicles.png");
 bool subs=Forge::vehicles().front().find("Наутилус")!=Str::npos;
 if(!subs)return 91;
 press(485,171);photo("forge-submarine.png");
 if(editor.menu!=0||editor.plan.watercraft.mode!=2)return 92;
 frame(168,101,true);press(728,33);press(427,98);
 press(subs?1031:476,subs?264:173);
 if(editor.menu!=0||editor.plan.parts.size()<3)return 78;
 photo("forge-vehicle.png");
 frame(168,101,true);press(851,32);press(343,94);press(807,390);frame(-1,-1);press(775,639);
 if(editor.menu!=0)return 79;
 photo("forge-replaced.png");
 frame(168,101,true);
 std::cout<<argv[3]<<" Operations, vehicles and engine replacement passed."<<std::endl;
 editor.plan.preset(4);editor.cancel();editor.partLibrary.reset();
 editor.folder=(profile/"legacy").string();
 std::filesystem::create_directories(editor.folder);
 float angle=editor.previewAngle;
 press(971,30);
 if(editor.menu!=13)return 6;
 const float x=(ui.w-1136)*.5f,y=(ui.h-650)*.5f;
 frame(x+412,y+33,true);
 if(editor.compositeDraft.size()!=2 || editor.compositeSelection!=1 || !CompositeTools::valid(editor.compositeDraft))return 12;
 frame(-1,-1,false,"angle-preview.png");
 if(highlightedPixels<100)return 13;
 auto steps=editor.compositeHistory.past.size();
 frame(x+515,y+99,true);
 frame(-1,-1,false,"mirror-before.png");
 if(markerPixels<15)return 41;
 const Vector2 unbalanced=marker;
 if(!editor.showMassCenter||editor.compositeHistory.past.size()!=steps)return 31;
 frame(x+980,y+495,false,"mirror-hover.png");
 if(editor.compositeDraft.size()!=2||editor.compositeHistory.past.size()!=steps)return 32;
 if(markerPixels<15||marker.x<=unbalanced.x+10)return 42;
 const Vector2 balanced=marker;
 pointerDown=true;
 frame(x+980,y+495,true);
 pointerDown=false;
 frame(-1,-1,false,"mirror-after.png");
 if(editor.compositeHistory.past.size()!=steps+1||editor.compositeSelection!=2||
    editor.compositeDraft.size()!=3||!CompositeTools::valid(editor.compositeDraft))return 33;
 if(markerPixels<15||hypotf(marker.x-balanced.x,marker.y-balanced.y)>1.5f)return 43;
 auto right=editor.compositeDraft[2].center;
 frame(x+980,y+495,true);
 if(editor.compositeDraft.size()!=3||editor.compositeHistory.past.size()!=steps+1)return 34;
 frame(x+673,y+33,true);
 if(editor.compositeDraft.size()!=2||editor.compositeSelection!=1)return 35;
 frame(x+980,y+538,false,"flip-hover.png");
 frame(x+980,y+538,true);
 frame(x+980,y+538,false,"flip-after.png");
 if(markerPixels<15||marker.x<=balanced.x+10)return 44;
 if((editor.compositeDraft[1].center-right).length()>.00001f||editor.compositeDraft.size()!=2)return 36;
 frame(x+673,y+33,true);
 if(editor.compositeDraft[1].center.x()>=0)return 37;
 frame(x+980,y+495,true);
 std::cout << argv[3] << " mass toggle, mirror preview, copy, occupied position and flip passed" << std::endl;
 if(editor.compositeDraft.size()!=3 || !CompositeTools::valid(editor.compositeDraft))return 14;
 frame(x+673,y+33,true);
 if(editor.compositeDraft.size()!=2 || !CompositeTools::valid(editor.compositeDraft))return 15;
 frame(x+775,y+33,true);
 std::cout << argv[3] << " L and U profiles, restore and reapply passed" << std::endl;
 if(editor.compositeDraft.size()!=3)return 7;
 // Pick the left side through the actual camera, then drag the green Y handle.
 frame(x+498,y+277,true);
 if(editor.compositeSelection!=1)return 16;
 frame(-1,-1);
 auto tip=editor.handles.tips[1];
 pointerDown=true;
 frame(tip.x,tip.y,true);
 frame(tip.x,tip.y-20);
 frame(tip.x,tip.y-40,false,"resize-preview.png");
 if(markerPixels<15||marker.x>=balanced.x-3||marker.y>=balanced.y-3)return 45;
 std::cout<<argv[3]<<" center pixels X: "<<unbalanced.x<<" -> "<<balanced.x<<" -> "<<marker.x<<" (L -> U -> live resize)"<<std::endl;
 if(editor.handles.axis!=1||editor.compositeDraft[1].size.y()<.27f||!CompositeTools::valid(editor.compositeDraft))return 17;
 pointerDown=false;
 frame(-1,-1);
 frame(x+673,y+33,true);
 if(abs(editor.compositeDraft[1].size.y()-.2f)>.0001f)return 18;
 frame(x+775,y+33,true);
 if(editor.compositeDraft[1].size.y()<.27f)return 19;
 frame(x+673,y+33,true);
 frame(x+733,y+97,true);
 if(!editor.handles.move)return 20;
 auto old=editor.compositeDraft[1].center;
 tip=editor.handles.tips[0];
 pointerDown=true;
 frame(tip.x,tip.y,true);
 frame(tip.x+22,tip.y,false,"slide-preview.png");
 if(editor.compositeDraft[1].center.x()<=old.x()||!CompositeTools::valid(editor.compositeDraft))return 21;
 pointerDown=false;
 frame(-1,-1);
 frame(x+673,y+33,true);
 if(editor.compositeDraft[1].center!=old)return 22;
 frame(-1,-1);
 tip=editor.handles.tips[1];
 pointerDown=true;
 frame(tip.x,tip.y,true);
 frame(tip.x,tip.y-60,false,"blocked-preview.png");
 if(!editor.handles.blocked||editor.compositeDraft[1].center!=old)return 23;
 pointerDown=false;
 frame(-1,-1);
 angle=editor.previewAngle;
 pointerDown=true;
 frame(x+375,y+145,true);
 pointerDelta={-15,-4};
 frame(x+360,y+141);
 if(editor.previewAngle>=angle)return 24;
 pointerDelta={};
 pointerDown=false;
 frame(x+649,y+99,true);
 frame(x+115,y+128,true);
 std::cout<<argv[3]<<" model selection, resize, one-step undo/redo, translation, rejected gap and orbit passed"<<std::endl;
 float density=editor.compositeMaterial.density;
 pointerDown=true;
 frame(x+1024,y+247,true);
 frame(x+1034,y+247);
 pointerDown=false;
 frame(-1,-1,false,"composite-preview.png");
 if(editor.compositeMaterial.density!=density+200.f||highlightedPixels<100)return 8;
 const int previewPixels=highlightedPixels;
 frame(x+944,y+33,true);
 if(!editor.partLibrary.open)return 25;
 const float lx=(ui.w-830)*.5f,ly=(ui.h-560)*.5f;
 editor.partLibrary.name=small?"Скоба малая":"Опора двигателя";
 frame(lx+710,ly+107,true);
 frame(-1,-1,false,"library.png");
 if(!editor.partLibrary.success||editor.partLibrary.records.empty())return 26;
 frame(lx+733,ly+30,true);
 frame(x+316,y+33,true);
 if(editor.compositeDraft.size()!=1)return 27;
 frame(x+944,y+33,true);
 frame(lx+725,ly+237,true);
 if(editor.partLibrary.open||editor.compositeDraft.size()!=3||editor.compositeMaterial.density!=density+200.f)return 28;
 std::cout<<argv[3]<<" saved to library, created blank block, loaded compound from library"<<std::endl;
 frame(x+1020,y+606,true);
 if(editor.tool!=GeneratedComposite||editor.brush.boxes.size()!=3)return 9;
 editor.brush.p=V(0,.14f,0);
 editor.place(editor.brush,false);
 const auto slot=(evidence/(std::string(argv[3])+"-compound.kin")).string();
 if(!editor.plan.save(slot)||!editor.plan.load(slot)||editor.plan.parts.size()!=1)return 10;
 const auto& part=editor.plan.parts.front();
 if(part.boxes.size()!=3||part.custom.density!=density+200.f)return 11;
 std::cout<<argv[3]<<" rendered "<<previewPixels<<" orange model pixels, reopened compound mass "
          <<part.mass()<<" kg at density "<<part.custom.density<<" kg/m^3\n";
 renderer.close();
 CloseWindow();
}
