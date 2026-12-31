#pragma once
namespace Forge {
struct Stats {float kw=0,nm=0,liters=0,mass=0;};
inline void normalizeEngine(ForgeSpec& s){
 s.cylinders=clamp(s.cylinders,1,16);s.layout=clamp(s.layout,0,2);
 s.bore=clamp(s.bore,35,160);s.stroke=clamp(s.stroke,30,200);
 s.compression=clamp(s.compression,60,200);s.rpm=clamp(s.rpm,2000,12000);
 s.boost=clamp(s.boost,0,250);
}
// Four-stroke brake mean effective pressure model. Limits reflect breathing
// losses at high mean piston speed. Ratings are for a complete assembly.
inline Stats engine(const ForgeSpec& spec){
 auto s=spec;normalizeEngine(s);
 Stats v;
 v.liters=.25f*PI*s.bore*s.bore*s.stroke*s.cylinders/1.e6f;
 float eta=(1-powf(.1f*s.compression,-.34f))/(1-powf(10.f,-.34f));
 float speed=2*s.stroke*s.rpm/60000.f;
 float breathing=1/(1+.0028f*powf(max(0.f,speed-19),2));
 float boost=1+.0081f*s.boost;
 float load=s.material==3?.48f:s.material==4?.31f:1.f;
 float bar=12.4f*eta*boost*breathing*load;
 v.nm=bar*v.liters*100/(4*PI);
 v.kw=v.nm*(.89f*s.rpm)*2*PI/60000.f;
 float casing=s.material==1?1.32f:s.material==3?.73f:s.material==4?.86f:1.f;
 v.mass=(11+19.f*v.liters+6.6f*s.cylinders+(s.layout?7:0)+.105f*s.boost)*casing;
 return v;
}
}
