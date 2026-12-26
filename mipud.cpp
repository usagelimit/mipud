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
    array<double, 3> p{}, size{}, step{};
    int count = 1;
};

#include "workshop.h"
#include "mesh.h"
#include "tower.h"
#include "lighting.h"
#include "export.h"
#include "viewer.h"
#include "game.h"

int run(int argc, wchar_t **argv) {
    if (argc == 2 && wstring(argv[1]) == L"--version") {
        cout << "MIPUD " MIPUD_VERSION "\n";
        return 0;
    }
    if (argc == 1) {
        home();
        return 0;
    }
    wstring mode = argv[1];
    if (mode == L"agent") {
        cout << "Y up. One row per line. RGB=6 hex digits.\n"
                "watchtower levels(1-6) seed RGB [next line: quest count seconds]\n"
                "box id x y z w h d [count dx dy dz]\n"
                "cone|cylinder x y z endX endY endZ radius sides RGB\n"
                "lathe x y z sides RGB radius height radius height ...\n"
                "mipud check file.mip; mipud glb file.mip new.glb\n";
        return 0;
    }
    if (mode == L"help" || mode == L"--help") {
        cout << "mipud demo [watchtower|bridge|tower|stairs]\n"
                "mipud new tower  (creates tower.mip)\n"
                "mipud new model.mip [watchtower|bridge|tower|stairs]\n"
                "mipud check|info|list|preview|ascii model.mip\n"
                "mipud compact|expand model.mip new.mip\n"
                "mipud glb|obj|luau model.mip new-output\n"
                "mipud play watchtower | mipud build watchtower new-folder\n"
                "watchtower levels seed roofRGB | quest embers seconds\n"
                "cylinder|cone x y z endX endY endZ radius sides RGB\n"
                "mipud agent   (compact language reference)\n"
                "mipud --version\n\n"
                "box id x y z width height depth [count dx dy dz]\n"
                "box step 0 0 0 4 .35 1 12 0 .35 1\n";
        return 0;
    }
    if (mode == L"new" && (argc == 3 || argc == 4)) {
        fs::path output(argv[2]);
        auto key = output.stem().wstring();
        if (argc == 4)
            key = argv[3];
        else if (key != L"watchtower" && key != L"tower" && key != L"stairs" && key != L"bridge")
            key = L"bridge";
        if (!output.has_extension())
            output += L".mip";
        auto data = sample(key);
        ofstream file(output, ios::out | ios::binary | ios::noreplace);
        if (!file) {
            if (fs::exists(output))
                wcerr << L"Already exists. Try mipud preview " << output << L"\n";
            else
                wcerr << L"Cannot create " << output << L"\n";
            return 1;
        }
        file << data;
        file.close();
        if (!file)
            throw runtime_error("write failed");
        wcout << L"Created " << output << L" (" << key << L")\nTry mipud preview " << output << L"\n";
        return 0;
    }
    bool demo = mode == L"demo";
    bool inspectOnly = mode == L"play" || mode == L"ascii" || mode == L"info" || mode == L"preview" ||
                       mode == L"check" || mode == L"list";
    bool rewrite = mode == L"compact" || mode == L"expand";
    if (!(demo ? argc <= 3
          : inspectOnly
              ? argc == 3
              : (rewrite || mode == L"build" || mode == L"glb" || mode == L"obj" || mode == L"luau") &&
                    argc == 4))
        throw runtime_error("invalid command or arguments; run mipud help");
    if (demo && argc == 3 && wstring(argv[2]) == L"watchtower")
        mode = L"preview";
    bool builtin = demo;
    ifstream file;
    istringstream example;
    if (demo)
        example.str(sample(argc == 3 ? argv[2] : L"tower"));
    else {
        fs::path src(argv[2]);
        auto recipe = src;
        recipe += L".mip";
        if (!src.has_extension() && fs::exists(recipe))
            src = recipe;
        if (src == L"watchtower" && !fs::exists(src)) {
            builtin = true;
            example.str(sample(L"watchtower"));
        } else
            file.open(src);
    }
    istream &in = builtin ? static_cast<istream &>(example) : static_cast<istream &>(file);
    if (!in)
        throw runtime_error("cannot read source");
    vector<Box> scene;
    forge::Mesh mesh;
    beacon::Settings cfg;
    bool quest = false;
    int custom = 0;
    bool hasTower = false;
    int line = 0, total = 0;
    const regex name("[A-Za-z][A-Za-z0-9_]{0,47}");
    for (string s; getline(in, s);) {
        ++line;
        if (line == 1 && s.rfind("\xef\xbb\xbf", 0) == 0)
            s.erase(0, 3);
        istringstream row(s.substr(0, s.find('#')));
        string op, extra;
        if (!(row >> op))
            continue;
        auto fail = [&](string why) { throw runtime_error("line " + to_string(line) + " " + why); };
        if (op == "quest") {
            if (quest || !(row >> cfg.count >> cfg.seconds) || cfg.count < 1 || cfg.count > 24 ||
                cfg.seconds < 5 || cfg.seconds > 600 || row >> extra)
                fail("expected quest embers(1-24) seconds(5-600)");
            quest = true;
            continue;
        }
        if (op == "watchtower") {
            int levels;
            unsigned seed;
            string color;
            if (!(row >> levels >> seed >> color) || levels < 1 || levels > 6 ||
                !regex_match(color, regex("[0-9a-fA-F]{6}")) || row >> extra || hasTower)
                fail("expected one watchtower levels(1-6) seed roofRGB");
            hasTower = true;
            mesh.state = seed;
            cfg.levels = levels;
            cfg.seed = seed;
            cfg.roof = stoul(color, nullptr, 16);
            if (mode != L"play" && mode != L"build")
                forge::watchtower(mesh, levels, cfg.roof);
            ++custom;
            continue;
        }
        if (op == "lathe") {
            forge::V o;
            int sides;
            string color;
            if (!(row >> o.x >> o.y >> o.z >> sides >> color) || sides < 3 || sides > 256 ||
                !regex_match(color, regex("[0-9a-fA-F]{6}")) ||
                max({abs(o.x), abs(o.y), abs(o.z)}) > 1e6)
                fail("lathe x y z sides RGB radius height ...");
            vector<pair<double, double>> profile;
            while (row >> ws && !row.eof()) {
                double r, h;
                if (!(row >> r >> h) || r < 0 || r > 1e6 || abs(h) > 1e6 || profile.size() >= 256 ||
                    (!profile.empty() &&
                     (h <= profile.back().second || (r == 0 && profile.back().first == 0))))
                    fail("expected radius and ascending height pairs");
                profile.emplace_back(r, h);
            }
            if (profile.size() < 2)
                fail("need at least two profile points");
            mesh.part("Lathe_" + to_string(++custom));
            for (size_t i = 1; i < profile.size(); i++) {
                auto [r, h] = profile[i - 1];
                auto [s, t] = profile[i];
                mesh.rod(o + forge::up * h, o + forge::up * t, r, s, stoul(color, nullptr, 16), sides,
                         i == 1, i + 1 == profile.size());
            }
            continue;
        }
        if (op == "cylinder" || op == "cone") {
            forge::V a, b;
            double r, t;
            string color;
            int sides;
            if (!(row >> a.x >> a.y >> a.z >> b.x >> b.y >> b.z >> r >> sides >> color) || sides < 3 ||
                sides > 256 || !(r > 0 && r <= 1e6) || !regex_match(color, regex("[0-9a-fA-F]{6}")) ||
                row >> extra)
                fail("expected x y z endX endY endZ radius sides RGB");
            for (double d : {a.x, a.y, a.z, b.x, b.y, b.z})
                if (!isfinite(d) || abs(d) > 1e6)
                    fail("invalid point");
            if ((a - b).dot(a - b) < 1e-12)
                fail("identical endpoints");
            t = op == "cone" ? 0 : r;
            mesh.part(op + "_" + to_string(custom + 1));
            mesh.rod(a, b, r, t, stoul(color, nullptr, 16), sides);
            ++custom;
            continue;
        }
        Box b;
        if (op != "box" || !(row >> b.id) || !regex_match(b.id, name))
            fail("expected box id");
        auto read3 = [&](auto &a) {
            for (auto &v : a)
                if (!(row >> v) || !isfinite(v) || abs(v) > 1e6)
                    fail("invalid vector");
        };
        read3(b.p);
        read3(b.size);
        for (double v : b.size)
            if (v <= 0)
                fail("size must be positive");
        row >> ws;
        if (!row.eof()) {
            if (!(row >> b.count) || b.count < 1)
                fail("invalid count");
            read3(b.step);
            if (row >> extra)
                fail("unexpected field");
        }
        if (b.count > 100000 - total)
            fail("limit 100000 boxes");
        total += b.count;
        scene.push_back(b);
    }
    if (in.bad() || (!total && !custom))
        throw runtime_error("empty or unreadable source");
    if (quest || mode == L"play" || mode == L"build") {
        if (!hasTower || custom != 1 || total)
            throw runtime_error("Emberwatch needs exactly one watchtower and optional quest");
        if (mode == L"play")
            return beacon::play(cfg);
        if (mode == L"build") {
            wchar_t exe[32768]{};
            GetModuleFileNameW(nullptr, exe, 32768);
            auto player = fs::path(exe).parent_path() / "player.exe";
            fs::path folder(argv[3]);
            if (!fs::is_regular_file(player))
                throw runtime_error("missing player.exe; reinstall the kit");
            if (!fs::create_directory(folder))
                throw runtime_error("choose a new folder");
            ofstream data(folder / "world.dat", ios::out | ios::noreplace);
            data << cfg.seed << " " << cfg.levels << " " << cfg.count << " " << cfg.seconds << " "
                 << cfg.roof << "\n";
            data.close();
            if (!data)
                throw runtime_error("failed to save world.dat");
            fs::copy_file(player, folder / "Emberwatch.exe");
            cout << "ok Emberwatch.exe + world.dat\n";
            return 0;
        }
    }
    if (custom || mode == L"glb") {
        if (total)
            mesh.part("Boxes");
        for (auto &b : scene)
            for (int i = 0; i < b.count; i++) {
                auto p = center(b, i);
                mesh.box({p[0], p[1], p[2]}, {b.size[0], b.size[1], b.size[2]}, 0x89bad0);
            }
        if (mode == L"preview")
            return viewer::show({}, argv[2], &mesh);
        if (mode == L"list") {
            for (auto &[index, name] : mesh.parts)
                cout << name << "\n";
            return 0;
        }
        if (mode == L"check" || mode == L"info") {
            cout << "ok " << custom + scene.size() << " recipes " << mesh.faces.size() << " triangles\n";
            return 0;
        }
        if (mode != L"glb" && mode != L"obj")
            throw runtime_error("mesh geometry requires preview, obj or glb; box-only command");
        ofstream dest(fs::path{argv[3]}, ios::out | ios::binary | ios::noreplace);
        if (!dest)
            throw runtime_error("need a new writable output path");
        if (mode == L"glb")
            forge::glb(mesh, dest);
        else
            forge::obj(mesh, dest);
        dest.close();
        if (!dest)
            throw runtime_error("write failed");
        cout << "ok " << mesh.faces.size() << " triangles\n";
        return 0;
    }
    if (mode == L"check") {
        cout << "ok " << scene.size() << " recipes " << total << " boxes\n";
        return 0;
    }
    if (mode == L"preview")
        return viewer::show(scene, argv[2]);
    if (demo || mode == L"info" || mode == L"ascii") {
        inspect(scene, total, mode != L"info");
        return 0;
    }
    if (mode == L"list") {
        for (auto &b : scene)
            cout << b.id << " x" << b.count << "\n";
        return 0;
    }
    if (rewrite)
        for (auto &b : scene)
            for (double x : center(b, b.count - 1))
                if (abs(x) > 1e6)
                    throw runtime_error("expanded center exceeds recipe range");
    fs::path dest(argv[3]);
    ofstream out(dest, ios::out | ios::noreplace | ios::binary);
    if (!out)
        throw runtime_error("need a new writable output path");
    out << setprecision(17);
    if (rewrite) {
        transformRows(scene, out, mode == L"compact");
        out.close();
        if (!out)
            throw runtime_error("write failed");
        cout << "ok " << total << " boxes\n";
        return 0;
    }
    int index = 0;
    if (mode == L"luau")
        out << "local m=Instance.new('Model')\nm.Name='MIPUD'\n";
    for (auto &b : scene) {
        if (mode == L"luau") {
            auto vec = [&](auto &a) {
                out << "Vector3.new(" << a[0] << "," << a[1] << "," << a[2] << ")";
            };
            out << "for i=0," << b.count - 1
                << " do\n local p=Instance.new('Part')\n p.Anchored=true\n p.Name='" << b.id
                << "'\n p.Size=";
            vec(b.size);
            out << "\n p.Position=";
            vec(b.p);
            out << "+";
            vec(b.step);
            out << "*i\n p.Parent=m\nend\n";
            continue;
        }
        for (int n = 0; n < b.count; ++n, ++index) {
            out << "o " << b.id << "_" << index << "\n";
            for (int v = 0; v < 8; ++v) {
                out << "v";
                for (int j = 0; j < 3; ++j)
                    out << " " << b.p[j] + n * b.step[j] + ((v >> j) & 1 ? .5 : -.5) * b.size[j];
                out << "\n";
            }
            constexpr int faces[][4] = {{1, 3, 4, 2}, {5, 6, 8, 7}, {1, 2, 6, 5},
                                        {3, 7, 8, 4}, {1, 5, 7, 3}, {2, 4, 8, 6}};
            for (auto &f : faces) {
                out << "f";
                for (int i : f)
                    out << " " << 8 * index + i;
                out << "\n";
            }
        }
    }
    if (mode == L"luau")
        out << "m.Parent=workspace\n";
    out.close();
    if (!out)
        throw runtime_error("write failed; discard partial output");
    cout << "ok " << total << " boxes\n";
    return 0;
}

int wmain(int argc, wchar_t **argv) {
    try {
        return run(argc, argv);
    } catch (const exception &e) {
        cerr << e.what() << "\n";
        return 1;
    }
}
