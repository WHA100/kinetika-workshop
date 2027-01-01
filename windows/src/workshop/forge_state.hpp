#pragma once
#include "forge_catalog.hpp"
#include "kpl_insert.hpp"
#include "kpl_patch.hpp"
#include "kpl_variables.hpp"
#include "kpl_rows.hpp"
#include "kpl_lessons.hpp"

struct ForgeState {
 enum Tab {Design,Operations,Engine,Collection,Language,Help};
 int tab=Language,section=0,page=0,editId=0,operation=0,drag=-1;
 bool wire=false,nodes=false,mounts=true,rotate=false,focus=false,dirty=false;
 float angle=.68f,tilt=.40f,zoom=1;
 Str message;
 ForgeSpec spec{},built{};
 Part sample;
 ForgeText name,query;
 bool searching=false;
 KplText code;
 KplVariables variables;
 int issue=0,lesson=0;
 Str error,checked;
 bool validCode=false,snippets=false;
 void openCode(bool reset=false){
  if(reset||!dirty){
   Str text=spec.source.empty()?Forge::compact(spec):spec.source;
   if(reset||code.doc.text!=text)code.load(text);
   checked.clear();error.clear();issue=0;validCode=false;
  }
  tab=Language;focus=true;snippets=false;message.clear();
 }
 void checkCode(){
  if(checked==code.doc.text&&!checked.empty())return;
  checked=code.doc.text;message.clear();issue=0;error.clear();
  ForgeSpec next;
  validCode=Forge::decode(checked,next,error,&issue);
  if(validCode){
   if(!built.pattern.count&&next.pattern.count)mounts=false;
   spec=next;name.set(spec.name);refresh();
   validCode=sample.forged();dirty=false;
  }
  variables.update(checked,validCode);
  if(!validCode){
   dirty=true;issue=max(1,issue);
   if(error.empty())error="Не удалось построить цельную деталь.";
  }
 }
 vector<ForgeSpec> past,future;
 ForgeSpec snapshot;
 bool held=false,ready=false;
 ForgeState(){
  spec.name="Профиль 120";spec.shape=1;spec.hollow=true;spec.width=120;spec.height=80;spec.length=240;
  name.set(spec.name);code.load(KplLessons::examples[0]);dirty=true;
 }
 void change(const ForgeSpec& next){
  spec=next;name.set(spec.name);operation=0;message.clear();focus=false;
  tab=spec.shape==8?Engine:Design;zoom=1;
 }
 void start(int id=0,const ForgeSpec* existing=nullptr){
  editId=id;message.clear();focus=rotate=held=false;drag=-1;
  if(existing){change(*existing);past.clear();future.clear();dirty=false;}
  openCode(existing!=nullptr);
 }
 void refresh(){
  Forge::normalize(spec);
  if(!ready||built!=spec||built.source!=spec.source){sample=Forge::make(spec);built=spec;ready=true;}
 }
 void commit(const ForgeSpec& before){
  if(before==spec)return;
  if(past.size()>=80)past.erase(past.begin());
  past.push_back(before);future.clear();
 }
 void restore(bool redo){
  auto& into=redo?past:future;
  auto& from=redo?future:past;
  if(from.empty())return;
  into.push_back(spec);
  int previous=tab;change(from.back());from.pop_back();
  if(previous==Operations&&Forge::supportsOps(spec.shape))tab=Operations;
 }
};
