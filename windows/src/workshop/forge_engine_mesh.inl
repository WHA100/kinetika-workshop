// Crankshaft along Z. Each barrel, head, plug and runner belongs to its bank.
inline void buildEngine(Builder& b,const ForgeSpec& s){
 const int rows=s.layout?(s.cylinders+1)/2:s.cylinders;
 const float d=s.bore*.001f,h=s.stroke*.001f,pitch=1.27f*d;
 const float l=pitch*rows+.055f,w=1.42f*d+.048f,a=.84f*h+.04f;
 b.box(O,V(w,a,l));
 b.box(-Y*(a*.62f),V(.83f*w,.24f*a,l*.85f));
 b.cylinder(-Z*(l*.5f+.026f),.63f*w,.052f);
 b.cylinder(Z*(l*.5f+.015f),.47f*w,.03f);
 float reach=h+.80f*d;
 for(int i=0;i<s.cylinders;++i){
  float side=i%2?1.f:-1.f;
  Q rot(Z,side*(s.layout==1?.66f:s.layout==2?PI*.5f:0.f));
  float z=((s.layout?i/2:i)-.5f*(rows-1))*pitch;
  if(s.layout)z+=side*.075f*d;
  V dir=quatRotate(rot,Y),tangent=quatRotate(rot,X);
  V base=Z*z+dir*(s.layout==2?.39f*w:.37f*a);
  auto axis=rot*Q(X,-PI*.5f);
  b.cylinder(base+dir*(.5f*reach),.57f*d,reach,axis);
  auto cap=base+dir*reach;
  b.box(cap,V(d*1.12f,d*.26f,d*1.10f),rot);
  b.cylinder(cap+dir*(d*.24f),.17f*d,d*.27f,axis,10);
  b.cylinder(cap-dir*(.36f*d)-tangent*(side*.75f*d),.16f*d,.55f*d,rot*Q(Y,PI*.5f),10);
 }
 if(s.boost>0){
  float r=.36f*w*(1+s.boost*.001f);
  for(int side:{-1,1}){
   V hub=X*(side*(w*.5f+r*.86f))+Z*(-.35f*l);
   b.cylinder(hub,r,.64f*w);
   b.cylinder(hub-Z*(.43f*w),.54f*r,.24f*w);
  }
 }
}
