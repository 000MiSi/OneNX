if(fixture=="hoc-test/") {
    auto& row=rows[2];
    auto& hk=rows[1];
    const string status=root+catalog[6].marker;
    fs::create_directories(root+"switch/.overlays");
    std::ofstream(status)<<"independent";
    assert(parse(catalog[1],load(fixture+"hekate.json"),hk.release));
    auto apply=[&](string folder,bool together=false) {
        fixture="hoc-test/"+folder+"/";
        row=Row{};
        assert(parse(catalog[2],load(fixture+"hoc.json"),row.release));
        classify(row,catalog[2]);
        classify(hk,catalog[1]);
        auto result=install(rows,bit(2)|(together?bit(1):0),progress,fromDisk);
        assert(!pending() && load(status)=="independent");
        std::cerr<<folder<<" "<<row.release.version<<" "<<(together?"batch":"single")<<": "<<(result.empty()?"OK":result)<<"\n";
        return result;
    };
    auto boot=[&](){return std::vector<string>{load(root+"payload.bin"),load(root+"bootloader/update.bin"),load(root+"bootloader/sys/nyx.bin")};};
    assert(apply("current").empty() && boot()==std::vector<string>(3));
    assert(apply("legacy").empty());
    const auto legacy=boot();
    for(auto& f:legacy) assert(!f.empty());
    assert(apply("partial",true)=="Incomplete Hocate boot set" && boot()==legacy);
    assert(apply("missing")=="Missing or empty: hoc.kip" && boot()==legacy);
    assert(apply("current").empty() && boot()==legacy && row.local=="2.7.0");
    assert(apply("current",true).empty());
    auto updated=boot();
    assert(updated[0]==legacy[0] && updated[1]==load("hoc-test/update.bin") && updated[2]==load("hoc-test/nyx.bin"));
    assert(apply("legacy",true).empty() && boot()==legacy);
    return 0;
}
