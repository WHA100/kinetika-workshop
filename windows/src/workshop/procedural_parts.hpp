#pragma once
#include "assembly.hpp"

namespace Procedural {
constexpr int maxCopies=12;
constexpr float clearance=.05f;

inline int sectionSides(int kind){return kind==GeneratedRod?rodSides:3;}

inline V sectionPoint(int kind,int index){
 if(kind==GeneratedRod){
  float angle=float(index)*2.f*PI/rodSides;
  return V(.5f*cosf(angle),.5f*sinf(angle),0);
 }
 const V triangle[]={V(-.5f,-.5f,0),V(.5f,-.5f,0),V(0,.5f,0)};
 return triangle[index%3];
}

inline array<PartBox,4> tubeWalls(const Part& part){
 V d=part.size();
 float t=part.tubeWall;
 return {{{V(0,(d.y()-t)*.5f,0),V(d.x(),t,d.z())},
          {V(0,-(d.y()-t)*.5f,0),V(d.x(),t,d.z())},
          {V((d.x()-t)*.5f,0,0),V(t,d.y()-2.f*t,d.z())},
          {V(-(d.x()-t)*.5f,0,0),V(t,d.y()-2.f*t,d.z())}}};
}

inline bool compoundProfile(int kind){return kind==GeneratedTube||kind==GeneratedComposite;}

template<class DrawBox>
void eachBox(const Part& part,const DrawBox& visit){
 if(part.k==GeneratedTube){
  for(const auto& wall:tubeWalls(part))visit(wall);
 }else if(part.boxes.empty())visit(PartBox{O,part.size()});
 else for(const auto& box:part.boxes)visit(PartBox{box.center*part.scale,box.size*part.scale});
}

inline float surfaceArea(const Part& part){
 if(part.forged()){
  auto& v=part.forgeGeometry->triangles;float area=0;
  if(part.scale==ONE)return part.forgeGeometry->area;
  for(size_t i=0;i<v.size();i+=3)
   area+=((v[i+1]-v[i])*part.scale).cross((v[i+2]-v[i])*part.scale).length()*.5f;
  return area;
 }
 V d=part.size();
 if(part.k==GeneratedComposite&&!part.boxes.empty()){
  array<PartBox,Part::maxBoxes> placed{};
  size_t count=0;
  float area=0;
  eachBox(part,[&](const PartBox& box){
   V size=box.size;
   area+=2.f*(size.x()*size.y()+size.y()*size.z()+size.z()*size.x());
   for(size_t i=0;i<count;++i){
    const auto& other=placed[i];
    V delta=(box.center-other.center).absolute();
    V half=(size+other.size)*.5f;
    for(int axis=0;axis<3;++axis)if(abs(half[axis]-delta[axis])<.00021f){
     int u=(axis+1)%3,v=(axis+2)%3;
     float overlapU=min({size[u],other.size[u],half[u]-delta[u]});
     float overlapV=min({size[v],other.size[v],half[v]-delta[v]});
     area-=2.f*max(0.f,overlapU)*max(0.f,overlapV);
    }
   }
   placed[count++]=box;
  });
  return area;
 }
 if(part.k==GeneratedTube){
  float t=part.tubeWall;
  return 4.f*(d.x()+d.y()-2.f*t)*(d.z()+t);
 }
 if(!generatedSection(part.k))return 2.f*(d.x()*d.y()+d.y()*d.z()+d.x()*d.z());
 float perimeter=0;
 for(int i=0;i<sectionSides(part.k);++i)
  perimeter+=((sectionPoint(part.k,i+1)-sectionPoint(part.k,i))*d).length();
 return perimeter*d.z()+2.f*d.x()*d.y()*sectionAreaFraction(part.k);
}

// Centroidal second moments of the actual extruded polygon.
inline V localInertia(const Part& part,float kg){
 if(part.forged()){
  V s=part.forgeGeometry->variance*part.scale*part.scale;
  return V(s.y()+s.z(),s.x()+s.z(),s.x()+s.y())*kg;
 }
 V d=part.size();
 if(compoundProfile(part.k)){
  V moment=O,center=part.boxCenter*part.scale;
  float volume=d.x()*d.y()*d.z();
  if(part.k==GeneratedTube)volume=2.f*part.tubeWall*(d.x()+d.y()-2.f*part.tubeWall)*d.z();
  else if(!part.boxes.empty())volume=part.boxVolume*part.scale.x()*part.scale.y()*part.scale.z();
  eachBox(part,[&](const PartBox& box){
   V squared=box.size*box.size,offset=box.center-center;
   float mass=kg*box.size.x()*box.size.y()*box.size.z()/volume;
   moment+=(V(squared.y()+squared.z(),squared.x()+squared.z(),squared.x()+squared.y())/12.f+
            ONE*offset.length2()-offset*offset)*mass;
  });
  return moment;
 }
 float x=d.x()*d.x()/12.f,y=d.y()*d.y()/12.f,z=d.z()*d.z()/12.f;
 if(part.k==GeneratedRod){
  float factor=(2.f+cosf(2.f*PI/rodSides))/48.f;
  x=d.x()*d.x()*factor;y=d.y()*d.y()*factor;
 }else if(part.k==GeneratedTriangle){
  x=d.x()*d.x()/24.f;y=d.y()*d.y()/18.f;
 }
 return V(y+z,x+z,x+y)*kg;
}

inline vector<V> sectionHull(const Part& part,int stations){
 vector<V> points;
 V d=part.size();
 for(int station=0;station<stations;++station){
  float axial=d.z()*(float(station)/(stations-1)-.5f);
  for(int i=0;i<sectionSides(part.k);++i)points.push_back(sectionPoint(part.k,i)*d+Z*axial);
 }
 return points;
}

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
 if(part.k==GeneratedTube&&!part.validTubeWall())return false;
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
