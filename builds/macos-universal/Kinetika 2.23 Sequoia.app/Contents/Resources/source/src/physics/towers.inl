// West switchbacks alternate two parallel routes, with a landing on
// every floor. The higher route over the same lane has 20 m of clearance.
auto slab=[&](float x,float z,float width,float depth,float h,int kind=44){
 box({x,h-.22f,z},{width,.44f,depth},0x606974,0,0,kind);
};
auto slope=[&](float x,float z,float y,int sign){
 ramp(x,sign>0?z:z+30,12,sign>0?y:y+5,30,sign*5);
 for(int s:{-1,1})
  box({x+s*5.79f,y+2.896f,z-15.f*sign},{.37,.841,30.39},Heights::colour(int(y/5)+1),0,atanf(sign/6.f));
};
for(int tier=0;tier<4;tier++){
 float h=tier*20.f;
 slope(600,94,h,1);
 slab(600,49,12,30,h+5);
 slope(600,34,h+5,1);
 slab(586,-9,40,26,h+10);
 slope(572,4,h+10,-1);
 slab(586,49,40,30,h+15);
 slope(572,64,h+15,-1);
 slab(591,107,50,26,h+20);
 slab(616,82,20,24,h+20);
 box({566.19f,h+10.46f,-9},{.38,.92,26},0xff8731);
 box({586,h+10.46f,-21.81},{40,.92,.38},0xff8731);
 box({591,h+20.46f,119.81},{50,.92,.38},0x14acbe);
 box({566.19f,h+20.46f,107},{.38,.92,26},0x14acbe);
 box({566.19f,h+15.46f,49},{.38,.92,30},0xff8731);
 box({594.19f,h+5.46f,49},{.38,.92,30},0xff8731);
}
for(int i=1;i<=Heights::decks;i++){
 float h=i*5.f;
 int colour=Heights::colour(i);
 slab(641,24,70,92,h,30);
 // Leave openings for the elevator, turnarounds and east skybridges.
 float start=i%4==0?626:606;
 box({(start+658)*.5f,h+.46f,69.81f},{658-start,.92,.38},colour,0,0,34);
 if(i%2==0){
  slab(690,24,28,12,h,42);
  for(int s:{-1,1})box({690,h+.47f,24.f+s*5.81f},{28,.94,.38},colour);
  slab(722,24,36,92,h,45);
  box({739.81f,h+.48f,24},{.38,.96,92},colour);
  for(float z:{-21.81f,69.81f})box({722,h+.48f,z},{36,.96,.38},colour);
  for(int j=0;j<4;j++){
   float z=2.f+j*13.4f;
   // Staggered concrete dividers and loose crates in the other lane.
   int side=(j%2?1:-1);
   box({722.f+side*12.7f,h+.65f,z},{10,1.3,1},colour,0,0,46);
   if(i%4==0)box({722.f+side*5.6f,h+.64f,z},{1.25,1.25,1.25},0xdd8033,46,0,2);
  }
  for(float z:{-2.f,50.f})box({675.81f,h+.46f,z},{.38,.92,40},0x82919c);
 }else box({675.81f,h+.46f,24},{.38,.92,92},0x83929e);
 if(i%4==0){
  // Open the ends of two lanes for launch ramps. One leads to the
  // descending test course, one to a clear drop over movable targets.
  ramp(616.25f,-9,11,h,13,i==16?4.7f:2.4f);
  if(i==16)ramp(649.25f,-12,11,h,10,1.46f);
 }else box({641,h+.46f,-21.81},{70,.92,.38},colour);
}
for(int i=0;i<5;i++)for(int j=0;j<6;j++)
 box({608.f+i*16.5f,39.78f,67.f-j*17.f},{1.05,79.56,1.05},0x97a4af,0,0,31);
for(int s:{-1,1})for(int j=0;j<4;j++)
 box({722.f+s*16.5f,39.78f,67.f-j*28.5f},{1.24,79.56,1.24},0x7d8b95,0,0,31);
for(float x:{567.f,592.f,605.f})for(float z:{-20.f,51.f,118.f})
 box({x,34.8f,z},{.82,69.6,.82},0x667380);
for(int s:{-1,1}){
 for(int i=0;i<4;i++)cone(600+s*5.7f,101.f+5*i);
 for(float z:{70.64f,91.4f})box({666+s*8.46f,41,z},{.61,82,.61},0xe99d2c,0,0,47);
}
// Roof marker and the coloured approaches to the lift.
box({642,84.82f,69.81f},{9.6,9.6,.59},0x1559a8,0,0,49);
box({666,-.208f,81},{15.94,.42,21.95},0x384454,0,0,43);
for(int i=0;i<4;i++){
 // Each descent ends in a short upturned lip. Gaps and vertical drop
 // let the driver choose between landing on the deck or overshooting.
 float z=-42.f-i*79,h=64.f-i*16;
 // The inclined landing absorbs part of the vertical velocity.
 float run=Heights::catchRun,drop=Heights::catchDrop;
 float angle=-atan2f(drop,run);
 box({649.25f,h+drop*.5f-.22f*cosf(angle),z-run*.5f-.22f*sinf(angle)},
     {18,.44f,hypotf(drop,run)},0x48535e,0,angle,48);
 slab(649.25f,z-(47+run)*.5f,18,47-run,h,48);
 ramp(649.25f,z-47,18,h,12,1.64f);
 for(int side:{-1,1}){
  float edge=649.25f+side*8.81f;
  box({edge,h+.39f+drop*.5f,z-run*.5f},{.38,.78,hypotf(run,drop)},Heights::colour(int(h/5)),0,angle);
  box({edge,h+.39f,z-(47+run)*.5f},{.38,.78,47-run},Heights::colour(int(h/5)));
  for(int j=0;j<2;j++)box({649.25f+side*7.9f,(h+Heights::landing(4+j*38))*.5f-.22f,z-4.f-j*38},{1.4f,h+Heights::landing(4+j*38)-.44f,1.4f},0x747f8a);
 }
}
for(float x:{616.25f,649.25f}){
 float z=x<640?-116.f:-405.f;
 for(int i=-3;i<=3;i++)for(int k=0;k<4;k++)
  box({x+i*1.35f,.671f+k*1.348f,z},{1.34,1.34,1.34},(i+k)%2?0x0eb7bd:0xf07f31,46,0,2);
}
ramp(640,142,12,0,19,6);
ramp(538,84,12,0,22,7);
box({538,3.83,6},{12,.38,26},0x48535e,0,-.3,32);
