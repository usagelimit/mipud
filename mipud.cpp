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

int run(int argc, wchar_t** argv) {
    if (argc == 2 && wstring(argv[1]) == L"--version") {
        cout << "MIPUD " MIPUD_VERSION "\n";
        return 0;
    }
    if (argc == 1) {
        cout << "MIPUD " MIPUD_VERSION "\n";
        cout << "mipud check|obj|luau file.mip [new-output]\n"
                "box id x y z width height depth [count dx dy dz]\n";
        return 0;
    }
    wstring mode = argv[1];
    if (!(mode == L"check" ? argc == 3 :
        (mode == L"obj" || mode == L"luau") && argc == 4))
        throw runtime_error("usage: mipud check file.mip | mipud obj|luau file.mip new-output");
    ifstream in{fs::path(argv[2])};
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
    fs::path dest(argv[3]);
    ofstream out(dest, ios::out|ios::noreplace|ios::binary);
    if (!out) throw runtime_error("need a new writable output path");
    out<<setprecision(17);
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
