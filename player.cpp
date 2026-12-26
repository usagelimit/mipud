#define NOMINMAX
#include <windows.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>
using namespace std;
#include "mesh.h"
#include "tower.h"
#include "lighting.h"
#include "game.h"

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
    try {
        wchar_t exe[32768]{};
        GetModuleFileNameW(nullptr, exe, 32768);
        ifstream config(filesystem::path(exe).parent_path() / "world.dat");
        beacon::Settings c;
        if (!(config >> c.seed >> c.levels >> c.count >> c.seconds >> c.roof) || c.levels < 1 ||
            c.levels > 6 || c.count < 1 || c.count > 24 || c.seconds < 5 || c.seconds > 600)
            throw runtime_error("Missing or invalid world.dat beside Emberwatch.exe");
        return beacon::play(c);
    } catch (const exception &e) {
        MessageBoxA(nullptr, e.what(), "MIPUD", MB_ICONERROR);
        return 1;
    }
}
