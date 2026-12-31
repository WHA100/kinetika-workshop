#version 330
in vec3 vertexPosition;
in vec3 vertexNormal;
in vec4 vertexColor;
uniform mat4 mvp;
uniform mat4 matModel;
uniform mat4 matNormal;
uniform mat4 lightVP;
uniform int mode;
uniform float timeOfRun;
uniform int gridType;
uniform vec3 dimensions;
uniform vec3 delta[90];
out vec3 P;
out vec3 N;
out vec4 C;
out vec4 L;
out float crush;
out vec3 materialPos;

// The same interpolation is used in the sun pass and the camera pass.
// delta is the local offset in original mesh units, including part scaling.
void deform(inout vec3 p,inout vec3 normal){
 vec3 uv;
 int row,layer,first,next;
 vec3 param;
 if(gridType==2){
  vec3 r=p/dimensions;
  float radius=length(r.yz);
  float angle=radius<1.e-6?0.:atan(-r.z,-r.y);
  uv=vec3(clamp(2.*r.x+1.,0.,1.9999),clamp((radius-.09)/.205,0.,1.9999),mod(angle*1.59154943+10.,10.));
  row=3;layer=9;
  param=vec3(2.,0.,0.);
 }else{
  param=vec3(4.,2.,5.);
  uv=clamp((p/dimensions+.5)*param,vec3(0.),param-.0001);
  row=5;layer=15;
 }
 ivec3 cell=ivec3(uv);
 first=cell.x+row*cell.y+layer*cell.z;
 next=first+layer;
 if(next>=90)next-=90;
 vec3 a=delta[first],b=delta[first+1],c=delta[first+row],d=delta[first+row+1];
 vec3 e=delta[next],f=delta[next+1],g=delta[next+row],h=delta[next+row+1];
 vec3 t=fract(uv);
 vec3 ac=mix(a,b,t.x),cd=mix(c,d,t.x),ef=mix(e,f,t.x),gh=mix(g,h,t.x);
 vec3 lo=mix(ac,cd,t.y),hi=mix(ef,gh,t.y);
 vec3 dx=mix(mix(b-a,d-c,t.y),mix(f-e,h-g,t.y),t.z);
 vec3 dy=mix(cd-ac,gh-ef,t.z);
 vec3 dz=hi-lo;
 if(gridType==2){
  vec2 v=p.yz/dimensions.yz;
  float r=max(length(v),.09);
  vec2 u=v/r;
  vec3 dr=dy*4.87805,da=dz*(1.59154943/r);
  dy=dr*u.x-da*u.y;
  dz=dr*u.y+da*u.x;
  param.yz=vec2(1.);
 }
 vec3 x=vec3(1.,0.,0.)+dx*(param.x/dimensions.x);
 vec3 y=vec3(0.,1.,0.)+dy*(param.y/dimensions.y);
 vec3 z=vec3(0.,0.,1.)+dz*(param.z/dimensions.z);
 if(gridType==1){
  float shortfall=1.-min(length(x),min(length(y),length(z)));
  float shear=max(abs(dot(x,y)),max(abs(dot(y,z)),abs(dot(x,z))));
  crush=smoothstep(.115,.68,max(shortfall,shear*.64));
 }
 vec3 n=mat3(cross(y,z),cross(z,x),cross(x,y))*normal;
 if(dot(n,n)>.000001)normal=n;
 p+=mix(lo,hi,t.z);
}
void main(){
 vec3 p=vertexPosition,n=vertexNormal;crush=0.;materialPos=p;
 if(gridType>0)deform(p,n);
 if(mode==7){
  vec3 q=(matModel*vec4(p,1.)).xyz;
  float a=.72*q.x+.43*q.z+1.3*timeOfRun,b=.34*q.z-.87*timeOfRun;
  p.y+=.075*sin(a)+.042*sin(b);
  n=normalize(vec3(-.054*cos(a),1.,-.03225*cos(a)-.01428*cos(b)));
 }
 vec4 world=matModel*vec4(p,1.);
 P=world.xyz;N=mode==7?n:normalize(mat3(matNormal)*n);
 C=vertexColor;L=lightVP*world;
 gl_Position=mvp*vec4(p,1.);
 if(mode==3)gl_Position.z=gl_Position.w;
}
