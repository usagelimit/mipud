#pragma once
#include <windowsx.h>
#include <GL/gl.h>
#pragma comment(lib,"opengl32.lib")
#pragma comment(lib,"user32.lib")
#pragma comment(lib,"gdi32.lib")

namespace viewer {
struct Camera {
    double yaw=-32, pitch=24, zoom=1, x=0, y=0;
};
struct Window {
    const vector<Box>& scene;
    Camera cam;
    forge::Mesh* mesh;
    GLuint display=0;
    HDC dc{};
    HGLRC context{};
    POINT last{};
    array<double,3> mid{};
    double radius{},floorY{};
    bool grid=true;

    explicit Window(const vector<Box>& boxes,forge::Mesh* model):scene(boxes),mesh(model) {
        array<double,3> low{1e15,1e15,1e15}, high{-1e15,-1e15,-1e15};
        for(auto& b:scene) for(int i:{0,b.count-1}) {
            auto p=center(b,i);
            for(int j=0;j<3;j++) {
                low[j]=min(low[j],p[j]-b.size[j]/2);
                high[j]=max(high[j],p[j]+b.size[j]/2);
            }
        }
        if(mesh) {
            for(auto& f:mesh->faces) for(auto p:{f.a,f.b,f.c}) {
                int j=0;
                for(double x:{p.x,p.y,p.z}) {
                    low[j]=min(low[j],x);high[j]=max(high[j],x);++j;
                }
            }
            grid=false;
            cam={-21,10,1.24};
        }
        for(int j=0;j<3;j++) {
            mid[j]=(low[j]+high[j])/2;
            radius=hypot(radius,(high[j]-low[j])/2);
        }
        if(radius<=0) throw runtime_error("model below coordinate precision");
        if(mesh) {
            auto norm=[&](forge::V p){return (p-forge::V{mid[0],mid[1],mid[2]})*(1./radius);};
            for(auto& f:mesh->faces) {f.a=norm(f.a);f.b=norm(f.b);f.c=norm(f.c);}
            forge::shade(*mesh);
        }
        floorY=(low[1]-mid[1])/radius-.002;
    }

    bool init(HWND hwnd) {
        dc=GetDC(hwnd);
        PIXELFORMATDESCRIPTOR fmt{};
        fmt.nSize=sizeof(fmt); fmt.nVersion=1;
        fmt.dwFlags=PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|PFD_DOUBLEBUFFER;
        fmt.iPixelType=PFD_TYPE_RGBA; fmt.cColorBits=24; fmt.cDepthBits=24;
        int format=ChoosePixelFormat(dc,&fmt);
        if(!format || !SetPixelFormat(dc,format,&fmt)) return false;
        context=wglCreateContext(dc);
        return context && wglMakeCurrent(dc,context);
    }

    void draw(HWND hwnd) {
        RECT rc;
        GetClientRect(hwnd,&rc);
        int w=rc.right,h=rc.bottom;
        if(!w || !h) return;
        glViewport(0,0,w,h);
        glClearColor(.055f,.076f,.11f,1);
        glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        double scale=1.1/(min(w,h)*cam.zoom);
        glOrtho(-w*scale,w*scale,-h*scale,h*scale,-8,8);
        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
        glTranslated(cam.x,cam.y,0);
        glRotated(cam.pitch,1,0,0);
        glRotated(cam.yaw,0,1,0);
        glEnable(GL_DEPTH_TEST);
        if(grid) {
            glBegin(GL_LINES);
            for(int i=-30;i<=30;i++) {
                if(i%5) glColor3ub(24,34,47); else glColor3ub(35,49,66);
                glVertex3d(i*.1,floorY,-3); glVertex3d(i*.1,floorY,3);
                glVertex3d(-3,floorY,i*.1); glVertex3d(3,floorY,i*.1);
            }
            glEnd();
            glClear(GL_DEPTH_BUFFER_BIT);
        }
        if(mesh) {
            if(!display) {
                display=glGenLists(1);
                glNewList(display,GL_COMPILE);
                glBegin(GL_TRIANGLES);
                for(auto& f:mesh->faces) {
                    glColor3ub(GLubyte(f.color>>16),GLubyte(f.color>>8),GLubyte(f.color));
                    for(auto v:{f.a,f.b,f.c}) glVertex3d(v.x,v.y,v.z);
                }
                glEnd();
                glEndList();
            }
            glCallList(display);
            SwapBuffers(dc);
            return;
        }
        constexpr int faces[][4]={{0,2,3,1},{4,5,7,6},{0,1,5,4},{2,6,7,3},{0,4,6,2},{1,3,7,5}};
        constexpr GLubyte color[][3]={{82,125,159},{107,178,208},{49,79,109},
                                      {197,239,244},{79,145,183},{62,109,146}};
        glEnable(GL_POLYGON_OFFSET_FILL);
        glPolygonOffset(1,1);
        for(int pass=0;pass<2;pass++) {
            glBegin(pass?GL_LINES:GL_QUADS);
            for(auto& b:scene) for(int i=0;i<b.count;i++) {
                auto p=center(b,i);
                double v[8][3];
                for(int k=0;k<8;k++) for(int j=0;j<3;j++)
                    v[k][j]=(p[j]-mid[j]+((k>>j)&1?.5:-.5)*b.size[j])/radius;
                if(pass) {
                    glColor3ub(29,61,85);
                    for(int k=0;k<8;k++) for(int bit:{1,2,4}) if(!(k&bit)) {
                        glVertex3dv(v[k]); glVertex3dv(v[k|bit]);
                    }
                } else for(int f=0;f<6;f++) {
                    glColor3ubv(color[f]);
                    for(int k:faces[f]) glVertex3dv(v[k]);
                }
            }
            glEnd();
        }
        SwapBuffers(dc);
    }

    static LRESULT CALLBACK proc(HWND h,UINT msg,WPARAM wp,LPARAM lp) {
        if(msg==WM_NCCREATE) SetWindowLongPtrW(h,GWLP_USERDATA,
            reinterpret_cast<LONG_PTR>(reinterpret_cast<CREATESTRUCTW*>(lp)->lpCreateParams));
        auto self=reinterpret_cast<Window*>(GetWindowLongPtrW(h,GWLP_USERDATA));
        if(!self) return DefWindowProcW(h,msg,wp,lp);
        auto& c=self->cam;
        POINT pt{GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};
        switch(msg) {
        case WM_CREATE: return self->init(h)?0:-1;
        case WM_PAINT: {
            PAINTSTRUCT paint;
            BeginPaint(h,&paint);
            self->draw(h);
            EndPaint(h,&paint);
            return 0;
        }
        case WM_LBUTTONDOWN: case WM_RBUTTONDOWN:
            SetCapture(h); self->last=pt; return 0;
        case WM_LBUTTONUP: case WM_RBUTTONUP:
            ReleaseCapture(); return 0;
        case WM_MOUSEMOVE: {
            if(GetCapture()!=h) return 0;
            int dx=pt.x-self->last.x,dy=pt.y-self->last.y;
            self->last=pt;
            if(wp&MK_RBUTTON) {
                RECT r; GetClientRect(h,&r);
                double unit=2.2/(max(1L,min(r.right,r.bottom))*c.zoom);
                c.x+=dx*unit; c.y-=dy*unit;
            } else {
                c.yaw+=dx*.45;
                c.pitch=clamp(c.pitch+dy*.45,-90.,90.);
            }
            break;
        }
        case WM_MOUSEWHEEL:
            c.zoom=clamp(c.zoom*pow(1.15,GET_WHEEL_DELTA_WPARAM(wp)/120.),.05,200.);
            break;
        case WM_KEYDOWN:
            if(wp==VK_ESCAPE) return DestroyWindow(h);
            if(wp=='R') c=self->mesh?Camera{-21,10,1.24}:Camera{};
            if(wp=='G') self->grid=!self->grid;
            break;
        case WM_DESTROY:
            wglMakeCurrent(nullptr,nullptr);
            wglDeleteContext(self->context);
            ReleaseDC(h,self->dc);
            PostQuitMessage(0); return 0;
        default: return DefWindowProcW(h,msg,wp,lp);
        }
        InvalidateRect(h,nullptr,FALSE);
        return 0;
    }
};

int show(const vector<Box>& scene,const fs::path& path,forge::Mesh* mesh=nullptr) {
    SetProcessDPIAware();
    Window view(scene,mesh);
    WNDCLASSW cls{};
    cls.style=CS_OWNDC|CS_HREDRAW|CS_VREDRAW;
    cls.lpfnWndProc=Window::proc;
    cls.hInstance=GetModuleHandleW(nullptr);
    cls.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));
    cls.lpszClassName=L"MipudPreview";
    if(!RegisterClassW(&cls)) throw runtime_error("cannot register preview window");
    auto title=L"MIPUD   /   "+path.filename().wstring()+
        L"       |       Drag: orbit     Wheel: zoom     Right drag: pan     R: reset     G: grid";
    HWND hwnd=CreateWindowW(cls.lpszClassName,title.c_str(),WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT,CW_USEDEFAULT,min(1080,GetSystemMetrics(SM_CXSCREEN)*9/10),
        min(760,GetSystemMetrics(SM_CYSCREEN)*8/10),nullptr,nullptr,cls.hInstance,&view);
    if(!hwnd) throw runtime_error("cannot open OpenGL window; try mipud ascii instead");
    ShowWindow(hwnd,SW_SHOW);
    MSG msg{};
    while(GetMessageW(&msg,nullptr,0,0)>0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return 0;
}
}
