static void partLibraryRoundTrip(){
 auto root=fs::temp_directory_path()/("kinetika-library-"+to_string(chrono::steady_clock::now().time_since_epoch().count()));
 check(fs::create_directory(root),"isolated library profile");
 Str dir=root.string();
 auto shape=CompositeTools::bracket(true);
 MaterialProfile mat;mat.density=1000;
 PartLibrary a;a.name="П-скоба №1";
 check(a.save(dir,shape,mat,false),"save named Cyrillic part");
 PartLibrary b;b.refresh(dir);
 check(b.records.size()==1&&b.records[0].boxes.size()==3&&b.records[0].name==a.name
       &&abs(b.records[0].mass-32.f)<.001f,"restore library in another project");
 b.name=a.name;mat.density=1500;
 check(!b.save(dir,shape,mat,false)&&b.confirm==1,"explicit overwrite required");
 check(b.save(dir,shape,mat,true),"confirm overwrite");
 a.refresh(dir);check(a.records.size()==1&&abs(a.records[0].mass-48.f)<.001f,"updated mass");
 a.name="   ";check(!a.save(dir,shape,mat,false),"reject blank names");
 a.name="Копия";check(a.save(dir,shape,mat,false),"independent copy");
 auto broken=shape;broken[1].center=O;
 a.name="Ошибка";check(!a.save(dir,broken,mat,false),"reject overlap");
 mat.density=0;check(!a.save(dir,shape,mat,false),"reject invalid material");
 ofstream(PartLibrary::location(dir,3))<<"KINETIKA-PART 1\nBad\n999999\n";
 a.refresh(dir);check(a.records.size()==2&&a.skipped==1&&a.freeId==4,"isolate corrupt records");
 fs::remove_all(root);
 printf("Part library: Russian name, reload, confirmed update 32 -> 48 kg, copy and invalid records passed\n");
}
