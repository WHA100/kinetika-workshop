static void mirrorAndBalance(){
 using namespace CompositeTools;
 Str reason;
 auto equal=[](const V& a,const V& b){return (a-b).length()<1.e-5f;};
 auto rejected=[&](vector<PartBox> boxes,int selected,int axis,bool whole){
  auto before=boxes;
  check(!mirror(boxes,selected,axis,whole,reason)&&!reason.empty(),"rejected mirror explains why");
  check(CompositeHistory::samePart({before,{},selected},{boxes,{},selected}),"failed mirror is atomic");
 };
 Part part;part.k=GeneratedComposite;part.material=1;
 auto draft=bracket(false);
 check(part.setBoxes(draft)&&abs(part.mass()-188.4f)<.001f&&equal(part.boxCenter,V(-.05f,-.05f,0)),
       "steel L profile balance");
 int selected=1;
 CompositeHistory history;
 CompositeHistory::State before{draft,{},selected};
 check(mirror(draft,selected,0,false,reason)&&draft.size()==3,"mirror L upright across the base");
 selected=2;
 history.record(before,{draft,{},selected},false);
 const auto channel=bracket(true);
 for(int i=0;i<3;++i)
  check(equal(draft[i].center,channel[i].center)&&draft[i].size==channel[i].size,"U profile matches preset");
 check(part.setBoxes(draft)&&abs(part.mass()-251.2f)<.001f&&equal(part.boxCenter,V(0,-.025f,0)),
       "steel U profile symmetry and vertical bias");
 MaterialProfile material;
 history.restore(false,draft,material,selected);
 check(history.past.empty()&&selected==1&&draft.size()==2,"single undo restores the original upright");
 history.restore(true,draft,material,selected);
 check(history.future.empty()&&selected==2&&draft.size()==3,"single redo selects the new upright");
 rejected(draft,2,0,false); // Occupied location.
 rejected(draft,2,0,true);  // Whole part already symmetric.
 rejected(draft,1,3,false);
 rejected(draft,-1,0,true);
 rejected({PartBox{}},0,0,false);
 auto loose=bracket(false);loose.back().center[1]+=.01f;
 rejected(loose,1,0,false);
 // The reflected upright lies over empty space (its Z differs from the other end).
 vector<PartBox> bent={{O,V(.4f,.1f,.1f)},{V(.15f,0,.2f),V(.1f,.1f,.3f)},
                       {V(.15f,.1f,.3f),V(.1f,.1f,.1f)}};
 check(valid(bent),"connected bent base");
 rejected(bent,2,0,false);
 vector<PartBox> many={PartBox{}};
 for(int i=1;i<Part::maxBoxes;i++)check(append(many,i-1,0,1),"connected chain");
 rejected(many,0,0,false);
 vector<PartBox> wide={{O,V(3,1,1)},{V(2,0,0),V(1,1,1)},{V(-2.5f,0,0),V(2,1,1)}};
 check(valid(wide),"exactly six metres before mirror");
 rejected(wide,2,0,false);
 for(int axis=0;axis<3;++axis){
  auto shape=bracket(false);
  V offset(.8f,-.6f,.3f),bias(-.05f,-.05f,0),center(-.05f,.05f,0);
  swap(bias[0],bias[axis]);swap(center[0],center[axis]);
  for(auto& b:shape){
   swap(b.center[0],b.center[axis]);swap(b.size[0],b.size[axis]);
   b.center+=offset;
  }
  Part sample=part;
  check(sample.setBoxes(shape)&&equal(sample.boxCenter,bias)&&equal(draftMassCenter(shape,sample),offset+center),
        "centroid projects back into translated draft");
  auto flipped=shape;
  bias[axis]*=-1;
  check(mirror(flipped,1,axis,true,reason)&&sample.setBoxes(flipped)&&equal(sample.boxCenter,bias)
        &&abs(sample.mass()-188.4f)<.001f,"whole flip preserves mass and reflects centroid");
  check(mirror(flipped,1,axis,true,reason)&&equal(flipped[1].center,shape[1].center),"two flips restore original");
  check(mirror(shape,1,axis,false,reason)&&sample.setBoxes(shape)&&abs(sample.boxCenter[axis])<1.e-5f,
        "copy on each axis through translated base");
  resizeBlock(shape,2,(axis==1?0:1),.35f);
  check(sample.setBoxes(shape)&&sample.boxCenter[axis]>.01f,"live resize moves centroid towards taller side");
 }
 part.scale=V(2,1.5f,.5f);
 part.p=V(.7f,1,-.9f);
 part.q=Q(Z,.7f);
 const V center=part.local()*V(0,-.0375f,0);
 check(equal(part.massCenter(),center)&&abs(part.mass()-376.8f)<.001f,"scaled rotated part balance");
 Editor editor;editor.plan.preset(4);editor.place(part,false);
 auto path=fs::temp_directory_path()/("kinetika-mirror-"+to_string(chrono::steady_clock::now().time_since_epoch().count())+".kin");
 Plan reopened;
 check(editor.plan.save(path.string())&&reopened.load(path.string())&&reopened.parts.size()==1,"save and reopen mirrored part");
 fs::remove(path);
 const auto& saved=reopened.parts.front();
 check(saved.boxes.size()==3&&equal(saved.massCenter(),center)&&abs(saved.mass()-376.8f)<.001f,"saved scale, mass and centroid");
 printf("Steel L -> U: 188.40 -> 251.20 kg, centroid (-50,-50,0) -> (0,-25,0) mm. Reopened %.2f kg. XYZ and limits passed.\n",saved.mass());
}
