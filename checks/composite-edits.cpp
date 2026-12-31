#include "raylib.h"
#include <cassert>
#include <cstdio>
static bool pressed=false,shifted=false;
static int modifier=0,key=0;
static bool isCompositeMouseDown(int button){return button==MOUSE_BUTTON_LEFT&&pressed;}
static bool isCompositeKeyDown(int k){return k==modifier||(k==KEY_LEFT_SHIFT&&shifted);}
static bool isCompositeKeyPressed(int k){return k==key;}
#define IsMouseButtonDown isCompositeMouseDown
#define IsKeyDown isCompositeKeyDown
#define IsKeyPressed isCompositeKeyPressed
#include "editor.hpp"

int main(){
 SetTraceLogLevel(LOG_WARNING);
 SetConfigFlags(FLAG_WINDOW_HIDDEN);
 InitWindow(1180,718,"Composite history");
 UI ui;ui.init();ui.w=1180;ui.h=718;ui.unit=1;
 Editor e;e.menu=13;
 e.folder=std::filesystem::absolute("test-library").string();
 assert(std::filesystem::create_directory(e.folder));
 auto draw=[&](int x,int y,bool click=false,bool held=false){
  ui.mx=(ui.w-1136)*.5f+x;ui.my=(ui.h-650)*.5f+y;ui.click=click;pressed=held;
  BeginDrawing();ClearBackground(bg);e.compositePanel(ui);EndDrawing();
 };
 auto click=[&](int x,int y){draw(x,y,true,true);draw(-1,-1);};
 auto shortcut=[&](int mod,int k,bool shift=false){
  modifier=mod;key=k;shifted=shift;draw(-1,-1);modifier=key=0;shifted=false;
 };
 auto& history=e.compositeHistory;
 click(508,33);
 assert(e.compositeDraft.size()==3&&history.past.size()==1);
 click(1030,128);
 assert(e.compositeMaterial.density==2700&&history.past.size()==2);
 draw(1024,247,true,true);
 for(int i=1;i<=8;i++)draw(1024+i*5,247,false,true);
 draw(-1,-1);
 assert(e.compositeMaterial.density==3500&&history.past.size()==3);
 shortcut(KEY_LEFT_SUPER,KEY_Z);
 assert(e.compositeMaterial.density==2700&&history.future.size()==1);
 shortcut(KEY_RIGHT_CONTROL,KEY_Y);
 assert(e.compositeMaterial.density==3500&&history.future.empty());
 click(673,33);click(775,33);
 assert(e.compositeMaterial.density==3500&&history.past.size()==3);
 click(673,33);
 draw(1024,247,true,true);draw(1034,247,false,true);draw(1024,247,false,true);draw(-1,-1);
 assert(history.future.size()==1&&history.past.size()==2);
 shortcut(KEY_LEFT_CONTROL,KEY_Z,true);
 assert(e.compositeMaterial.density==3500);
 click(308,377); // Detach the upper block from its supporting face.
 assert(!CompositeTools::valid(e.compositeDraft));
 click(1020,606);assert(e.menu==13);
 click(505,607);assert(CompositeTools::valid(e.compositeDraft));
 shortcut(KEY_RIGHT_SUPER,KEY_Z);
 assert(!CompositeTools::valid(e.compositeDraft));
 click(775,33);assert(CompositeTools::valid(e.compositeDraft));
 click(926,32);assert(e.partLibrary.open);
 e.partLibrary.name="Test U";
 click(855,156);
 assert(e.partLibrary.success&&e.partLibrary.records.size()==1);
 click(885,76);assert(!e.partLibrary.open);
 click(316,33);click(900,130);
 assert(e.compositeDraft.size()==1&&e.compositeMaterial.density==7850);
 click(925,31);click(878,280);
 assert(!e.partLibrary.open&&e.compositeDraft.size()==3&&e.compositeMaterial.density==3500);
 click(673,33);
 assert(e.compositeDraft.size()==1&&e.compositeMaterial.density==7850);
 click(1030,128);
 assert(history.future.empty()&&e.compositeMaterial.density==2700);
 click(1020,606);assert(e.menu==0&&e.brush.boxes.size()==1&&e.brush.custom.density==2700);
 assert(e.past.empty());
 for(int i=1;i<=4;++i)assert(validMaterial(CompositeTools::materialPreset(i)));
 UnloadFont(ui.font);CloseWindow();
 puts("PASS: material presets, single-step drag, no-op drag, Cmd/Ctrl undo, redo, disconnected shape, repair, library load undo, new history branch, placement");
}
