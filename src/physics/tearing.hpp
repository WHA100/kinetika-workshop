#pragma once
#include "assembly.hpp"

// Cells in undeformed part coordinates. The renderer cuts the original
// triangles along the same boundaries as the collision and replay data.
struct Cut {
 int nx=1,nz=1,ny=1;
 static Cut layout(int k){
  switch(k){
   case SedanGlass:case CoupeGlass:case WagonGlass:case VelaGlass:return {4,4};
   case Scoop:case DriftRear:case VelaNose:case VelaTail:return {3,2};
   case DesertPanels:return {2,3};
   case Hood:case Bumper:case IonWing:case IonTail:case RodGrille:return {3,1};
   case DriftDoors:case VelaDoors:return {2,1};
   case Stage:return {2,2,3};
   case Cap:return {2,2,1};
   case Transit:case Parcel:case TruckCab:return {3,2,2};
   case MainRotor:case TailRotor:return {3,1};
   case Treads:return {1,6};
   case Bore:case TailBoom:return {1,3};
   case Citadel:return {2,2};
   case SweepL:case SweepR:case Wing:case LongWing:case Stabilizer:return {3,1};
   case Freight:case Cistern:return {2,3};
   case SideRail:case Fork:return {2,1};
   case Frame:case RaceFrame:case DriftFrame:case Mono:case DesertFrame:case IonFrame:case RodFrame:
   case TruckFrame:case Deck:case Swift:case Skylance:case Kite:case Condor:
   case Bastion:case Tipper:return {2,3};
   case Cage:case RodCab:case DesertCage:case Guard:case Rack:return {2,2};
   case Engine:case V8:case Blower:case Diesel:case V12:case Jet:case Bell:
   case Twin:case Electric:case Flux:case Turbo4:return {2,2};
   case Cushion:return {2,1};
   default:{
    if(isWheel(k))return {1,2,2};
    // Every catalog entry, including future parts, has a fracture path.
    // Split across the longest dimension. Oblique seams avoid a flat grid.
    V span=defs[k].size;
    int cells=span[span.maxAxis()]>1.48f?3:2;
    if(span.maxAxis()==0)return {cells,1};
    if(span.maxAxis()==1)return {1,1,cells};
    return {1,cells};
   }
  }
 }
 int count()const{return nx*nz*ny;}
 // Oblique fracture planes in material space. Map both rendering and
 // collision samples through the same coordinates before bending them.
 V material(V p)const{
  float a=nx==4?.24f:.09f,b=nz==1?0.f:.12f;
  return {p.x()+a*p.z()+.09f*p.y(),p.y(),p.z()-b*p.x()};
 }
 V original(V p)const{
  float a=nx==4?.24f:.09f,b=nz==1?0.f:.12f;
  float x=(p.x()-a*p.z()-.09f*p.y())/(1+a*b);
  return {clamp(x,-.5f,.5f),p.y(),clamp(p.z()+b*x,-.5f,.5f)};
 }
 V middle(int i)const{return {(i%nx+.5f)/nx-.5f,(i/(nx*nz)+.5f)/ny-.5f,((i/nx)%nz+.5f)/nz-.5f};}
 V size()const{return {1.f/nx,1.f/ny,1.f/nz};}
 int cell(V uv)const{
  uv=material(uv);
  return clamp(int((uv.x()+.5f)*nx),0,nx-1)+nx*clamp(int((uv.z()+.5f)*nz),0,nz-1)
   +nx*nz*clamp(int((uv.y()+.5f)*ny),0,ny-1);
 }
};
struct Fragment{
 V center;
 Body* body;
 T transform()const{return body->getWorldTransform()*pos(-center);}
};
