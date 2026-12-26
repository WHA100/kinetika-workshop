struct SkinBuffer {
 Mesh mesh{};int revision=-1;V origin=O;float blend=-1;
 vector<V> samples,normals;
 // A shared corner may have several distinct normals and materials. Sample
 // its position only once per frame and retain each face's own lighting.
 vector<int> corners,uniqueSamples;
 vector<V> positions;
 ~SkinBuffer(){if(mesh.vaoId)UnloadMesh(mesh);}
 void create(Mesh src,const Part& part){
  vector<Color> cols;
  auto split=[&](auto& split, V a,V b,V c,V na,V nb,V nc, Color color,int depth)->void{
   V mid=(a+b)*.5f,mid2=(a+c)*.5f,mid3=(b+c)*.5f;
   if(depth>0&&max({(a-b).length2(),(a-c).length2(),(b-c).length2()})>.0625f){
    V n1=(na+nb)*.5f,n2=(na+nc)*.5f,n3=(nb+nc)*.5f;
    split(split,a,mid,mid2,na,n1,n2,color,depth-1);
    split(split,mid,b,mid3,n1,nb,n3,color,depth-1);
    split(split,mid2,mid3,c,n2,n3,nc,color,depth-1);
    split(split,mid,mid3,mid2,n1,n3,n2,color,depth-1);return;
   }
   samples.insert(samples.end(),{a,b,c});normals.insert(normals.end(),{na,nb,nc});
   cols.insert(cols.end(),3,color);
  };
  auto get=[](float* p){return V(p[0],p[1],p[2]);};
  for(int i=0;i<src.vertexCount;i+=3){
   float* v=src.vertices+i*3,*n=src.normals+i*3;Color col;memcpy(&col,src.colors+4*i,4);
   // Duplicate the central seam in material space. Before rupture both
   // faces follow one lattice. Afterwards neither face bridges the tear.
   int depth=src.vertexCount>25000?0:src.vertexCount>8000?1:3;
   for(int side:{-1,1}){
    V q[5],nn[5];int count=0;
    for(int j=0;j<3;j++){
     int k=(j+1)%3;
     V a=get(v+j*3),b=get(v+k*3),na=get(n+j*3),nb=get(n+k*3);
     if(a.x()*side>=0){q[count]=a;nn[count++]=na;}
     if(a.x()*b.x()<0){
      float t=a.x()/(a.x()-b.x());
      q[count]=a.lerp(b,t);q[count].setX(0);nn[count++]=na.lerp(nb,t);
     }
    }
    for(int j=0;j<count;j++)if(abs(q[j].x())<1.e-6f)q[j].setX(side*.000001f);
    for(int j=2;j<count;j++)split(split,q[0],q[j-1],q[j],nn[0],nn[j-1],nn[j],col,depth);
   }
  }
  if(part.k==Cushion){
   unordered_map<string_view,int> lookup;
   corners.reserve(samples.size());
   for(int i=0;i<int(samples.size());i++){
    string_view key(reinterpret_cast<const char*>(&samples[i][0]),12);
    auto [it,inserted]=lookup.emplace(key,int(uniqueSamples.size()));
    if(inserted)uniqueSamples.push_back(i);
    corners.push_back(it->second);
   }
   positions.resize(uniqueSamples.size());
  }
  mesh.vertexCount=samples.size();mesh.triangleCount=mesh.vertexCount/3;
  mesh.vertices=(float*)MemAlloc(samples.size()*12);mesh.normals=(float*)MemAlloc(samples.size()*12);
  mesh.colors=(unsigned char*)MemAlloc(samples.size()*4);memcpy(mesh.colors,cols.data(),cols.size()*4);
  UploadMesh(&mesh,true);
 }
 template<class Field> void update(const Field& field,const Part& part){
  if(revision==field.revision)return;
  revision=field.revision;
  for(size_t n=0;n<uniqueSamples.size();n++){
   V p=samples[uniqueSamples[n]];
   positions[n]=p+field.displacement(p*part.scale)/part.scale;
  }
  for(size_t i=0;i<samples.size();i+=3){
   V v[3];
   for(int j=0;j<3;j++){
    if(!corners.empty())v[j]=positions[corners[i+j]];
    else{V p=samples[i+j];v[j]=p+field.displacement(p*part.scale)/part.scale;}
    memcpy(mesh.vertices+(i+j)*3,&v[j][0],12);
   }
   V n=(v[1]-v[0]).cross(v[2]-v[0]),old=(samples[i+1]-samples[i]).cross(samples[i+2]-samples[i]);
   Q q=Q::getIdentity();
   if(n.length2()>1.e-14&&old.length2()>1.e-14)q=shortestArcQuat(old.normalized(),n.normalized());
   for(int j=0;j<3;j++){V nn=quatRotate(q,normals[i+j]);memcpy(mesh.normals+(i+j)*3,&nn[0],12);}
  }
  UpdateMeshBuffer(mesh,0,mesh.vertices,mesh.vertexCount*12,0);
  UpdateMeshBuffer(mesh,2,mesh.normals,mesh.vertexCount*12,0);
 }
};
map<pair<unsigned long,int>,SkinBuffer> buffers;
void skins(Simulation* scene){
 if(!scene){buffers.clear();return;}
 auto& list=scene->world.residents;
 erase_if(buffers,[&](const auto& b){return none_of(list.begin(),list.end(),[&](auto* s){return s->runId==b.first.first;});});
 for(auto* sim:list)for(auto& [id,l]:sim->pads){
  auto& skin=buffers[{sim->runId,id}];
  if(skin.revision==l.revision&&skin.blend==sim->blend)continue;
  auto& a=*sim->plan.find(id);
  if(!skin.mesh.vaoId)skin.create(models[a.k],a);
  auto field=l.sample(sim->blend);
  skin.origin=field.origin;skin.blend=sim->blend;skin.revision=-1;
  skin.update(field,a);
 }
}
// Send just the displacement field. Indexed model buffers remain immutable,
// even on a train with dozens of constantly moving tyres.
struct GridUniforms {
 Shader shader{};int type=-1,dimensions=-1,delta=-1;
 void init(Shader s){
  shader=s;type=GetShaderLocation(s,"gridType");
  dimensions=GetShaderLocation(s,"dimensions");delta=GetShaderLocation(s,"delta[0]");
  if(type<0||dimensions<0||delta<0)throw runtime_error("Deformation shader");
 }
 void set(const SoftBody& body,const Part& a){
  static_assert(SoftBody::N==90);
  Vector3 offsets[SoftBody::N];
  for(int i=0;i<SoftBody::N;i++){
   auto& n=body.nodes[i];offsets[i]=rv((n.point()-n.start)/a.scale);
  }
  Vector3 dim=rv(defs[a.k].size);
  int kind=body.wheel?2:1;
  SetShaderValue(shader,type,&kind,SHADER_UNIFORM_INT);
  SetShaderValue(shader,dimensions,&dim,SHADER_UNIFORM_VEC3);
  SetShaderValueV(shader,delta,offsets,SHADER_UNIFORM_VEC3,SoftBody::N);
 }
 void clear(){int zero=0;SetShaderValue(shader,type,&zero,SHADER_UNIFORM_INT);}
} sunGrid,viewGrid;
void exhaust(T t,const Part& a,float level,float time){
 if(level<.01)return;
 bool bell=a.k==Bell,down=a.k==Thruster||bell;
 V noz=down?-Y:Z;
 T origin=t*pos(noz*a.scale*(bell?.614:down?.4:a.k==MicroJet?.553:.794),down?Q(X,PI/2):Q::getIdentity());
 float len=(bell?3.9f:a.k==Rocket?2.16f:down?.66f:1.13f)*level*(1+.068f*sinf(time*78));
 float r=(bell?.509f:down?.132f:a.k==Rocket?.185f:.258f)*sqrtf(level);
 for(int j=0;j<4;j++){
  float f=1-.206f*j;
  scalar("alpha",.28f+.203f*j);
  draw(sphere,origin*pos(Z*(len*f*.41)),V(r*f,r*f,len*f*.59),j==3?0xfff7ce:bell?(j?0xff9832:0xff5414):a.k==Rocket?(j?0xffab2b:0xff4c11):(j?0x71dfff:0x366cff),4);
 }
 scalar("alpha",1);
}
// One draw per visible ring, including the alternating marker colours.
void makeRings(){
 for(int k=0;k<3;k++){
  Mesh& ring=rings[k];ring.triangleCount=28*cube.triangleCount;ring.vertexCount=3*ring.triangleCount;
  ring.vertices=(float*)MemAlloc(ring.vertexCount*12);
  ring.normals=(float*)MemAlloc(ring.vertexCount*12);
  ring.colors=(unsigned char*)MemAlloc(ring.vertexCount*4);
  for(int j=0;j<28;j++){
   float phi=j*2*PI/28;
   Color c=rgb(k==0?0x48de92:k==1?(j%4?0xff752b:0xffe6a1):(j%4?0x489cbd:0xb8deec));
   Q q(Z,phi);
   for(int a=0;a<3*cube.triangleCount;a++){
    int i=j*3*cube.triangleCount+a;
    float* raw=cube.vertices+3*(cube.indices?cube.indices[a]:a);
    V p=quatRotate(q,V(13+.58f*raw[0],2.77f*raw[1],.44f*raw[2]));
    memcpy(ring.vertices+3*i,&p[0],12);memcpy(ring.normals+3*i,&Z[0],12);
    memcpy(ring.colors+4*i,&c,4);
   }
  }
  UploadMesh(&ring,false);
 }
}
void flightRings(Simulation& s){
 for(int i=0;i<size(gates);i++)if(visible(gates[i],14,780))
  draw(rings[i<s.gatesHit?0:i==s.gatesHit?1:2],pos(gates[i]),ONE,0xffffff,5);
}
