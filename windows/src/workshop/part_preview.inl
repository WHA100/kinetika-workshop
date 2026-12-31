float Editor::dragPreviewValue(UI& u,int field,float x,float y,float width,float value,float step){
 if(!IsMouseButtonDown(MOUSE_BUTTON_LEFT))previewDragField=-1;
 if(u.hit(x,y,width,30)){
  previewDragField=field;
  previewDragStart=u.mx;
  previewDragValue=value;
 }
 if(previewDragField==field&&IsMouseButtonDown(MOUSE_BUTTON_LEFT))
  return previewDragValue+roundf((u.mx-previewDragStart)/5.f)*step;
 return value;
}

void Editor::partPreview(UI& u,float x,float y,float width,float height,
                         Part& part,const vector<PartBox>& draft,int selected,
                         const vector<PartBox>* mirrorPreview){
 const auto& shown=mirrorPreview?*mirrorPreview:draft;
 const bool copying=mirrorPreview&&shown.size()>draft.size();
 const Color balanceColor=rgb(0x60f1df);
 u.rect(x,y,width,height,bg,9);
 u.stroke(x,y,width,height,lineC,9);
 const bool editing=&draft==&compositeDraft&&selected>=0&&selected<int(draft.size());
 const bool held=IsMouseButtonDown(MOUSE_BUTTON_LEFT);
 if(!held||u.click){
  handles.release();previewRotating=false;
 }
 if(editing){
  u.label("Блок №"+num(selected+1),x+14,y+16,16,ink);
  if(u.button(x+111,y+9,125,30,"Центр масс",showMassCenter,14))showMassCenter=!showMassCenter;
  if(u.button(x+width-192,y+9,86,30,"Размер",!handles.move,14))handles.move=false;
  if(u.button(x+width-100,y+9,88,30,"Сдвиг",handles.move,14))handles.move=true;
 }else{
  u.label("Предпросмотр",x+12,y+10,15,ink);
  if(u.hit(x,y,width,height))previewRotating=true;
 }
 if(previewRotating&&held){
  auto delta=GetMouseDelta();
  previewAngle+=delta.x*.012f;
  previewTilt=clamp(previewTilt+delta.y*.008f,-1.2f,1.2f);
 }
 struct Face { Vector2 points[3]; float depth; Color color; };
 vector<Face> faces;
 V center(0,0,0);
 float radius=part.size().length()*.5f;
 if(!shown.empty()){
  V lo=shown.front().center-shown.front().size*.5f;
  V hi=shown.front().center+shown.front().size*.5f;
  for(const auto& block:shown){
   lo.setMin(block.center-block.size*.5f);
   hi.setMax(block.center+block.size*.5f);
  }
  center=(lo+hi)*.5f;
  radius=(hi-lo).length()*.5f;
 }
 V right(cosf(previewAngle),0,-sinf(previewAngle));
 V view(sinf(previewAngle)*cosf(previewTilt),sinf(previewTilt),cosf(previewAngle)*cosf(previewTilt));
 V up=view.cross(right);
 float scale=editing?min(width-88,height-170)*.5f/max(.01f,radius):
                     min(width-24,height-58)*.5f/max(.01f,radius);
 const float cx=x+width*.5f,cy=y+height*.5f+(editing?-3:3);
 int hotAxis=-1,hovered=-1;
 Vector2 pivot{};
 auto project=[&](V p)->Vector2{
  return {cx+(p-center).dot(right)*scale,cy-(p-center).dot(up)*scale};
 };
 Vector2 marker{};
 bool mark=false;
 if(editing){
  if(handles.block!=selected||handles.initial.size()!=draft.size())handles.release();
  if(handles.axis>=0){
   center=handles.center;scale=handles.scale;
   handles.update(compositeDraft,u.mx,u.my);
  }
  // The camera stays fixed during a drag while setBoxes recenters each frame.
  // The footer and the marker both use this frame's geometry.
  mark=part.setBoxes(shown)&&showMassCenter;
  if(mark)marker=project(CompositeTools::draftMassCenter(shown,part));
  if(!mirrorPreview){
   Vector2 directions[3]{};
   auto positionHandles=[&](){
    const auto& box=draft[selected];
    pivot=project(box.center);
    for(int a=0;a<3;++a){
     int sign=handles.move?1:PreviewHandles::freeEnd(draft,selected,a);
     Vector2 d={right[a]*sign,-up[a]*sign};
     directions[a]=d;
     float length=hypotf(d.x,d.y);
     // When looking straight along an axis use a short diagonal slider.
     if(length<.18f){
      d={-.72f,.72f};directions[a]=d;length=1.f;
     }
     float distance=max(46.f,box.size[a]*.5f*scale*length+23.f);
     Vector2 tip{};
     const float ideal=distance;
     for(int attempt=0;attempt<6;++attempt){
      tip={clamp(pivot.x+d.x*distance/length,x+16,x+width-16),
           clamp(pivot.y+d.y*distance/length,y+60,y+height-65)};
      bool overlaps=mark&&hypotf(tip.x-marker.x,tip.y-marker.y)<30;
      for(int b=0;b<a;++b)if(hypotf(tip.x-handles.tips[b].x,tip.y-handles.tips[b].y)<30)overlaps=true;
      if(!overlaps)break;
      distance=max(40.f,ideal+(attempt%2?-1:1)*(1+attempt/2)*34.f);
     }
     handles.tips[a]=tip;
    }
   };
   positionHandles();
   if(u.hover(x+2,y+44,width-4,height-91)&&handles.axis<0&&!previewRotating){
    for(int a=0;a<3;++a)
     if(hypotf(u.mx-handles.tips[a].x,u.my-handles.tips[a].y)<=16)hotAxis=a;
    auto cursor=center+right*((u.mx-cx)/scale)-up*((u.my-cy)/scale);
    hovered=PreviewHandles::pick(draft,cursor,view);
    u.hot=true;
    if(u.click){
     if(hotAxis>=0){
      handles.axis=hotAxis;handles.block=selected;
      handles.direction=directions[hotAxis];
      handles.start={u.mx,u.my};handles.scale=scale;handles.center=center;
      handles.initial=draft;
     }else if(hovered>=0){
      compositeSelection=selected=hovered;
      positionHandles();
     }else previewRotating=true;
    }
   }
  }
  BeginScissorMode(int((x+1)*u.unit),int((y+44)*u.unit),int((width-2)*u.unit),int((height-91)*u.unit));
 }
 auto addMesh=[&](const vector<Vertex>& mesh,V offset,Color tint){
  for(size_t index=0;index+2<mesh.size();index+=3){
   V normal(mesh[index].n[0],mesh[index].n[1],mesh[index].n[2]);
   if(normal.dot(view)<=0)continue;
   Face face{};
   face.color=ColorBrightness(tint,-.28f+.24f*normal.dot(view)+.15f*normal.y());
   for(int corner=0;corner<3;++corner){
    const auto& point=mesh[index+corner].p;
    V p=V(point[0],point[1],point[2])+offset-center;
    face.points[corner]={(cx+p.dot(right)*scale)*u.unit,
                        (cy-p.dot(up)*scale)*u.unit};
    face.depth+=p.dot(view);
   }
   faces.push_back(face);
  }
 };
 if(!shown.empty()){
  for(size_t index=0;index<shown.size();++index)
   addMesh(rectangularMesh(shown[index].size),shown[index].center,
           mirrorPreview&&(!copying||index==draft.size())?rgb(0x64cadf):
           int(index)==selected?accent:int(index)==hovered?rgb(0x96bad9):rgb(0x708ba5));
 }else{
  const Color materials[]={rgb(0x8c9aaa),rgb(0xb9cfd9),rgb(0x46525b),rgb(0x70cbd9)};
  Color tint=materials[clamp(part.materialKind(),1,4)-1];
  if(part.k==GeneratedTube){
   for(const auto& wall:Procedural::tubeWalls(part))addMesh(rectangularMesh(wall.size),wall.center,tint);
  }else if(generatedSection(part.k)){
   addMesh(extrudedSectionMesh(part.k,part.size()),center,tint);
  }else addMesh(rectangularMesh(part.size()),center,tint);
 }
 stable_sort(faces.begin(),faces.end(),[](const Face& a,const Face& b){return a.depth<b.depth;});
 for(const auto& face:faces)DrawTriangle(face.points[0],face.points[1],face.points[2],face.color);
 if(editing){
  const Color colors[]={rgb(0xff9a81),rgb(0x86e5aa),rgb(0x80caff)};
  const int active=handles.axis>=0?handles.axis:hotAxis;
  if(!mirrorPreview){
   for(int a=0;a<3;++a){
    Vector2 p=handles.tips[a];
    u.ln(pivot.x,pivot.y,p.x,p.y,bg,4);
    u.ln(pivot.x,pivot.y,p.x,p.y,colors[a],a==active?3:1.6f);
   }
   u.dot(pivot.x,pivot.y,5,bg);u.dot(pivot.x,pivot.y,3,ink);
   for(int a=0;a<3;++a){
    Vector2 p=handles.tips[a];
    float r=active==a?15:13;
    u.dot(p.x,p.y,r+2,bg);u.dot(p.x,p.y,r,active==a?ink:colors[a]);
    u.label(Str(1,"XYZ"[a]),p.x,p.y-8,16,bg,.5f);
   }
  }
  Str balance;
  if(showMassCenter){
   if(mark){
    u.dot(marker.x,marker.y,11,bg);
    u.dot(marker.x,marker.y,9,balanceColor);
    u.dot(marker.x,marker.y,6,bg);
    u.dot(marker.x,marker.y,3,balanceColor);
    balance="От центра габаритов, мм";
    for(int axis=0;axis<3;++axis){
     float mm=part.boxCenter[axis]*1000.f;
     balance+="    "+Str(1,"XYZ"[axis])+" "+str(abs(mm)<.05f?0.f:mm,1);
    }
   }else balance="Для расчёта соедините блоки без пересечений";
  }
  EndScissorMode();
  Str message="Клик по блоку — выбор   /   Фон — вращение";
  if(mirrorPreview)message=copying?"Голубой блок — будущая копия":"Предпросмотр отражённой формы";
  else if(active>=0){
   auto& b=draft[selected];
   message=(handles.move?Str("Сдвиг "):Str("Размер "))+Str(1,"XYZ"[active])+"   "+
           str((handles.move?b.center:b.size)[active]*100.f,1)+" см";
   if(handles.blocked)message+="   /   Нарушен стык";
   else if(handles.snapped)message+="   /   По грани";
  }
  u.label(message,cx,y+height-43,14,handles.blocked?accent:ink,.5f,width-16);
  if(showMassCenter)u.label(balance,cx,y+height-23,14,balanceColor,.5f,width-16);
  else if(mirrorPreview)u.label("Щёлкните по оси, чтобы применить",cx,y+height-22,13,muted,.5f);
  else u.label(handles.move?"Тяните X, Y, Z   /   Шаг 5 мм и привязка к граням":
                       "Тяните X, Y, Z   /   Размер с шагом 1 см",
          cx,y+height-22,13,muted,.5f,width-16);
 }else u.label("Модель и числа можно тянуть",cx,y+height-21,12,muted,.5,width-12);
}
