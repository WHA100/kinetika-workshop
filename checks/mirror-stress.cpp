// Independent sampling for mirror planes and volume-weighted centers of mass.
#include "composite_history.hpp"
#include "composite_tools.hpp"
#include <cassert>
#include <random>
#include <cstdio>
int main(){
 std::mt19937 gen(232);
 int copies=0,flips=0,blocked=0;
 double maxError=0;
 for(int trial=0;trial<10000;++trial){
  auto boxes=CompositeTools::bracket((trial&1)!=0);
  for(int step=0;step<trial%9;++step){
   int index=gen()%boxes.size(),axis=gen()%3,sign=gen()%2?1:-1;
   CompositeTools::append(boxes,index,axis,sign);
  }
  V offset=O;
  for(int a=0;a<3;++a)offset[a]=(int(gen()%1001)-500)*.005f;
  for(auto& b:boxes)b.center+=offset;
  Part original;original.k=GeneratedComposite;
  assert(original.setBoxes(boxes));
  int selected=gen()%boxes.size();
  for(int a=0;a<3;++a)for(bool whole:{false,true}){
   auto next=boxes;
   Str reason;
   if(!CompositeTools::mirror(next,selected,a,whole,reason)){
    ++blocked;
    assert(!reason.empty());
    assert(CompositeHistory::samePart({boxes,{},selected},{next,{},selected}));
    continue;
   }
   assert(reason.empty()&&next.size()==boxes.size()+!whole);
   Part result;result.k=GeneratedComposite;
   assert(result.setBoxes(next));
   if(whole){
    ++flips;
    assert(original.mass()==result.mass());
    auto expected=original.boxCenter;expected[a]*=-1;
    assert((result.boxCenter-expected).length()<1.e-5f);
    auto back=next;
    assert(CompositeTools::mirror(back,selected,a,true,reason));
    for(size_t i=0;i<back.size();i++)assert((boxes[i].center-back[i].center).length()<1.e-5f&&boxes[i].size==back[i].size);
   }else{
    ++copies;
    for(size_t i=0;i<boxes.size();i++)assert(boxes[i].center==next[i].center&&boxes[i].size==next[i].size);
    assert(next.back().size==boxes[selected].size);
    double low=20,high=-20;
    for(int i=0;i<int(boxes.size());i++)if(i!=selected){
     low=std::min(low,boxes[i].center[a]-.5*boxes[i].size[a]);
     high=std::max(high,boxes[i].center[a]+.5*boxes[i].size[a]);
    }
    assert(fabs(next.back().center[a]+boxes[selected].center[a]-low-high)<1.e-5);
   }
   auto marker=CompositeTools::draftMassCenter(next,result);
   for(int i=0;i<3;i++){
    double sum=0,volume=0;
    for(const auto& b:next){
     double v=double(b.size.x())*b.size.y()*b.size.z();
     volume+=v;
     sum+=b.center[i]*v;
    }
    maxError=std::max(maxError,fabs(marker[i]-sum/volume));
   }
  }
 }
 assert(copies>0&&flips>0&&blocked>0&&maxError<1.e-5);
 printf("PASS: 10000 translated shapes, %d copies, %d flips, %d atomic rejections. Maximum centroid error %.9f m.\n",copies,flips,blocked,maxError);
}
