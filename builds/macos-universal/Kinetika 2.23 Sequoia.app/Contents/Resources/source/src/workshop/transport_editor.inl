void Editor::transportPanel(UI& u){
 u.lock=false;u.rect(0,0,u.w,u.h,rgb(0x040608,182));
 float w=480,h=395,x=(u.w-w)/2,y=(u.h-h)/2;
 u.card(x,y,w,h);u.label("Новые виды транспорта",x+20,y+15,24);
 if(u.button(x+w-45,y+12,30,30,"×")){menu=1;return;}
 const char* names[]={"Амфибия","Подлодка","Дирижабль","Маглев","Шагающий робот"};
 for(int i=0;i<5;i++)if(u.button(x+20,y+62+i*53,w-40,41,names[i],false,18)){
  Plan next=plan;next.transportPreset(i+1);switchPlan(std::move(next));return;
 }
 if(u.button(x+20,y+h-48,120,31,"Назад"))menu=1;
}
