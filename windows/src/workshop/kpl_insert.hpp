#pragma once
#include "kpl_text.hpp"

namespace KplInsert {
inline const char* names[]={"Вырезать","Нарастить","Корпус","Цистерна","Винт","Руль глубины","С нуля","Симметричная пара"};
inline const char* captions[]={"subtract cylinder","union block","module hull","module ballast","module propeller","module plane","Новый блок 120 × 80 × 240 мм","place  /  по оси X"};
inline const char* blank=R"(part "Новая деталь" {
  material steel
  geometry {
    block(width: 120, height: 80, length: 240)
  }
})";

// Ignore braces in quoted names and comments, retaining original byte offsets.
inline Str masked(const Str& source){
 Str syntax=source;
 bool quote=false,comment=false;
 for(size_t i=0;i<source.size();i++){
  if(source[i]=='\n'){comment=false;continue;}
  if(!quote&&(source[i]=='#'||source.compare(i,2,"//")==0))comment=true;
  if(comment){syntax[i]=' ';continue;}
  if(quote&&source[i]=='\\'&&i+1<source.size()){syntax[i]=' ';syntax[++i]=' ';continue;}
  if(source[i]=='"'){quote=!quote;syntax[i]=' ';}
  if(quote)syntax[i]=' ';
 }
 return syntax;
}
inline void apply(KplText& code,const ForgeSpec& s,int which,int height=0){
 if(which==6){code.replace(blank);return;}
 const bool op=which<2;
 const Str syntax=masked(code.doc.text);
 size_t tag=syntax.find(op?"geometry":"part");
 size_t open=syntax.find('{',tag),close=op?syntax.find('}',open):syntax.rfind('}');
 if(open==Str::npos||close==Str::npos||close<=open){
  code.warning="Завершите скобки в part и geometry";return;
 }
 if(op&&(!Forge::supportsOps(s.shape)||s.ops.size()>=8)){
  code.warning="Для этой формы операция недоступна";return;
 }
 if(which==7&&syntax.find("place")!=Str::npos){code.warning="В рецепте уже есть place.";return;}
 if(!op&&which!=7&&syntax.find("module")!=Str::npos){
  code.warning="В рецепте уже есть module. Измените его в тексте.";return;
 }
 if(!op&&which!=7&&s.shape==8){code.warning="Выберите деталь без двигателя";return;}
 int dia=max(4,min(s.height,s.length)/3);
 Str fragment;
 if(which==7){
  auto p=Forge::make(s);
  fragment="place(count: 2, axis: X, step: "+num(int(ceil(p.size().x()*1000))+60)+", x: 0, y: "+num(height)+", z: 0)";
 }else if(which==0)fragment="subtract cylinder(axis: X, width: "+num(dia)+", length: "+num(min(3000,s.width+12))+", z: "+num(-s.length/5)+")";
 else if(which==1)fragment="union block(width: "+num(s.width/2)+", height: "+num(dia)+", length: "+num(dia)+", x: "+num(s.width/2)+")";
 else fragment=Str(captions[which])+(which==3&&syntax.find("tune")==Str::npos?" litres 300 pump 65":"");
 Str indent=op?"    ":"  ";
 auto insert=[&](size_t i)->bool{
  if(i<=open||i>close)return false;
  Str addition="\n"+indent+fragment+"\n"+(op?"  ":"");
  if(i==code.beginLine(i))addition=indent+fragment+"\n";
  Str candidate=code.doc.text;
  candidate.insert(i,addition);
  ForgeSpec check;Str error;
  if(!Forge::decode(candidate,check,error)){
   if(i==close)code.warning=error;return false;
  }
  code.edit(i,i,addition);return true;
 };
 // Prefer the cursor, retaining every byte of the user's source and selection.
 // A cursor inside a parameter list falls back to the enclosing section's end.
 if(!insert(code.doc.caret)){
  auto line=code.beginLine(close);
  if(line<=open||syntax.find_first_not_of(" \t",line)!=close||!insert(line))insert(close);
 }
}
}
