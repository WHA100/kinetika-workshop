#pragma once
#include "kpl_text.hpp"

struct KplVariables {
 using Variable=Forge::Parser::Variable;
 vector<Variable> list;
 int page=0,step=1;
 bool collapsed=false;
 void update(const Str& source,bool valid){
  list.clear();
  if(valid&&source.find("let")!=Str::npos){
   Forge::Parser parser;
   try{parser.parse(source);list=std::move(parser.variables);}
   catch(const Forge::Parser::Error&){}
  }
  page=clamp(page,0,max(0,(int(list.size())-1)/4));
 }
 static Str format(double value,int precision){
  ostringstream text;text.imbue(locale::classic());
  text<<fixed<<setprecision(precision)<<value;
  return text.str();
 }
 void select(KplText& code,const Variable& v){
  code.go(v.begin);code.go(v.end,true);code.warning.clear();
 }
 // Update only the literal bytes in the original document. Never store an
 // invalid intermediate result or create undo entries for a rejected change.
 bool adjust(KplText& code,const Variable& v,int sign){
  if(v.expression){select(code,v);return false;}
  int scale=1;for(int i=0;i<v.precision;i++)scale*=10;
  auto raw=llround(v.value*scale);
  Str why;
  for(int n=1;n<=10;n++){
   auto next=raw+sign*step*n;
   auto literal=format(double(next)/scale,v.precision);
   Str source=code.doc.text;
   source.replace(v.begin,v.end-v.begin,literal);
   ForgeSpec check;
   if(Forge::decode(source,check,why)){
    code.edit(v.begin,v.end,literal);
    return true;
   }
   if(!why.starts_with("Нужно целое число"))break;
  }
  code.warning=why.empty()?"Недопустимый шаг":why;
  return false;
 }
};
