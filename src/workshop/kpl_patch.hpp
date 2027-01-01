#pragma once
#include "assembly.hpp"

namespace Forge {
// When sliders edit literal dimensions, only replace the token that supplied
// the number. Locked expressions and exact original whitespace survive.
inline bool revise(const ForgeSpec& from,ForgeSpec& to,Str& why){
 if(from.source.empty()){to.source.clear();return true;}
 Parser parser;
 try{
  if(parser.parse(from.source)!=from){to.source.clear();return true;}
 }catch(const Parser::Error&){to.source.clear();return true;}
 struct Edit {size_t a,b;Str value;};
 vector<Edit> edits;
 bool structural=from.shape!=to.shape||from.ops.size()!=to.ops.size();
 Str extras,params;
 auto change=[&](Str key,int a,int b,bool geometry=true){
  if(a==b)return;
  auto it=parser.fields.find(key);
  if(it==parser.fields.end()){
   if(key.starts_with("op")){structural=true;return;}
   if(geometry)params+=", "+key+": "+num(b);
   else extras+="  "+key+" "+num(b)+"\n";
   return;
  }
  auto field=it->second;
  if(field.linked){
   why="Параметр "+key+" задан формулой. Измените let в коде.";return;
  }
  Str value;
  if(field.mult==2){
   if(b%2){why="Радиус задан в мм. Укажите чётный диаметр.";return;}
   value=num(b/2);
  }else if(field.mult==1)value=num(b);
  else value=str(float(b)/field.mult,field.mult==10?1:2);
  edits.push_back({field.begin,field.end,value});
 };
 auto token=[&](Str key,Str value){
  auto it=parser.fields.find(key);
  if(it==parser.fields.end()){
   if(key=="hollow")params+=", hollow: "+value;
   else extras+="  "+key+" "+value+"\n";
  }else edits.push_back({it->second.begin,it->second.end,value});
 };
 change("length",from.length,to.length);change("width",from.width,to.width);
 change("height",from.height,to.height);change("wall",from.wall,to.wall);
 change("count",from.count,to.count);change("tune",from.tune,to.tune,false);
 change("bore",from.bore,to.bore);change("stroke",from.stroke,to.stroke);
 change("cylinders",from.cylinders,to.cylinders);change("rpm",from.rpm,to.rpm);
 change("compression",from.compression,to.compression);
 change("boost",from.boost,to.boost);
 if(from.material!=to.material)token("material",materials[to.material]);
 if(from.hollow!=to.hollow)token("hollow",to.hollow?"true":"false");
 if(from.module!=to.module)token("module",modules[to.module]);
 if(from.name!=to.name){ostringstream text;text<<quoted(to.name);token("part",text.str());}
 for(size_t i=0;i<min(from.ops.size(),to.ops.size());++i){
  auto& a=from.ops[i];auto& b=to.ops[i];
  Str name="op"+num(int(i))+".";
  change(name+"width",a.width,b.width);change(name+"height",a.height,b.height);
  change(name+"length",a.length,b.length);change(name+"x",a.x,b.x);
  change(name+"y",a.y,b.y);change(name+"z",a.z,b.z);
  structural|=a.axis!=b.axis||a.shape!=b.shape||a.subtract!=b.subtract;
 }
 if(!why.empty()&&from.shape==to.shape)return false;
 if(!structural){
  if(!params.empty())edits.push_back({parser.parametersEnd,parser.parametersEnd,params+" "});
  if(!extras.empty())edits.push_back({parser.partEnd,parser.partEnd,extras});
  sort(edits.begin(),edits.end(),[](auto& a,auto& b){return a.a>b.a;});
  auto text=from.source;
  for(auto& edit:edits)text.replace(edit.a,edit.b-edit.a,edit.value);
  try{
   if(Parser{}.parse(text)==to){to.source=std::move(text);return true;}
  }catch(const Parser::Error&){}
 }
 if(!parser.symbols.empty()||any_of(parser.fields.begin(),parser.fields.end(),[](auto& i){return i.second.linked;})){
  why="Есть формулы. Измените эту настройку в «Код KPL».";return false;
 }
 to.source.clear();
 return true;
}
}
