// A skin can expand into a neighbour AFTER Bullet integrated the bodies.
// Solve the new contact planes together, without changing velocities or the
// manifolds that are still needed by the impact and telemetry consumers.
void projectPieces(){
 constexpr float maxShift=.10f,slop=.002f;
 if(!pieceSteps)return;
 --pieceSteps;
 struct Piece{Body* body;V shift;float weight,limit;};
 struct Contact{int a,b;V normal;float depth;};
 vector<Piece> items;
 vector<Contact> contacts;
 map<const btCollisionObject*,int> index;
 for(auto& [id,parts]:fragments)for(auto& piece:parts){
  auto b=piece.body;
  if(!b->isActive())continue;
  world.updateSingleAabb(b);
  V lo,hi;b->getCollisionShape()->getAabb(pos(),lo,hi);
  V dim=hi-lo;
  index.emplace(b,int(items.size()));
  items.push_back({b,O,b->getInvMass(),min(maxShift,.2f*dim[dim.minAxis()])});
 }
 // Include a halo for BOTH bodies' travel. A neighbour across a narrow
 // gap must constrain the separation even if it doesn't touch yet.
 struct Query:btCollisionWorld::ContactResultCallback,btBroadphaseAabbCallback{
  Simulation& s;
  const map<const btCollisionObject*,int>& ids;
  vector<Contact>& result;
  Body* body=nullptr;
  int i=0;
  Query(Simulation& s,decltype(ids) ids,decltype(result) result):s(s),ids(ids),result(result){}
  bool process(const btBroadphaseProxy* p)override{
   auto* other=static_cast<btCollisionObject*>(p->m_clientObject);
   if(!needsCollision(other->getBroadphaseHandle()))return true;
   auto j=ids.find(other);
   if(j!=ids.end()&&j->second<=i)return true;
   // Match Bullet's existing grace period for shapes touching at release.
   if((p->m_collisionFilterGroup&(64|2|targetCategory))&&s.releasePair(body,other))return true;
   s.world.contactPairTest(body,other,*this);
   return true;
  }
  btScalar addSingleResult(btManifoldPoint& p,const btCollisionObjectWrapper* a,int,int,const btCollisionObjectWrapper* b,int,int)override{
   bool first=a->getCollisionObject()==body;
   auto j=ids.find(first?b->getCollisionObject():a->getCollisionObject());
   result.push_back({i,j==ids.end()?-1:j->second,first?p.m_normalWorldOnB:-p.m_normalWorldOnB,-p.getDistance()});
   return 0;
  }
 } query(*this,index,contacts);
 for(int i=0;i<int(items.size());++i){
  auto b=items[i].body;query.body=b;query.i=i;
  query.m_collisionFilterMask=b->getBroadphaseHandle()->m_collisionFilterMask;
  query.m_collisionFilterGroup=b->getBroadphaseHandle()->m_collisionFilterGroup;
  query.m_closestDistanceThreshold=items[i].limit+maxShift;
  V lo,hi;b->getAabb(lo,hi);
  V padding=ONE*query.m_closestDistanceThreshold;
  broad.aabbTest(lo-padding,hi+padding,query);
 }
 // Other bodies follow their prescribed Bullet poses. Limit the shared
 // multiplier so neither piece exceeds its travel budget. This keeps
 // the centre of mass of an isolated pair fixed even at the limit.
 Piece fixed{nullptr,O,0,0};
 for(int pass=0;pass<8;pass++)for(auto& c:contacts){
  Piece& a=items[c.a];Piece& b=c.b<0?fixed:items[c.b];
  float d=c.depth-slop-(a.shift-b.shift).dot(c.normal);if(d<=0)continue;
  float magnitude=d/(a.weight+b.weight);
  auto limit=[&](Piece& p,V n){
   float r2=p.limit*p.limit;
   if(!p.weight||(p.shift+n*(magnitude*p.weight)).length2()<=r2)return;
   float dot=p.shift.dot(n);
   magnitude=min(magnitude,(sqrtf(dot*dot+max(0.f,r2-p.shift.length2()))-dot)/p.weight);
  };
  limit(a,c.normal);limit(b,-c.normal);
  V delta=c.normal*magnitude;a.shift+=delta*a.weight;b.shift-=delta*b.weight;
 }
 // In a jam the finite solver can leave a residual. Limit travel toward
 // external obstacles to the available clearance on their support planes.
 for(auto& c:contacts)if(c.b<0){
  V& shift=items[c.a].shift;
  float closing=-shift.dot(c.normal),clearance=max(0.f,-c.depth)+slop;
  if(closing>clearance)shift*=clearance/closing;
 }
 for(auto& a:items)if(a.shift.length2()>1.e-10f){
  auto b=a.body;b->translate(a.shift);
  b->setInterpolationWorldTransform(b->getWorldTransform());world.updateSingleAabb(b);
 }
}
