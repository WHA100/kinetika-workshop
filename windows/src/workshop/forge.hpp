#pragma once
#include "forge_spec.hpp"
#include "forge_engine.hpp"
#include "forge_builder.hpp"
namespace Forge {
inline void normalize(ForgeSpec& s){
 normalizeEngine(s);
 s.shape=clamp(s.shape,0,9);s.module=clamp(s.module,0,8);
 s.width=clamp(s.width,20,3000);s.height=clamp(s.height,20,3000);s.length=clamp(s.length,20,maxLength(s));
 s.count=clamp(s.count,2,12);s.wall=clamp(s.wall,1,maxWall(s));
 s.material=clamp(s.material,1,4);s.hollow=s.hollow&&supportsHollow(s.shape);
 s.tune=clamp(s.tune,s.module==6?1:30,maxTune(s));
 s.pump=s.module==6?clamp(s.pump,0,5000):0;
 s.grid=clamp(s.grid,0,500);s.strength=clamp(s.strength,10,500);
 if(s.shape!=9)s.pin=s.groove=s.cavity=0;
 s.pin=clamp(s.pin,0,min(s.width-2,s.length*3/5));
 s.cavity=clamp(s.cavity,0,s.length-1);s.groove=clamp(s.groove,0,s.wall-1);
 if(s.shape==8)s.module=1;else if(s.module==1)s.module=0;
 if(!supportsOps(s.shape))s.ops.clear();
 if(s.ops.size()>8)s.ops.resize(8);
 for(auto& op:s.ops){
  op.shape=clamp(op.shape,0,1);op.axis=clamp(op.axis,0,2);
  op.width=clamp(op.width,2,3000);op.height=clamp(op.height,2,3000);op.length=clamp(op.length,2,3000);
  op.x=clamp(op.x,-3000,3000);op.y=clamp(op.y,-3000,3000);op.z=clamp(op.z,-3000,3000);
 }
 if(!validName(s.name))s.name="KPF";
}
inline float resolution(const Part& p){return p.forged()?p.forgeGeometry->stepMm:0;}
inline Part make(ForgeSpec);
inline Str encode(const ForgeSpec&);
inline bool decode(const Str&,ForgeSpec&,Str&,int* line=nullptr);
inline bool read(const filesystem::path&,ForgeSpec&,Str&);
inline bool write(const filesystem::path&,const ForgeSpec&,Str&);
inline vector<V> scaled(vector<V> a,V scale){for(auto& x:a)x*=scale;return a;}
inline vector<V> mesh(const Part& p){return p.forged()?scaled(p.forgeGeometry->triangles,p.scale):vector<V>{};}
inline vector<V> nodes(const Part& p){return p.forged()?scaled(p.forgeGeometry->nodes,p.scale):vector<V>{};}
inline vector<V> mounts(const Part& p){return p.forged()?scaled(p.forgeGeometry->mounts,p.scale):vector<V>{};}
}
#include "forge_csg.hpp"
namespace Forge {
inline Part make(ForgeSpec s){
 normalize(s);
 Builder builder;
 if(s.shape==9||!s.ops.empty()){
  if(!compose(builder,s))return {};
 }else construct(builder,s);
 if(!(builder.volume>0))return {};
 builder.finish(s);
 for(const auto& c:s.connectors)if(!(s.shape==9&&c.name=="wrist_pin"&&c.axis==0))
  builder.g.mounts.push_back(V(c.x,c.y,c.z)*.001f);
 Part part;part.k=GeneratedComposite;part.forge=s;
 part.material=s.material;part.paint=s.material==1?3:s.material==2?5:s.material==3?6:2;
 part.forgeGeometry=make_shared<const Geometry>(std::move(builder.g));
 part.boxBounds=part.forgeGeometry->bounds;part.boxCenter=part.forgeGeometry->center;
 part.boxVolume=part.forgeGeometry->volume;
 return part;
}
}
#include "forge_recipe.hpp"
