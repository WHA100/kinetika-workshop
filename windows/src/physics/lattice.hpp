#pragma once
#include "assembly.hpp"

// Flexible cargo and impact pads. Each mass participates in Bullet's contact
// solve. The constraint projections run on predicted displacements relative to
// a nearby origin to retain precision when the train is far from the yard.
struct Lattice {
 static constexpr int nx=6,ny=3,nz=4,N=nx*ny*nz;
 using Points=array<V,N>;
 struct Edge{
  int i,j;float rest,lambda=0;
  bool crosses()const{return (i%nx<nx/2)!=(j%nx<nx/2);}
 };
 bool torn=false;
 int fractures=0;
 float work=0;
 vector<btTypedConstraint*> pins;
 void split(bool state){
  torn=state;fractures=0;
  if(state)for(auto& e:edges)fractures+=e.crosses();
 }
 array<Body*,N> nodes{};
 Points local,previous;
 vector<Edge> edges;
 V cell=O;
 float radius=0,mass=0,peak=0,strain=0;
 int revision=0;
 static int index(int x,int y,int z){return (z*ny+y)*nx+x;}
 explicit Lattice(const Part& p){
  mass=p.mass()/N;
  V dim=p.size(),unit=dim/V(nx,ny,nz);
  radius=.48f*unit[unit.minAxis()];
  cell=(dim-ONE*(2*radius))/V(nx-1,ny-1,nz-1);
  // Cubic cells include the face and body diagonals for shear resistance.
  for(int z=0;z<nz;z++)for(int y=0;y<ny;y++)for(int x=0;x<nx;x++){
   int i=index(x,y,z);
   local[i]=cell*V(x-(nx-1)*.5f,y-(ny-1)*.5f,z-(nz-1)*.5f);
   for(int a=max(0,x-1);a<=min(nx-1,x+1);a++)
    for(int b=max(0,y-1);b<=min(ny-1,y+1);b++)
     for(int c=max(0,z-1);c<=z;c++){
      int j=index(a,b,c);
      if(j<i)edges.push_back({i,j,(local[i]-local[j]).length()});
     }
  }
 }
 Points positions()const{
  Points p;for(int i=0;i<N;i++)p[i]=nodes[i]->getCenterOfMassPosition();return p;
 }
 void predict(float dt){
  previous=positions();
  Points q;
  for(int i=0;i<N;i++)q[i]=previous[i]-previous[0]+nodes[i]->getLinearVelocity()*dt;
  for(auto& e:edges)e.lambda=0;
  // XPBD distance constraints with uniform nodal masses. Pair corrections
  // are equal and opposite, so free translation is unaffected.
  float alpha=mass/(17500.f*dt*dt);
  for(int pass=0;pass<5;pass++)for(int k=0;k<int(edges.size());k++){
   auto& e=edges[pass%2?edges.size()-1-k:k];
   if(torn&&e.crosses())continue;
   V d=q[e.i]-q[e.j];float len=d.length();if(len<1.e-6f)continue;
   float delta=(e.rest-len-alpha*e.lambda)/(2+alpha);
   e.lambda+=delta;
   V dx=d*(delta/len);
   q[e.i]+=dx;q[e.j]-=dx;
  }
  Points velocity;
  for(int i=0;i<N;i++)velocity[i]=(q[i]-(previous[i]-previous[0]))/dt;
  for(auto& e:edges){
   if(torn&&e.crosses())continue;
   V d=q[e.i]-q[e.j];float l2=d.length2();
   if(l2<1.e-10f)continue;
   V drag=d*(.041f*(velocity[e.i]-velocity[e.j]).dot(d)/l2);
   velocity[e.i]-=drag;velocity[e.j]+=drag;
  }
  for(int i=0;i<N;i++)nodes[i]->setLinearVelocity(velocity[i]);
 }
 void measure(){
  float sq=0;
  for(auto& e:edges){
   if(torn&&e.crosses())continue;
   V d=nodes[e.i]->getCenterOfMassPosition()-nodes[e.j]->getCenterOfMassPosition();
   float stretch=d.length()/e.rest-1;
   sq+=stretch*stretch;
  }
  strain=sqrtf(sq/(edges.size()-fractures));peak=max(peak,strain);revision++;
  if(!torn)work+=max(0.f,strain-.215f)*.48f;
 }
 // Extrapolate over the collision radii, so the outside of the rendered
 // skin follows the outer faces of the moving contact spheres.
 struct Surface{
  Points points;
  V cell,origin;
  int revision;bool torn;
  V displacement(V p)const{
   V uv=p/cell+V((nx-1)*.5f,(ny-1)*.5f,(nz-1)*.5f);
   int x=clamp(int(uv.x()),0,nx-2),y=clamp(int(uv.y()),0,ny-2),z=clamp(int(uv.z()),0,nz-2);
   if(torn)x=p.x()<0?min(x,nx/2-2):max(x,nx/2);
   auto row=[&](int j,int k){int a=index(x,j,k);return points[a].lerp(points[a+1],uv.x()-x);};
   auto layer=[&](int k){return row(y,k).lerp(row(y+1,k),uv.y()-y);};
   return layer(z).lerp(layer(z+1),uv.z()-z)-p;
  }
 };
 Surface sample(float blend)const{
  Surface field{positions(),cell,O,revision,torn};
  field.origin=previous[0].lerp(field.points[0],blend);
  for(int i=0;i<N;i++)field.points[i]=previous[i].lerp(field.points[i],blend)-field.origin;
  return field;
 }
};
