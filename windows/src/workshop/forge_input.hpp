#pragma once
#include "part_library.hpp"

// Cursor offsets are UTF-8 byte offsets. Only whole code points can be removed.
struct ForgeText {
 Str value;
 size_t cursor=0;
 int scroll=0;
 bool selected=false;
 void set(Str text){value=std::move(text);cursor=0;selected=false;scroll=0;}
 size_t prev(size_t i)const{
  if(!i)return 0;
  while(--i&&(value[i]&0xc0)==0x80){}
  return i;
 }
 size_t next(size_t i)const{
  if(i>=value.size())return value.size();
  while(++i<value.size()&&(value[i]&0xc0)==0x80){}
  return i;
 }
 void clearSelection(){
  if(selected){value.clear();cursor=0;scroll=0;selected=false;}
 }
 void insert(const Str& s,bool code){
  if((selected?0:value.size())+s.size()>(code?16384:96))return;
  clearSelection();value.insert(cursor,s);cursor+=s.size();
 }
 bool paste(bool code){
  const char* text=GetClipboardText();
  if(!text)return false;
  Str in;
  while(*text){
   int bytes=0,c=GetCodepointNext(text,&bytes);
   if(bytes<=0||in.size()>16384)return false;
   if(c=='\r'){text+=bytes;continue;}
   if(code&&c=='\t')in+="  ";
   else if((code&&c=='\n')||PartLibrary::allowed(c))in.append(text,bytes);
   else return false;
   text+=bytes;
  }
  if(in.empty()||(selected?0:value.size())+in.size()>(code?16384:96))return false;
  insert(in,code);return true;
 }
 void draw(UI& u,float x,float y,float w,float h,bool code,bool& focus){
  const int step=code?21:22;
  const int rows=max(1,int((h-10)/step));
  const bool ctrl=IsKeyDown(KEY_LEFT_CONTROL)||IsKeyDown(KEY_RIGHT_CONTROL)||IsKeyDown(KEY_LEFT_SUPER)||IsKeyDown(KEY_RIGHT_SUPER);
  auto pressed=[](int key){return IsKeyPressed(key)||IsKeyPressedRepeat(key);};
  auto rowStart=[&](size_t i){return i?value.rfind('\n',i-1)+1:0ul;};
  auto rowEnd=[&](size_t i){return min(value.size(),value.find('\n',i));};
  auto width=[&](size_t a,size_t b){return MeasureTextEx(u.font,value.substr(a,b-a).c_str(),16,0).x;};
  auto closest=[&](size_t start,float target){
   size_t end=rowEnd(start);
   while(start<end&&width(start,end)>target)end=prev(end);
   return end;
  };
  if(u.click){
   bool was=focus;focus=u.hover(x,y,w,h);
   selected=focus&&!was&&!code;
   if(focus){
    size_t i=0;
    for(int n=0;n<scroll+max(0,int((u.my-y-5)/step));++n)i=next(rowEnd(i));
    cursor=closest(i,u.mx-x-8);
   }
  }
  if(focus){
   Str old=value;size_t initial=cursor;
   if(ctrl&&IsKeyPressed(KEY_A))selected=true;
   if(ctrl&&(IsKeyPressed(KEY_C)||IsKeyPressed(KEY_X))){
    SetClipboardText(value.c_str());
    if(IsKeyPressed(KEY_X)){selected=true;clearSelection();}
   }
   if(ctrl&&IsKeyPressed(KEY_V))paste(code);
   if(pressed(KEY_BACKSPACE)){
    if(selected)clearSelection();
    else if(cursor){size_t i=prev(cursor);value.erase(i,cursor-i);cursor=i;}
   }
   if(pressed(KEY_DELETE)){
    if(selected)clearSelection();else value.erase(cursor,next(cursor)-cursor);
   }
   if(pressed(KEY_LEFT)){cursor=selected?0:prev(cursor);selected=false;}
   if(pressed(KEY_RIGHT)){cursor=selected?value.size():next(cursor);selected=false;}
   if(pressed(KEY_HOME)){cursor=rowStart(cursor);selected=false;}
   if(pressed(KEY_END)){cursor=rowEnd(cursor);selected=false;}
   if(code&&(pressed(KEY_UP)||pressed(KEY_DOWN))){
    size_t start=rowStart(cursor);
    cursor=closest(pressed(KEY_UP)?rowStart(prev(start)):next(rowEnd(cursor)),width(start,cursor)+.5f);
    selected=false;
   }
   if(IsKeyPressed(KEY_ENTER)){if(code)insert("\n",true);else focus=false;}
   if(code&&IsKeyPressed(KEY_TAB))insert("  ",true);
   for(int c=GetCharPressed();c;c=GetCharPressed())if(!ctrl&&PartLibrary::allowed(c)){
    int bytes=0;auto p=CodepointToUTF8(c,&bytes);insert(Str(p,bytes),code);
   }
   if(old!=value||initial!=cursor){
    int line=count(value.begin(),value.begin()+cursor,'\n');
    scroll=clamp(scroll,max(0,line-rows+1),line);
   }
  }
  int lines=1+int(count(value.begin(),value.end(),'\n'));
  if(u.hover(x,y,w,h))scroll-=int(GetMouseWheelMove()*3);
  scroll=clamp(scroll,0,max(0,lines-rows));
  u.rect(x,y,w,h,bg,7);
  u.stroke(x,y,w,h,focus?accent:lineC,7);
  BeginScissorMode((x+3)*u.unit,(y+1)*u.unit,(w-6)*u.unit,(h-2)*u.unit);
  size_t start=0;
  for(int line=0;line<min(lines,scroll+rows);line++){
   size_t end=rowEnd(start);
   if(line>=scroll){
    float yy=y+(code?6.f:(h-16)*.45f)+(line-scroll)*step;
    bool here=focus&&cursor>=start&&cursor<=end;
    float dx=here?width(start,cursor):0;
    float xx=x+10-max(0.f,dx-w+24.f);
    if(focus&&selected)u.rect(x+5,yy-2,w-10,20,rgb(0x285574),2);
    u.label(value.substr(start,end-start),xx,yy,16,code?rgb(0xd0e7f2):ink,0,100000);
    if(here&&!selected&&fmod(GetTime(),1.)<.65)u.ln(xx+dx,yy,xx+dx,yy+17,accent,2);
   }
   start=next(end);
  }
  EndScissorMode();
  if(lines>rows)u.rect(x+w-4,y+h*scroll/lines,3,h*rows/lines,muted,2);
 }
};
