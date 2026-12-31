// Forge recipes share immutable geometry between the plan, edits and simulation.
// The pick mesh and the indexed draw batches use the same local coordinates.
struct ForgeModel {
 weak_ptr<const Forge::Geometry> owner;
 Mesh picking{};
 vector<Mesh> batches;
 void release(){
  for(auto& m:batches)UnloadMesh(m);
  batches.clear();
  if(picking.vertices)UnloadMesh(picking);
  picking={};
 }
};
unordered_map<const Forge::Geometry*,ForgeModel> forgeModels;
void pruneForge(bool all=false){
 for(auto i=forgeModels.begin();i!=forgeModels.end();){
  if(all||i->second.owner.expired()){i->second.release();i=forgeModels.erase(i);}
  else ++i;
 }
}
ForgeModel& forgeModel(const Part& p){
 auto& model=forgeModels[p.forgeGeometry.get()];
 if(!model.owner.expired())return model;
 model.release();model.owner=p.forgeGeometry;
 auto& points=p.forgeGeometry->triangles;
 vector<Vertex> surface;surface.reserve(points.size());
 for(size_t i=0;i+2<points.size();i+=3){
  V n=(points[i+1]-points[i]).cross(points[i+2]-points[i]);
  if(n.length2()<1.e-24f)continue;
  n.normalize();
  for(size_t j=i;j<i+3;j++){
   V v=points[j];
   surface.push_back({{v.x(),v.y(),v.z()},{n.x(),n.y(),n.z()},WHITE});
  }
 }
 model.picking=partMesh(surface,model.batches);
 return model;
}
