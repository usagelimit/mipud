#include <algorithm>
#include <limits>

struct Palette {
    HANDLE handle = GetStdHandle(STD_OUTPUT_HANDLE);
    DWORD original{};
    bool active = GetConsoleMode(handle, &original) &&
                  SetConsoleMode(handle, original | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    const char* ink(const char* code) const { return active ? code : ""; }
    ~Palette() { cout.flush(); if (active) SetConsoleMode(handle, original); }
};

void home() {
    Palette c;
    auto cyan=c.ink("\033[96m"), dim=c.ink("\033[90m"), reset=c.ink("\033[0m");
    cout << cyan << "MIPUD " MIPUD_VERSION "\n"
         << "  /\\/\\    " << reset << "Model workshop" << dim << "    /    Windows x64\n"
         << "  ----------------------------------------------------------\n"
         << cyan << "  CREATE                         INSPECT\n" << reset
         << "  new       Start a model        check     Validate a recipe\n"
         << "  demo      Preview a sample     info      Size and geometry\n"
         << "  preview   Open 3D view         list      Groups and copies\n\n"
         << cyan << "  TRANSFORM                      EXPORT\n" << reset
         << "  compact   Fold repeated rows   obj       Wavefront mesh\n"
         << "  expand    One row per box      luau      Roblox script\n\n"
         << "  play      Run Emberwatch       glb       Colored 3D mesh\n"
         << "  build     Windows game         ascii     Text preview\n\n"
         << cyan << "  Try  " << reset << "mipud demo watchtower" << dim << "     |     " << reset
         << "mipud help" << dim << " for syntax\n" << reset;
}

const char* sample(wstring key) {
    if (key==L"watchtower") return "watchtower 2 42 327375\n";
    if (key==L"bridge") return
        "box plank -7 0 0 .92 .35 4 15 1 0 0\n"
        "box pier -6 -1.8 -1.4 .7 3.3 .7 4 4 0 0\n"
        "box pier -6 -1.8 1.4 .7 3.3 .7 4 4 0 0\n"
        "box post -7 1 -1.8 .25 2 .25 8 2 0 0\n"
        "box post -7 1 1.8 .25 2 .25 8 2 0 0\n"
        "box rail 0 2 -1.8 14.4 .24 .3 2 0 0 3.6\n";
    if (key==L"tower") return
        "box base 0 0 0 7 1 7\nbox keep 0 4 0 5 7 5\n"
        "box crown 0 8 0 6 1 6\n"
        "box merlon -2.5 9 -2.5 1 1 1 4 1.6666666666666667 0 0\n"
        "box merlon -2.5 9 2.5 1 1 1 4 1.6666666666666667 0 0\n"
        "box stair 0 .25 6 2 .5 1 4 0 .5 -1\n";
    if (key==L"stairs") return "box step 0 0 0 4 .35 1 12 0 .35 1\n";
    throw runtime_error("choose watchtower, bridge, tower or stairs");
}

array<double,3> center(const Box& b, int i) {
    auto p=b.p;
    for(int j=0;j<3;j++) p[j]+=i*b.step[j];
    return p;
}

void inspect(const vector<Box>& scene,int total,bool render) {
    array<double,3> lo{1e15,1e15,1e15}, hi{-1e15,-1e15,-1e15};
    for(auto& b:scene) for(int n:{0,b.count-1}) {
        auto p=center(b,n);
        for(int j=0;j<3;j++) {
            lo[j]=min(lo[j],p[j]-b.size[j]/2);
            hi[j]=max(hi[j],p[j]+b.size[j]/2);
        }
    }
    double x=hi[0]-lo[0], y=hi[1]-lo[1], z=hi[2]-lo[2];
    cout<<total<<" boxes  |  "<<total*8<<" vertices  |  "<<total*6<<" quads  |  "<<x<<" x "<<y<<" x "<<z<<"\n";
    if(!render) return;
    constexpr int W=68,H=20;
    double scale=min(64/max(1e-12,x+.6*z),36/max(1e-12,y+.3*x+.5*z));
    char pixels[H][W]{};
    double depth[H][W];
    // Orthographic rays. Screen coordinates u=x-.6z, v=y-.3x-.5z.
    for(auto& b:scene) for(int i=0;i<b.count;i++) {
        auto p=center(b,i);
        for(int j=0;j<3;j++) p[j]=(p[j]-(lo[j]+hi[j])/2)*scale;
        double a=b.size[0]*scale/2, h=b.size[1]*scale/2, d=b.size[2]*scale/2;
        double u=p[0]-.6*p[2]+W/2, v=(.3*p[0]+.5*p[2]-p[1])/2+H/2;
        double du=a+.6*d, dv=(h+.3*a+.5*d)/2;
        for(int r=max(0,int(v-dv));r<min(H,int(v+dv)+1);r++)
        for(int col=max(0,int(u-du));col<min(W,int(u+du)+1);col++) {
            double q=col+.5-u, t=(v-r-.5)*2+.3*q;
            double side=(a-q)/.6, top=(h-t)/.68;
            double front=min({side,top,d});
            if(front<max({(-a-q)/.6,(-h-t)/.68,-d})) continue;
            if(!pixels[r][col] || front+p[2]>depth[r][col]) {
                depth[r][col]=front+p[2];
                pixels[r][col]=front==top?'#':front==side?':':'+';
            }
        }
    }
    Palette c;
    for(auto& row:pixels) {
        char prev=0;
        for(char ch:row) {
            if(c.active && ch!=prev)
                cout<<(ch=='#'?"\033[96m":ch=='+'?"\033[36m":ch==':'?"\033[94m":"\033[0m");
            cout<<(!ch?' ':ch);
            prev=ch;
        }
        cout<<c.ink("\033[0m")<<"\n";
    }
}

void transformRows(const vector<Box>& scene,ostream& out,bool compact) {
    vector<Box> rows;
    for(auto& b:scene) for(int i=0;i<b.count;i++) {
        Box row=b;
        row.p=center(b,i);
        row.count=1;
        row.step={};
        rows.push_back(row);
    }
    for(size_t i=0;i<rows.size();) {
        Box b=rows[i];
        if(compact && i+1<rows.size()) {
            for(int j=0;j<3;j++) b.step[j]=rows[i+1].p[j]-b.p[j];
            while(i+b.count<rows.size() && abs(b.step[0])<=1e6 && abs(b.step[1])<=1e6 && abs(b.step[2])<=1e6) {
                auto& next=rows[i+b.count];
                if(next.id!=b.id || next.size!=b.size || center(b,b.count)!=next.p) break;
                ++b.count;
            }
        }
        out<<"box "<<b.id;
        for(double n:b.p) out<<" "<<n;
        for(double n:b.size) out<<" "<<n;
        if(b.count>1) {
            out<<" "<<b.count;
            for(double n:b.step) out<<" "<<n;
        }
        out<<"\n";
        i+=b.count;
    }
}
