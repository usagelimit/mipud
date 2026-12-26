#define NOMINMAX
#include <windows.h>
#include "out/version.h"
#include <array>
#include <fstream>
#include <iostream>
#include <iomanip>
#include <sstream>
#include <vector>
#include <regex>
#include <filesystem>
#include <cmath>
using namespace std;
namespace fs = std::filesystem;

struct Box {
    string id;
    array<double,3> p{}, size{}, step{};
    int count = 1;
};

#include "workshop.h"
#include "viewer.h"

int run(int argc, wchar_t** argv) {
    if (argc == 2 && wstring(argv[1]) == L"--version") {
        cout << "MIPUD " MIPUD_VERSION "\n";
        return 0;
    }
    if (argc==1) { home(); return 0; }
    wstring mode=argv[1];
    if(mode==L"help" || mode==L"--help") {
        cout<<"mipud demo [bridge|tower|stairs]\n"
              "mipud new tower  (creates tower.mip)\n"
              "mipud new model.mip [bridge|tower|stairs]\n"
              "mipud check|info|list|preview|ascii model.mip\n"
              "mipud compact|expand model.mip new.mip\n"
              "mipud obj|luau model.mip new-output\n"
              "mipud --version\n\n"
              "box id x y z width height depth [count dx dy dz]\n"
              "box step 0 0 0 4 .35 1 12 0 .35 1\n";
        return 0;
    }
    if(mode==L"new" && (argc==3 || argc==4)) {
        fs::path output(argv[2]);
        auto key=output.stem().wstring();
        if(argc==4) key=argv[3];
        else if(key!=L"tower" && key!=L"stairs" && key!=L"bridge") key=L"bridge";
        if(!output.has_extension()) output+=L".mip";
        auto data=sample(key);
        ofstream file(output,ios::out|ios::binary|ios::noreplace);
        if(!file) {
            if(fs::exists(output))
                wcerr<<L"Already exists. Try mipud preview "<<output<<L"\n";
            else wcerr<<L"Cannot create "<<output<<L"\n";
            return 1;
        }
        file<<data;
        file.close();
        if(!file) throw runtime_error("write failed");
        wcout<<L"Created "<<output<<L" ("<<key<<L")\nTry mipud preview "<<output<<L"\n";
        return 0;
    }
    bool demo=mode==L"demo";
    bool inspectOnly=mode==L"ascii" || mode==L"info" || mode==L"preview" || mode==L"check" || mode==L"list";
    bool rewrite=mode==L"compact" || mode==L"expand";
    if(!(demo ? argc<=3 : inspectOnly ? argc==3 :
        (rewrite || mode==L"obj" || mode==L"luau") && argc==4))
        throw runtime_error("invalid command or arguments; run mipud help");
    ifstream file;
    istringstream example;
    if(demo) example.str(sample(argc==3?argv[2]:L"tower"));
    else {
        fs::path src(argv[2]);
        auto recipe=src;
        recipe+=L".mip";
        if(!src.has_extension() && fs::exists(recipe)) src=recipe;
        file.open(src);
    }
    istream& in=demo?static_cast<istream&>(example):static_cast<istream&>(file);
    if (!in) throw runtime_error("cannot read source");
    vector<Box> scene;
    int line = 0, total = 0;
    const regex name("[A-Za-z][A-Za-z0-9_]{0,47}");
    for (string s; getline(in,s);) {
        ++line;
        if (line == 1 && s.rfind("\xef\xbb\xbf",0)==0) s.erase(0,3);
        istringstream row(s.substr(0,s.find('#')));
        string op, extra;
        if (!(row >> op)) continue;
        auto fail = [&](string why){ throw runtime_error("line "+to_string(line)+" "+why); };
        Box b;
        if (op!="box" || !(row>>b.id) || !regex_match(b.id,name)) fail("expected box id");
        auto read3 = [&](auto& a) {
            for (auto& v:a) if (!(row>>v) || !isfinite(v) || abs(v)>1e6) fail("invalid vector");
        };
        read3(b.p);
        read3(b.size);
        for (double v:b.size) if (v<=0) fail("size must be positive");
        row >> ws;
        if (!row.eof()) {
            if (!(row>>b.count) || b.count<1) fail("invalid count");
            read3(b.step);
            if (row>>extra) fail("unexpected field");
        }
        if (b.count>100000-total) fail("limit 100000 boxes");
        total+=b.count;
        scene.push_back(b);
    }
    if (in.bad() || !total) throw runtime_error("empty or unreadable source");
    if (mode==L"check") {
        cout<<"ok "<<scene.size()<<" recipes "<<total<<" boxes\n";
        return 0;
    }
    if(mode==L"preview") return viewer::show(scene,argv[2]);
    if(demo || mode==L"info" || mode==L"ascii") {
        inspect(scene,total,mode!=L"info");
        return 0;
    }
    if(mode==L"list") {
        for(auto& b:scene) cout<<b.id<<" x"<<b.count<<"\n";
        return 0;
    }
    if(rewrite) for(auto& b:scene)
        for(double x:center(b,b.count-1)) if(abs(x)>1e6)
            throw runtime_error("expanded center exceeds recipe range");
    fs::path dest(argv[3]);
    ofstream out(dest, ios::out|ios::noreplace|ios::binary);
    if (!out) throw runtime_error("need a new writable output path");
    out<<setprecision(17);
    if(rewrite) {
        transformRows(scene,out,mode==L"compact");
        out.close();
        if(!out) throw runtime_error("write failed");
        cout<<"ok "<<total<<" boxes\n";
        return 0;
    }
    int index=0;
    if (mode==L"luau") out<<"local m=Instance.new('Model')\nm.Name='MIPUD'\n";
    for (auto& b:scene) {
        if (mode==L"luau") {
            auto vec=[&](auto& a){out<<"Vector3.new("<<a[0]<<","<<a[1]<<","<<a[2]<<")";};
            out<<"for i=0,"<<b.count-1<<" do\n local p=Instance.new('Part')\n p.Anchored=true\n p.Name='"<<b.id<<"'\n p.Size=";
            vec(b.size);
            out<<"\n p.Position=";
            vec(b.p);
            out<<"+";
            vec(b.step);
            out<<"*i\n p.Parent=m\nend\n";
            continue;
        }
        for (int n=0;n<b.count;++n,++index) {
            out<<"o "<<b.id<<"_"<<index<<"\n";
            for (int v=0;v<8;++v) {
                out<<"v";
                for (int j=0;j<3;++j)
                    out<<" "<<b.p[j]+n*b.step[j]+((v>>j)&1 ? .5 : -.5)*b.size[j];
                out<<"\n";
            }
            constexpr int faces[][4]={{1,3,4,2},{5,6,8,7},{1,2,6,5},{3,7,8,4},{1,5,7,3},{2,4,8,6}};
            for (auto& f:faces) {
                out<<"f";
                for (int i:f) out<<" "<<8*index+i;
                out<<"\n";
            }
        }
    }
    if (mode==L"luau") out<<"m.Parent=workspace\n";
    out.close();
    if (!out) throw runtime_error("write failed; discard partial output");
    cout<<"ok "<<total<<" boxes\n";
    return 0;
}

int wmain(int argc,wchar_t** argv) {
    try { return run(argc,argv); }
    catch(const exception& e) { cerr<<e.what()<<"\n"; return 1; }
}
