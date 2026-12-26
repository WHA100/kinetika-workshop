// Cut once per mesh type. Preserve the original material, normals and
// vertex positions, so the displacement shader still matches the instant
// of failure. The cells all share the original border vertices.
map<int,vector<Mesh>> cuts;
void drawFragments(const Part& a,const vector<Fragment>& pieces){
 auto& out=cuts[a.k];
 if(out.empty()){
  auto& src=models[a.k];Cut cut=Cut::layout(a.k);
  out.resize(cut.count());
  V dim=defs[a.k].size;
  struct Corner {V x,n;};
  for(int cell=0;cell<cut.count();cell++){
   V mid=dim*cut.middle(cell),half=dim*cut.size()*.5f;
   vector<Corner> poly,tmp,points;
   vector<Color> colors;
   auto clip=[&](int axis,float sign){
    tmp.clear();
    auto side=[&](V v){return (cut.material(v/dim)[axis]*dim[axis]-mid[axis])*sign-half[axis];};
    if(poly.empty())return;
    Corner prev=poly.back();
    for(auto& cur:poly){
     float d=side(prev.x),e=side(cur.x);
     if((d<=0)!=(e<=0)){
      float t=d/(d-e);
      tmp.push_back({prev.x.lerp(cur.x,t),prev.n.lerp(cur.n,t)});
     }
     if(e<=0)tmp.push_back(cur);
     prev=cur;
    }
    poly.swap(tmp);
   };
   for(int i=0;i<src.vertexCount;i+=3){
    poly.clear();
    for(int j=i;j<i+3;j++){
     auto p=src.vertices+j*3,n=src.normals+j*3;
     poly.push_back({V(p[0],p[1],p[2]),V(n[0],n[1],n[2])});
    }
    if(cell%cut.nx)clip(0,-1);
    if(cell%cut.nx+1<cut.nx)clip(0,1);
    if(cell/cut.nx%cut.nz)clip(2,-1);
    if(cell/cut.nx%cut.nz+1<cut.nz)clip(2,1);
    if(cell/(cut.nx*cut.nz))clip(1,-1);
    if(cell/(cut.nx*cut.nz)+1<cut.ny)clip(1,1);
    Color color;memcpy(&color,src.colors+4*i,4);
    for(int j=2;j<int(poly.size());j++){
     points.insert(points.end(),{poly[0],poly[j-1],poly[j]});colors.insert(colors.end(),3,color);
    }
   }
   if(points.empty())continue;
   Mesh& m=out[cell];m.vertexCount=points.size();m.triangleCount=points.size()/3;
   m.vertices=(float*)MemAlloc(points.size()*12);m.normals=(float*)MemAlloc(points.size()*12);
   m.colors=(unsigned char*)MemAlloc(points.size()*4);memcpy(m.colors,colors.data(),points.size()*4);
   for(int i=0;i<int(points.size());i++){
    memcpy(m.vertices+i*3,&points[i].x[0],12);memcpy(m.normals+i*3,&points[i].n[0],12);
   }
   UploadMesh(&m,false);
  }
 }
 rlDisableBackfaceCulling();
 for(int i=0;i<int(out.size());i++)if(out[i].vertexCount)
  draw(out[i],pieces[i].transform(),a.scale,paints[a.paint],0);
 rlEnableBackfaceCulling();
}
