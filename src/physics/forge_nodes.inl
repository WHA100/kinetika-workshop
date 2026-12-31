// Forge interiors need not span a rectangular lattice. Use the same
// 90-node budget and solver with rest lengths from the generated geometry.
// A nearest spanning tree preserves thin necks, then local neighbours
// provide shear and bending resistance around the occupied cells.
void forgeNetwork(const Part& p){
 static_assert(N==90);
 auto sites=Forge::nodes(p);
 for(int i=0;i<N;i++){
  auto& n=nodes[i];n.start=n.x=n.rest=sites[i];
  n.mount=1.f;
 }
 bool connected[N]{},edge[N][N]{};
 auto join=[&](int i,int j){
  if(edge[i][j]||i==j)return;
  float l=(sites[i]-sites[j]).length();
  if(l<1.e-7f)return;
  edge[i][j]=edge[j][i]=true;
  beams.push_back({i,j,l,l,0,false,true});
 };
 float best[N];fill_n(best,N,1.e20f);int parent[N]{};
 int root=0;
 for(int k=0;k<N;k++){
  connected[root]=true;
  int next=-1;
  for(int j=0;j<N;j++)if(!connected[j]){
   float d=(sites[root]-sites[j]).length2();
   if(d<best[j]){best[j]=d;parent[j]=root;}
   if(next<0||best[j]<best[next])next=j;
  }
  if(next<0)break;
  join(parent[next],next);root=next;
 }
 for(int i=0;i<N;i++){
  array<pair<float,int>,N> neighbors;
  for(int j=0;j<N;j++)neighbors[j]={(sites[i]-sites[j]).length2(),j};
  partial_sort(neighbors.begin(),neighbors.begin()+8,neighbors.end());
  for(int k=1;k<=7;k++)join(i,neighbors[k].second);
 }
}
