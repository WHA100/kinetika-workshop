void Editor::forgeView(UI& u,float x,float y,float width,float height){
 auto& f=forge;auto& p=f.sample;
 u.rect(x,y,width,height,bg,10);u.stroke(x,y,width,height,lineC,10);
 const float cx=x+width*.5f,cy=y+height*.5f;
 if(!p.forged()){
  u.label("Нет цельной детали",cx,cy-36,21,accent,.5);
  u.label("Проверьте размеры и смещения.",cx,cy,16,ink,.5);
  u.label("Можно отменить последнюю операцию.",cx,cy+24,15,muted,.5);
  return;
 }
 if(u.hit(x+4,y+4,width-8,height-8))f.rotate=true;
 if(!IsMouseButtonDown(MOUSE_BUTTON_LEFT))f.rotate=false;
 if(f.rotate){
  auto d=GetMouseDelta();f.angle+=d.x*.011f;f.tilt=clamp(f.tilt+d.y*.009f,-1.45f,1.45f);
 }
 if(u.hover(x,y,width,height))f.zoom=clamp(f.zoom*powf(1.09f,GetMouseWheelMove()),.55f,3.8f);
 V right(cosf(f.angle),0,-sinf(f.angle));
 V view(sinf(f.angle)*cosf(f.tilt),sinf(f.tilt),cosf(f.angle)*cosf(f.tilt));
 V up=view.cross(right);
 bool group=!f.editId&&p.forge.pattern.count;
 auto row=group?Forge::layout(plan,selection,p):Forge::Row{};
 V center=group?(row.lo+row.hi)*.5f:O;
 if(!group)row.centers.push_back(O);
 float span=max(.001f,group?(row.hi-row.lo).length():p.size().length());
 float scale=min(width-54,height-70)*f.zoom/span;
 auto project=[&](V point)->Vector2{return {cx+scale*right.dot(point),cy-scale*up.dot(point)};};
 V target3=(right*(u.w*.5f-cx)+up*(cy-u.h*.5f))/scale;
 Camera3D cam={rv(target3+view*max(12.f,span*1.5f)),rv(target3),rv(up),u.h/scale,CAMERA_ORTHOGRAPHIC};
 BeginScissorMode((x+3)*u.unit,(y+3)*u.unit,(width-6)*u.unit,(height-6)*u.unit);
 ClearBackground(rgb(0x101821));
 const float spacing=span*.09f;
 const V ground=Y*(group?row.lo.y()-center.y()-spacing*.08f:-p.size().y()*.5f-spacing*.08f);
 auto line=[&](V a,V b,Color c){auto l=project(a),r=project(b);u.ln(l.x,l.y,r.x,r.y,c);};
 for(int i=-12;i<=12;++i){
  auto color=i==0?rgb(0x304559):rgb(0x1d2b37);
  line(ground+(X*i-Z*12)*spacing,ground+(X*i+Z*12)*spacing,color);
  line(ground+(Z*i-X*12)*spacing,ground+(Z*i+X*12)*spacing,color);
 }
 if(group){
  for(auto& part:plan.parts){
   auto half=part.size()*.5f;
   auto corner=[&](int i){return part.p-center+quatRotate(part.q,V(i&1?half.x():-half.x(),i&2?half.y():-half.y(),i&4?half.z():-half.z()));};
   for(int i=0;i<8;i++)for(int j:{1,2,4})if(!(i&j))line(corner(i),corner(i|j),part.id==row.anchor?accent:rgb(0x465f76));
  }
  for(auto& pos:row.centers)line(row.origin-center,pos-center,row.ready()?rgb(0x5ba097):accent);
  auto pt=project(row.origin-center);
  u.dot(pt.x,pt.y,5,accent);u.dot(pt.x,pt.y,2,bg);
 }
 const auto& mesh=p.forgeGeometry->triangles;
 BeginMode3D(cam);
 V light=(view*.35f+Y*.8f-right*.5f).normalized();
 const Color finishes[]={WHITE,rgb(0x9ab8cd),rgb(0xc9d2dc),rgb(0xe69757),rgb(0x6dccd9)};
 for(auto& pos:row.centers){
 V offset=pos-center;
 for(size_t i=0;i+2<mesh.size();i+=3){
  V a=quatRotate(row.rotation,mesh[i])+offset,b=quatRotate(row.rotation,mesh[i+1])+offset,c=quatRotate(row.rotation,mesh[i+2])+offset;
  V n=(b-a).cross(c-a);
  if(n.length2()<1.e-24f)continue;
  n.normalize();
  if(!f.wire){
   if(n.dot(view)<=0)continue;
   float intensity=clamp(-.36f+.45f*n.dot(light)+.13f*n.dot(view),-.66f,.22f);
   auto tint=finishes[f.spec.material];
   if(f.spec.shape==8&&mesh[i].y()>p.size().y()*.23f)tint=rgb(0xff834a);
   if(group)tint=row.ready()?rgb(0x50e1ce):rgb(0xff7059);
   DrawTriangle3D(rv(a),rv(b),rv(c),ColorBrightness(tint,intensity));
  }else{
   Color c1=n.dot(view)>0?rgb(0x8dd3f2):rgb(0x455e74);
   DrawLine3D(rv(a),rv(b),c1);DrawLine3D(rv(b),rv(c),c1);DrawLine3D(rv(c),rv(a),c1);
  }
 }
 }
 EndMode3D();
 for(auto& pos:row.centers){
 if(f.nodes)for(auto v:Forge::nodes(p)){
  auto pt=project(quatRotate(row.rotation,v)+pos-center);
  u.dot(pt.x,pt.y,3.6f,bg);u.dot(pt.x,pt.y,2.4f,accent);
 }
 if(f.mounts)for(auto v:Forge::mounts(p)){
  auto pt=project(quatRotate(row.rotation,v)+pos-center);
  u.dot(pt.x,pt.y,7.3f,bg);u.dot(pt.x,pt.y,5.7f,lime);u.dot(pt.x,pt.y,3.f,bg);
 }
 if(group){
  auto pt=project(pos-center);
  u.dot(pt.x,pt.y,4,bg);u.dot(pt.x,pt.y,2,lime);
 }
 }
 EndScissorMode();
 if(group)u.label(row.ready()?"Контур — сборка   /   точка — опора":"Проверьте расстановку",x+12,y+11,14,row.ready()?muted:accent,0,width-24);
 const Color colors[]={rgb(0xff9473),lime,rgb(0x7bc7ff)};
 for(int a=0;a<3;++a){
  V axis=btMatrix3x3(row.rotation).getColumn(a);
  float tx=x+46+26*right.dot(axis),ty=y+height-45-26*up.dot(axis);
  u.ln(x+46,y+height-45,tx,ty,colors[a],1.6f);
  u.dot(tx,ty,9,bg);u.label(Str(1,"XYZ"[a]),tx,ty-7,13,colors[a],.5f);
 }
 if(u.button(x+width-111,y+height-39,100,29,"Сброс вида",false,13)){
  f.zoom=1;f.tilt=.4f;f.angle=.68f;f.rotate=false;
 }
}
