#pragma once
#include "assembly.hpp"
#include "heights.hpp"
#include "circuit.hpp"
struct Prop{T t;V size;int color;float mass=0;int kind=0;Body* body=nullptr;};
const V gates[]={{130,16,-24},{130,27,-126},{121,35,-232},{115,40,-346},{126,47,-471},{142,55,-598}};
vector<Prop> rangeProps(int zone=0){
 vector<Prop> list;
 auto box=[&](V p,V d,int color,float kg=0,float pitch=0,int k=0){list.push_back({pos(p,Q(X,pitch)),d,color,kg,k});};
 auto cone=[&](float x,float z){box({x,.39,z},{.53,.78,.53},0xf9580c,3,0,1);};
 auto container=[&](float x,float z,int color){box({x,1.36,z},{3.1,2.72,12},color,0,0,3);};
 for(int s:{-1,1}){
  for(int j=0;j<20;j++)cone(s*3.55,-7.f-6*j);
  for(int j=0;j<5;j++)container(s*37,-73.f+14*j,j%3==0?0x9e4426:j%3==1?0x435865:0xcca55d);
  for(int j=0;j<31;j++)box({130.f+12.f*s,.154f,195.f-31*j},{.29,.308,.59},0x9cdbfc,0,0,4);
  for(int j=0;j<10;j++)cone(-94.f+4*s,-5.f-8*j);
  for(int j=0;j<12;j++)box({-94.f+8*s,.6f,6.f-8*j},{.6,1.2,7.98},j%2?0xeeeeec:0xdd602e);
  for(int j=0;j<7;j++)cone(-205.f+6*s,72.f-10*j);
 }
 box({0,.74,-38},{6.7,.34,9},0x49515a,0,.2);
 box({-14,1.32,-49},{8,.4,10},0x49515a,0,.31);
 box({14,.44,-40},{7,.35,7},0x49515a,0,.17);
 box({14,.44,-46.9},{7,.35,7},0x49515a,0,-.17);
 for(int j=0;j<10;j++)box({-11,.048f,-10.f-2*j},{4,.12,.43},j%2?0x292f34:0xffae24);
 for(int x=-2;x<=2;x++)for(int j=0;j<3;j++)box({float(x)*1.05f,.51f+j*1.013f,-68},{1,1,1},0xbe8653,31,0,2);
 for(int x=0;x<5;x++)box({5.f+2*x,.48,-6},{.95,.96,.96},0xd2a76e,56,0,2);
 for(int j=0;j<9;j++)cone(17.f+(j%2)*6,-12.f-10*j);
 box({0,1.35,-117},{13,2.7,.7},0xb8b3a5);
 box({-94,2.46,-79},{15,4.92,1.6},0x8c9498,0,0,5);
 for(int i=0;i<7;i++){
  box({-120.f+3*i,1.81,-112},{.65,3.62,.65},0xea802e);
  box({-57,1.8f,-26.f-18*i},{1.4,3.6,1.36},0x41494b);
  box({-31,1.8f,-26.f-18*i},{1.4,3.6,1.36},0x41494b);
  box({-44,3.96f,-26.f-18*i},{27.4,.74,1.36},0xffbd30);
 }
 box({-205,4.544,-4},{14,.56,25},0x445565,0,.397);
 box({-205,4.544,-76},{14,.56,25},0x445565,0,-.397);
 float y=-.2f,z=-141;
 for(int i=0;i<8;i++){
  float a=i*.098f,sz=6.1;
  box({-205,y+sz*.5f*sinf(a),z-sz*.5f*cosf(a)},{18,.45,sz},0x4d565f,0,a);
  y+=sz*sinf(a);z-=sz*cosf(a);
 }
 for(int i=0;i<26;i++){
  float a=.074f+.011f*(i%9);
  box({234.f+(i%2?.48f:-.48f),.053f,-7.f-i*2.62f},{5.f,a*1.7f,.58f},i%2?0x7d6855:0xba9561,0,(i%2?1:-1)*.063);
 }
 for(int j=0;j<5;j++){
  float k=.129f+.043f*j;
  for(int s:{-1,1})box({234,4.99f*sinf(k)-.145f,-89.f-j*24.f+s*4.99f*cosf(k)},{11,.32,10},0x998365,0,k*s);
 }
 for(int i=0;i<20;i++){
  float a=i*PI/10;
  box({39+36*cosf(a),.68f,-245+36*sinf(a)},{1.36,1.36,1.36},i%2?0xf56b27:0xf2eee3);
 }
 for(int j=0;j<12;j++)container(-67,-215.f+j*14,j%2?0x3e6170:0xc05326);
 // Red and white safety barriers along both turns and straights.
 for(int i=0;i<120;i++){
  float s=Circuit::length*i/120;
  V a=Circuit::sample(s),b=Circuit::sample(Circuit::length*(i+1)/120);
  V outward=(b-a).cross(Y).normalized();
  for(int side:{-1,1}){
   if(side==1&&(i==1||i==2||i==3))continue; // access road
   V p=(a+b)*.5f+outward*(side*11.4f)+Y*.48f;
   float yaw=atan2f(outward.z(),outward.x());
   list.push_back({pos(p,Q(Y,-yaw)),{.58,.96,(b-a).length()*(1+side*(abs(outward.z())>.001?.134f:0.f))+.1f},i%2?0xe55022:0xeeeeec});
  }
 }
 for(int side:{-1,1})box({-327.f+10.55f*side,3.8,-10},{.5,7.6,.6},0x222930);
 box({-327,7.0,-10},{21.6,1.3,.51},0x1e272d,0,0,6);
 if(zone==7){
  // Free-standing targets with individual masses. Keep the centre lane
  // free for long trailers except at the far end of the range.
  for(int s:{-1,0,1})for(int y=0;y<3;y++)for(int x=-2;x<=2;x++)
   box({73.f+s*12+x*1.23f,.59f+y*1.18f,s?106.f:46.f},{1.21,1.17,1.19},(x+y)%2?0x405266:0xf58d30,49,0,2);
  for(int s:{-1,1}){
   for(int j=0;j<10;j++){
    float z=131.f-29*j;
    container(73.f+s*24,z,j%2?0x266979:0xc5532b);
    if(j%3==1)box({73.f+s*24,4.09f,z},{3.1,2.72,12},0xeda034,0,0,3);
    cone(73.f+s*8,121.f-j*21);
   }
  }
 }else if(zone==6){
  for(int i=0;i<12;i++){
   float z=135.f-i*50;
   box({364,3.55,z},{.25,7.1,.28},0x515e6a);
   box({366.4,6.99,z},{5.11,.25,.28},0x647078);
   box({364.16,2.9,z},{.21,.6,.51},0xffc248);
  }
  for(int j=0;j<6;j++){
   box({375, .56f,110.f-j*12},{7.55,1.12,11.98},0x8a8882);
   container(378,105.f-j*13,j%2?0xd66232:0x36748a);
  }
  for(int s:{-1,1}){
   box({368.f+s*5.8f,.59,-310},{4.9,1.18,65},0x899398);
   box({368.f+s*3.4f,1.21,-310},{.21,.07,65},0xffb52b);
   box({368.f+s*2.7f,1.47,-310},{.22,2.94,.27},0x37edc6);
  }
 }
 // A continuous pair of ramps on the west side. The pitched top face
 // meets each landing exactly, including the half thickness of the deck.
 if(zone==8||zone==9){
  auto ramp=[&](float x,float z,float width,float y,float run,float rise){
   float a=atan2f(rise,run);
   box({x,y+rise*.5f-.18f*cosf(a),z-run*.5f-.18f*sinf(a)},{width,.36f,hypotf(run,rise)},0x48535e,0,a,32);
  };
  #include "towers.inl"
  // Soil tiles can settle into the underlying ground plane under wheel load.
  for(int x=0;x<16;x++)for(int z=0;z<16;z++)
   box({515.f+x*1.5f,.09f,-245.f-z*1.5f},{1.499f,.38f,1.499f},
       (x+z)%3?0x806344:0x896a49,0,0,62);
  // Deep-water test basin. The approach climbs to the rim.
  box({550,3.5f,-345},{1,7,40},0x556b77);
  box({590,3.5f,-345},{1,7,40},0x556b77);
  box({570,3.5f,-365},{40,7,1},0x556b77);
  box({570,3.5f,-325},{40,7,1},0x556b77);
  ramp(570,-294,12,0,30,7);
  // Magnetic guideway, 120 m long. Its top is the levitation reference.
  box({820,.35f,-180},{2.4f,.7f,120},0x536875);
  // Independent three-storey collapse rig east of the parking complex.
  // Kind 60 is a column segment, 61 a floor slab.
  for(int level=0;level<3;level++){
   float y=level*3.5f;
   for(int sx:{-1,1})for(int sz:{-1,1})
    box({792.f+sx*5.2f,y+1.65f,24.f+sz*5.2f},{.65f,3.3f,.65f},0xb98d56,1700,0,60);
   box({792.f,y+3.4f,24.f},{12, .4f,12},0x78838c,14500,0,61);
  }
  // Two overlapping skid circles, a slalom and three launch angles.
  for(int side:{-1,1}){
   for(int i=0;i<16;i++){
    float a=PI*i/8.f;
    cone(850+side*32.f+19.f*sinf(a),12+19*cosf(a));
   }
   for(int i=0;i<9;i++){
    cone(850+side*(76.f+i%2*9),86.f-i*19.f);
    container(850+side*103.f,93.f-i*23.f,i%2?0x355170:0xe76133);
   }
   for(int j=0;j<5;j++)box({850+side*99.f,6.6f,102.f-j*61},{.29,13.2,.29},0x343d49,0,0,35);
  }
  for(int j=-1;j<=1;j++){
   ramp(850+32*j,-76,13,0,17,4.8f+2.7f*j);
   box({850.f+32*j,2.11,-176},{18,4.22,1.28},0xef6127,0,0,5);
  }
 }
 // Windsock poles are solid. The fabric itself is a lightweight indicator.
 if(zone==1)for(int j=0;j<7;j++){
  float s=j%2?-1:1;
  box({130+14.8f*s,3.3f,142.f-124*j},{.116f,6.6f,.116f},0xe8edee,0,0,41);
 }
 if(zone==8||zone==9){
  box({586,3.3,96},{.116,6.6,.116},0xe8edee,0,0,41);
  box({866,3.3,67},{.116,6.6,.116},0xe8edee,0,0,41);
 }
 return list;
}
