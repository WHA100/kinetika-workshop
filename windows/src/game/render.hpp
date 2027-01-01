#pragma once
#include "physics.hpp"
#include "procedural_parts.hpp"
#include <unordered_map>
struct Vertex {float p[3],n[3];Color c;};
static_assert(sizeof(Vertex)==28);
// Retain the source triangle list for exact picking and the damage solver.
// Static draws share only byte-identical vertices (including split normals,
// paint and material). Cut at triangle boundaries to fit 16-bit GPU indices.
Mesh partMesh(const vector<Vertex>& v,vector<Mesh>& batches){
 Mesh m{};m.vertexCount=v.size();m.triangleCount=v.size()/3;
 m.vertices=(float*)MemAlloc(12*v.size());m.normals=(float*)MemAlloc(12*v.size());m.colors=(unsigned char*)MemAlloc(4*v.size());
 for(int i=0;i<m.vertexCount;i++){
  memcpy(m.vertices+i*3,v[i].p,12);memcpy(m.normals+i*3,v[i].n,12);memcpy(m.colors+i*4,&v[i].c,4);
 }
 using Key=string_view;
 unordered_map<Key,unsigned short> table;
 table.reserve(min(size_t(65535),v.size()));
 vector<Vertex> unique;
 vector<unsigned short> indices;
 auto flush=[&](){
  if(indices.empty())return;
  Mesh out{};out.vertexCount=int(unique.size());out.triangleCount=int(indices.size()/3);
  out.vertices=(float*)MemAlloc(unique.size()*12);out.normals=(float*)MemAlloc(unique.size()*12);
  out.colors=(unsigned char*)MemAlloc(unique.size()*4);
  out.indices=(unsigned short*)MemAlloc(indices.size()*2);
  memcpy(out.indices,indices.data(),indices.size()*2);
  for(size_t j=0;j<unique.size();++j){
   memcpy(out.vertices+3*j,unique[j].p,12);memcpy(out.normals+3*j,unique[j].n,12);
   memcpy(out.colors+4*j,&unique[j].c,4);
  }
  UploadMesh(&out,false);batches.push_back(out);
  table.clear();indices.clear();unique.clear();
 };
 for(size_t j=0;j<v.size();j++){
  if(j%3==0&&unique.size()>65532)flush();
  Key key(reinterpret_cast<const char*>(&v[j]),sizeof(Vertex));
  auto [it,inserted]=table.emplace(key,static_cast<unsigned short>(unique.size()));
  if(inserted)unique.push_back(v[j]);
  indices.push_back(it->second);
 }
 flush();return m;
}
vector<Vertex> readPartVertices(Str name){
 ifstream f("assets/"+name+".mesh",ios::binary|ios::ate);if(!f)throw runtime_error(name);
 vector<Vertex> v(size_t(f.tellg())/sizeof(Vertex));f.seekg(0);f.read((char*)v.data(),v.size()*sizeof(Vertex));
 return v;
}
vector<Vertex> rectangularMesh(V size){
 const int cells[]={SoftBody::NX-1,SoftBody::NY-1,SoftBody::NZ-1};
 vector<Vertex> triangles;
 for(int axis=0;axis<3;++axis)for(int side:{-1,1}){
  int u=(axis+1)%3,v=(axis+2)%3;
  const array<int,6> order=side>0?array<int,6>{0,1,2,0,2,3}:array<int,6>{0,2,1,0,3,2};
  for(int row=0;row<cells[v];++row)for(int col=0;col<cells[u];++col){
   constexpr int du[]={0,1,1,0},dv[]={0,0,1,1};
   for(int corner:order){
    Vertex vertex{};
    vertex.p[axis]=side*size[axis]*.5f;
    vertex.p[u]=size[u]*(float(col+du[corner])/cells[u]-.5f);
    vertex.p[v]=size[v]*(float(row+dv[corner])/cells[v]-.5f);
    vertex.n[axis]=float(side);
    vertex.c=WHITE;
    triangles.push_back(vertex);
   }
  }
 }
 return triangles;
}
vector<Vertex> extrudedSectionMesh(int kind,V dim){
 vector<Vertex> triangles;
 auto vertex=[&](V point,V normal){
  triangles.push_back({{point.x(),point.y(),point.z()},{normal.x(),normal.y(),normal.z()},WHITE});
 };
 constexpr int segments=SoftBody::NZ-1;
 V center=sectionCentroid(kind,dim);
 for(int i=0;i<Procedural::sectionSides(kind);++i){
  V a=Procedural::sectionPoint(kind,i)*dim,b=Procedural::sectionPoint(kind,i+1)*dim;
  V normal=(b-a).cross(Z).normalized();
  for(int j=0;j<segments;++j){
   V lo=Z*(dim.z()*(float(j)/segments-.5f));
   V hi=Z*(dim.z()*(float(j+1)/segments-.5f));
   for(V point:{a+lo,b+lo,b+hi,a+lo,b+hi,a+hi})vertex(point,normal);
  }
  V end=Z*(dim.z()*.5f);
  for(V point:{center+end,a+end,b+end})vertex(point,Z);
  for(V point:{center-end,b-end,a-end})vertex(point,-Z);
 }
 return triangles;
}
vector<Vertex> catalogVertices(int kind){
 if(kind==GeneratedTube){
  Part sample;sample.k=kind;
  vector<Vertex> surface;
  for(const auto& wall:Procedural::tubeWalls(sample)){
   auto mesh=rectangularMesh(wall.size);
   for(auto& vertex:mesh)for(int axis=0;axis<3;++axis)vertex.p[axis]+=wall.center[axis];
   surface.insert(surface.end(),mesh.begin(),mesh.end());
  }
  return surface;
 }
 if(generatedSection(kind))return extrudedSectionMesh(kind,defs[kind].size);
 return generatedPart(kind)?rectangularMesh(defs[kind].size):readPartVertices(defs[kind].file);
}
struct Renderer {
 #include "forge_render.inl"
 Shader shader{};Material mat{},depth{};RenderTexture shadow{};
 Mesh models[Count],cube,plane,sphere,roundShadow;
 vector<Mesh> gpu[Count],hands[6];
 Mesh rings[3]{},waterMesh{};
 RenderTexture horizon{};
 int modeLoc=-1;
 void part(int kind,T t,V scale,int color){
  for(const auto& mesh:gpu[kind])draw(mesh,t,scale,color,0);
 }
 void part(const Part& p,T t,int color){
  if(p.forged()){
   for(auto& mesh:forgeModel(p).batches)draw(mesh,t,p.scale,color,0);
   return;
  }
  if(!Procedural::compoundProfile(p.k)){part(p.k,t,p.scale,color);return;}
  Procedural::eachBox(p,[&](const PartBox& box){
   part(GeneratedBlock,t*pos(box.center),box.size/defs[GeneratedBlock].size,color);
  });
 }
 RenderTexture icons[Count],vehicles[size(titles)]{};
 float sectionTop=10000;
 int liftStop=-1;
 bool casting=false;int style=0,mode=-1;V sun=V(5,8,-4).normalized();
 Camera3D cam{};
 V eye=O,forward=-Z;
 float halfCone=0;
 // Conservative enclosing cone for the viewport. Keep large objects at its edges.
 bool visible(V p,float r,float range)const{
  V delta=p-eye;float d2=delta.length2();
  if(d2>(range+r)*(range+r))return false;
  float z=delta.dot(forward);
  if(z < -r)return false;
  float limit=max(0.f,z)*halfCone+r*(1.f+halfCone);
  return d2-z*z<=limit*limit;
 }
 bool showFPS=false;
 // A directional light is translation invariant. For a rigid flying assembly
 // with no terrain in its light volume, reuse a shadow only while the actual
 // caster poses still match. Editing, damage and landing invalidate the cache.
 struct Caster {int kind;V location,scale;Q q;};
 vector<Caster> previousCasters,currentCasters;
 Matrix cachedVP{};
 V cachedCenter=O;
 float cachedSpan=0;
 unsigned long cachedSession=0;
 unsigned long shadowPasses=0;
 bool reuseShadow(Plan& plan,Simulation* s,V center,float span,int selection){
  if(selection<0||(s&&(center.y()<72||!s->pads.empty()||s->maxDent>.001f||s->pull.id||!s->broken.empty()||s->plan.vertical()||s->plan.count(Pusher)||s->plan.count(Duct)))){
   previousCasters.clear();return false;
  }
  unsigned long key=s?s->runId:0;
  bool reuse=!plan.parts.empty()&&key==cachedSession&&previousCasters.size()==plan.parts.size()
    &&abs(span-cachedSpan)<.0001f;
  currentCasters.clear();
  for(auto& a:plan.parts){
   T t=s?s->pose(a,true):a.local();
   if(s&&isWheel(a.k)){
    const Wheel& w=s->wheels.at(a.id);
    t=s->visualBase(a.parent)*a.local()*pos(Y*w.travel,Q(Y,w.turn));
   }
   if(s&&a.k==Airbrake&&s->braking)t=t*pos(-Z*.32f,Q(X,-1.23f))*pos(Z*.32f);
   if(s&&a.k==Flaps)t=t*pos(-Z*.185f,Q(X,s->flapAngle))*pos(Z*.185f);
   Caster caster{a.k,t.getOrigin()-center,a.scale,t.getRotation()};
   if(reuse){
    const auto& old=previousCasters[currentCasters.size()];
    reuse=old.kind==caster.kind&&old.scale==caster.scale
      &&(old.location-caster.location).length2()<.000004f&&abs(old.q.dot(caster.q))>.9999998f;
   }
   currentCasters.push_back(caster);
  }
  if(!reuse){
   previousCasters.swap(currentCasters);cachedSpan=span;cachedCenter=center;cachedSession=key;
  }
  return reuse;
 }
 void close(){if(waterMesh.vertexCount)UnloadMesh(waterMesh);pruneForge(true);for(auto& icon:vehicles)if(icon.id)UnloadRenderTexture(icon);for(auto& set:hands)for(auto& mesh:set)UnloadMesh(mesh);buffers.clear();for(auto& [k,set]:cuts)for(auto& mesh:set)if(mesh.vaoId)UnloadMesh(mesh);cuts.clear();}
 void integer(const char* name,int i){SetShaderValue(shader,GetShaderLocation(shader,name),&i,SHADER_UNIFORM_INT);}
 void scalar(const char* name,float i){SetShaderValue(shader,GetShaderLocation(shader,name),&i,SHADER_UNIFORM_FLOAT);}
 void point(const char* name,V v){Vector3 a=rv(v);SetShaderValue(shader,GetShaderLocation(shader,name),&a,SHADER_UNIFORM_VEC3);}
 void init(){
  shader=LoadShader("assets/surface.vs","assets/surface.fs");
  if(shader.id==rlGetShaderIdDefault())throw runtime_error("GLSL");
  scalar("damage",-1);shader.locs[SHADER_LOC_MAP_EMISSION]=GetShaderLocation(shader,"shadows");
  mat=LoadMaterialDefault();depth=LoadMaterialDefault();mat.shader=shader;
  depth.shader=LoadShader("assets/surface.vs","assets/depth.fs");
  sunGrid.init(depth.shader);viewGrid.init(shader);
  shadow=LoadRenderTexture(2048,2048);
  shadow.depth.id=rlLoadTextureDepth(2048,2048,false);
  rlFramebufferAttach(shadow.id,shadow.depth.id,RL_ATTACHMENT_DEPTH,RL_ATTACHMENT_TEXTURE2D,0);
  mat.maps[MATERIAL_MAP_EMISSION].texture=shadow.depth;
  roundShadow=GenMeshCylinder(.5f,1.f,20);
  cube=GenMeshCube(1,1,1);plane=GenMeshPlane(1,1,1,1);sphere=GenMeshSphere(1,20,28);
  modeLoc=GetShaderLocation(shader,"mode");
  for(int k=0;k<Count;k++)models[k]=partMesh(catalogVertices(k),gpu[k]);
  for(int i=0;i<6;i++){
   auto cpu=partMesh(readPartVertices("hand"+num(i)),hands[i]);
   MemFree(cpu.vertices);MemFree(cpu.normals);MemFree(cpu.colors);
  }
  makeRings();
  // Bake the stationary horizon once. At 12,288 samples per revolution the
  // angular detail exceeds the chase camera's pixel density on this Retina display.
  horizon=LoadRenderTexture(12288,512);
  if(!IsRenderTextureValid(horizon))throw runtime_error("horizon texture");
  BeginTextureMode(horizon);ClearBackground(BLACK);
  BeginShaderMode(shader);point("sun",sun);integer("studio",0);integer("mode",6);
  DrawRectangle(0,0,12288,512,WHITE);
  EndShaderMode();EndTextureMode();
  SetTextureFilter(horizon.texture,TEXTURE_FILTER_BILINEAR);
  SetTextureWrap(horizon.texture,TEXTURE_WRAP_CLAMP);
  mat.maps[MATERIAL_MAP_ALBEDO].texture=horizon.texture;
  for(int i=0;i<Count;i++){
   icons[i]=LoadRenderTexture(160,112);
   BeginTextureMode(icons[i]);ClearBackground(BLANK);
   V d=defs[i].size;
   Camera3D cam={rv(V(3,2,-4)),rv(O),rv(Y),max({d.x()*.83f,d.y()*.95f,d.z()*.78f})*1.49f,CAMERA_ORTHOGRAPHIC};
   BeginMode3D(cam);setup(cam,2);part(i,pos(),ONE,paints[0]);EndMode3D();
   EndTextureMode();SetTextureFilter(icons[i].texture,TEXTURE_FILTER_BILINEAR);
  }
 }
 void makeVehicleIcons(){
  for(int k=0;k<size(titles);++k){
   Plan plan;plan.preset(k);if(plan.parts.empty())continue;
   V lo=ONE*1e4f,hi=-lo;
   for(auto& a:plan.parts){lo.setMin(a.p-a.extent());hi.setMax(a.p+a.extent());}
   V center=(lo+hi)*.5f;
   V dir=V(1.33,.68,-1).normalized();
   V right=dir.cross(Y).normalized(),up=right.cross(dir);
   float span=0;
   for(auto& a:plan.parts){
    V delta=a.p-center,extent=a.extent();
    span=max(span,abs(up.dot(delta))+up.absolute().dot(extent));
    span=max(span,(abs(right.dot(delta))+right.absolute().dot(extent))*.61f);
   }
   auto& rt=vehicles[k];rt=LoadRenderTexture(192,116);
   Camera3D c={rv(center+dir*56),rv(center),rv(Y),span*2.08f,CAMERA_ORTHOGRAPHIC};
   BeginTextureMode(rt);ClearBackground(BLANK);BeginMode3D(c);setup(c,2);
   solids(plan,nullptr,0,nullptr);
   EndMode3D();EndTextureMode();SetTextureFilter(rt.texture,TEXTURE_FILTER_BILINEAR);
  }
 }
 void setup(Camera3D c,int s){
  mode=-1;style=s;cam=c;integer("studio",s);point("sun",sun);point("eye",vec(c.position));scalar("alpha",1);scalar("focus",0);
 }
 void draw(Mesh m,T t,V scale,int color,int kind=1){
  auto q=t.getRotation();Matrix a=MatrixMultiply(MatrixScale(scale.x(),scale.y(),scale.z()),QuaternionToMatrix({q.x(),q.y(),q.z(),q.w()}));
  V p=t.getOrigin();a.m12=p.x();a.m13=p.y();a.m14=p.z();
  if(casting){DrawMesh(m,depth,a);return;}
  if(kind!=mode){mode=kind;SetShaderValue(shader,modeLoc,&mode,SHADER_UNIFORM_INT);}
  mat.maps[0].color=rgb(color);
  DrawMesh(m,mat,a);
 }
 void box(T t,V d,int color){draw(cube,t,d,color);}
 void bar(V a,V b,float w,int color){
  V v=b-a;if(v.length2()<.00001)return;
  box(pos((a+b)*.5,shortestArcQuat(Y,v.normalized())),V(w,v.length(),w),color);
 }
 #include "skin.inl"
 #include "fragments.inl"
 void deckSign(V p,int value,int colour,float scale){
  // Raised seven-segment numerals on the south face of the deck.
  box(pos(p),V(3.24,2.38,.13)*scale,0x172639);
  box(pos(p+Y*1.11f*scale+Z*.09f),V(3.24,.15,.07)*scale,colour);
  constexpr int mask[]={63,6,91,79,102,109,125,7,127,111};
  for(int n=0;n<2;n++){
   int digit=n?value%10:value/10;
   for(int j=0;j<7;j++)if(mask[digit]&(1<<j)){
    float x=(n?.67f:-.67f)+(j==1||j==2?.43f:j==4||j==5?-.43f:0.f);
    float y=j==0?.79f:j==3?-.79f:j==6?0.f:j==1||j==5?.4f:-.4f;
    bool horizontal=j==0||j==3||j==6;
    draw(cube,pos(p+V(x,y,.098f)*scale),(horizontal?V(.78,.13,.04):V(.13,.72,.04))*scale,0xfff3ca,4);
   }
  }
 }
 void prop(Prop& o){
  T t=o.body?o.body->getWorldTransform():o.t;
  if(t.getOrigin().y()>sectionTop)return;
  float radius=o.size.length()*.5f;
  if(!casting&&!visible(t.getOrigin(),radius,o.kind==1?98.f:620.f))return;
  float d=(t.getOrigin()-vec(cam.position)).length();
  if(casting&&d>42.f+radius)return;
  if(!casting&&o.mass==0){
   V view=vec(cam.position)-vec(cam.target);
   float len=view.length();
   if(len>2&&len<52&&d<len+o.size.length()){
    auto h=GetRayCollisionBox({cam.position,rv(-view/len)},{rv(t.getOrigin()-o.size*.5),rv(t.getOrigin()+o.size*.5)});
    if(h.hit&&h.distance<len-.4)return;
   }
  }
  if(o.kind==1){part(Cone,t,ONE,o.color);return;}
  box(t,o.size,o.color);
  if(casting||d>210.f)return;
  if(o.kind==41){
   for(int j=0;j<5;j++)box(t*pos({0,-2.875f+j*1.23f,0}),{.124,.62,.124},0xff4716);
   box(t*pos({0,-3.18,0}),{.65,.24,.65},0x495663);
   draw(sphere,t*pos(Y*3.34f),ONE*.115f,0xff773f,4);
  }else if(o.kind==30||o.kind==45){
   int i=int(roundf((t.getOrigin().y()+.22f)/5));
   int color=Heights::colour(i);
   float width=o.size.x();
   box(t*pos({0,0,46.028}),{width,.34,.061},color);
   for(int sign:{-1,1})box(t*pos({(width*.5f+.02f)*sign,0,0}),{.054,.29,92},color);
   if(o.kind==30&&d<213&&eye.z()>63)deckSign(t*V(12,-.44,46.38),i+1,color,.89);
   if(abs(eye.y()-t.getOrigin().y())<7.5f&&d<94){
    for(int j=0;j<5;j++)for(int k=-1;k<=1;k++)
     draw(cube,t*pos({k*width*.32f,-.265f,-39.f+17*j}),{4.7,.068,.23},0xfff3cf,4);
    if(o.kind==30)deckSign(t*V(0,-2.61,9.7),i,Heights::colour(i-1),.56);
   }
  }else if(o.kind==31){
   int near=int(eye.y()/5);
   for(int i=max(0,near-2);i<min(16,near+3);i++){
    T level=pos({t.getOrigin().x(),i*5.f+1.1f,t.getOrigin().z()});
    box(level,{1.07,1.14,1.07},Heights::colour(i));
    for(int j=-1;j<=1;j++)box(level*pos(Y*(.347f*j)),{1.082,.109,1.082},0x192331);
   }
  }else if(o.kind==43){
   for(int s:{-1,1}){
    box(t*pos({s*7.52f,.224,0}),{.768,.02,21.94},0xffb126);
    for(int i=-6;i<=6;i++)box(t*pos({s*7.51f,.239f,i*1.62f},Q(Y,.5f)),{.78,.013,.54},0x1e2732);
    for(int j=-1;j<=1;j++)box(t*pos({1.22f*s,.235f,j*3.5f},Q(Y,-.46f*s)),{2.84,.022,.362},0xffcb43);
   }
  }else if(o.kind==42||o.kind==48){
   for(int s:{-1,1})box(t*pos({0,.228f,s*(o.size.z()*.5f-.53f)}),{o.size.x(),.013,.29},0x77eee9);
   if(o.kind==48)box(t*pos(Y*.23f),{.42,.022,o.size.z()},0x348bff);
  }else if(o.kind==49){
   for(int side:{-1,1}){
    for(int dir:{-1,1}){
     draw(cube,t*pos({dir*4.48f,0,side*.33f}),{.19f,9.16f,.08f},0xe4f6ff,4);
     draw(cube,t*pos({0,dir*4.48f,side*.33f}),{8.97f,.19f,.08f},0xe4f6ff,4);
    }
    draw(cube,t*pos({-1.96f*side,0,side*.33f}),{1.37f,6.83f,.08f},0xfffffb,4);
    for(float y:{2.77f,-.21f})draw(cube,t*pos({-.08f*side,y,side*.33f}),{3.96f,1.29f,.08f},0xfffffb,4);
    draw(cube,t*pos({1.91f*side,1.28f,side*.33f}),{1.35f,3.54f,.08f},0xfffffb,4);
   }
  }else if(o.kind==47){
   for(int j=0;j<=16;j++){
    float y=j*5.f;
    if(y>sectionTop)break;
    int light=j==liftStop?0x67ff97:0xff7846;
    draw(cube,pos({t.getOrigin().x(),y+.79f,t.getOrigin().z()}),{.67,.44,.67},light,4);
    if(d<112&&t.getOrigin().x()<666&&t.getOrigin().z()<80&&abs(eye.y()-y)<12){
     draw(cube,pos({666,y+.023f,69.62f}),{15.85f,.035f,.43f},light,4);
     for(int s:{-1,1})for(int arrow=0;arrow<2;arrow++)
      box(pos({666+s*1.07f,y+.025f,61.f+4*arrow},Q(Y,.46f*s)),{2.57,.026,.41},0xffbd3b);
    }
   }
  }else if(o.kind==46){
   for(int j=-4;j<=4;j++)box(t*pos({j*1.1f,0,.512f},Q(Z,.32f)),{.35,1.19,.042},0x222937);
  }else if(o.kind==32){
   for(int s:{-1,1}){
    box(t*pos({s*(o.size.x()*.5f-.464f),.185f,0}),{.25,.012,o.size.z()},0xffad27);
    for(int j=-1;j<2;j++)box(t*pos({1.22f*s,.192f,j*3.5f},Q(Y,-.46f*s*(o.t.getBasis()*Y).z()/max(.001f,abs((o.t.getBasis()*Y).z())))),{2.84,.015,.362},0xffcb43);
   }
  }else if(o.kind==34){
   for(int j=-2;j<=2;j++)draw(cube,t*pos({j*6.f,.164,.205}),{2.717,.106,.065},0xfffaca,4);
  }else if(o.kind==35){
   box(t*pos({0,6.52,0}),{4.6,.47,.86},0x253345);
   draw(cube,t*pos({0,6.49,0}),{4.3,.24,.89},0xfffaeb,4);
  }else if(o.kind==2){
   if(d>78.f)return;
   for(int s:{-1,1})for(int a:{-1,1}){
    box(t*pos({s*.42f,0,a*.478f}),{.092,1,.056},0x785333);
    box(t*pos({a*.476f,s*.38f,0}),{.065,.08,1.01},0x86613f);
    box(t*pos({s*.37f,.485,0}),{.063,.055,1},0x67432a);
   }
  }else if(o.kind==6){
   for(int i=-18;i<=18;i++)for(int j=0;j<2;j++)
    box(t*pos({i*.55f,j*.55f-.275f,.27}),{.55,.55,.04},(i+j)%2?0xf9f8ef:0x161b1f);
  }else if(o.kind==27){
   for(int i=0;i<6;i++)for(int j=0;j<7;j++)
    box(t*pos({(i-2.5f)*.39f,(j-3)*.395f,.589f}),{.39,.395,.034},(i+j)%2?0xffab2b:0x272b31);
  }else if(o.kind==5){
   int cols=max(1,int(o.size.x()/.8f));
   float width=(o.size.x()-.08f)/cols;
   for(int i=0;i<cols;i++)for(int j=0;j<5;j++)box(t*pos({(i-.5f*(cols-1))*width,j*.82f-1.6f,.811}),{width-.002f,.815,.035},(i+j)%2?0xf9ac23:0x24262a);
  }else if(o.kind==3&&d<105){
   for(int i=-17;i<=17;i++)box(t*pos({t.getOrigin().x()>0?-1.57f:1.57f,0,i*.34f}),{.084,2.6,.147},o.color);
   for(int i:{-1,1})box(t*pos({0,i*1.33f,0}),{3.28,.116,12.1},0x383e41);
  }else if(o.size.y()<.6&&o.size.z()>3){
   for(int s:{-1,1})box(t*pos({s*(o.size.x()*.5f-.178f),o.size.y()*.5f,0}),{.17,.02,o.size.z()},0xffad29);
  }
 }
 void landscape(const Climate& air){
  Q facing(Y,-air.bearing);

  for(int i=0;i<8;i++){
   V p((i%2?-1:1)*(58.f+13*(i%3)),0,19.f-i*23.f);
   if(!visible(p+Y*21,23,970))continue;
   box(pos(p+Y*14),{.86,28,.86},0xf8f8ef);
   box(pos(p+Y*28,facing),{1.4,1.5,3.8},0xe4e4dc);
   for(int k=0;k<3;k++){
    Q q=facing*Q(Z,k*2*PI/3+air.turbine+i*.77f);
    box(pos(p+Y*28+quatRotate(facing,Z*2)+quatRotate(q,Y*7),q),{.57,14,.24},0xf9f8ef);
   }
  }
  for(int i=-3;i<=3;i++){
   V p(i*17,0,62);
   if(!visible(p+Y*4,15,970))continue;
   box(pos(p+Y*4),{16.9,8,19},0x818994);
   box(pos(p+Y*4-Z*9.51),{12,6.68,.15},0x374555);
   box(pos(p+Y*7.5-Z*9.65),{16.9,.51,.4},0xf78428);
  }
 }
 void solids(Plan& plan,Simulation* sim,int selection,const Part* ghost,bool guest=false,int copies=1,int growthCm=0){
  if(sim&&!guest)for(auto* s:sim->world.residents)if(s!=sim){
   if(!s->pieceCount()&&!s->jointsLost()&&s->pads.empty()&&s->links.size()==1){
    V origin=s->origin();
    float radius=(s->frames[0].hi-s->frames[0].lo).length()+1;
    if(!casting&&!visible(origin,radius,590))continue;
    if(casting&&(origin-vec(cam.target)).length()>radius+48)continue;
   }
   solids(s->plan,s,-1,nullptr,true);
  }
  for(auto& a:plan.parts){
   T t=sim?sim->surfacePose(a,true):a.local();



   if(sim&&!casting&&a.k==Beacon&&!sim->broken.count(a.id)&&fmodf(sim->clock,1.f)<.34f)
    draw(sphere,t*pos(Y*.022f),a.scale*V(.161,.117,.161),0xffbd36,4);


   if(selection==a.id&&!casting)scalar("focus",.88);
   // The hub, tread and engine internals do not need individual shadow draws.
   if(casting&&isWheel(a.k)&&(!sim||(!sim->fragments.count(a.id)&&sim->soft.at(a.id).deflection<.047f))){
    T axis=t*pos(X*(a.size().x()*.5f),Q(Z,PI/2));
    draw(roundShadow,axis,V(a.size().y(),a.size().x(),a.size().z()),0);
    continue;
   }
   if(casting&&sim&&!sim->fragments.count(a.id)&&sim->soft.count(a.id)&&sim->soft.at(a.id).deflection<.01f&&(a.k==Diesel||a.k==Engine||a.k==Electric||a.k==V8||a.k==Twin)){
    box(t,a.size()*.91f,0);continue;
   }
   auto skin=buffers.find({sim?sim->runId:0,a.id});
   if(sim&&a.k==Cushion)t=pos(skin->second.origin);
   if(sim&&!casting&&sim->stress)scalar("damage",a.k==Cushion?sat(sim->pads.at(a.id).strain*4):1-sim->condition(a.id));
   bool marked=sim&&!casting&&sim->scars.count(a.id);
   if(marked){
    auto& impacts=sim->scars.at(a.id);
    int n=int(impacts.size());
    SetShaderValueV(shader,GetShaderLocation(shader,"marks[0]"),impacts.data(),SHADER_UNIFORM_VEC4,n);
    SetShaderValue(shader,GetShaderLocation(shader,"markCount"),&n,SHADER_UNIFORM_INT);
   }
   if(sim&&skin!=buffers.end())draw(skin->second.mesh,t,a.scale,paints[a.paint],0);
   else{
    auto& grid=casting?sunGrid:viewGrid;
    auto* body=sim?&sim->soft.at(a.id):nullptr;
    bool deform=body&&!Procedural::compoundProfile(a.k)&&(body->deflection>.00045f||sim->stress);
    if(deform)grid.set(*body,a);
    if(sim&&sim->fragments.count(a.id))drawFragments(a,sim->fragments.at(a.id));
    else part(a,t,paints[a.paint]);
    if(deform)grid.clear();
   }
   if(marked){int zero=0;SetShaderValue(shader,GetShaderLocation(shader,"markCount"),&zero,SHADER_UNIFORM_INT);}
   if(sim&&!casting&&sim->stress)scalar("damage",-1);
   if(a.k==TailLamp&&sim&&!sim->broken.count(a.id)&&sim->braking&&!casting)for(int s:{-1,1})
    draw(cube,t*pos({s*.5f,0,.113}),{.52,.083,.01},0xff2323,4);
   if(selection==a.id&&!casting)scalar("focus",0);
   if(!sim||!sim->broken.count(a.id)){
    if(a.k==Fender){
     for(int s:{-1,1})bar(t*V(0,.14,s*.29f),t*V(a.p.x()>0?-.38:.38,-.31,s*.29f),.048,0x59606b);
    }
    if(a.k==Spoiler){
     for(int s:{-1,1})bar(t*V(s*.58,-.15,0),t*V(s*.58,-.51,-.49),.071,0x454954);
    }
    if(eProp(a.k))bar(t*V(0,0,-.12),t*V(0,0,-.44),.13,0x697683);
    if(a.k==Rocket||a.k==Jet){
     box(t*pos({0,-.076,-.632}),{.327,.27,.39},0x383e47);
     if(a.k==Rocket)box(t*pos({0,-.193,-.548}),{.43,.152,.774},0x4c5560);
    }
    if(a.k==Stabilizer){
     for(int s:{-1,1})bar(t*V(s*.63,0,0),t*V(s*.63,-.88,-.43),.076,0x5d6570);
    }
   }
   if(a.k==Engine&&(!sim||!sim->broken.count(a.id))){
    for(int s:{-1,1}){
     box(t*pos({s*.256f,-.243,0}),{.105,.206,.73},0x383d46);
     bar(t*V(s*.28,-.291,.31),t*V(s*.562,-.364,.33),.069,0x939fa5);
    }
   }
   if(!a.detached&&isWheel(a.k)&&(!sim||!sim->broken.count(a.id))){
    T ref=sim?sim->visualBase(a.parent):pos();
    V p=t.getOrigin(),end=ref*(a.p+X*(a.p.x()>0?-.44:.44)+Y*.118);
    bar(p,end,.086,0x646c77);
   }
   if(!a.detached&&a.k==Tipper&&sim&&!sim->links.at(a.group()).torn){
    for(int s:{-1,1}){
     V base=sim->visualBase()*(a.p+V(.74f*s,-.93f,-.19f));
     V top=t*V(.74f*s,-.64f,-1.34f);
     bar(base,base.lerp(top,.57f),.155,0x35444c);bar(base.lerp(top,.57f),top,.099,0xcacdd0);
    }
   }
   if(!a.detached&&a.k==Ram&&sim&&!sim->links.at(a.group()).torn){
    V start=sim->visualBase(a.parent)*(a.p-quatRotate(a.q,Y*.42));
    bar(start,t.getOrigin(),.14,0xc0c7ca);
   }
  }
  if(guest)return;
  if(sim&&sim->plan.zone==6&&!casting){
   for(int side:{-1,1}){
    float x=368+.76f*side;
    box(pos({x,.008f,eye.z()}),{.13,.027,1130},0x9ca8b1);
   }
  }
  if(sim&&(!casting||cam.position.y<65.f||sim->space->lift.deck))for(auto& o:sim->props)prop(o);
  if(sim&&!casting){
   // Draw opaque geometry first. Only the uncovered pixels need terrain or sky.
   float altitude=max(0.f,eye.y());
   float width=4096.f+20.f*altitude;
   V ground(128.f*roundf(eye.x()/128.f),-.004f,128.f*roundf(eye.z()/128.f));
   draw(plane,pos(ground),V(width,1,width),0,2);
   rlDisableDepthMask();
   rlDisableBackfaceCulling();
   draw(cube,pos(eye),ONE*128,0,3);
   rlEnableBackfaceCulling();
   rlEnableColorBlend();BeginBlendMode(BLEND_ADDITIVE);
   for(auto& a:plan.parts)if(!sim->broken.count(a.id)&&sim->thrustFactor(a)>0&&(a.k==Bell||a.k==Rocket||gasJet(a.k)||a.k==Thruster))exhaust(sim->pose(a,true),a,sim->output[a.id],sim->clock);
   rlEnableDepthMask();EndBlendMode();
   if(sim->space->waterEnabled&&abs(eye.x()-551)<470&&abs(eye.z()+333)<470){
    if(!waterMesh.vertexCount)waterMesh=GenMeshPlane(1,1,80,80);
    rlDisableDepthMask();rlDisableBackfaceCulling();
    scalar("wake",sat(abs(sim->speed)*.18f));
    draw(waterMesh,pos({570,7.1f,-345}),{39,1,39},0,7);
    draw(waterMesh,pos({530,1.2f,-310}),{36,1,28},0,7);
    rlEnableBackfaceCulling();rlEnableDepthMask();
   }
  }
  if(ghost&&!casting){
   rlEnableColorBlend();
   scalar("alpha",.62);scalar("focus",.62);
   for(int index=0;index<copies;++index){
    Part preview=Procedural::rowPart(*ghost,index,copies,growthCm);
    part(preview,preview.local(),0x84f4bb);
   }
   scalar("alpha",1);scalar("focus",0);
  }
 }
 void scene(Camera3D camera,Plan& plan,Simulation* sim,int selection,Part* ghost,V center,int copies=1,int growthCm=0){
  pruneForge();
  skins(sim);scalar("damage",-1);
  auto c=sim?sim->space->climate:Climate{};
  float a=c.hour*PI/12;
  sun=sim?V(sinf(a),max(.26f,abs(cosf(a))),-.45f).normalized():V(5,8,-4).normalized();
  point("climate",V(c.sun(),c.cloud(),c.wet()));scalar("timeOfRun",c.time);point("advection",c.advection);
  point("weather",V(c.hour,c.weather==4,c.weather==3));
  point("headPos",sim?(sim->marineHull?sim->visualBase()*sim->plan.center():sim->visualBase().getOrigin()):O);
  point("headDir",sim&&!sim->links[0].retired&&sim->count(Seat)?sim->visualBase().getBasis()*-Z:O);
  float span=sim?39.f:clamp(camera.fovy==0?10.f:(vec(camera.position)-center).length()*1.35f,7.f,50.f);
  cam=camera;
  liftStop=-1;
  if(sim){
   const auto& lift=sim->space->lift;
   if(lift.deck&&lift.ready(lift.target))liftStop=lift.target;
  }
  Camera3D light={rv(center+sun*55),rv(center),rv(Y),span,CAMERA_ORTHOGRAPHIC};
  rlDisableColorBlend();
  Matrix vp;
  if((!sim||(sim->world.residents.size()==1&&!sim->space->lift.deck))&&reuseShadow(plan,sim,center,span,selection)){
   V delta=cachedCenter-center;
   vp=MatrixMultiply(MatrixTranslate(delta.x(),delta.y(),delta.z()),cachedVP);
  }else{
   casting=true;rlSetClipPlanes(.1,130);++shadowPasses;
   BeginTextureMode(shadow);ClearBackground(WHITE);BeginMode3D(light);
   cachedVP=vp=MatrixMultiply(rlGetMatrixModelview(),rlGetMatrixProjection());
   solids(plan,sim,-1,nullptr);EndMode3D();EndTextureMode();
   casting=false;
  }
  eye=vec(camera.position);forward=(vec(camera.target)-eye).normalized();
  float aspect=(float)GetScreenWidth()/max(1,GetScreenHeight());
  halfCone=tanf(camera.fovy*.5f*DEG2RAD)*sqrtf(1+aspect*aspect);
  rlSetClipPlanes(.04,sim?1800.f+9.f*max(0.f,eye.y()):750.f);
  BeginMode3D(camera);setup(camera,sim?0:1);
  SetShaderValueMatrix(shader,GetShaderLocation(shader,"lightVP"),vp);
  scalar("span",span*7.6f);
  if(sim){
   landscape(sim->space->climate);flightRings(*sim);
   if(plan.zone==1&&!plan.aviation()){
    for(int s:{-1,1}){
     V base(130+11.59f*s,0,160-Sprint::finish);
     box(pos(base+Y*2.35f),{.28,4.7,.28},0x222930);
     for(int j=0;j<4;j++)for(int k=0;k<7;k++)
      box(pos(base+V((.28f+.47f*j)*s,4.4f-.47f*k,0)),{.47,.47,.12},(j+k)%2?0xf9f8ef:0x151b20);
    }
   }
   if(plan.zone==5){
    const auto& lap=sim->race;
    V side=Circuit::right(Circuit::length*lap.next/Circuit::sectors);
    for(int s:{-1,1}){
     V base=lap.goal()+side*(9.77f*s);
     draw(cube,pos(base+Y*2.35f),{.28,4.7,.28},0x35efcb,4);
     for(int k:{-1,1})bar(base+Y*3,base+side*s+Y*(3+.85f*k),.25,0x1c5548);
    }
   }
  }
  if(!sim)draw(plane,pos(V(0,-.004,0)),V(5900,1,5900),0,2);
  solids(plan,sim,selection,ghost,false,copies,growthCm);
  EndMode3D();rlEnableColorBlend();

 }
};
