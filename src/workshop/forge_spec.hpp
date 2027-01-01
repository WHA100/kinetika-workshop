#pragma once
#include "base.hpp"
#include <iomanip>

// User-facing lengths are integral millimetres. Compression is in tenths
// and boost in hundredths of a bar. Geometry is generated in SI units.
struct ForgeOp {
 int shape=0,axis=2,x=0,y=0,z=0,width=36,height=36,length=150;
 bool subtract=true;
 bool operator==(const ForgeOp&)const=default;
};
struct ForgeConnector {
 Str name="mount",type="fixed";
 int axis=2,x=0,y=0,z=0;
 bool operator==(const ForgeConnector&)const=default;
};
struct ForgePattern {
 int count=0,axis=0,step=0,x=0,y=0,z=0;
 bool operator==(const ForgePattern&)const=default;
};
struct ForgeParameters {
 ForgePattern pattern;
 int shape=0,length=80,width=86,height=60,wall=5,material=1,count=6,module=0;
 int cylinders=8,bore=86,stroke=86,layout=0,compression=100,rpm=7000,boost=0,tune=100;
 int pump=0; // L/s. Zero selects the default rate for older recipes.
 bool hollow=false;
 Str name="KPF";
 vector<ForgeOp> ops;
 int pin=0,groove=0,cavity=0,grid=0,strength=100;
 bool thermal=true;
 vector<ForgeConnector> connectors;
 bool operator==(const ForgeParameters&)const=default;
};
struct ForgeSpec:ForgeParameters {
 Str source; // exact author text, independent from parameter identity
};
namespace Forge {
struct Geometry {
 vector<vector<V>> hulls;
 vector<V> triangles,mounts,nodes;
 V bounds=O,center=O,variance=O;
 float volume=0,area=0,kg=0,stepMm=0;
};
inline int maxLength(const ForgeSpec& s){return s.module==5?8000:3000;}
inline int maxTune(const ForgeSpec& s){return s.module==6?100000:300;}
inline bool supportsOps(int shape){return shape>=0&&shape<=7;}
inline bool supportsHollow(int shape){return shape==0||shape==1||shape==3||shape==4||shape==7;}
inline int maxWall(const ForgeSpec& s){
 int w=clamp(s.width,20,3000),h=clamp(s.height,20,3000);
 int span=s.shape==1||s.shape==2||s.shape==5?min(w,h):s.shape==3||s.shape==7?w/2:w;
 if(s.shape==6)span=min(h,clamp(s.length,20,3000)/clamp(s.count,2,12)+2);
 return max(1,(span-2)/2);
}
inline bool validName(const Str& s){
 return !s.empty()&&s.size()<=96&&s.front()!=' '&&s.back()!=' '&&
  none_of(s.begin(),s.end(),[](unsigned char c){return c<32||c==127;});
}
}
