// GPL-3.0-only. Native Windows MUDLARK front end. Bitmap helper adapted from sibling GRITBREAK (same Granularity fork).
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>
#include <stdexcept>
#include "mudlark_ground.h"
#include "fatal.h"
#include "../tests/mudlark-native/drive.h"
namespace {
using namespace mudlark;
struct Bitmap {
    HDC dc=nullptr; HBITMAP bitmap=nullptr; HGDIOBJ previous=nullptr;
    uint32_t* px=nullptr; int w=0,h=0;
    Bitmap(int width,int height):w(width),h(height){
        BITMAPINFO info{};
        info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER); info.bmiHeader.biWidth=w;
        info.bmiHeader.biHeight=-h; info.bmiHeader.biPlanes=1; info.bmiHeader.biBitCount=32;
        info.bmiHeader.biCompression=BI_RGB;
        dc=CreateCompatibleDC(nullptr);
        bitmap=CreateDIBSection(dc,&info,DIB_RGB_COLORS,reinterpret_cast<void**>(&px),nullptr,0);
        if(!dc||!bitmap||!px)throw std::runtime_error("Could not allocate scene image");
        previous=SelectObject(dc,bitmap);
    }
    ~Bitmap(){if(dc&&previous)SelectObject(dc,previous); if(bitmap)DeleteObject(bitmap); if(dc)DeleteDC(dc);}
    Bitmap(const Bitmap&)=delete;
    void clear(COLORREF c){std::fill_n(px,size_t(w)*h,(uint32_t(GetRValue(c))<<16)|(uint32_t(GetGValue(c))<<8)|GetBValue(c));}
    void fill(int x,int y,int width,int height,COLORREF c){
        RECT r{x,y,x+width,y+height}; auto b=CreateSolidBrush(c); FillRect(dc,&r,b); DeleteObject(b);
    }
    void polygon(std::initializer_list<POINT> p,COLORREF c,COLORREF edge){
        auto b=CreateSolidBrush(c); auto pen=CreatePen(PS_SOLID,1,edge);
        auto oldb=SelectObject(dc,b),oldp=SelectObject(dc,pen);
        Polygon(dc,p.begin(),int(p.size())); SelectObject(dc,oldp); SelectObject(dc,oldb);
        DeleteObject(pen); DeleteObject(b);
    }
    void line(POINT a,POINT b,COLORREF c,int width=1){
        auto pen=CreatePen(PS_SOLID,width,c); auto old=SelectObject(dc,pen);
        MoveToEx(dc,a.x,a.y,nullptr); LineTo(dc,b.x,b.y); SelectObject(dc,old); DeleteObject(pen);
    }
    void text(int x,int y,const std::wstring& s,COLORREF c,int size=16,int weight=FW_NORMAL){
        HFONT font=CreateFontW(-size,0,0,0,weight,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,
            CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
        auto old=SelectObject(dc,font); SetBkMode(dc,TRANSPARENT); SetTextColor(dc,c);
        TextOutW(dc,x,y,s.c_str(),int(s.size())); SelectObject(dc,old); DeleteObject(font);
    }
    void disk(int x,int y,int r,Vec3 color,bool shiny=false){
        if(x+r<0||x-r>=w||y+r<0||y-r>=h)return;
        const float inv=1.f/std::max(1,r);
        for(int v=std::max(-r,-y);v<=std::min(r,h-1-y);++v){
            for(int u=std::max(-r,-x);u<=std::min(r,w-1-x);++u){
                float a=u*inv,b=v*inv,rr=a*a+b*b;if(rr>1)continue;
                float nz=std::sqrt(std::max(0.f,1-rr));
                float light=.47f+.53f*std::max(0.f,(-a-b)*.36f+nz*.86f);
                float gloss=shiny? .43f*std::pow(std::max(0.f,(-a-b)*.38f+nz*.88f),14.f):0;
                auto sat=[&](float f){return uint32_t(std::clamp((f*light+gloss)*255.f,0.f,255.f));};
                px[size_t(y+v)*w+x+u]=(sat(color.x)<<16)|(sat(color.y)<<8)|sat(color.z);
            }
        }
    }
    bool save(const std::string& path){
        GdiFlush();
        BITMAPFILEHEADER file{}; BITMAPINFOHEADER info{};
        info.biSize=sizeof(info);info.biWidth=w;info.biHeight=-h;info.biPlanes=1;info.biBitCount=32;info.biCompression=BI_RGB;
        info.biSizeImage=DWORD(size_t(w)*h*4);
        file.bfType=0x4d42;file.bfOffBits=sizeof(file)+sizeof(info);file.bfSize=file.bfOffBits+info.biSizeImage;
        std::ofstream out(path,std::ios::binary);
        out.write(reinterpret_cast<const char*>(&file),sizeof(file));
        out.write(reinterpret_cast<const char*>(&info),sizeof(info));
        out.write(reinterpret_cast<const char*>(px),info.biSizeImage);
        return static_cast<bool>(out);
    }
};

struct Projection {
    int w,h; bool top,close; Vec3 center;
    float scale()const{
        return std::max(1.f,std::min((w-45)/(close?5.0f:top?9.7f:11.6f),(h-190)/(close?3.4f:top?4.6f:4.0f)));
    }
    POINT point(Vec3 p)const{
        float s=scale(), x=p.x-center.x, z=p.z-center.z;
        return {LONG(w*.5f+s*(x+(top?0.f:.50f*z))),LONG(h*.50f+s*(top?z:.85f*z-p.y+.12f))};
    }
    float depth(Vec3 p)const{return top?p.y:(p.z+.6f*p.y-.50f*p.x);}
};
struct Run {
    Scene scene=overburden();
    Sim sim;
    Trial trial;
    SimParams params;
    std::vector<ParticleSample> particles,initial;
    GroundFeedback ground{};
    bool paused=true, feedback=true;
    unsigned ticks=0;
    float minWet=1,maxWet=0,minBed=1,maxBed=0;
    Run(){sim.load(scene,true);sim.snapshot(initial,true);reset();}
    void reset(){
        sim.reset();trial={}; params=settings(scene); ticks=0;paused=true;
        minWet=1;maxWet=0;minBed=1;maxBed=0;
        sim.snapshot(particles);ground=measureGround(particles,trial.pos);
    }
    void advance(Controls controls){
        if(paused||trial.end!=End::Running)return;
        ground=measureGround(particles,trial.pos);
        minWet=std::min(minWet,ground.wetFraction);maxWet=std::max(maxWet,ground.wetFraction);
        minBed=std::min(minBed,ground.surface);maxBed=std::max(maxBed,ground.surface);
        trial.advance(controls,params,feedback?&ground:nullptr);
        sim.step(params,scene.substeps);++ticks;sim.snapshot(particles);
    }
};
std::wstring decimal(float f,int digits=1){
    wchar_t buf[48]{};swprintf_s(buf,L"%.*f",digits,f);return buf;
}
void render(Bitmap& b,const Run& r,bool top,bool close){
    int w=b.w,h=b.h; b.clear(RGB(15,21,24));
    Projection a{w,h,top,close,close?r.trial.pos:Vec3{0,0,0}};
    auto p=[&](float x,float y,float z){return a.point({x,y,z});};
    b.polygon({p(minX,0,minZ),p(maxX,0,minZ),p(maxX,0,maxZ),p(minX,0,maxZ)},RGB(52,47,42),RGB(106,100,87));
    // All visible terrain and landmarks are the actual solver particles.
    struct Entry{float depth;const ParticleSample* grain;};
    std::vector<Entry> draw;draw.reserve(r.particles.size()+1);
    for(auto& g:r.particles)draw.push_back({a.depth(g.position),&g});
    draw.push_back({a.depth(r.trial.pos),nullptr});
    std::sort(draw.begin(),draw.end(),[](auto x,auto y){return x.depth<y.depth;});
    GdiFlush();
    for(auto e:draw){
        if(!e.grain){
            auto q=a.point(r.trial.pos); int rad=std::max(4,int(a.scale()*radius+.5f));
            b.disk(q.x,q.y,rad+2,{.62f,.78f,.78f},true);
            b.disk(q.x,q.y,rad,{.19f,.47f,.50f},true);
            continue;
        }
        auto& g=*e.grain; if(g.material>=unsigned(r.scene.matCount))continue;
        auto q=a.point(g.position);
        auto& c=r.scene.mat[g.material].color;
        float var=.79f+.23f*float((g.id*37)%59)/58.f;
        // Native altitude, not a painted rut: deep clay is darker and pushed-up piles catch light.
        if(g.material==1) var*=.57f+.52f*std::clamp(g.position.y/.245f,0.f,1.f);
        b.disk(q.x,q.y,std::max(1,int(a.scale()*g.radius+.65f)),{c[0]*var,c[1]*var,c[2]*var});
    }
    auto pos=a.point(r.trial.pos);
    auto nose=a.point({r.trial.pos.x+.43f*std::cos(r.trial.heading),r.trial.pos.y+.09f,r.trial.pos.z+.43f*std::sin(r.trial.heading)});
    b.line(pos,nose,RGB(155,240,243),3);
    auto ring=[&](const Gate& g,COLORREF c){
        POINT q=p(g.x+g.radius,.05f,g.z);
        for(int i=1;i<=50;++i){float f=6.2831853f*i/50;POINT n=p(g.x+g.radius*std::cos(f),.05f,g.z+g.radius*std::sin(f));b.line(q,n,c,1);q=n;}
    };
    for(unsigned i=0;i<gates.size();++i){
        auto& g=gates[i];COLORREF c=int(i)<r.trial.next?RGB(84,170,122):int(i)==r.trial.next?RGB(255,218,129):RGB(148,139,113);
        ring(g,c);auto q=p(g.x,.38f,g.z);
        b.text(q.x-25,q.y-32,std::to_wstring(i+1)+L" "+std::wstring(g.name,g.name+strlen(g.name)),c,13,FW_BOLD);
    }
    ring(marker,r.trial.surveyed?RGB(84,170,122):RGB(113,192,247));
    auto mq=p(marker.x,.38f,marker.z);b.text(mq.x-27,mq.y-25,L"SURVEY",RGB(113,192,247),13,FW_BOLD);
    int y=h-100;
    b.fill(0,0,w,87,RGB(20,28,32));b.line({0,86},{w,86},RGB(70,86,89));
    b.text(18,10,L"MUDLARK / OVERBURDEN RUN",RGB(218,233,233),24,FW_BOLD);
    b.text(18,42,L"W/S  Drive / reverse    A/D  Steer    Space  Brake    Tab  Overhead    C  Close view",RGB(165,190,190),15);
    b.text(18,62,L"Enter  Start / pause    R  Restore trial    Esc  Exit",RGB(165,190,190),15);
    b.fill(0,y,w,100,RGB(20,28,32));b.line({0,y},{w,y},RGB(70,86,89));
    auto e=r.trial.end;
    std::wstring status=e==End::Complete?L"TRIAL COMPLETE":e==End::Boundary?L"OUT OF BOUNDS":
        e==End::Timeout?L"TRIAL EXPIRED":r.paused?L"READY / PAUSED":L"RUNNING";
    COLORREF c=e==End::Complete?RGB(101,230,170):e!=End::Running?RGB(250,108,91):RGB(240,194,100);
    b.text(18,y+9,status,c,20,FW_BOLD);
    std::wstring next=e==End::Running?std::wstring(gates[r.trial.next].name,gates[r.trial.next].name+strlen(gates[r.trial.next].name)):L"---";
    b.text(18,y+38,L"Gates "+std::to_wstring(r.trial.next)+L"/4   Next "+next+L"    Survey "+(r.trial.surveyed?L"FOUND":L"optional")+L"    Sim "+decimal(r.trial.ticks*stepTime)+L" s",RGB(207,220,220),16);
    b.text(18,y+65,L"Return through your own displaced trail. Ground contact is sampled from live grains.",RGB(144,177,178),14);
    int bx=std::max(w-264,20);b.text(bx,y+10,L"SPEED "+decimal(std::abs(r.trial.velocity),2)+L" m/s",RGB(180,223,223),16,FW_BOLD);
    b.text(bx,y+37,L"Clay "+decimal(r.ground.wetFraction*100,0)+L"%    Bed "+decimal(r.ground.surface*100,0)+L" cm",RGB(189,173,150),14);
    b.fill(bx,y+62,220,6,RGB(49,58,60));b.fill(bx,y+62,int(220*r.ground.wetFraction),6,RGB(151,92,49));
}
struct Input{
    bool up=false,down=false,left=false,right=false,brake=false;
    void release(){*this={};}
    void key(WPARAM k,bool held){
        switch(k){case 'W':case VK_UP:up=held;break;case 'S':case VK_DOWN:down=held;break;
        case 'A':case VK_LEFT:left=held;break;case 'D':case VK_RIGHT:right=held;break;case VK_SPACE:brake=held;break;}
    }
    Controls controls()const{return{float(up)-float(down),float(right)-float(left),brake};}
};
struct Window{
    Run run;Input input; bool top=false,close=false;
    double carry=0;std::chrono::steady_clock::time_point last=std::chrono::steady_clock::now();
    void update(){
        auto now=std::chrono::steady_clock::now();float dt=std::chrono::duration<float>(now-last).count();last=now;
        if(run.paused||run.trial.end!=End::Running){carry=0;return;}carry+=std::min(.07f,dt);
        for(int i=0;i<2&&carry>=stepTime;++i,carry-=stepTime)run.advance(input.controls());
        carry=std::min(carry,double(stepTime));
    }
};
LRESULT CALLBACK proc(HWND wnd,UINT msg,WPARAM wp,LPARAM lp){
    if(msg==WM_NCCREATE)SetWindowLongPtrW(wnd,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(reinterpret_cast<CREATESTRUCTW*>(lp)->lpCreateParams));
    auto* v=reinterpret_cast<Window*>(GetWindowLongPtrW(wnd,GWLP_USERDATA));if(!v)return DefWindowProcW(wnd,msg,wp,lp);
    try{switch(msg){
        case WM_ERASEBKGND:return 1;
        case WM_PAINT:{
            RECT rc{};GetClientRect(wnd,&rc);PAINTSTRUCT ps{};HDC target=BeginPaint(wnd,&ps);
            if(rc.right>=700&&rc.bottom>=500){Bitmap b(rc.right,rc.bottom);render(b,v->run,v->top,v->close);BitBlt(target,0,0,b.w,b.h,b.dc,0,0,SRCCOPY);}
            EndPaint(wnd,&ps);return 0;
        }
        case WM_GETMINMAXINFO:reinterpret_cast<MINMAXINFO*>(lp)->ptMinTrackSize={920,620};return 0;
        case WM_TIMER:v->update();InvalidateRect(wnd,nullptr,FALSE);return 0;
        case WM_KEYDOWN:
            v->input.key(wp,true);if(!(lp&(1LL<<30))){
                if(wp==VK_RETURN)v->run.paused=!v->run.paused;
                if(wp==VK_TAB)v->top=!v->top;if(wp=='C')v->close=!v->close;
                if(wp=='R'){v->run.reset();v->input.release();}if(wp==VK_ESCAPE)DestroyWindow(wnd);
            }return 0;
        case WM_KEYUP:v->input.key(wp,false);return 0;
        case WM_KILLFOCUS:v->input.release();v->run.paused=true;return 0;
        case WM_DESTROY:KillTimer(wnd,1);PostQuitMessage(0);return 0;
    }}catch(const std::exception& e){MessageBoxA(wnd,e.what(),"MUDLARK error",MB_OK|MB_ICONERROR);DestroyWindow(wnd);return 0;}
    return DefWindowProcW(wnd,msg,wp,lp);
}
int witness(){
    setFatalQuiet(true); Run r; Bitmap b(1280,820);
    std::ofstream report("mudlark-view-witness.txt");
    auto capture=[&](const char* name,bool top,bool close){render(b,r,top,close);if(!b.save(name))throw std::runtime_error("capture write");};
    capture("mudlark-start.bmp",false,false);
    Input keys; keys.key('W',true);r.advance(keys.controls());
    if(r.ticks!=0)return 11;
    r.paused=false;
    // Binary keyboard commands use the normal game action handler and native feedback.
    evidence::Drive pilot(true);
    std::vector<Controls> intents; std::vector<Vec3> actualPose; std::vector<float> actualSpeed;
    for(int i=0;i<1500&&r.trial.end==End::Running;++i){
        auto c=pilot.input(r.trial);
        keys.key('W',c.drive>.1f);keys.key('S',c.drive<-.1f);
        // Pulse the binary steering so its average equals the requested intent.
        float phase=float((i*37)%100)/100.f;
        keys.key('A',c.steer<0&&phase<-c.steer);keys.key('D',c.steer>0&&phase<c.steer);
        keys.key(VK_SPACE,c.brake);intents.push_back(keys.controls());r.advance(intents.back());actualPose.push_back(r.trial.pos);actualSpeed.push_back(r.trial.velocity);
        if(i==220)capture("mudlark-cut.bmp",false,true);

    }
    capture("mudlark-finish.bmp",true,false);
    report<<"finish="<<int(r.trial.end)<<" gates="<<r.trial.next<<" survey="<<r.trial.surveyed<<" ticks="<<r.ticks
        <<" wet_range="<<r.minWet<<","<<r.maxWet<<" bed_range="<<r.minBed<<","<<r.maxBed<<" bad="<<r.sim.stats().badParticles<<"\n";
    bool complete=r.trial.end==End::Complete&&r.trial.surveyed&&r.trial.next==4&&r.sim.stats().badParticles==0;
    std::vector<ParticleSample> cut,still,reset;
    r.sim.snapshot(cut,true);int duration=r.ticks;
    float liveX=r.trial.pos.x,liveZ=r.trial.pos.z;
    r.reset();r.paused=false;
    for(int i=0;i<duration;++i)r.advance({});
    r.sim.snapshot(still,true);
    size_t rut=0,depth=0,anchors=0;
    for(size_t i=0;i<cut.size();++i){
        if(cut[i].id!=still[i].id)return 12;
        auto a=cut[i].position,q=still[i].position;
        float d=std::hypot(a.x-q.x,a.z-q.z),dy=std::abs(a.y-q.y);
        if(cut[i].material==1){rut+=d>.08f;depth+=dy>.035f;}
        if(cut[i].material>=2&&d+dy>1e-5f)++anchors;
    }
    report<<"wet_displaced_gt8cm="<<rut<<" depth_gt3_5cm="<<depth<<" moved_pins="<<anchors<<" stationary_gates="<<r.trial.next<<"\n";
    const bool idle=r.trial.next==0;
    // Identical recorded commands, same authored scene and solver, native footprint feedback disabled.
    r.reset();r.feedback=false;r.paused=false;
    float dyMax=0,dxMax=0,dvMax=0;
    for(size_t i=0;i<intents.size();++i){
        r.advance(intents[i]);auto a=actualPose[i],q=r.trial.pos;
        dyMax=std::max(dyMax,std::abs(a.y-q.y));dxMax=std::max(dxMax,std::hypot(a.x-q.x,a.z-q.z));
        dvMax=std::max(dvMax,std::abs(actualSpeed[i]-r.trial.velocity));
    }
    report<<"feedback_off_gates="<<r.trial.next<<" max_y_delta="<<dyMax<<" max_planar_delta="<<dxMax<<" max_speed_delta="<<dvMax<<"\n";
    r.feedback=true;
    r.reset();r.sim.snapshot(reset,true);size_t mismatch=0;
    for(size_t i=0;i<reset.size();++i){auto a=reset[i].position,q=r.initial[i].position;
        mismatch+=reset[i].id!=r.initial[i].id||std::hypot(a.x-q.x,a.z-q.z)+std::abs(a.y-q.y)>1e-6f;}
    report<<"reset_mismatch="<<mismatch<<" paused="<<r.paused<<" particles="<<reset.size()<<"\n";
    r.paused=false;keys.release();keys.key('W',true);keys.key('A',true);
    for(int i=0;i<500&&r.trial.end==End::Running;++i)r.advance(keys.controls());
    capture("mudlark-wrong-line.bmp",false,false);
    report<<"wrong_line_end="<<int(r.trial.end)<<" gates="<<r.trial.next<<" final="<<liveX<<","<<liveZ<<"\n";
    return complete&&idle&&dyMax>.035f&&dxMax>.06f&&dvMax>.06f&&rut>100&&depth>100&&!anchors&&!mismatch&&r.trial.end!=End::Complete?0:13;
}
}
int WINAPI wWinMain(HINSTANCE inst,HINSTANCE,PWSTR args,int show)try {
    if(std::wstring(args)==L"--witness")return witness();
    Window v;WNDCLASSW cls{};cls.hInstance=inst;cls.lpfnWndProc=proc;
    cls.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));cls.lpszClassName=L"MudlarkTrial";
    if(!RegisterClassW(&cls))return 1;
    HWND wnd=CreateWindowExW(0,cls.lpszClassName,L"MUDLARK - Overburden Run",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,1280,820,nullptr,nullptr,inst,&v);
    if(!wnd)return 2;ShowWindow(wnd,show);SetTimer(wnd,1,16,nullptr);
    MSG m{};while(GetMessageW(&m,nullptr,0,0)>0){TranslateMessage(&m);DispatchMessageW(&m);}return int(m.wParam);
}catch(const std::exception& e){if(std::wstring(args)!=L"--witness")MessageBoxA(nullptr,e.what(),"MUDLARK startup error",MB_OK|MB_ICONERROR);return 3;}
