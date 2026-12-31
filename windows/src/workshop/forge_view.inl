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
 float scale=min(width-54,height-70)*f.zoom/max(.001f,p.size().length());
 auto project=[&](V point)->Vector2{return {cx+scale*right.dot(point),cy-scale*up.dot(point)};};
 V target3=(right*(u.w*.5f-cx)+up*(cy-u.h*.5f))/scale;
 Camera3D cam={rv(target3+view*12),rv(target3),rv(up),u.h/scale,CAMERA_ORTHOGRAPHIC};
 BeginScissorMode((x+3)*u.unit,(y+3)*u.unit,(width-6)*u.unit,(height-6)*u.unit);
 ClearBackground(rgb(0x101821));
 const float spacing=p.size().length()*.09f;
 const V ground=-Y*(p.size().y()*.5f+spacing*.08f);
 auto line=[&](V a,V b,Color c){auto l=project(a),r=project(b);u.ln(l.x,l.y,r.x,r.y,c);};
 for(int i=-12;i<=12;++i){
  auto color=i==0?rgb(0x304559):rgb(0x1d2b37);
  line(ground+(X*i-Z*12)*spacing,ground+(X*i+Z*12)*spacing,color);
  line(ground+(Z*i-X*12)*spacing,ground+(Z*i+X*12)*spacing,color);
 }
 const auto& mesh=p.forgeGeometry->triangles;
 BeginMode3D(cam);
 V light=(view*.35f+Y*.8f-right*.5f).normalized();
 const Color finishes[]={WHITE,rgb(0x9ab8cd),rgb(0xc9d2dc),rgb(0xe69757),rgb(0x6dccd9)};
 for(size_t i=0;i+2<mesh.size();i+=3){
  V a=mesh[i],b=mesh[i+1],c=mesh[i+2];
  V n=(b-a).cross(c-a);
  if(n.length2()<1.e-24f)continue;
  n.normalize();
  if(!f.wire){
   if(n.dot(view)<=0)continue;
   float intensity=clamp(-.36f+.45f*n.dot(light)+.13f*n.dot(view),-.66f,.22f);
   auto tint=finishes[f.spec.material];
   if(f.spec.shape==8&&a.y()>p.size().y()*.23f)tint=rgb(0xff834a);
   DrawTriangle3D(rv(a),rv(b),rv(c),ColorBrightness(tint,intensity));
  }else{
   Color c1=n.dot(view)>0?rgb(0x8dd3f2):rgb(0x455e74);
   DrawLine3D(rv(a),rv(b),c1);DrawLine3D(rv(b),rv(c),c1);DrawLine3D(rv(c),rv(a),c1);
  }
 }
 EndMode3D();
 if(f.nodes)for(auto v:Forge::nodes(p)){
  auto pt=project(v);
  u.dot(pt.x,pt.y,3.6f,bg);u.dot(pt.x,pt.y,2.4f,accent);
 }
 if(f.mounts)for(auto v:Forge::mounts(p)){
  auto pt=project(v);
  u.dot(pt.x,pt.y,7.3f,bg);u.dot(pt.x,pt.y,5.7f,lime);u.dot(pt.x,pt.y,3.f,bg);
 }
 EndScissorMode();
 const Color colors[]={rgb(0xff9473),lime,rgb(0x7bc7ff)};
 for(int a=0;a<3;++a){
  float tx=x+46+26*right[a],ty=y+height-45-26*up[a];
  u.ln(x+46,y+height-45,tx,ty,colors[a],1.6f);
  u.dot(tx,ty,9,bg);u.label(Str(1,"XYZ"[a]),tx,ty-7,13,colors[a],.5f);
 }
 if(u.button(x+width-111,y+height-39,100,29,"Сброс вида",false,13)){
  f.zoom=1;f.tilt=.4f;f.angle=.68f;f.rotate=false;
 }
}
