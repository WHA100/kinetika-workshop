#pragma once
#include "assembly.hpp"
namespace Forge {
// place coordinates are millimetres along anchor axes, or workshop axes without an anchor. The anchor stays
// fixed throughout preview and commit, including for asymmetric assemblies.
struct Row {
 Q rotation=Q::getIdentity();
 V origin=O,lo=O,hi=O;
 vector<V> centers;
 Str error;
 int parent=0,anchor=0;
 float top=0;
 bool ready()const{return error.empty()&&!centers.empty();}
};
// Separating axes for the two oriented bounding boxes. A shared face is legal.
inline bool rowOverlap(const Part& a,const Part& b){
 const btMatrix3x3 r(a.q),s(b.q);
 const V ha=a.size()*.5f,hb=b.size()*.5f;
 auto separate=[&](V axis){
  if(axis.length2()<1.e-10f)return false;
  axis.normalize();
  return abs(axis.dot(a.p-b.p))>=ha.dot((axis*r).absolute())+hb.dot((axis*s).absolute())-.00005f;
 };
 for(int i=0;i<3;i++){
  if(separate(r.getColumn(i))||separate(s.getColumn(i)))return false;
  for(int j=0;j<3;j++)if(separate(r.getColumn(i).cross(s.getColumn(j))))return false;
 }
 return true;
}
inline Row layout(const Plan& plan,int selected,const Part& sample){
 Row out;
 bool first=true;
 for(auto& a:plan.parts){
  const auto e=a.extent();
  if(first){first=false;out.lo=out.hi=a.p;}
  out.lo.setMin(a.p-e);out.hi.setMax(a.p+e);
  if(a.id==selected){out.origin=a.p;out.rotation=a.q;out.anchor=a.id;out.parent=a.group();}
 }
 if(!out.anchor)out.origin=(out.lo+out.hi)*.5f;
 out.top=out.hi.y()-out.origin.y();
 if(out.anchor){
  const auto up=quatRotate(out.rotation,Y);out.top=0;
  for(auto& a:plan.parts)out.top=max(out.top,(a.p-out.origin).dot(up)+a.size().dot((up*btMatrix3x3(a.q)).absolute())*.5f);
 }
 const auto& rule=sample.forge.pattern;
 if(!rule.count||!sample.forged())return out;
 if(rule.count<1||rule.count>16||rule.axis<0||rule.axis>2){
  out.error="Проверьте число деталей и ось.";return out;
 }
 Part copy=sample;copy.q=out.rotation;
 auto extent=copy.extent();
 auto center=V(rule.x,rule.y,rule.z)*.001f;
 for(int i=0;i<rule.count;++i){
  auto p=center;p[rule.axis]+=float(i-(rule.count-1)*.5f)*rule.step*.001f;
  p=out.origin+quatRotate(out.rotation,p);copy.p=p;
  out.centers.push_back(p);
  out.hi.setMax(p+extent);out.lo.setMin(p-extent);
  if(p.y()<extent.y()-.00001f)out.error="Ниже пола. Увеличьте y.";
  if(p.absolute()[p.absolute().maxAxis()]>60)out.error="Вне мастерской. Уменьшите смещение.";
  for(auto& a:plan.parts){
   auto hit=extent+a.extent()-(p-a.p).absolute();
   if(hit[hit.minAxis()]>.00005f&&out.error.empty()&&rowOverlap(a,copy))out.error="Пересечение с #"+num(a.id)+". Измените x, y или z.";
  }
 }
 if(rule.count>1&&rule.step*.001f<sample.size()[rule.axis]-.00001f)out.error="Детали пересекаются. Увеличьте step.";
 if(plan.parts.size()+rule.count>250||plan.next>1000001-rule.count)out.error="Не хватает места для всей группы.";
 return out;
}
inline bool installRow(Plan& plan,int selected,const Part& sample){
 const auto row=layout(plan,selected,sample);
 if(!row.ready())return false;
 Plan next=plan;
 for(const auto& center:row.centers){
  Part copy=sample;
  copy.p=center;copy.q=row.rotation;copy.id=next.next++;copy.parent=row.parent;
  next.parts.push_back(std::move(copy));
 }
 plan=std::move(next);return true;
}
}
