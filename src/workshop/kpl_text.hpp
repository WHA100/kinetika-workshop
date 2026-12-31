#pragma once
#include "forge_input.hpp"

struct KplText {
 struct State {Str text;size_t caret=0,anchor=0;};
 State doc;
 vector<State> past,future;
 int top=0;
 float left=0;
 bool dragging=false,reveal=false;
 Str warning;
 void load(Str text){
  doc={std::move(text)};past.clear();future.clear();warning.clear();
  top=0;left=0;reveal=true;dragging=false;
 }
 size_t lo()const{return min(doc.caret,doc.anchor);}
 size_t hi()const{return max(doc.caret,doc.anchor);}
 void all(){doc.anchor=0;doc.caret=doc.text.size();}
 void go(size_t i,bool range=false){doc.caret=i;if(!range)doc.anchor=i;reveal=true;}
 size_t prev(size_t i)const{
  if(!i)return 0;
  while(--i&&(doc.text[i]&0xc0)==0x80){}
  return i;
 }
 size_t next(size_t i)const{
  if(i>=doc.text.size())return doc.text.size();
  while(++i<doc.text.size()&&(doc.text[i]&0xc0)==0x80){}
  return i;
 }
 size_t beginLine(size_t i)const{return i?doc.text.rfind('\n',i-1)+1:size_t(0);}
 size_t endLine(size_t i)const{return min(doc.text.size(),doc.text.find('\n',i));}
 int line()const{return 1+int(count(doc.text.begin(),doc.text.begin()+doc.caret,'\n'));}
 size_t startOf(int row)const{
  size_t at=0;
  while(row-->0&&at<doc.text.size())at=next(endLine(at));
  return at;
 }
 void remember(){
  if(past.size()>=120)past.erase(past.begin());
  past.push_back(doc);future.clear();warning.clear();
 }
 void restore(bool redo){
  auto& into=redo?past:future;
  auto& from=redo?future:past;
  if(from.empty())return;
  into.push_back(std::move(doc));doc=std::move(from.back());from.pop_back();
  reveal=true;warning.clear();
 }
 void edit(size_t at,size_t end,Str text){
  if(doc.text.size()-(end-at)+text.size()>16384){warning="Рецепт длиннее 16384 байт";return;}
  if(at==end&&text.empty())return;
  remember();doc.text.replace(at,end-at,text);go(at+text.size());
 }
 void insert(Str text){edit(lo(),hi(),std::move(text));}
 void replace(Str text){edit(0,doc.text.size(),std::move(text));go(0);}
 void paste(bool whole){
  const char* p=GetClipboardText();
  if(!p||!*p){warning="В буфере обмена нет текста";return;}
  Str text;
  while(*p){
   int bytes=0,c=GetCodepointNext(p,&bytes);
   if(bytes<=0||(c=='?'&&*p!='?')||(c<32&&c!='\t'&&c!='\n'&&c!='\r')){
    warning="Вставьте обычный текст KPL";return;
   }
   if(c!='\r')text.append(p,bytes);
   if(text.size()>16384){warning="Рецепт длиннее 16384 байт";return;}
   p+=bytes;
  }
  if(whole)replace(std::move(text));else insert(std::move(text));
 }
 void input(UI& u,float x,float y,float w,float h){
  const int rows=max(1,int((h-14)/23));
  bool ctrl=IsKeyDown(KEY_LEFT_CONTROL)||IsKeyDown(KEY_RIGHT_CONTROL)||IsKeyDown(KEY_LEFT_SUPER)||IsKeyDown(KEY_RIGHT_SUPER);
  bool shift=IsKeyDown(KEY_LEFT_SHIFT)||IsKeyDown(KEY_RIGHT_SHIFT);
  auto key=[](int k){return IsKeyPressed(k)||IsKeyPressedRepeat(k);};
  auto width=[&](size_t a,size_t b){return MeasureTextEx(u.font,doc.text.substr(a,b-a).c_str(),17,0).x;};
  auto nearest=[&](size_t a,float dx){
   size_t b=endLine(a),low=a;
   while(low<b){
    size_t i=(low+b)/2;
    while(i>low&&(doc.text[i]&0xc0)==0x80)--i;
    if((width(a,i)+width(a,next(i)))*.5f<=dx)low=next(i);else b=i;
   }
   return low;
  };
  if(u.hover(x,y,w,h))top=max(0,top-int(GetMouseWheelMove()*3));
  if(!IsMouseButtonDown(0))dragging=false;
  bool click=u.hit(x,y,w,h);
  if(click||dragging){
   if(!click&&u.my<y&&top>0)--top;
   if(!click&&u.my>y+h)++top;
   int row=top+clamp(int((u.my-y-7)/23),0,rows-1);
   go(nearest(startOf(row),u.mx-x-54+left),shift||!click);
   dragging=true;
  }
  if(ctrl&&key(KEY_Z))restore(shift);
  if(ctrl&&key(KEY_Y))restore(true);
  if(ctrl&&IsKeyPressed(KEY_A))all();
  if(ctrl&&(IsKeyPressed(KEY_C)||IsKeyPressed(KEY_X))){
   SetClipboardText((lo()==hi()?doc.text:doc.text.substr(lo(),hi()-lo())).c_str());
   if(IsKeyPressed(KEY_X)&&hi()>lo())insert("");
  }
  if(ctrl&&IsKeyPressed(KEY_V))paste(false);
  if(key(KEY_BACKSPACE))edit(lo()==hi()?prev(lo()):lo(),hi(),"");
  if(key(KEY_DELETE))edit(lo(),lo()==hi()?next(hi()):hi(),"");
  if(key(KEY_LEFT))go(ctrl?beginLine(doc.caret):!shift&&lo()!=hi()?lo():prev(doc.caret),shift);
  if(key(KEY_RIGHT))go(ctrl?endLine(doc.caret):!shift&&lo()!=hi()?hi():next(doc.caret),shift);
  if(key(KEY_HOME))go(ctrl?0:beginLine(doc.caret),shift);
  if(key(KEY_END))go(ctrl?doc.text.size():endLine(doc.caret),shift);
  int delta=key(KEY_UP)?-1:key(KEY_DOWN)?1:key(KEY_PAGE_UP)?-rows:key(KEY_PAGE_DOWN)?rows:0;
  if(delta)go(nearest(startOf(max(0,line()-1+delta)),width(beginLine(doc.caret),doc.caret)),shift);
  if(!ctrl&&key(KEY_ENTER)){
   size_t a=beginLine(doc.caret),i=a;
   while(i<doc.caret&&doc.text[i]==' ')++i;
   insert("\n"+Str(i-a+(doc.caret&&doc.text[doc.caret-1]=='{'?2:0),' '));
  }
  if(key(KEY_TAB))insert("  ");
  Str typed;
  for(int c=GetCharPressed();c;c=GetCharPressed())if(!ctrl&&c>=32&&c!=127){
   int n=0;const char* p=CodepointToUTF8(c,&n);typed.append(p,n);
  }
  if(!typed.empty())insert(typed);
  if(reveal){
   int row=line()-1;top=clamp(top,max(0,row-rows+1),row);
   float px=width(beginLine(doc.caret),doc.caret);
   left=clamp(left,max(0.f,px-w+79),px);reveal=false;
  }
  top=clamp(top,0,max(0,int(count(doc.text.begin(),doc.text.end(),'\n'))+1-rows));
 }
 void draw(UI& u,float x,float y,float w,float h,int errorLine){
  const int rows=max(1,int((h-14)/23));
  int lines=1+int(count(doc.text.begin(),doc.text.end(),'\n'));
  u.rect(x,y,w,h,bg,9);u.stroke(x,y,w,h,lineC,9);
  u.ln(x+43,y+8,x+43,y+h-8,lineC);
  size_t start=startOf(top);
  for(int row=top;row<min(lines,top+rows);row++){
   size_t end=endLine(start);
   bool here=doc.caret>=start&&doc.caret<=end;
   bool bad=row+1==errorLine;
   float yy=y+9+(row-top)*23;
   if(bad||here)u.rect(x+4,yy-3,w-9,23,bad?rgb(0x482724):rgb(0x1e2b37),4);
   u.label(num(row+1),x+34,yy+1,14,bad?accent:here?ink:muted,1);
   BeginScissorMode((x+47)*u.unit,(yy-3)*u.unit,(w-54)*u.unit,23*u.unit);
   float origin=x+54-left;
   auto px=[&](size_t i){return origin+MeasureTextEx(u.font,doc.text.substr(start,i-start).c_str(),17,0).x;};
   if(lo()!=hi()&&lo()<=end&&hi()>start){
    float from=px(max(lo(),start));
    u.rect(from,yy-2,px(min(hi(),end))-from+(hi()>end?7:0),21,rgb(0x355473));
   }
   float xx=origin;
   for(size_t i=start;i<end;){
    Color color=ink;size_t j=i+1;
    auto& t=doc.text;unsigned char c=t[i];
    if(c=='#'||(c=='/'&&j<end&&t[j]=='/')){j=end;color=rgb(0x83a59c);}
    else if(c=='"'){
     while(j<end){if(t[j++]=='"')break;if(t[j-1]=='\\'&&j<end)++j;}
     color=lime;
    }else if(isdigit(c)||c=='-'){
     while(j<end&&(isdigit((unsigned char)t[j])||t[j]=='.'))++j;
     color=rgb(0xffb476);
    }else if(isalpha(c)||c=='_'||c>=128){
     while(j<end&&(isalnum((unsigned char)t[j])||t[j]=='_'||(unsigned char)t[j]>=128))++j;
     color=(j<end&&t[j]==':')?rgb(0xc0d5df):rgb(0x83c7fc);
    }else color=muted;
    auto token=t.substr(i,j-i);
    u.label(token,xx,yy,17,color,0,100000);xx+=MeasureTextEx(u.font,token.c_str(),17,0).x;
    i=j;
   }
   if(here&&fmod(GetTime(),1.)<.68)u.ln(px(doc.caret),yy-1,px(doc.caret),yy+18,accent,2);
   EndScissorMode();
   start=next(end);
  }
  if(lines>rows)u.rect(x+w-5,y+h*top/lines,3,h*rows/lines,muted,2);
 }
};
