void Editor::generatorPanel(UI& u){
 u.lock=false;
 u.rect(0,0,u.w,u.h,rgb(0x040608,182));
 float w=574,h=480,x=(u.w-w)/2,y=(u.h-h)/2;
 u.card(x,y,w,h);
 u.label("Генератор деталей",x+20,y+16,24);
 if(u.button(x+w-46,y+12,30,30,"×")){menu=0;return;}
 for(int kind=GeneratedBeam;kind<=GeneratedBlock;++kind)
  if(u.button(x+20+(kind-GeneratedBeam)*180,y+60,173,32,defs[kind].name,generatedKind==kind))
   generatedKind=kind;

 auto& dimensions=generatedDimensions[generatedKind-GeneratedBeam];
 const char* axes[]={"Ширина X","Высота Y","Длина Z"};
 for(int axis=0;axis<3;++axis){
  float yy=y+109+40*axis;
  u.label(axes[axis],x+20,yy+7,15,muted);
  u.label(str(dimensions[axis]*.01f,2)+" м",x+257,yy+7,16,ink,.5);
  constexpr int amounts[]={-10,-1,1,10};
  const char* labels[]={"-10","-1","+1","+10"};
  for(int i=0;i<4;++i)if(u.button(x+318+i*57,yy,51,30,labels[i],false,14))
   dimensions[axis]=clamp(dimensions[axis]+amounts[i],Procedural::minCm(generatedKind,axis),
                          Procedural::maxCm(generatedKind,axis));
 }
 u.label("Материал",x+20,y+241,15,muted);
 const char* materials[]={"Сталь","Алюминий","Резина","Стекло"};
 for(int i=0;i<4;++i)if(u.button(x+117+i*111,y+232,105,30,materials[i],generatedMaterial==i+1,14))
  generatedMaterial=i+1;

 auto adjust=[&](const char* name,int& value,int lo,int hi,int step,float yy,const char* unit){
  u.label(name,x+20,yy+7,15,muted);
  if(u.button(x+318,yy,51,30,"-",false,16))value=max(lo,value-step);
  if(u.button(x+495,yy,51,30,"+",false,16))value=min(hi,value+step);
  u.label(num(value)+unit,x+431,yy+6,16,ink,.5);
 };
 adjust("Деталей в ряду",generatedCount,1,Procedural::maxCopies,1,y+277,"");
 int maxGrowth=generatedCount>1?(Procedural::maxCm(generatedKind,2)-dimensions[2])/(generatedCount-1):0;
 generatedGrowth=min(generatedGrowth,maxGrowth);
 adjust("Прибавка длины на деталь",generatedGrowth,0,maxGrowth,1,y+316," см");

 Part first=Procedural::make(generatedKind,dimensions,generatedMaterial);
 Part last=Procedural::rowPart(first,generatedCount-1,generatedCount,generatedGrowth);
 if(generatedCount>1&&generatedGrowth>0)
  u.label("Длина   "+str(first.size().z(),2)+"–"+str(last.size().z(),2)+" м     Масса   "+
          str(first.mass(),1)+"–"+str(last.mass(),1)+" кг",x+20,y+364,16,lime);
 else u.label("Масса детали   "+str(first.mass(),1)+" кг",x+20,y+364,16,lime);
 bool room=plan.parts.size()+generatedCount<=250;
 u.label(room?"Свободно мест в сборке   "+num(250-plan.parts.size()):
              "В сборке недостаточно мест для партии",x+20,y+391,14,room?muted:accent);
 if(u.button(x+w-176,y+427,156,35,"К размещению",room)&&room){
  setTool(generatedKind);
  brush=first;
  placementCopies=generatedCount;
  placementGrowth=generatedGrowth;
  menu=0;
 }
}
