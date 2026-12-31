#pragma once
namespace Forge {
// Sample the ordered expression on an axis-aligned adaptive grid. Coordinates
// of op faces are inserted explicitly so a narrow planar cut isn't rounded off.
// The Greedy cuboids are disjoint and feed rendering, mass and collision alike.
inline bool compose(Builder& out,const ForgeSpec& s){
 const bool piston=s.shape==9;
 V dims(s.width,s.height,s.length);
 if(s.shape==0||s.shape==3||s.shape==7||piston)dims.setY(dims.x());
 if(s.shape==4)dims=V(s.width+s.length*.5f,s.width,s.width+s.length*.5f);
 V lo=-dims*.5f,hi=-lo;
 vector<float> ticks[3];
 auto faces=[&](V a,V b){
  for(int i=0;i<3;i++){ticks[i].push_back(a[i]);ticks[i].push_back(b[i]);}
 };
 faces(lo,hi);faces(lo+ONE*float(s.wall),hi-ONE*float(s.wall));
 auto size=[](const ForgeOp& op){
  V dim;dim[(op.axis+1)%3]=op.width;dim[(op.axis+2)%3]=op.shape?op.height:op.width;dim[op.axis]=op.length;
  return dim;
 };
 for(auto& op:s.ops){
  V c(op.x,op.y,op.z),d=size(op)*.5f;
  faces(c-d,c+d);
  if(!op.subtract){lo.setMin(c-d);hi.setMax(c+d);}
 }
 const float r=s.width*.5f,l=s.length*.5f,w=s.wall;
 float pin=s.pin?s.pin*.5f:min(roundf(s.width*.256f)*.5f,l*.45f);
 float crown=s.cavity?s.length-s.cavity:min(l*.65f,2*w),ring=s.groove?float(s.groove):min(.4f*w,r*.15f);
 if(piston){
  ticks[2].insert(ticks[2].end(),{l-crown,.62f*l,.72f*l,-.25f*l-pin,-.25f*l+pin});
  ticks[1].insert(ticks[1].end(),{-pin,pin});
 }
 if(s.shape==6){
  float t=min(w,2*l/(s.count*1.5f));
  for(int i=0;i<s.count;i++){
   float z=-l+(2*l-t)*i/(s.count-1);
   ticks[2].insert(ticks[2].end(),{z,z+t});
  }
 }
 int n[3];
 for(int i=0;i<3;i++){
  auto& v=ticks[i];
  int steps=s.grid?clamp(int(ceilf((hi[i]-lo[i])/s.grid)),8,48):piston?40:24;
  for(int k=1;k<steps;k++)v.push_back(lo[i]+(hi[i]-lo[i])*k/steps);
  erase_if(v,[&](float x){return x<lo[i]||x>hi[i];});
  sort(v.begin(),v.end());
  v.erase(unique(v.begin(),v.end(),[](float a,float b){return abs(a-b)<.0001f;}),v.end());
  n[i]=int(v.size())-1;
  for(int k=0;k<n[i];k++)out.g.stepMm=max(out.g.stepMm,v[k+1]-v[k]);
 }
 auto inside=[&](V p){
  V gap=p.absolute()-dims*.5f;
  if(gap[gap.maxAxis()]>0)return false;
  float x=p.x(),y=p.y(),z=p.z(),rho=hypotf(x,y),h=s.height*.5f;
  if(s.shape==9){
   float outside=r-((z>.62f*l&&z<.72f*l)?ring:0);
   return rho<=outside&&(z>l-crown||rho>=r-w)&&hypotf(y,z+.25f*l)>=pin;
  }
  if(s.shape==1)return !s.hollow||abs(x)>=r-w||abs(y)>=h-w;
  if(s.shape==2)return x<=w-r||y<=w-h;
  if(s.shape==5)return rho>=min(h,r)-w;
  if(s.shape==6){
   if(y<w-h)return true;
   float t=min(w,2*l/(s.count*1.5f)),pitch=(2*l-t)/(s.count-1);
   return abs(remainderf(z+l-t*.5f,pitch))<=t*.5f;
  }
  if(s.shape==4){
   float bend=r+l;
   x+=dims.x()*.5f;z+=dims.z()*.5f;
   rho=hypotf(hypotf(x,z)-bend,y);
  }
  float outer=s.shape==7?r*(.75f-.25f*z/l):s.shape==3&&abs(z)<.66f*l?.62f*r:r;
  float inner=s.shape==3?.62f*r-w:outer-w;
  return rho<=outer&&(!s.hollow||rho>=inner);
 };
 vector<unsigned char> cells(n[0]*n[1]*n[2]);
 auto index=[&](int x,int y,int z){return (z*n[1]+y)*n[0]+x;};
 auto at=[&](int x,int y,int z){return V(ticks[0][x],ticks[1][y],ticks[2][z]);};
 int occupied=0,seed=0;
 for(int z=0;z<n[2];z++)for(int y=0;y<n[1];y++)for(int x=0;x<n[0];x++){
  V p=(at(x,y,z)+at(x+1,y+1,z+1))*.5f;
  bool solid=inside(p);
  for(auto& op:s.ops){
   V d=(p-V(op.x,op.y,op.z)).absolute(),half=size(op)*.5f;
   int u=(op.axis+1)%3,v=(op.axis+2)%3;
   if(d[op.axis]<=half[op.axis]&&(op.shape?(d[u]<=half[u]&&d[v]<=half[v]):d[u]*d[u]+d[v]*d[v]<=half[u]*half[u]))solid=!op.subtract;
  }
  if(solid){cells[seed=index(x,y,z)]=1;++occupied;}
 }
 if(!occupied)return false;
 vector<int> queue{seed};cells[seed]=2;
 for(size_t j=0;j<queue.size();j++){
  int i=queue[j],stride=1;
  for(int axis=0;axis<3;axis++){
   int c=i/stride%n[axis];
   for(int step:{-1,1})if(c+step>=0&&c+step<n[axis]&&cells[i+step*stride]==1){
    cells[i+step*stride]=2;queue.push_back(i+step*stride);
   }
   stride*=n[axis];
  }
 }
 if(int(queue.size())!=occupied)return false;
 for(int z=0;z<n[2];z++)for(int y=0;y<n[1];y++)for(int x=0;x<n[0];x++){
  if(!cells[index(x,y,z)])continue;
  int u=x+1,v=y+1,q=z+1;
  while(u<n[0]&&cells[index(u,y,z)])++u;
  auto full=[&](int j,int k){for(int i=x;i<u;i++)if(!cells[index(i,j,k)])return false;return true;};
  while(v<n[1]&&full(v,z))++v;
  while(q<n[2]){
   bool ok=true;for(int j=y;j<v;j++)if(!full(j,q)){ok=false;break;}
   if(!ok)break;
   ++q;
  }
  for(int k=z;k<q;k++)for(int j=y;j<v;j++)for(int i=x;i<u;i++)cells[index(i,j,k)]=0;
  V a=at(x,y,z),b=at(u,v,q);out.box((a+b)*.0005f,(b-a)*.001f);
  if(out.g.hulls.size()>768)return false;
 }
 if(piston)out.g.mounts={V(-r,0,-.25f*l)*.001f,V(r,0,-.25f*l)*.001f,Z*(l*.001f)};
 return true;
}
}
