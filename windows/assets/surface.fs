#version 330
in vec3 P;
in vec3 N;
in vec4 C;
in vec4 L;
in float crush;
in vec3 materialPos;
out vec4 frag;
uniform vec3 eye;
uniform vec3 sun;
uniform vec3 climate;   // solar intensity, cloud cover, wetness
uniform vec3 weather;   // clock time, snow, fog
uniform vec3 headPos, headDir;
uniform float wake;
uniform float timeOfRun;
uniform vec3 advection;
vec3 ambientSky(){
 float twilight=1.-abs(climate.x*2.-1.);
 return mix(vec3(.066,.099,.172),vec3(.78,.828,.868),climate.x)
     +vec3(.28,.03,-.12)*twilight*(1.-climate.y);
}
float lightning(){
 float t=mod(timeOfRun,11.);
 return step(.94,climate.y)*(.63*exp(-19.*t)+.38*exp(-33.*abs(t-.27)));
}
uniform vec4 colDiffuse;
uniform sampler2D shadows;
uniform sampler2D texture0;
uniform int mode;
uniform int studio;
uniform float span;
uniform float alpha;
uniform float focus;
uniform float damage;
uniform int markCount;
uniform vec4 marks[16];
const vec3 mist=vec3(.78,.828,.868);
float hash(vec2 p){
 vec3 v=fract(p.xyx*vec3(.1031,.103,.0973));
 v+=dot(v,v.yzx+33.33);
 return fract((v.x+v.y)*v.z);
}
float noise(vec2 p){
 vec2 i=floor(p),u=fract(p);u=u*u*(3.-2.*u);
 return mix(mix(hash(i),hash(i+vec2(1,0)),u.x),mix(hash(i+vec2(0,1)),hash(i+1.),u.x),u.y);
}
float line(float c,float d,float s){
 float v=abs(fract(c/s+.5)-.5)*s;
 return 1.-smoothstep(d,d+max(fwidth(c),.0005),v);
}
float shade(vec3 n){
 if(studio==2)return 1.;
 vec3 uv=L.xyz/L.w*.5+.5;
 if(any(greaterThan(abs(uv-.5),vec3(.497,.497,.5))))return 1.;
 float bias=span*(.000006+.000009*(1.-max(0.,dot(n,sun))));
 float v=0.;
 for(int i=-1;i<=1;i++)for(int j=-1;j<=1;j++){
  float d=texture(shadows,uv.xy+vec2(i,j)/vec2(textureSize(shadows,0))).r;
  v+=step(uv.z-bias,d);
 }
 return mix(v/9.,1.,smoothstep(.42,.50,max(abs(uv.x-.5),abs(uv.y-.5))));
}
vec3 sky(vec3 r){
 if(studio==1){
  float t=clamp(r.y+.35,0.,1.);
  return mix(vec3(.132,.162,.187),vec3(.035,.05,.074),t);
 }
 if(r.y<-.01)return mist;
 float h=pow(max(0.,r.y),.52);
 vec3 s=mix(mist,vec3(.14,.408,.672),h);
 vec2 p=r.xz/max(.02,r.y+.04)*1.8;
 p-=advection.xz*.0014;
 float clouds=noise(p)+.52*noise(p*2.7)+.21*noise(p*7.9);
 s=mix(s,vec3(.973,.967,.949),smoothstep(.87,1.43,clouds)*smoothstep(.01,.22,r.y)*.71);
 // Three distant ridgelines beyond the test range.
 float a=atan(r.z,r.x);
 if(r.y<.19)for(int j=0;j<3;j++){
  vec2 q=vec2(11.*a+float(j)*13.,float(j)*3.);
  float ridge=.028+.086*noise(q)+.035*noise(q*3.4)+.015*noise(q*11.7)+.005*noise(q*39.)-.032*float(j);
  vec3 rock=mix(vec3(.50,.556,.613),vec3(.232,.282,.299),float(j)*.41);
  rock+=.073*noise(vec2(a*44.-r.y*43.,r.y*42.))+.047*noise(vec2(a*257.,r.y*127.));
  if(j==0)rock=mix(rock,vec3(.946,.923,.904),smoothstep(.103,.146,r.y+noise(q*8.)*.052));
  s=mix(s,mix(rock,mist,.56-float(j)*.154),smoothstep(-.001,.001,ridge-r.y));
 }
 float g=max(0.,dot(r,sun));
 s+=vec3(1.,.836,.5)*(.14*pow(g,6.)+.8*pow(g,430.));
 return mix(mist,s,smoothstep(-.01,.028,r.y));
}
// Basin extents and travelling waves follow WorldPhysics::waterHeight.
float basin(vec3 p){
 vec2 a=abs(p.xz-vec2(570.,-345.)),b=abs(p.xz-vec2(530.,-310.));
 return max(a.x,a.y)<19.53?7.1:(b.x<18.&&b.y<14.?1.2:-100.);
}
float ripples(vec2 x){
 return .075*sin(.72*x.x+.43*x.y+1.3*timeOfRun)+.042*sin(.34*x.y-.87*timeOfRun);
}
void main(){
 if(mode==6){
  float angle=gl_FragCoord.x*(6.28318530718/12288.)-3.14159265359;
  float y=gl_FragCoord.y*(.22/512.)-.015;
  float horizontal=sqrt(1.-y*y);
  frag=vec4(sky(vec3(horizontal*cos(angle),y,horizontal*sin(angle))),1.);
  return;
 }
 if(mode==5){frag=vec4(C.rgb,1.);return;}
 vec3 n=normalize(N),v=normalize(eye-P),r=reflect(-v,n);
 float dst=length(P-eye);
 if(mode==7){
  vec2 q=P.xz;
  float t=timeOfRun;
  vec3 wave=normalize(n+vec3(.065*sin(4.1*q.y+1.8*t)+.028*cos(7.7*q.x-t),0.,.048*cos(3.2*q.x+2.7*q.y+1.9*t)));
  float fres=pow(1.-clamp(abs(dot(v,wave)),0.,1.),3.);
  vec3 refl=reflect(-v,wave);
  float glint=pow(max(0.,dot(refl,sun)),129.);
  vec2 trail=q-headPos.xz;
  float aft=-dot(trail,headDir.xz);
  float crossTrack=abs(trail.x*headDir.z-trail.y*headDir.x);
  float foam=exp(-6.*abs(crossTrack-1.-.24*aft+.15*sin(t*4.-aft*3.)))*smoothstep(0.,2.,aft)
   *(1.-smoothstep(3.,11.,aft))*wake*(1.-smoothstep(.2,2.,P.y-headPos.y));
  vec3 surface=mix(vec3(.015,.39,.51),vec3(.69,.88,.94),.2+.67*fres+.12*wave.x);
  surface*=.45+.55*climate.x;
  float below=smoothstep(-.16,.16,basin(eye)+ripples(eye.xz)-eye.y);
  surface=mix(surface,mix(vec3(.017,.30,.40),vec3(.57,.89,.91),1.-fres),below);
  float cover=mix(.24,.69,below);
  frag=vec4(surface+vec3(glint*.8+foam),clamp(cover+.47*fres+glint+foam,.16,.94));
  return;
 }
 if(mode==4){frag=vec4(colDiffuse.rgb,alpha);return;}
 if(mode==3){
  vec3 ray=-v;
  if(ray.y<-.01)frag=vec4(mist,1.);
  else if(ray.y<.195)frag=texture(texture0,vec2(atan(ray.z,ray.x)/6.28318530718+.5,(ray.y+.015)/.22));
  else frag=vec4(sky(ray),1.);
  float daylight=climate.x, cover=climate.y;
  float dusk=(1.-abs(2.*daylight-1.))*(1.-cover);
  float h=max(0.,ray.y);
  vec3 night=mix(vec3(.058,.093,.173),vec3(.006,.014,.052),smoothstep(.0,.79,h));
  vec2 cel=ray.xz/(1.+h)*630.;
  float star=smoothstep(.9976,1.,hash(floor(cel)))*(1.-smoothstep(.015,.35,length(fract(cel)-.5)));
  night+=star*smoothstep(.12,.34,h);
  vec3 base=mix(night,frag.rgb,daylight);
  float a=weather.x*3.141593/12.;
  vec3 body=normalize(vec3(sin(a),max(.04,abs(cos(a))),-.45));
  float g=max(0.,dot(ray,body));
  base=mix(base,vec3(1.,.452,.227),dusk*exp(-h*4.)*(.54+.36*g));
  base+=mix(vec3(.68,.81,1.),vec3(1.,.74,.34),daylight)*
       (.18*pow(g,75.)+smoothstep(.99960,.99976,g));
  vec2 uv=ray.xz/(.25+h)*1.84;
  float cloud=noise(uv-advection.xz*.0023)*.72+.28*noise(uv*3.7);
  vec3 overcast=mix(vec3(.052,.073,.102),vec3(.34,.414,.498),daylight)*(.65+.83*cloud);
  base=mix(base,overcast,cover*smoothstep(.013,.18,h));
  base=mix(base,ambientSky(),max(weather.z*.81,1.-smoothstep(.0,.052,h)));
  frag=vec4(base+lightning(),1.);
  return;
 }
 float sh=shade(n);
 vec3 albedo=mode==0?C.rgb:colDiffuse.rgb;
 float metal=mode==0?C.a*.91:.16;
 if(mode==0&&C.a>.999){albedo=colDiffuse.rgb;metal=.4;}
 vec3 result;
 // Exposed metal and scuffing follow strained cells, including torn
 // panels in flight. Sampling in undeformed coordinates keeps marks fixed.
 if(mode==0&&crush>.01){
  vec2 q=materialPos.xz+materialPos.y*vec2(.73,.41);
  float scratches=noise(q*vec2(57.,11.))*.44+noise(q*vec2(112.,37.))*.56;
  float chipped=crush*smoothstep(.39,.75,scratches);
  albedo=mix(albedo*(1.-crush*.28),mix(vec3(.067,.074,.08),vec3(.52,.56,.58),smoothstep(.63,.78,scratches)),chipped);
  metal=mix(metal,.82,chipped);
 }
 for(int i=0;i<markCount;i++){
  float r=distance(materialPos,marks[i].xyz)/marks[i].w;
  if(r<1.4){
   r*=.82+.42*hash(floor(materialPos.xy*147.+materialPos.z*41.));
   albedo=mix(albedo,vec3(.034,.031,.029),.92*(1.-smoothstep(.42,1.27,r)));
   albedo=mix(albedo,vec3(.49,.485,.45),.84*(1.-smoothstep(.03,.134,abs(r-.497))));
   metal*=smoothstep(.27,.53,r);
  }
 }
 float nv=max(dot(n,v),0.),nl=max(dot(n,sun),0.);
 if(mode==2&&studio==1){
  vec2 p=P.xz;
  float dist=length(p);
  float tile=hash(floor(p*.5));
  float lamp=exp(-dot(p-vec2(1.,-1.),p-vec2(1.,-1.))*.053);
  float grid=max(line(p.x,.002,.25),line(p.y,.002,.25))*.038+max(line(p.x,.004,1.),line(p.y,.004,1.))*.052;
  float ring=abs(dist-3.05);
  vec3 base=vec3(.138,.164,.195)+.018*tile+lamp*vec3(.088,.103,.112)+.032*(hash(p*186.)-.5);
  base+=grid*exp(-.03*dist*dist);
  base+=vec3(.16,.18,.19)*(1.-smoothstep(.004,.012,ring));
  if(abs(dist-3.18)<.057&&fract(atan(p.y,p.x)*28.648)<.17)base+=vec3(.31,.303,.27);
  if(abs(p.x)<.16&&p.y< -2.52&&p.y> -2.94&&abs(abs(p.x)-.62*(p.y+2.94))<.042)base=vec3(1.,.64,.18);
  float ao=1.-.49*exp(-p.x*p.x*.89-p.y*p.y*.38);
  result=mix(base*(.55+.45*sh)*ao,vec3(.132,.162,.187),smoothstep(4.,14.,dist));
  frag=vec4(result,1);return;
 }
 if(mode==2){
  vec2 p=P.xz;float x=abs(p.x);
  float detail=1.-smoothstep(8.,85.,dst);
  float grain=detail*(hash(p*182.)-.5);
  float asphalt=.10+grain*.092;
  if(dst<130.)asphalt+=((noise(p*.36)-.5)*.05+(noise(p*1.6)-.5)*.035)*(1.-smoothstep(40.,130.,dst));
  // Stable world-space texture at several scales. The test range and road
  // markings retain their original world coordinates as the mesh recentres.
  vec2 q=mat2(.92,.392,-.392,.92)*p;
  float outer=max(max(-p.x-560.,p.x-320.),max(p.y-245.,-p.y-815.));
  if(outer>0.){
   float meadow=noise(p*.00155)*.54+noise(p*.0058)*.30+noise(p*.019)*.16;
   vec2 field=q/vec2(172.,103.);
   float crop=hash(floor(field));
   vec2 edge=abs(fract(field)-.5);
   float path=smoothstep(.479,.497,max(edge.x,edge.y))*(1.-smoothstep(700.,2100.,dst));
   vec3 patch=mix(vec3(.29,.344,.197),vec3(.604,.521,.31),crop);
   vec3 prairie=mix(vec3(.362,.363,.222),vec3(.587,.523,.34),meadow);
   albedo=mix(prairie,patch,smoothstep(.26,.64,meadow)*.68);
   albedo+=path*vec3(.064,.057,.032)+(.08*noise(p*.043)-.04)+grain*.08;
   vec3 border=p.x< -300.?vec3(.29,.365,.235):vec3(.506,.463,.338);
   albedo=mix(border,albedo,smoothstep(0.,180.,outer));
  }else{
  albedo=vec3(.224,.244,.261)+asphalt;
  if(p.x< -300.){
   vec2 track=p-vec2(-412.,clamp(p.y,-260.,-10.));
   float lane=abs(length(track)-85.);
   albedo=vec3(.29,.365,.235)+.095*(noise(p*.41)-.5)*detail+.073*grain;
   if(lane<10.25){
    albedo=vec3(.18,.193,.206)+asphalt;
    if(abs(lane-9.)<.113)albedo=vec3(.94)-asphalt;
    if(lane>9.37)albedo=mix(vec3(.964,.254,.081),vec3(.925),step(.5,fract((p.y+p.x*.72)/6.)));
    if(lane<.09&&abs(track.y)<.01&&mod(p.y,10.)<4.)albedo=vec3(.96)-asphalt;
    if(p.x>-412.&&abs(p.y+10.)<1.6)albedo=mix(vec3(.09),vec3(.92),mod(floor(p.x*1.25)+floor((p.y+10.)*1.25),2.));
   }
  }else if(abs(p.x-130.)<18.&&p.y>-790.&&p.y<204.){
   float lane=abs(p.x-130.);
   albedo=vec3(.263,.28,.299)+asphalt*.78;
   if((lane<.22&&mod(p.y,28.)<13.)||abs(lane-11.)<.141||(lane<9.5&&mod(lane,1.35)<.91&&p.y>119.&&p.y<135.))albedo=vec3(.97)-asphalt;
   if(abs(lane-14.)<.091)albedo=vec3(.95,.65,.14);
   if(abs(lane-1.1)<.27)albedo*=.77+.22*noise(p*vec2(31.,.32));
   if(lane<11.&&abs(p.y+242.336)<1.2)
    albedo=mix(vec3(.066),vec3(.95),mod(floor(p.x*1.666667)+floor((p.y+242.336)*1.666667),2.));
  }else if((p.x< -43.&&p.x>-225.&&p.y>-316.&&p.y<131.)){
   float d=min(abs(p.x+205.),abs(p.x+94.));
   if(abs(d-6.)<.15||(d<.09&&mod(p.y,6.)<3.))albedo=vec3(.99,.702,.193)-asphalt;
   if(d<6.&&mod(p.y,10.)<.125)albedo=vec3(.94)-asphalt;
  }else if(x>44.||p.y< -316.||p.y>51.)albedo=vec3(.506,.463,.338)+.1*(noise(p)-.5)*detail+.12*(noise(p*.044)-.5)+.06*grain;
  else{
   float joints=max(line(p.x,.014,7.5),line(p.y,.012,7.5));
   albedo-=.072*joints;
   if(abs(x-3.)<.08||abs(x-3.26)<.024||abs(x-25.)<.1)albedo=vec3(.99,.702,.193)-asphalt;
   if(x<.071&&mod(p.y,6.)<3.&&p.y< -4.)albedo=vec3(.97)-asphalt;
   if(abs(x-1.1)<.27)albedo*=.83+.14*noise(p*vec2(32.,.31));
   if(abs(p.y+4.)<.35&&x<3.&&mod(floor(p.x*3.)+floor((p.y+4.)*3.),2.)<.5)albedo=vec3(.919)-asphalt;
  }
  }
  // Repeating railway sleepers and industrial loading bays in world space.
  if(abs(p.x-368.)<2.1){
   float dx=abs(p.x-368.);
   albedo=vec3(.29,.284,.28)+grain*.23;
   if(dx<1.46&&mod(p.y,.693)<.232)albedo=vec3(.264,.21,.174)+grain*.12;
   if(abs(dx-.76)<.089)albedo=vec3(.62,.67,.7);
   if(abs(dx-.76)<.162&&mod(p.y,.693)<.23)albedo=vec3(.14,.155,.171);
  }
  if(abs(p.x-73.)<29.&&p.y> -485.&&p.y<199.){
   float d=abs(p.x-73.);
   albedo=vec3(.232,.249,.263)+asphalt;
   albedo-=.05*max(line(p.x,.015,8.),line(p.y,.015,8.));
   if(abs(d-8.)<.1||abs(d-26.5)<.114)albedo=vec3(.97,.69,.204);
   if((d<.103&&mod(p.y,9.)<3.6)||(d>8.&&mod(p.y,6.)<.134))albedo=vec3(.958);
   if(d<8.&&mod(p.y,50.)<.24)albedo=vec3(.995,.641,.085);
  }
  if(abs(p.x-630.)<115. && abs(p.y+123.)<300.){
   albedo=vec3(.204,.226,.255)+asphalt;
   if(p.x>606.&&p.x<676.&&p.y>-22.&&p.y<70.){
    vec2 bay=mod(p-vec2(608.,-18.),vec2(16.5,17.));
    if((bay.y<6. && mod(bay.x,4.125)<.104)||abs(bay.y-6.)<.08)albedo=vec3(.93);
    albedo*=.77;
   }
   if((abs(abs(p.x-600.)-5.73)<.1||abs(p.x-600.)<.085&&mod(p.y,7.)<3.)&&p.y>94.)albedo=vec3(1.,.7,.14);
   if(p.y>70.&&abs(mod(p.x-616.,33.))<.17)albedo=vec3(.96);
  }
  if(abs(p.x-850.)<104.&&abs(p.y+31.)<151.){
   vec2 d=p-vec2(850.,12.);
   float radius=length(vec2(abs(d.x)-32.,d.y));
   albedo=vec3(.151,.169,.193)+asphalt;
   albedo-=.044*max(line(d.x,.021,12.),line(d.y,.02,12.));
   float tyre=1.-smoothstep(.0,4.,abs(radius-31.));
   albedo*=1.-tyre*(.09+.18*noise(vec2(radius*13.,p.y*.41)));
   if(abs(radius-19.)<.21||abs(radius-44.)<.195)albedo=vec3(.97,.977,.992);
   if(abs(radius-20.)<.31)albedo=mix(vec3(.07,.79,.78),vec3(.94),step(.5,fract(atan(d.y,abs(d.x)-32.)*6.3662)));
   if(abs(radius-43.4)<.28)albedo=vec3(1.,.387,.06);
   if(abs(radius-31.)<.10 && cos(atan(d.y,abs(d.x)-32.)*26.)>0.)albedo=vec3(.87,.86,.819);
   if(abs(d.y-66.)<1.46&&abs(d.x)<12.)albedo=mix(vec3(.12),vec3(.93),mod(floor(d.x*1.35)+floor(d.y*1.35),2.));
   if((abs(abs(d.x)-11.97)<.15||abs(abs(d.x)-93.)<.15)&&d.y>44.)albedo=vec3(.962,.695,.176);
   if(abs(d.x)>61.&&abs(d.x)<98.&&mod(p.y,19.)<.124)albedo=vec3(.874);
   if(d.y< -56.&&abs(mod(d.x+16.,32.)-16.)<.138&&mod(p.y,7.)<3.6)albedo=vec3(.988,.641,.153);
  }
  metal=0.;
 }
 vec3 h=normalize(v+sun);
 float fresnel=pow(1.-nv,4.);
 float spec=pow(max(dot(n,h),.0),mix(22.,132.,metal));
 float hemi=.5+.5*n.y;
 vec3 ambient=mix(vec3(.34,.30,.286),vec3(.59,.69,.79),hemi);
 vec3 direct=vec3(1.13,1.036,.929)*nl*sh;
 vec3 env=mix(vec3(.202,.208,.213),vec3(.75,.833,.931),smoothstep(-.16,.22,r.y));
 if(studio>0){
  ambient=mix(vec3(.32,.33,.365),vec3(.694,.735,.79),hemi);
  direct+=vec3(.284,.343,.412)*max(0.,dot(n,normalize(vec3(-.75,.39,.61))));
  float strip=smoothstep(.87,.982,abs(r.x)*.84+r.y*.54)*.59+smoothstep(.9,.985,-r.z*.86+r.y*.53);
  env=vec3(.13,.16,.19)+vec3(.91,.934,1.)*strip;
 }
 float ao=mix(.72,1.,smoothstep(0.,.6,P.y));
 result=albedo*(ambient+direct*.61)*ao;
 result+=env*(.038+metal*.28+fresnel*.17)*(.32+.68*sh);
 result+=vec3(1.,.91,.79)*spec*sh*(.19+metal*.64);
 if(mode==0&&C.a>.993&&C.a<.999)result+=albedo*.82;
 if(mode==0&&focus>0.)result=mix(result,vec3(1.,.785,.204),focus*(.12+.55*pow(1.-nv,2.)));
 if(mode==0&&damage>=0.)result=mix(result,mix(vec3(.12,.77,.71),vec3(1.,.092,.014),min(1.,damage*1.6)),.68);
 if(studio==0){
  float day=climate.x, wet=climate.z;
  float sunset=(1.-abs(2.*day-1.))*(1.-climate.y);
  vec3 light=mix(vec3(.255,.346,.54),vec3(1.),day)*(1.-climate.y*.27)
             +sunset*vec3(.324,.006,-.145)+lightning();
  bool roof=((P.x>606.&&P.x<676.)||(P.x>704.&&P.x<740.))&&P.z>-22.&&P.z<70.&&P.y<79.99;
  // Deck markings remain legible across the whole height of both towers.
  if(mode==1&&n.y>.99&&P.y>4.9&&abs(mod(P.y+.025,5.)-.025)<.016&&P.z>-22.&&P.z<70.){
   if(P.x>=606.&&P.x<=676.){
    vec2 bay=mod(P.xz-vec2(608.,-18.),vec2(16.5,17.));
    if((bay.y<6.&&mod(bay.x,4.125)<.104)||abs(bay.y-6.)<.08)result=vec3(.86,.884,.916)*light;
    if(abs(bay.y-11.)<.084&&mod(bay.x,6.)<3.)result=vec3(.992,.707,.16)*light;
   }
   if(P.x>704.&&P.x<740.&&abs(P.x-722.)<.147&&mod(P.z,5.)<3.)result=vec3(.941,.751,.272)*light;
   if(P.x>676.&&P.x<704.&&abs(abs(P.z-24.)-5.)<.42)result=vec3(.95,.584,.1)*light;
  }
  if(roof){wet=0.;light=max(light,vec3(.59,.635,.7));}
  result*=light;
  if(mode==0&&C.a>.993&&C.a<.999)result+=albedo*(1.-day);
  if((mode==2||mode==1)&&n.y>.62){
   float flakes=noise(P.xz*1.6);
   if(weather.y>0.&&!roof)result=mix(result,vec3(.86,.917,.955)*light*(.74+.26*sh),.34+.44*flakes);
   else if(wet>.0){
    float puddle=smoothstep(.28,.73,noise(P.xz*.4)*.72+flakes*.28);
    float sheen=(.16+.52*fresnel)*wet*(.21+.79*puddle);
    result=mix(result*(1.-wet*.33),ambientSky()*(.56+.25*sh),sheen);
   }
   vec3 path=P-headPos;
   float z=dot(path,headDir);
   float x=abs(path.x*headDir.z-path.z*headDir.x);
   float cone=smoothstep(.5,3.8,z)*(1.-smoothstep(8.,34.,z))*(1.-smoothstep(.12,.98,abs(x-.85)/(.38+.27*z)));
   cone*=1.-smoothstep(.85,3.1,abs(path.y));
   result+=vec3(.86,.915,1.)*cone*(1.-day*.97)*(.55+wet*.23);
   if(abs(P.x-850.)<105.){
    float halo=length(vec2(abs(P.x-850.)-94.,mod(P.z-102.+30.5,61.)-30.5));
    result+=vec3(.58,.68,.78)*exp(-halo*halo*.006)*(1.-day);
   }
  }
  float level=basin(P);
  if(level>0.&&P.y<level+ripples(P.xz)){
   vec2 xy=P.xz+vec2(.12*P.y,-.32*P.y);
   float path=dst*clamp((level-P.y)/max(.001,eye.y-P.y),0.,1.);
   if(eye.y<level)path=dst;
   float lines=sin(xy.x*4.+timeOfRun+sin(xy.y*3.3))+cos(xy.y*4.3-timeOfRun*.91+sin(xy.x*2.7));
   float sparkle=exp(-9.*abs(lines))*(.12+.09*sin(xy.y+timeOfRun));
   if(mode==2){
    vec2 grid=abs(fract(P.xz/2.)-.5);
    result=mix(vec3(.045,.28,.34),vec3(.19,.62,.68),smoothstep(.481,.499,max(grid.x,grid.y)));
    float lane=abs(abs(P.x-570.)-4.);
    if(lane<.10)result=vec3(.93,.75,.30);
    // Each chevron marks another five metres along the test lane.
    float dx=abs(P.x-570.);
    float dz=abs(mod(P.z+347.5-.55*dx,5.)-2.5);
    if(dx<.96&&dz<.105)result=vec3(.8,.96,.89);
    if(abs(P.x-570.)<4.&&abs(P.z+361.)<.30)
     result=mix(vec3(.95,.57,.23),vec3(.92,.98,.95),step(.5,fract(P.x)));
   }else if(mode==1&&abs(n.y)<.2&&abs(fract(P.y)-.5)>.457){
    result=mix(vec3(.15,.80,.85),vec3(1.,.72,.24),step(.99,mod(P.y+.03,2.)));
   }
   vec3 tint=vec3(.012,.205,.28)+vec3(.028,.155,.20)*clamp(P.y/level,0.,1.);
   result*=vec3(.94,1.06,1.11);
   result+=sparkle*max(n.y,.12)*vec3(.49,.95,1.);
   result=mix(result,tint,1.-exp(-.060*path));
  }
  float height=max(0.,eye.y);
  float distanceRatio=length(P.xz-eye.xz)/(425.+height*3.35);
  float haze=1.-exp(-distanceRatio*distanceRatio);
  float vapor=dst*(.0017*climate.y+.021*weather.z);
  haze=max(haze,1.-exp(-vapor*vapor));
  result=mix(result,ambientSky()+lightning(),clamp(haze+.14*smoothstep(30.,1100.,height)*(1.-haze),0.,1.));
 }
 frag=vec4(result,alpha);
}
