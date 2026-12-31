#pragma once
#include "assembly.hpp"

struct CompositeHistory {
 struct State {
  vector<PartBox> boxes;
  MaterialProfile material;
  int selected;
 };
 static bool sameMaterial(const MaterialProfile& a,const MaterialProfile& b){
  return a.density==b.density&&a.stiffness==b.stiffness&&a.yield==b.yield&&
         a.friction==b.friction&&a.thermal==b.thermal&&a.electrical==b.electrical;
 }
 static bool samePart(const State& a,const State& b){
  // Selection and camera changes alone are not edits.
  if(a.boxes.size()!=b.boxes.size()||!sameMaterial(a.material,b.material))return false;
  for(size_t i=0;i<a.boxes.size();i++)
   if(a.boxes[i].center!=b.boxes[i].center||a.boxes[i].size!=b.boxes[i].size)return false;
  return true;
 }
 vector<State> past,future;
 State start{};
 bool dragging=false;
 void commit(const State& before,const State& after){
  if(samePart(before,after))return;
  if(past.size()>=80)past.erase(past.begin());
  past.push_back(before);
  future.clear();
 }
 void beginFrame(const State& current,bool mouseDown,bool click){
  if(dragging&&(!mouseDown||click)){
   commit(start,current);
   dragging=false;
  }
 }
 void record(const State& before,const State& current,bool mouseDown){
  if(dragging||samePart(before,current))return;
  if(mouseDown){start=before;dragging=true;}
  else commit(before,current);
 }
 void restore(bool redo,vector<PartBox>& boxes,MaterialProfile& material,int& selected){
  auto& into=redo?past:future;
  auto& from=redo?future:past;
  if(from.empty()||dragging)return;
  into.push_back({boxes,material,selected});
  boxes=std::move(from.back().boxes);
  material=from.back().material;
  selected=clamp(from.back().selected,0,int(boxes.size())-1);
  from.pop_back();
 }
};
