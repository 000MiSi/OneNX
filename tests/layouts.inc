if(fixture=="layouts/") {
    auto tryLayout=[&](string name,int i,string expected) {
        fixture="layouts/"+name+"/";
        auto& row=rows[i];
        row=Row{};
        assert(parse(catalog[i],load(fixture+"release.json"),row.release));
        classify(row,catalog[i]);
        if(i==emuIndex) assert(chooseBuild(row.release,"DDR200"));
        auto before=load(root+catalog[i].marker);
        auto result=install(rows,bit(i),progress,fromDisk);
        std::cerr<<name<<": "<<(result.empty()?"OK":result)<<"\n";
        assert(result==expected && !pending() && !fs::exists(root+"README.md"));
        if(expected.empty()) assert(row.state==Current);
        else assert(load(root+catalog[i].marker)==before);
    };
    tryLayout("mixed",13,"Unsafe or mixed ZIP paths");
    tryLayout("unsafe",13,"Unsafe or mixed ZIP paths");
    tryLayout("unknown",13,"Unsupported: other.nro");
    tryLayout("empty",13,"Missing or empty: exefs.nsp");
    tryLayout("wrapped",13,"");
    tryLayout("without-benchmark",2,"");
    tryLayout("without-sdbench",emuIndex,"");
    return 0;
}
