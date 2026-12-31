#pragma once
#include "assembly.hpp"
namespace Forge {
inline filesystem::path library(){return filesystem::path("assets")/"forge";}
inline Str code(int index){return (index<9?"0":"")+num(index+1);}
inline filesystem::path recipe(int index){return filesystem::path("parts")/(code(index)+".kpart");}
inline filesystem::path vehiclePath(int index){return filesystem::path("vehicles")/(code(index)+".kin");}
inline vector<ForgeSpec> catalog(){
 static const auto list=[]{
  vector<ForgeSpec> data;
  for(int i=0;i<256;++i){
   auto path=library()/recipe(i);if(!filesystem::exists(path))break;
   ForgeSpec s;Str error;
   if(read(path,s,error))data.push_back(std::move(s));
  }
  return data;
 }();
 return list;
}
inline vector<Str> vehicles(){
 static const auto list=[]{
  vector<Str> data;ifstream file(library()/"vehicles.txt");
  Str title;
  while(data.size()<128&&getline(file,title)){
   if(!title.empty()&&title.back()=='\r')title.pop_back();
   if(validName(title))data.push_back(title);
  }
  return data;
 }();
 return list;
}
inline bool buildVehicle(int index,Plan& target){
 if(index<0||index>=int(vehicles().size()))return false;
 Plan next;
 if(!next.load((library()/vehiclePath(index)).string()))return false;
 target=std::move(next);return true;
}
inline bool replaceEngine(Plan& plan,const ForgeSpec& s){
 if(s.shape!=8)return false;
 for(auto& p:plan.parts)if(auto m=motor(p);m&&m->cylinders){
  auto next=make(s);
  if(!next.forged())return false;
  next.p=p.p;next.q=p.q;next.id=p.id;next.paint=p.paint;next.parent=p.parent;
  p=std::move(next);return true;
 }
 return false;
}
}
