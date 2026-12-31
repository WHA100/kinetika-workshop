#pragma once
#include "assembly.hpp"

namespace CompositeTools {
inline vector<PartBox> bracket(bool channel){
 vector<PartBox> boxes={{O,V(.40f,.10f,.40f)},{V(-.15f,.15f,0),V(.10f,.20f,.40f)}};
 if(channel)boxes.push_back({V(.15f,.15f,0),V(.10f,.20f,.40f)});
 return boxes;
}

inline bool valid(const vector<PartBox>& draft){
 Part candidate;candidate.k=GeneratedComposite;
 return candidate.setBoxes(draft);
}

// Keep the draft in its own coordinates. setBoxes recenters only the final part.
inline bool append(vector<PartBox>& draft,int selected,int axis,int side){
 if(draft.size()>=Part::maxBoxes||selected<0||selected>=int(draft.size()))return false;
 PartBox next=draft[selected];
 next.center[axis]+=side*next.size[axis];
 draft.push_back(next);
 if(valid(draft))return true;
 draft.pop_back();
 return false;
}

inline void resizeBlock(vector<PartBox>& draft,int selected,int axis,float size){
 PartBox& block=draft[selected];
 float delta=size-block.size[axis];
 if(delta==0)return;
 // A shared face should stay fixed when the free end changes length.
 int anchor=0;
 for(int i=0;i<int(draft.size());++i)if(i!=selected){
  V separation=draft[i].center-block.center;
  V overlap=(draft[i].size+block.size)*.5f-separation.absolute();
  if(abs(overlap[axis])>.00005f||overlap[(axis+1)%3]<=.00005f||overlap[(axis+2)%3]<=.00005f)continue;
  int side=separation[axis]>0?1:-1;
  if(anchor&&anchor!=side){anchor=0;break;}
  anchor=side;
 }
 block.size[axis]=size;
 block.center[axis]-=anchor*delta*.5f;
}
}

namespace CompositeTools {
// Match the game's density, stiffness, yield and thermal presets.
inline MaterialProfile materialPreset(int kind){
 switch(kind){
  case 2:return {materialDensity(2),.55f,.048f,.55f,160.f,35.e6f};
  case 3:return {materialDensity(3),.07f,.64f,1.15f,.16f,0.f};
  case 4:return {materialDensity(4),1.38f,.012f,.45f,1.05f,0.f};
  default:return MaterialProfile{};
 }
}

// Align one face, preserving both the dimensions and the two other coordinates.
// Never offer a fix that would leave another intersection or a disconnected block.
inline bool repair(vector<PartBox>& draft,int selected){
 if(selected<0||selected>=int(draft.size())||valid(draft))return false;
 const auto original=draft[selected];
 float best=1.e6f;
 V result=original.center;
 for(int i=0;i<int(draft.size());++i)if(i!=selected){
  for(int axis=0;axis<3;++axis)for(int side:{-1,1}){
   V target=original.center;
   target[axis]=draft[i].center[axis]+side*(draft[i].size[axis]+original.size[axis])*.5f;
   float delta=abs(target[axis]-original.center[axis]);
   if(delta>=best||abs(target[axis])>6.f)continue;
   draft[selected].center=target;
   if(valid(draft)){result=target;best=delta;}
  }
 }
 draft[selected].center=result;
 return best<1.e6f;
}
inline Str invalidReason(const vector<PartBox>& draft){
 for(size_t i=0;i<draft.size();++i)for(size_t j=0;j<i;++j){
  V d=(draft[i].size+draft[j].size)*.5f-(draft[i].center-draft[j].center).absolute();
  if(d[d.minAxis()]>.00005f)return "Пересечение блоков "+to_string(j+1)+" и "+to_string(i+1);
 }
 if(!draft.empty()){
  V lo=draft[0].center,hi=lo;
  for(const auto& b:draft){lo.setMin(b.center-b.size*.5f);hi.setMax(b.center+b.size*.5f);}
  V bounds=hi-lo;
  if(bounds[bounds.maxAxis()]>6.f)return "Габариты детали больше 6 м";
 }
 return "Соедините блоки гранями";
}

// normalized must be the result of a successful setBoxes(draft).
inline V draftMassCenter(const vector<PartBox>& draft,const Part& normalized){
 return draft.front().center-normalized.boxes.front().center+normalized.boxCenter;
}

// A mirrored copy uses the midplane of the other blocks' bounding box.
// A whole-part flip uses all blocks. Never round the original contact faces.
inline bool mirror(vector<PartBox>& draft,int selected,int axis,bool whole,Str& reason){
 reason.clear();
 if(axis<0||axis>2||selected<0||selected>=int(draft.size())||!valid(draft)){
  reason="Сначала соедините все блоки";return false;
 }
 if(!whole&&draft.size()>=Part::maxBoxes){reason="В детали уже 8 блоков";return false;}
 if(draft.size()<2){reason="Добавьте ещё один блок";return false;}
 float lo=20,hi=-20;
 for(int i=0;i<int(draft.size());++i)if(whole||i!=selected){
  const PartBox& b=draft[i];
  lo=min(lo,b.center[axis]-b.size[axis]*.5f);
  hi=max(hi,b.center[axis]+b.size[axis]*.5f);
 }
 auto next=draft;
 if(!whole)next.push_back(draft[selected]);
 for(size_t i=whole?0:draft.size();i<next.size();++i){
  float& c=next[i].center[axis];
  c=lo+hi-c;
  if(abs(c)>6.00001f){reason="Смещение больше 6 м";return false;}
  c=clamp(c,-6.f,6.f);
 }
 if(!valid(next)){reason=invalidReason(next);return false;}
 if(whole&&all_of(next.begin(),next.end(),[&](const PartBox& b){
  return any_of(draft.begin(),draft.end(),[&](const PartBox& a){
   return (a.center-b.center).length2()<1.e-12f&&(a.size-b.size).length2()<1.e-12f;
  });
 })){reason="Форма уже симметрична";return false;}
 draft=std::move(next);
 return true;
}
}
