void Editor::compositePanel(UI& u){
 u.lock=false;
 bool down=IsMouseButtonDown(MOUSE_BUTTON_LEFT);
 auto state=[&](){return CompositeHistory::State{compositeDraft,compositeMaterial,compositeSelection};};
 auto& history=compositeHistory;
 auto before=state();
 history.beginFrame(before,down,u.click);
 if(drawLibrary(u)){
  history.record(before,state(),down);
  return;
 }
 u.rect(0,0,u.w,u.h,rgb(0x040608,197));
 constexpr float w=1136,h=650;
 float x=(u.w-w)/2,y=(u.h-h)/2;
 u.card(x,y,w,h);
 auto button=[&](float xx,float yy,float bw,float bh,const Str& label,bool enabled=true,bool active=false,int size=15){
  if(enabled)return u.button(x+xx,y+yy,bw,bh,label,active,size);
  u.stroke(x+xx,y+yy,bw,bh,lineC,7);
  u.label(label,x+xx+bw*.5f,y+yy+(bh-size)*.46f,size,muted,.5f,bw-8);
  return false;
 };
 u.label("Своя форма",x+20,y+19,24);
 if(button(1080,15,36,36,"×",true,false,23)){menu=editComposite?0:12;return;}
 if(button(852,15,194,36,"Мои детали")){openPartLibrary();return;}
 bool cmd=IsKeyDown(KEY_LEFT_SUPER)||IsKeyDown(KEY_RIGHT_SUPER)||IsKeyDown(KEY_LEFT_CONTROL)||IsKeyDown(KEY_RIGHT_CONTROL);
 bool shift=IsKeyDown(KEY_LEFT_SHIFT)||IsKeyDown(KEY_RIGHT_SHIFT);
 bool z=cmd&&IsKeyPressed(KEY_Z);
 bool back=button(625,15,96,36,"Отмена",!history.past.empty())||(z&&!shift);
 bool forward=button(727,15,96,36,"Повтор",!history.future.empty())||(z&&shift)||(cmd&&IsKeyPressed(KEY_Y));
 if(back||forward){
  history.restore(forward,compositeDraft,compositeMaterial,compositeSelection);
  before=state();
 }
 u.label("Заготовки",x+180,y+25,15,muted);
 const char* forms[]={"Блок","Г-уголок","П-скоба"};
 for(int i=0;i<3;i++)if(button(271+i*96,15,90,36,forms[i])){
  compositeDraft=i==0?vector<PartBox>{PartBox{}}:CompositeTools::bracket(i==2);
  compositeSelection=int(compositeDraft.size())-1;
 }
 u.ln(x+20,y+64,x+w-20,y+64,lineC);
 u.label("Блок "+num(compositeSelection+1),x+20,y+80,19);
 u.label(num(compositeDraft.size())+" из "+num(Part::maxBoxes),x+328,y+83,15,muted,1);
 for(int i=0;i<int(compositeDraft.size());++i)
  if(button(20+39*i,111,34,34,num(i+1),true,compositeSelection==i))compositeSelection=i;
 int field=10;
 auto adjust=[&](float xx,float yy,const char* label,float& value,float lo,float hi,float step,int precision){
  u.label(label,x+xx,y+yy+7,15,muted,0,142);
  if(button(xx+147,yy,34,30,"−",true,false,17))value=max(lo,value-step);
  if(button(xx+275,yy,33,30,"+",true,false,17))value=min(hi,value+step);
  float left=x+xx+187,top=y+yy;
  value=clamp(dragPreviewValue(u,field++,left,top,82,value,step),lo,hi);
  u.rect(left,top,82,30,u.hover(left,top,82,30)?over:tile,7);
  u.label(str(value,precision),left+41,top+7,16,ink,.5,77);
 };
 u.label("Размеры, м",x+20,y+158,16);
 u.label("Смещение, м",x+20,y+297,16);
 const char* labels[]={"Ширина X","Высота Y","Длина Z"};
 const char* offsets[]={"По оси X","По оси Y","По оси Z"};
 for(int axis=0;axis<3;++axis){
  auto& box=compositeDraft[compositeSelection];
  float size=box.size[axis];
  adjust(20,186+axis*37,labels[axis],size,.02f,3.f,.01f,3);
  CompositeTools::resizeBlock(compositeDraft,compositeSelection,axis,size);
  adjust(20,325+axis*37,offsets[axis],box.center[axis],-6.f,6.f,.005f,3);
 }
 u.label("Добавить копию к грани",x+20,y+445,16);
 const char* faces[]={"+X","−X","+Y","−Y","+Z","−Z"};
 Str hint;
 for(int face=0;face<6;++face){
  float left=20+face*52;
  auto next=compositeDraft;
  bool fits=CompositeTools::append(next,compositeSelection,face/2,face%2?-1:1);
  if(button(left,474,47,32,faces[face],fits)){
   compositeDraft=std::move(next);
   compositeSelection=int(compositeDraft.size())-1;
  }
  if(!fits&&u.hover(x+left,y+474,47,32))
   hint=compositeDraft.size()>=Part::maxBoxes?"В детали уже 8 блоков":"Нет места у этой грани";
 }
 if(button(20,521,308,35,"Удалить блок",compositeDraft.size()>1)){
  compositeDraft.erase(compositeDraft.begin()+compositeSelection);
  compositeSelection=min(compositeSelection,int(compositeDraft.size())-1);
 }
 auto& mat=compositeMaterial;
 u.label("Материал",x+808,y+80,19);
 u.label("Для всей детали",x+1116,y+83,15,muted,1);
 const char* materials[]={"Сталь","Алюминий","Резина","Стекло"};
 for(int i=0;i<4;i++){
  auto preset=CompositeTools::materialPreset(i+1);
  if(button(808+157*(i%2),111+41*(i/2),151,34,materials[i],true,CompositeHistory::sameMaterial(mat,preset)))mat=preset;
 }
 u.label("Свойства",x+808,y+201,16);
 adjust(808,232,"Плотность, кг/м³",mat.density,100,25000,100,0);
 adjust(808,271,"Жёсткость",mat.stiffness,.02f,5.f,.05f,2);
 adjust(808,310,"Предел текучести",mat.yield,.005f,.8f,.005f,3);
 adjust(808,349,"Трение",mat.friction,.05f,2.f,.05f,2);
 adjust(808,388,"Тепло, Вт/(м·К)",mat.thermal,0,500,5,2);
 float conductivity=mat.electrical/1.e6f;
 float initial=conductivity;
 adjust(808,427,"Проводимость, МСм/м",conductivity,0,100,1,2);
 if(conductivity!=initial)mat.electrical=conductivity*1.e6f;
 vector<PartBox> mirrored;
 const bool mirrorHover=!IsMouseButtonDown(MOUSE_BUTTON_LEFT)&&!previewRotating;
 for(int row=0;row<2;++row){
  float top=478.f+row*43.f;
  u.label(row?"Отразить форму":"Зеркальная копия",x+808,y+top+8,16);
  for(int axis=0;axis<3;++axis){
   float left=956.f+axis*55.f;
   int action=row*3+axis;
   const bool hovered=u.hover(x+left,y+top,50,35);
   if(appliedMirror==action&&!hovered)appliedMirror=-1;
   auto next=compositeDraft;
   Str reason;
   bool fits=CompositeTools::mirror(next,compositeSelection,axis,row!=0,reason);
   if(button(left,top,50,35,Str(1,"XYZ"[axis]),fits)){
    compositeDraft=std::move(next);
    appliedMirror=action;
    if(!row)compositeSelection=int(compositeDraft.size())-1;
   }else if(mirrorHover&&hovered&&appliedMirror!=action){
    if(fits){
     mirrored=std::move(next);
     hint=row?"Через центр всей формы":"Через центр остальных блоков";
    }else hint=reason;
   }
  }
 }
 Part part;part.k=GeneratedComposite;part.material=5;part.custom=mat;
 partPreview(u,x+348,y+76,440,480,part,compositeDraft,compositeSelection,mirrored.empty()?nullptr:&mirrored);
 bool valid=!part.boxes.empty()&&validMaterial(mat);
 bool canPlace=valid&&(editComposite||plan.parts.size()<250);
 u.ln(x+20,y+572,x+w-20,y+572,lineC);
 if(valid){
  V d=part.size();
  u.label(str(part.mass(),2)+" кг",x+20,y+592,23,lime,0,192);
  u.label(str(d.x(),3)+" × "+str(d.y(),3)+" × "+str(d.z(),3)+" м",x+233,y+596,17,ink,0,308);
  if(!canPlace)hint="В сборке нет места для детали";
  if(hint.empty())hint="Все блоки соединены";
  u.label(hint,x+571,y+597,16,canPlace?muted:accent,0,304);
 }else{
  u.label(CompositeTools::invalidReason(compositeDraft),x+20,y+594,19,accent,0,363);
  auto repaired=compositeDraft;
  if(CompositeTools::repair(repaired,compositeSelection)){
   if(button(405,585,227,42,"Состыковать блок "+num(compositeSelection+1)))compositeDraft=std::move(repaired);
  }else u.label("Выберите блок и измените его смещение или нажмите «Отмена».",x+405,y+597,15,muted,0,471);
 }
 history.record(before,state(),down);
 if(button(902,585,214,44,editComposite?"Применить":"К размещению",canPlace,canPlace,17)){
  if(auto* previous=plan.find(editComposite)){
   checkpoint();
   part.p=previous->p;part.q=previous->q;part.id=previous->id;
   part.parent=previous->parent;part.paint=previous->paint;
   keepAbove(part);*previous=part;select(part.id);
  }else{
   setTool(GeneratedComposite);
   part.paint=3;brush=std::move(part);
  }
  menu=0;
 }
}
