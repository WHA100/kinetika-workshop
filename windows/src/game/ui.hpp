#pragma once
#include "render.hpp"

const Color bg=rgb(0x101419),panel=rgb(0x171c22,249),lineC=rgb(0x343b43),tile=rgb(0x222930),over=rgb(0x323d46),muted=rgb(0x9caab5),ink=rgb(0xeff3f6),accent=rgb(0xff7339),lime=rgb(0x98e7bc);
struct UI {
 Font font{};float w=0,h=0,mx=0,my=0,unit=1;bool click=false,hot=false,lock=false;
 void init(){
  vector<int> codes;
  for(int i=32;i<127;i++)codes.push_back(i);
  for(int i=1024;i<1120;i++)codes.push_back(i);
  for(int i:{178,179,171,187,176,183,215,8212,8211,8592,8594,8593,8595,8722,8470})codes.push_back(i);
  font=LoadFontEx("assets/ui.ttf",46,codes.data(),codes.size());GenTextureMipmaps(&font.texture);SetTextureFilter(font.texture,TEXTURE_FILTER_TRILINEAR);
 }
 void refresh(){
  unit=clamp(min(GetScreenWidth()/1180.f,GetScreenHeight()/718.f),.63f,1.22f);
  w=GetScreenWidth()/unit;h=GetScreenHeight()/unit;
  mx=GetMouseX()/unit;my=GetMouseY()/unit;click=IsMouseButtonPressed(0);hot=false;lock=false;
 }
 bool hover(float x,float y,float a,float b){return !lock&&mx>=x&&mx<x+a&&my>=y&&my<y+b;}
 void rect(float x,float y,float a,float b,Color c,float rad=0){
  Rectangle r={x*unit,y*unit,a*unit,b*unit};
  if(rad>0)DrawRectangleRounded(r,min(1.f,2*rad/min(a,b)),6,c);else DrawRectangleRec(r,c);
 }
 void stroke(float x,float y,float a,float b,Color c,float rad=0){
  DrawRectangleRoundedLinesEx({x*unit,y*unit,a*unit,b*unit},min(1.f,2*rad/min(a,b)),6,unit,c);
 }
 void ln(float x,float y,float a,float b,Color c,float t=1){DrawLineEx({x*unit,y*unit},{a*unit,b*unit},t*unit,c);}
 void label(const Str& s,float x,float y,float size=16,Color c=ink,float align=0,float maxwidth=1000){
  float width=MeasureTextEx(font,s.c_str(),size,0).x;if(width>maxwidth){size*=maxwidth/width;width=maxwidth;}
  DrawTextEx(font,s.c_str(),{roundf((x-width*align)*unit),roundf(y*unit)},size*unit,0,c);
 }
 void card(float x,float y,float a,float b){
  rect(x+1,y+4,a,b,rgb(0x050809,55),14);rect(x,y,a,b,panel,13);stroke(x,y,a,b,lineC,13);
 }
 void dot(float x,float y,float rad,Color c){DrawCircleV({x*unit,y*unit},rad*unit,c);}
 void arrow(float x,float y,int s,Color c){
  ln(x-s*2,y-4,x+s*2,y,c,1.7);ln(x+s*2,y,x-s*2,y+4,c,1.7);
 }
 bool hit(float x,float y,float a,float b){
  if(!hover(x,y,a,b))return false;
  hot=true;return click;
 }
 bool button(float x,float y,float a,float b,Str s,bool main=false,int fs=15){
  bool hv=hover(x,y,a,b);
  rect(x,y,a,b,main?(hv?rgb(0xff945d):accent):(hv?over:tile),7);
  label(s,x+a/2,y+(b-fs)*.46,fs,main?bg:ink,.5,a-8);return hit(x,y,a,b);
 }
 void icon(Renderer& r,int k,float cx,float cy,float a){
  Texture2D tx=r.icons[k].texture;
  DrawTexturePro(tx,{0,0,(float)tx.width,-(float)tx.height},{(cx-a/2)*unit,(cy-a*.35f)*unit,a*unit,a*.7f*unit},{},0,WHITE);
 }
 void logo(float x,float y){
  for(int j=0;j<3;j++){
   float a=x+9*j;
   ln(a,y+23,a+10,y,accent,6);
  }
  label("KINETIKA",x+42,y-1,23,ink);
 }
};
