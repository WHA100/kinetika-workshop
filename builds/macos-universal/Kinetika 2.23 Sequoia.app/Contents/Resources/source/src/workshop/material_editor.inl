void Editor::materialPanel(UI& u){
 u.lock=false;
 u.rect(0,0,u.w,u.h,rgb(0x040608,182));
 float w=490,h=410,x=(u.w-w)/2,y=(u.h-h)/2;
 u.card(x,y,w,h);
 u.label("Свой материал",x+20,y+15,24);
 if(u.button(x+w-46,y+12,30,30,"×")){menu=0;return;}
 auto* part=plan.find(selection);
 if(!part||part->material!=5){menu=0;return;}
 u.label("Деталь #"+num(part->id),x+20,y+49,15,muted);
 auto& c=part->custom;
 struct Field{const char* name;float* value;float lo,hi,step;};
 Field fields[]={
  {"Плотность, кг/м³",&c.density,100,25000,100},
  {"Жёсткость, коэф.",&c.stiffness,.02f,5,.05f},
  {"Текучесть, коэф.",&c.yield,.005f,.8f,.005f},
  {"Трение",&c.friction,.05f,2,.05f},
  {"Теплопроводность, Вт/мК",&c.thermal,0,500,5},
  {"Электропроводность, См/м",&c.electrical,0,1.e8f,1.e6f}
 };
 for(int i=0;i<6;i++){
  auto& f=fields[i];float yy=y+80+i*46;
  u.label(f.name,x+20,yy+7,15,muted,0,208);
  u.label(str(*f.value,i==2?3:2),x+310,yy+7,16,ink,.5,90);
  for(int d:{-1,1})if(u.button(x+365+(d>0?51:0),yy,43,30,d>0?"+":"-",false,18)){
   float v=clamp(*f.value+d*f.step,f.lo,f.hi);
   if(v!=*f.value){checkpoint();*f.value=v;}
  }
 }
 if(u.button(x+20,y+h-42,128,29,"Сбросить")){checkpoint();c=MaterialProfile();}
 if(u.button(x+w-133,y+h-42,113,29,"Готово",true))menu=0;
}
