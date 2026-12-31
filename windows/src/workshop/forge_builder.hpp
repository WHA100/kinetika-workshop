#pragma once
namespace Forge {
// Each convex cell has two matching convex end contours. Its tetrahedra
// integrate volume, centroid and second moments of the actual mesh.
struct Builder {
 Geometry g;
 V lo=ONE*100,hi=-lo;
 double volume=0,first[3]{},second[3]{};
 void cell(const vector<V>& a,const vector<V>& b){
  int n=int(a.size());auto& points=g.hulls.emplace_back(a);
  points.insert(points.end(),b.begin(),b.end());
  V center=O;
  for(V p:points){lo.setMin(p);hi.setMax(p);center+=p;}
  center/=float(2*n);
  auto tri=[&](V x,V y,V z){
   V normal=(y-x).cross(z-x);
   float signedVolume=(x-center).dot(normal);
   if(signedVolume<0)swap(y,z);
   if(normal.length2()<1.e-24f)return;
   g.triangles.insert(g.triangles.end(),{x,y,z});
   g.area+=normal.length()*.5f;
   double v=abs(signedVolume)/6.;
   volume+=v;
   for(int i=0;i<3;i++){
    double sum=0,sq=0;
    for(double d:{x[i],y[i],z[i],center[i]}){sum+=d;sq+=d*d;}
    first[i]+=v*sum*.25;second[i]+=v*(sum*sum+sq)*.05;
   }
  };
  for(int i=1;i<n-1;i++){tri(a[0],a[i],a[i+1]);tri(b[0],b[i],b[i+1]);}
  for(int i=0;i<n;i++){
   int j=(i+1)%n;tri(a[i],a[j],b[j]);tri(b[j],b[i],a[i]);
  }
 }
 void box(V center,V size,Q rotation=Q::getIdentity()){
  vector<V> a,b;
  for(V xy:{-X-Y,X-Y,X+Y,-X+Y}){
   a.push_back(center+quatRotate(rotation,(xy-Z)*size*.5f));
   b.push_back(center+quatRotate(rotation,(xy+Z)*size*.5f));
  }
  cell(a,b);
 }
 void cylinder(V center,float radius,float length,Q rotation=Q::getIdentity(),int sides=16){
  vector<V> a,b;
  for(int i=0;i<sides;i++){
   float t=i*2.f*PI/sides;
   V xy=V(cosf(t),sinf(t),0)*radius;
   a.push_back(center+quatRotate(rotation,xy-Z*(.5f*length)));
   b.push_back(center+quatRotate(rotation,xy+Z*(.5f*length)));
  }
  cell(a,b);
 }
 void tube(T start,T finish,float r0,float r1,float wall,int sides=24){
  auto ring=[&](T t,float r,int i){
   float angle=(i%sides)*2.f*PI/sides;
   return t*V(cosf(angle)*r,sinf(angle)*r,0);
  };
  vector<V>a,b;
  for(int i=0;i<sides;i++){
   if(wall>0){
    cell({ring(start,r0,i),ring(start,r0,i+1),ring(start,r0-wall,i+1),ring(start,r0-wall,i)},
         {ring(finish,r1,i),ring(finish,r1,i+1),ring(finish,r1-wall,i+1),ring(finish,r1-wall,i)});
   }else{a.push_back(ring(start,r0,i));b.push_back(ring(finish,r1,i));}
  }
  if(!wall)cell(a,b);
 }
 void finish(const ForgeSpec& s){
  V mid=(lo+hi)*.5f;
  g.bounds=hi-lo;g.volume=float(volume);
  g.kg=s.shape==8?engine(s).mass:g.volume*materialDensity(s.material);
  for(int i=0;i<3;i++){
   double c=first[i]/volume;
   g.center[i]=float(c)-mid[i];g.variance[i]=float(max(0.,second[i]/volume-c*c));
  }
  for(auto& face:g.triangles)face-=mid;
  for(auto& mount:g.mounts)mount-=mid;
  for(auto& hull:g.hulls)for(auto& x:hull)x-=mid;
  // Deterministic interior sampling. Farther samples fill the unrepresented
  // ends of thin webs and keep the nodes in solid cells, never in the bore.
  vector<V> candidates;
  for(auto& hull:g.hulls){
   V c=O;for(V x:hull)c+=x;c/=float(hull.size());candidates.push_back(c);
   int rounds=max(1,180/int(g.hulls.size()*hull.size()));
   for(int i=0;i<rounds;i++)for(size_t j=0;j<hull.size();j++){
    V edge=hull[j].lerp(hull[(j+1)%hull.size()],i%2?.5f:0.f);
    candidates.push_back(c.lerp(edge,.96f-float(i/2)*.82f/max(1,rounds/2)));
   }
  }
  vector<float> distance(candidates.size(),1.e8f);
  size_t pick=0;
  for(int i=0;i<90;i++){
   V p=candidates[pick];g.nodes.push_back(p);
   for(size_t j=0;j<candidates.size();j++){
    distance[j]=min(distance[j],(p-candidates[j]).length2());

   }
   pick=max_element(distance.begin(),distance.end())-distance.begin();
  }
  if(g.mounts.empty()){
   for(V axis:{X,-X,Y,-Y,Z,-Z}){
    V best=O;float score=-1.e6f;
    for(auto& hull:g.hulls)for(V p:hull){
     float value=p.dot(axis)-.05f*p.length();
     if(value>score){best=p;score=value;}
    }
    g.mounts.push_back(best);
   }
  }
 }
};
#include "forge_engine_mesh.inl"
inline void construct(Builder& b,const ForgeSpec& s){
 float w=s.width*.001f,h=s.height*.001f,l=s.length*.001f,t=s.wall*.001f,r=w*.5f;
 float wall=s.hollow?t:0;
 auto z=[&](float x){return pos(Z*(x*l));};
 switch(s.shape){
  case 0:b.tube(z(-.5f),z(.5f),r,r,wall);break;
  case 1:
   if(!wall)b.box(O,V(w,h,l));
   else for(int side:{-1,1}){
    b.box(Y*((h-t)*.5f*side),V(w,t,l));b.box(X*((w-t)*.5f*side),V(t,h-2*t,l));
   }
   break;
  case 2:b.box(-Y*((h-t)*.5f),V(w,t,l));b.box(-X*((w-t)*.5f)+Y*(t*.5f),V(t,h-t,l));break;
  case 3:
   b.tube(z(-.5f),z(-.33f),r,r,wall?wall+.38f*r:0);
   b.tube(z(-.33f),z(.33f),r*.62f,r*.62f,wall);
   b.tube(z(.33f),z(.5f),r,r,wall?wall+.38f*r:0);
   break;
  case 4:{
   float bend=r+l*.5f;
   auto section=[&](int i){
    float angle=i*(PI/16.f);
    return pos(V(bend*cosf(angle),0,bend*sinf(angle)),Q(Y,-angle));
   };
   for(int i=0;i<8;i++)b.tube(section(i),section(i+1),r,r,wall,16);
   b.g.mounts={section(0).getOrigin(),section(8).getOrigin()};break;
  }
  case 5:{
   // Radial cells joining a circular negative profile to all four sides.
   float radius=min(w,h)*.5f-t;
   vector<V> outer,inner;
   for(int quadrant=0;quadrant<4;quadrant++){
    float a=atan2f(h,w);
    const float limits[]={a,PI-a,PI+a,2*PI-a,2*PI+a};
    for(int j=0;j<8;j++){
     float ang=limits[quadrant]+j*(limits[quadrant+1]-limits[quadrant])/8.f;
     V d(cosf(ang),sinf(ang),0);
     outer.push_back(d*(.5f/max(abs(d.x())/w,abs(d.y())/h)));inner.push_back(d*radius);
    }
   }
   for(int i=0;i<32;i++){
    int j=(i+1)%32;vector<V>a,bottom;
    for(V p:{outer[i],outer[j],inner[j],inner[i]}){a.push_back(p-Z*(l*.5f));bottom.push_back(p+Z*(l*.5f));}
    b.cell(a,bottom);
   }
   break;
  }
  case 6:{
   b.box(-Y*((h-t)*.5f),V(w,t,l));
   float width=min(t,l/(s.count*1.5f));
   for(int i=0;i<s.count;i++)b.box(Y*(t*.5f)+Z*((l-width)*(float(i)/(s.count-1)-.5f)),V(w,h-t,width));
   break;
  }
  case 7:b.tube(z(-.5f),z(.5f),r,r*.50f,wall);break;
  case 8:buildEngine(b,s);break;
 }
 if(s.shape==0||s.shape==3||s.shape==5||s.shape==7)b.g.mounts={-Z*(l*.5f),Z*(l*.5f)};
}
}
