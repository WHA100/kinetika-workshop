#pragma once
#include "composite_tools.hpp"

struct PreviewHandles {
 bool move=false,blocked=false,snapped=false;
 int axis=-1,block=-1;
 float scale=1;
 V center=O;
 Vector2 start{},direction{};
 array<Vector2,3> tips{};
 vector<PartBox> initial;
 void release(){
  block=axis=-1;
  initial.clear();
  blocked=snapped=false;
 }

 // The preview uses parallel rays. Intersect all slabs and take the nearest
 // visible surface, independent of the order in which the user added blocks.
 static int pick(const vector<PartBox>& boxes,V cursor,V view){
  float closest=-1e9f;
  int hit=-1;
  for(int i=0;i<int(boxes.size());++i){
   const auto& b=boxes[i];
   float nearT=-1e9f,farT=1e9f;
   for(int a=0;a<3;++a){
    float delta=b.center[a]-cursor[a],radius=b.size[a]*.5f;
    if(abs(view[a])<1e-6f){
     if(abs(delta)>radius){farT=-1e10f;break;}
    }else{
     float mid=delta/view[a],span=radius/abs(view[a]);
     nearT=max(nearT,mid-span);farT=min(farT,mid+span);
    }
   }
   if(nearT<=farT&&farT>closest){closest=farT;hit=i;}
  }
  return hit;
 }

 // Prefer an exposed end when resizing a block fixed to a neighbour.
 static int freeEnd(const vector<PartBox>& boxes,int selected,int axis){
  bool positive=false,negative=false;
  for(int i=0;i<int(boxes.size());++i)if(i!=selected){
   auto delta=boxes[i].center-boxes[selected].center;
   auto overlap=(boxes[i].size+boxes[selected].size)*.5f-delta.absolute();
   if(abs(overlap[axis])<.00005f&&overlap[(axis+1)%3]>.00005f&&overlap[(axis+2)%3]>.00005f){
    if(delta[axis]>0)positive=true;else negative=true;
   }
  }
  return positive&&!negative?-1:1;
 }

 void update(vector<PartBox>& boxes,float mx,float my){
  float projected=(mx-start.x)*direction.x+(my-start.y)*direction.y;
  float pixels=scale*max(.24f,hypotf(direction.x,direction.y));
  float delta=projected/(pixels*max(.24f,hypotf(direction.x,direction.y)));
  auto next=initial;
  auto& b=next[block];
  blocked=snapped=false;
  if(move){
   b.center[axis]=clamp(b.center[axis]+roundf(delta*200)*.005f,-6.f,6.f);
   float best=.006f,snap=b.center[axis];
   for(int i=0;i<int(next.size());++i)if(i!=block){
    const auto& other=next[i];
    for(int face:{-1,1})for(int end:{-1,1}){
     float target=other.center[axis]+.5f*(face*other.size[axis]-end*b.size[axis]);
     float distance=abs(b.center[axis]-target);
     if(distance>=best||abs(target)>6.f)continue;
     auto aligned=next;aligned[block].center[axis]=target;
     if(CompositeTools::valid(aligned)){best=distance;snap=target;snapped=true;}
    }
   }
   if(abs(delta)>.0025f)b.center[axis]=snap;
  }else{
   float value=clamp(b.size[axis]+roundf(delta*100)*.01f,.02f,3.f);
   CompositeTools::resizeBlock(next,block,axis,value);
  }
  if(CompositeTools::valid(next))boxes[block]=next[block];
  else blocked=true;
 }
};
