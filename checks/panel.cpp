#include "play.hpp"
#include <cassert>
int main(){
 SetConfigFlags(FLAG_WINDOW_HIDDEN);
 InitWindow(1180,718,"Kinetika UI check");
 UI u;u.init();u.w=1180;u.h=718;u.unit=1;
 Editor e; e.menu=13;
 auto target=LoadRenderTexture(1180,718);
 auto draw=[&](int x,int y){
  u.mx=(u.w-1136)*.5f+x;u.my=(u.h-650)*.5f+y;u.click=x>=0;
  BeginTextureMode(target);
  ClearBackground(bg);
  e.compositePanel(u);
  EndTextureMode();
 };
 draw(508,33);
 assert(e.compositeDraft.size()==3&&e.compositeSelection==2);
 draw(-1,-1);
 Image shot=LoadImageFromTexture(target.texture);
 ImageFlipVertical(&shot);
 assert(ExportImage(shot,"channel.png"));
 UnloadImage(shot);
 draw(308,238);
 assert(CompositeTools::valid(e.compositeDraft)&&abs(e.compositeDraft[2].size.y()-.21f)<1e-5f);
 draw(168,538);
 assert(e.compositeDraft.size()==2);
 draw(673,33);
 assert(e.compositeDraft.size()==3);
 draw(316,33);
 assert(e.compositeDraft.size()==1);
 draw(43,490);
 assert(e.compositeDraft.size()==2);
 draw(95,490);
 assert(e.compositeDraft.size()==2);
 draw(1020,606);
 assert(e.menu==0&&e.brush.boxes.size()==2&&e.brush.k==GeneratedComposite);
 UnloadRenderTexture(target);
 UnloadFont(u.font);
 CloseWindow();
 puts("PASS: preview, channel, resize, delete, restore, reset, directional copy, occupied face, placement");
}
