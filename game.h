#pragma once
#include <GL/gl.h>
#include <chrono>
#pragma comment(lib, "opengl32.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
namespace beacon {
using namespace forge;
struct Settings {
    unsigned seed = 42;
    int levels = 2, count = 6, seconds = 60;
    unsigned roof = 0x327375;
};
struct State {
    Settings cfg;
    double angle = 0, distance = 12, time = 0, elapsed = 0, heading = 0;
    bool moving = false, running = false, win = false, lost = false, paused = false;
    unsigned found = 0;
    int score = 0;
    V target(int i) const { return radial((i + .55) * tau / cfg.count, 7.1 + 2.1 * (i % 3)); }
    void tick(double dt, int side, int forward) {
        if (paused)
            return;
        time += dt;
        moving = (side || forward) && !win && !lost;
        if (win || lost)
            return;
        if (side || forward)
            running = true;
        if (!running)
            return;
        elapsed += dt;
        if (elapsed >= cfg.seconds) {
            lost = true;
            return;
        }
        double step = dt * 5.6 / (side && forward ? sqrt(2.) : 1.);
        angle += side * step / distance;
        distance = clamp(distance - forward * step, 5.4, 12.5);
        if (side || forward)
            heading = atan2(double(side), -double(forward));
        V pos = radial(angle, distance);
        for (int i = 0; i < cfg.count; i++)
            if (!(found & (1u << i))) {
                V delta = target(i) - pos;
                if (delta.dot(delta) < 1.05) {
                    found |= 1u << i;
                    ++score;
                }
            }
        win = score == cfg.count && distance < 6.1 && abs(remainder(angle, tau)) < .19;
    }
};
void vertex(V v) { glVertex3d(v.x, v.y, v.z); }
void color(Color rgb) { glColor3ub(GLubyte(rgb >> 16), GLubyte(rgb >> 8), GLubyte(rgb)); }
void drawMesh(const Mesh &mesh) {
    glBegin(GL_TRIANGLES);
    for (auto &f : mesh.faces) {
        color(f.color);
        vertex(f.a);
        vertex(f.b);
        vertex(f.c);
    }
    glEnd();
}
void terrain(Mesh &m) {
    m.lathe(-.25, .24, 45, 45, 0x395653, 96);
    // Circular path, tufts and fireweed.
    for (int j = 0; j < 3; j++)
        for (int i = 0; i < 120; i++) {
            double a = i * tau / 120;
            m.wedge(a, a + .0519, -.026, .03, 7.35 + 2.1 * j, 7.35 + 2.1 * j, .5, m.vary(0x756d59, .07));
        }
    for (int i = 0; i < 1800; i++) {
        double a = tau * m.random(), r = 5.3 + 10 * m.random();
        if (abs(remainder(r - 7.1, 2.1)) < .42)
            continue;
        V v = radial(a, r);
        for (int s = 0; s < 3; s++) {
            V d = radial(s * 2 + i, .05);
            m.tri(v - d, v + d, v + d * 2 + up * (.08 + .25 * m.random()), m.vary(0x729250, .4));
        }
        if (i % 13 == 0)
            m.rod(v + up * .18, v + up * .38, .073, .02, i % 3 ? 0xe88b63 : 0xffd268, 5);
    }
    for (int i = 0; i < 200; i++) {
        double a = i * 2.4, r = 23 + 13 * m.random(), h = 2 + 8 * m.random();
        V v = radial(a, r);
        m.rod(v, v + up * h, .21, .03, 0x362a31, 6);
        for (int j = 0; j < 4; j++)
            m.rod(v + up * (h * (.14 + j * .17)), v + up * (h * (.57 + j * .17)), h * (.23 - .036 * j),
                  0, m.vary(j % 2 ? 0x224647 : 0x18323e, .25), 9);
    }
    for (int i = 0; i < 72; i++) {
        V v = radial(i * tau / 72, 48 + 10 * m.random(), -5);
        m.rod(v, v + up * (16 + 18 * m.random()), 14, 0, m.vary(0x676480, .2), 7);
    }
}
struct Game {
    State state;
    HDC dc{};
    HGLRC context{};
    GLuint world = 0, font = 0, hero = 0;
    bool keys[256]{};
    using Clock = chrono::steady_clock;
    Clock::time_point last;
    bool init(HWND hwnd) {
        dc = GetDC(hwnd);
        PIXELFORMATDESCRIPTOR fmt{};
        fmt.nSize = sizeof(fmt);
        fmt.nVersion = 1;
        fmt.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
        fmt.iPixelType = PFD_TYPE_RGBA;
        fmt.cColorBits = 24;
        fmt.cDepthBits = 24;
        int n = ChoosePixelFormat(dc, &fmt);
        if (!n || !SetPixelFormat(dc, n, &fmt))
            return false;
        context = wglCreateContext(dc);
        if (!context || !wglMakeCurrent(dc, context))
            return false;
        font = glGenLists(128);
        HFONT face = CreateFontW(-18, 0, 0, 0, 600, FALSE, FALSE, FALSE, ANSI_CHARSET, 0, 0,
                                 NONANTIALIASED_QUALITY, 0, L"Segoe UI");
        auto old = SelectObject(dc, face);
        wglUseFontBitmapsW(dc, 0, 128, font);
        SelectObject(dc, old);
        DeleteObject(face);
        Mesh m;
        m.state = state.cfg.seed;
        watchtower(m, state.cfg.levels, state.cfg.roof);
        double size = 10 + 2 * state.cfg.levels;
        for (auto &f : m.faces)
            for (auto p : {&f.a, &f.b, &f.c})
                *p = (*p - up * size) * (1. / (size + 2));
        shade(m);
        world = glGenLists(1);
        glNewList(world, GL_COMPILE);
        glPushMatrix();
        glTranslated(0, size, 0);
        glScaled(size + 2, size + 2, size + 2);
        drawMesh(m);
        glPopMatrix();
        m.faces.clear();
        terrain(m);
        drawMesh(m);
        glEndList();
        hero = glGenLists(1);
        glNewList(hero, GL_COMPILE);
        m.faces.clear();
        m.rod(up * .27, up * 1.18, .42, .24, 0xa83430);
        m.rod(up * .29, up * .34, .43, .42, brass);
        m.rod(up * .99, up * 1.41, .31, .34, 0xdb5035);
        m.rod(up * 1.41, up * 1.68, .34, .06, 0xff7544);
        m.box({0, 1.27, .26}, {.43, .28, .14}, 0x261f31, 0, .05);
        for (double side : {-.105, .105})
            m.box({side, 1.28, .34}, {.047, .082, .02}, 0xffdd89);
        m.rod(up * .91, up * 1.05, .38, .32, brass);
        drawMesh(m);
        glEndList();
        last = Clock::now();
        return SetTimer(hwnd, 1, 16, nullptr) != 0;
    }
    void textAt(int x, int y, string s, Color c = 0xffebc6) {
        color(c);
        glRasterPos2i(x, y);
        glListBase(font);
        glCallLists(GLsizei(s.size()), GL_UNSIGNED_BYTE, s.data());
    }
    void frame(HWND hwnd) {
        RECT rc;
        GetClientRect(hwnd, &rc);
        int w = rc.right, h = rc.bottom;
        if (!w || !h)
            return;
        auto &g = state;
        glViewport(0, 0, w, h);
        glClearColor(.96f, .62f, .42f, 1);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        double aspect = double(w) / h;
        glFrustum(-.067 * aspect, .067 * aspect, -.067, .067, .1, 110);
        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
        glRotated(21, 1, 0, 0);
        glTranslated(0, -5.8, -g.distance - 6.4);
        glRotated(-g.angle * 180 / pi, 0, 1, 0);
        glEnable(GL_DEPTH_TEST);
        GLfloat fog[] = {.95f, .62f, .52f, 1};
        glFogfv(GL_FOG_COLOR, fog);
        glFogi(GL_FOG_MODE, GL_LINEAR);
        glFogf(GL_FOG_START, 15);
        glFogf(GL_FOG_END, 64);
        glEnable(GL_FOG);
        glCallList(world);
        glDisable(GL_FOG);
        auto heroPos = radial(g.angle, g.distance);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);
        auto shadow = [](V pos, double a, double b, double y) {
            glBegin(GL_TRIANGLE_FAN);
            glColor4ub(19, 14, 31, 187);
            vertex(pos + up * y);
            glColor4ub(19, 14, 31, 0);
            for (int i = 0; i <= 48; i++)
                vertex(pos + V{a * cos(i * tau / 48), y, b * sin(i * tau / 48)});
            glEnd();
        };
        shadow({}, 7, 7, .012);
        shadow(heroPos, .85, .85, .017);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        auto halo = [&](V center, double r) {
            glBegin(GL_TRIANGLE_FAN);
            glColor4ub(255, 138, 25, 165);
            vertex(center);
            glColor4ub(255, 124, 20, 0);
            for (int i = 0; i <= 24; i++)
                vertex(center + radial(g.angle + pi / 2, r * cos(tau * i / 24), r * sin(tau * i / 24)));
            glEnd();
        };
        for (int i = 0; i < g.cfg.count; i++)
            if (!(g.found & (1u << i)))
                halo(g.target(i) + up * (1.05 + .16 * sin(2 * g.time + i)), 1.12);
        for (double dx : {-1.34, 1.34})
            halo({dx, 2.31, 3.58}, .81);
        if (g.score == g.cfg.count)
            halo({0, 2, 3.7}, 2.4);
        if (g.win)
            for (int i = 0; i < 120; i++)
                halo(radial(i * 2.4 + g.time * .4, 4.3 + sin(i * 1.8), fmod(i * .8 + g.time * 2, 12.)),
                     .2);
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
        glPushMatrix();
        glTranslated(heroPos.x, 0, heroPos.z);
        glRotated((g.angle + g.heading) * 180 / pi, 0, 1, 0);
        double stride = g.moving && !g.paused ? sin(g.time * 12) * .12 : 0;
        Mesh feet;
        for (double side : {-1., 1.})
            feet.box({side * .14, .18, side * stride}, {.18, .34, .22}, dark);
        drawMesh(feet);
        glTranslated(0, abs(stride) * .5, 0);
        glCallList(hero);
        glPopMatrix();
        double closest = 1e9;
        V goal = {0, 0, 5.55};
        for (int i = 0; i < g.cfg.count; i++)
            if (!(g.found & (1u << i))) {
                V p = g.target(i);
                V delta = p - heroPos;
                if (delta.dot(delta) < closest) {
                    closest = delta.dot(delta);
                    goal = p;
                }
                double y = 1.05 + .16 * sin(2 * g.time + i);
                glBegin(GL_TRIANGLES);
                for (int j = 0; j < 5; j++) {
                    V a = p + radial(g.time + j * tau / 5, .29, y),
                      b = p + radial(g.time + (j + 1) * tau / 5, .29, y);
                    color(j % 2 ? 0xffefa1 : 0xffc040);
                    vertex(a);
                    vertex(b);
                    vertex(p + up * (y + .52));
                    color(j % 2 ? 0xffad23 : 0xf78132);
                    vertex(a);
                    vertex(b);
                    vertex(p + up * (y - .52));
                }
                glEnd();
                glBegin(GL_LINE_LOOP);
                color(brass);
                for (int j = 0; j < 40; j++)
                    vertex(p + radial(j * tau / 40, .65, .045));
                glEnd();
            }
        glDisable(GL_DEPTH_TEST);
        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        glOrtho(0, w, 0, h, -1, 1);
        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glColor4ub(11, 21, 35, 223);
        glRecti(0, h - 55, w, h);
        glRecti(0, 0, w, 43);
        glDisable(GL_BLEND);
        textAt(24, h - 35,
               "EMBERWATCH    /    " + to_string(g.score) + " of " + to_string(g.cfg.count) + " embers");
        textAt(w - 105, h - 35, to_string(max(0, int(ceil(g.cfg.seconds - g.elapsed)))) + " sec");
        string label = g.win                    ? "Beacon restored!    R to replay"
                       : g.lost                 ? "Night has fallen.    R to retry"
                       : g.paused               ? "Paused    /    P to resume"
                       : g.score == g.cfg.count ? "Return to the tower door"
                                                : "Collect the floating embers";
        textAt(24, 15, label, 0xffcc69);
        if (w > 720)
            textAt(w - 330, 15, "WASD   Move     P   Pause     R   Retry");
        if (g.running) {
            color(0xfcd083);
            glRecti(0, h - 57, int(w * max(0., 1 - g.elapsed / g.cfg.seconds)), h - 54);
        }
        if (!g.win && !g.lost) {
            double dir = atan2(goal.x, goal.z) - g.angle;
            double x = sin(dir) * hypot(goal.x, goal.z),
                   y = g.distance - cos(dir) * hypot(goal.x, goal.z);
            glTranslated(w * .5, h - 85, 0);
            color(0x192032);
            glBegin(GL_POLYGON);
            for (int i = 0; i < 32; i++)
                glVertex2d(21 * sin(i * tau / 32), 21 * cos(i * tau / 32));
            glEnd();
            glRotated(-atan2(x, y) * 180 / pi, 0, 0, 1);
            color(0xffda69);
            glBegin(GL_TRIANGLES);
            glVertex2i(0, 15);
            glVertex2i(-10, -9);
            glVertex2i(10, -9);
            glEnd();
        }
        SwapBuffers(dc);
    }
    static LRESULT CALLBACK proc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
        if (msg == WM_NCCREATE)
            SetWindowLongPtrW(
                h, GWLP_USERDATA,
                reinterpret_cast<LONG_PTR>(reinterpret_cast<CREATESTRUCTW *>(lp)->lpCreateParams));
        auto g = reinterpret_cast<Game *>(GetWindowLongPtrW(h, GWLP_USERDATA));
        if (!g)
            return DefWindowProcW(h, msg, wp, lp);
        auto &s = g->state;
        switch (msg) {
        case WM_CREATE:
            return g->init(h) ? 0 : -1;
        case WM_TIMER: {
            auto now = Clock::now();
            double dt = chrono::duration<double>(now - g->last).count();
            g->last = now;
            if (IsIconic(h) || GetForegroundWindow() != h)
                return 0;
            auto k = g->keys;
            s.tick(min(dt, .1), (k['D'] || k[VK_RIGHT]) - (k['A'] || k[VK_LEFT]),
                   (k['W'] || k[VK_UP]) - (k['S'] || k[VK_DOWN]));
            InvalidateRect(h, nullptr, FALSE);
            return 0;
        }
        case WM_KILLFOCUS:
            fill_n(g->keys, 256, false);
            return 0;
        case WM_KEYDOWN:
            if (wp == VK_ESCAPE)
                return DestroyWindow(h);
            if (wp == 'R')
                s = State{s.cfg};
            if (wp == 'P' && !(lp & (1 << 30)))
                s.paused = !s.paused;
            if (wp < 256)
                g->keys[wp] = true;
            return 0;
        case WM_KEYUP:
            if (wp < 256)
                g->keys[wp] = false;
            return 0;
        case WM_PAINT: {
            PAINTSTRUCT p;
            BeginPaint(h, &p);
            g->frame(h);
            EndPaint(h, &p);
            return 0;
        }
        case WM_DESTROY:
            KillTimer(h, 1);
            wglMakeCurrent(nullptr, nullptr);
            wglDeleteContext(g->context);
            ReleaseDC(h, g->dc);
            PostQuitMessage(0);
            return 0;
        }
        return DefWindowProcW(h, msg, wp, lp);
    }
};
int play(Settings cfg) {
    SetProcessDPIAware();
    Game game;
    game.state.cfg = cfg;
    WNDCLASSW wc{};
    wc.lpfnWndProc = Game::proc;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.lpszClassName = L"MipudGame";
    wc.style = CS_OWNDC;
    wc.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
    RegisterClassW(&wc);
    HWND h =
        CreateWindowW(wc.lpszClassName, L"Emberwatch   /   MIPUD", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT,
                      CW_USEDEFAULT, 1100, 730, nullptr, nullptr, wc.hInstance, &game);
    if (!h)
        throw runtime_error("game window failed");
    ShowWindow(h, SW_SHOW);
    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return 0;
}
} // namespace beacon
