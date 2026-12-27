#pragma once
#include "assembly.hpp"

namespace Procedural {
constexpr int maxCopies=12;
constexpr float clearance=.05f;

inline int baseCm(int kind,int axis){return int(lroundf(defs[kind].size[axis]*100.f));}
inline int minCm(int kind,int axis){return (3*baseCm(kind,axis)+9)/10;}
inline int maxCm(int kind,int axis){return 4*baseCm(kind,axis);}

inline Part make(int kind,const array<int,3>& dimensions,int material){
 Part part;
 part.k=kind;
 part.material=material;
 part.paint=material==1?3:material==2?5:material==3?6:2;
 for(int axis=0;axis<3;++axis)part.scale[axis]=float(dimensions[axis])/baseCm(kind,axis);
 return part;
}

inline bool validRow(const Part& part,int count,int growthCm){
 if(!generatedPart(part.k)||count<1||count>maxCopies||growthCm<0||growthCm>maxCm(part.k,2))
  return false;
 if(part.materialKind()<1||part.materialKind()>5||(part.material==5&&!validMaterial(part.custom)))
  return false;
 V last=part.scale;
 last.setZ(last.z()+float(growthCm*(count-1))/baseCm(part.k,2));
 for(int axis=0;axis<3;++axis)if(!(part.scale[axis]>=.3f&&last[axis]<=4.f))
  return false;
 return true;
}

inline Part rowPart(Part part,int index,int count,int growthCm){
 if(count<=1)return part;
 Part longest=part;
 float growth=float(growthCm)/baseCm(part.k,2);
 longest.scale.setZ(part.scale.z()+growth*(count-1));
 float pitch=longest.extent().x()*2.f+clearance;
 part.p+=X*(pitch*(index-(count-1)*.5f));
 part.scale.setZ(part.scale.z()+growth*index);
 return part;
}
}
