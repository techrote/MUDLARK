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
    Course course=Course::Overburden;
    Scene scene=overburden();
    Sim sim;
    Trial trial;
    SimParams params;
    std::vector<ParticleSample> particles,initial;
    GroundFeedback ground{};
    bool paused=true, feedback=true, slopeInfluence=true, lowRange=false, rimInfluence=true;
    float effort=0;
    unsigned ticks=0, lap=1, previousTicks=0;
    float minWet=1,maxWet=0,minBed=1,maxBed=0,minGrade=1,maxGrade=-1;
    Run(){select(Course::Overburden);}
    void select(Course c){
        course=c;scene=course==Course::Frost?frost():course==Course::Terrace?terrace():overburden();
        sim.load(scene,true);sim.snapshot(initial,true);reset();
    }
    GroundFeedback sample() const { return course!=Course::Overburden?measureTerrace(particles,trial.pos,trial.heading):measureGround(particles,trial.pos,trial.heading); }
    void reset(){
        sim.reset();lap=1;previousTicks=0;stage();
    }
    // A completed lap may be staged again without touching the finite native stock.
    // Both sweep endpoints move together: no invisible bulldozer sweep across the map.
    bool repeat(){
        if(trial.end!=End::Complete)return false;
        previousTicks=ticks;++lap;stage();return true;
    }
    void stage(){
        trial={};trial.course=course;trial.pos=courseStart(course);
        params=settings(scene);params.ballFrom=params.ballTo=trial.pos;ticks=0;paused=true;lowRange=false;effort=0;
        minWet=1;maxWet=0;minBed=1;maxBed=0;minGrade=1;maxGrade=-1;
        sim.snapshot(particles);ground=sample();
    }
    void advance(Controls controls){
        if(paused||trial.end!=End::Running)return;
        ground=sample();
        minWet=std::min(minWet,ground.wetFraction);maxWet=std::max(maxWet,ground.wetFraction);
        minBed=std::min(minBed,ground.surface);maxBed=std::max(maxBed,ground.surface);
        minGrade=std::min(minGrade,ground.grade);maxGrade=std::max(maxGrade,ground.grade);
        auto effective=ground;if(!slopeInfluence)effective.grade=0;
        if(!rimInfluence)effective.frontRise=effective.rearRise=0;
        controls.lowRange=lowRange;
        effort=rutResistance(effective,controls.drive);
        trial.advance(controls,params,feedback?&effective:nullptr);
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
            // Armored spherical survey rover. Shell remains a sphere matching the real contact proxy.
            b.disk(q.x,q.y,rad+2,{.29f,.43f,.44f},true);
            b.disk(q.x,q.y,rad,{.26f,.60f,.62f},true);
            POINT left=a.point({r.trial.pos.x-radius*.73f*std::sin(r.trial.heading),r.trial.pos.y+radius*.30f,r.trial.pos.z+radius*.73f*std::cos(r.trial.heading)});
            POINT right=a.point({r.trial.pos.x+radius*.73f*std::sin(r.trial.heading),r.trial.pos.y+radius*.30f,r.trial.pos.z-radius*.73f*std::cos(r.trial.heading)});
            b.line(left,right,RGB(32,58,63),std::max(2,rad/5));
            auto core=a.point({r.trial.pos.x,r.trial.pos.y+radius*.56f,r.trial.pos.z});
            GdiFlush();
            b.disk(core.x,core.y,std::max(2,rad/3),{.94f,.69f,.30f},true);
            GdiFlush();
            continue;
        }
        auto& g=*e.grain; if(g.material>=unsigned(r.scene.matCount))continue;
        auto q=a.point(g.position);
        auto& c=r.scene.mat[g.material].color;
        float var=.79f+.23f*float((g.id*37)%59)/58.f;
        // Native altitude, not a painted rut: deep clay is darker and pushed-up piles catch light.
        if(g.material==1&&r.course!=Course::Frost) var*=.57f+.52f*std::clamp(g.position.y/.245f,0.f,1.f);
        b.disk(q.x,q.y,std::max(1,int(a.scale()*g.radius+.65f)),{c[0]*var,c[1]*var,c[2]*var});
    }
    auto pos=a.point(r.trial.pos);
    auto nose=a.point({r.trial.pos.x+.43f*std::cos(r.trial.heading),r.trial.pos.y+.09f,r.trial.pos.z+.43f*std::sin(r.trial.heading)});
    b.line(pos,nose,RGB(155,240,243),3);
    auto ring=[&](const Gate& g,COLORREF c){
        float y=r.course==Course::Frost?frostBed(g.x,g.z)+.075f:r.course==Course::Terrace?terraceBed(g.x,g.z)+.075f:.05f;
        POINT q=p(g.x+g.radius,y,g.z);
        for(int i=1;i<=50;++i){float f=6.2831853f*i/50;POINT n=p(g.x+g.radius*std::cos(f),y,g.z+g.radius*std::sin(f));b.line(q,n,c,1);q=n;}
    };
    for(unsigned i=0;i<gates.size();++i){
        auto& g=courseGates(r.course)[i];COLORREF c=int(i)<r.trial.next?RGB(84,170,122):int(i)==r.trial.next?RGB(255,218,129):RGB(148,139,113);
        ring(g,c);auto q=p(g.x,.38f,g.z);
        b.text(q.x-25,q.y-32,std::to_wstring(i+1)+L" "+std::wstring(g.name,g.name+strlen(g.name)),c,13,FW_BOLD);
    }
    auto marker=courseMarker(r.course);
    ring(marker,r.trial.surveyed?RGB(84,170,122):RGB(113,192,247));
    auto mq=p(marker.x,.38f,marker.z);b.text(mq.x-27,mq.y-25,L"SURVEY",RGB(113,192,247),13,FW_BOLD);
    int y=h-114;
    b.fill(0,0,w,87,RGB(20,28,32));b.line({0,86},{w,86},RGB(70,86,89));
    b.text(18,10,r.course==Course::Frost?L"MUDLARK / FROST RUNOUT":r.course==Course::Terrace?L"MUDLARK / TERRACE CUT":L"MUDLARK / OVERBURDEN RUN",RGB(218,233,233),24,FW_BOLD);
    b.text(18,42,L"W/S  Drive / reverse    A/D  Steer    Space  Brake    G  Low range    Tab  Overhead    C  Close view",RGB(165,190,190),15);
    b.text(18,62,L"1  Overburden   2  Terrace   3  Frost   Enter  Run / pause   L  Re-lap   R  Fresh reset   Esc  Exit",RGB(165,190,190),15);
    b.fill(0,y,w,114,RGB(20,28,32));b.line({0,y},{w,y},RGB(70,86,89));
    auto e=r.trial.end;
    std::wstring status=e==End::Complete?L"TRIAL COMPLETE / L TO RE-LAP":e==End::Boundary?L"OUT OF BOUNDS":
        e==End::Timeout?L"TRIAL EXPIRED":r.paused?(r.lap>1?L"RUTS RETAINED / ENTER":L"READY / ENTER"):L"RUNNING";
    COLORREF c=e==End::Complete?RGB(101,230,170):e!=End::Running?RGB(250,108,91):RGB(240,194,100);
    b.text(18,y+9,status,c,20,FW_BOLD);
    const auto& gs=courseGates(r.course); std::wstring next=e==End::Running?std::wstring(gs[r.trial.next].name,gs[r.trial.next].name+strlen(gs[r.trial.next].name)):L"---";
    b.text(18,y+38,L"Gates "+std::to_wstring(r.trial.next)+L"/4   Next "+next+L"    Survey "+(r.trial.surveyed?L"FOUND":L"optional")+L"    Lap "+std::to_wstring(r.lap)+L"  "+decimal(r.trial.ticks*stepTime)+L" s",RGB(207,220,220),16);
    b.text(18,y+65,r.course==Course::Frost?L"Gravel descent or snow survey: manage speed; brake before the runout.":r.course==Course::Terrace?L"Raised shale bench vs slow clay shortcut; brake on descent, reverse if bogged.":L"Return through your own displaced trail. Ground contact is sampled from live grains.",RGB(144,177,178),14);
    int bx=std::max(w-264,20);b.text(bx,y+10,L"SPEED "+decimal(std::abs(r.trial.velocity),2)+L" m/s",RGB(180,223,223),16,FW_BOLD);
    b.text(bx,y+37,(r.course==Course::Frost?std::wstring(L"Snow "):std::wstring(L"Clay "))+decimal(r.ground.wetFraction*100,0)+L"%    Bed "+decimal(r.ground.surface*100,0)+L" cm",RGB(189,173,150),14);
    b.text(bx,y+84,(r.lowRange?L"LOW RANGE  ":L"HIGH RANGE  ")+std::wstring(L"Bank ")+decimal(r.effort*100,0)+L"%",r.lowRange?RGB(250,194,100):RGB(156,198,199),13,FW_BOLD);
    if(r.previousTicks)b.text(bx,y+63,L"Prior "+decimal(r.previousTicks*stepTime)+L" s"+(r.course==Course::Overburden?L"":L"   Grade "+decimal(r.ground.grade*100,0)+L"%"),RGB(176,201,204),13); else if(r.course!=Course::Overburden)b.text(bx,y+63,L"Grade "+decimal(r.ground.grade*100,0)+L"%",RGB(176,201,204),13);
    else { b.fill(bx,y+62,220,6,RGB(49,58,60));b.fill(bx,y+62,int(220*r.ground.wetFraction),6,RGB(151,92,49)); }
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
                if(wp==VK_TAB)v->top=!v->top;if(wp=='C')v->close=!v->close;if(wp=='G')v->run.lowRange=!v->run.lowRange;
                if(wp=='1'||wp=='2'||wp=='3'){v->run.select(wp=='3'?Course::Frost:wp=='2'?Course::Terrace:Course::Overburden);v->input.release();}if(wp=='L'&&v->run.repeat()){v->input.release();}if(wp=='R'){v->run.reset();v->input.release();}if(wp==VK_ESCAPE)DestroyWindow(wnd);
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
int terraceWitness(){
    setFatalQuiet(true); Run r; Bitmap bmp(1280,820);
    std::ofstream report("mudlark-terrace-witness.txt");
    auto capture=[&](const char* name,bool top,bool close){render(bmp,r,top,close);if(!bmp.save(name))throw std::runtime_error("capture write");};
    r.select(Course::Terrace);capture("terrace-start.bmp",false,false);
    const size_t count=r.initial.size();
    std::vector<Controls> benchInputs;std::vector<float> benchSpeed;std::vector<Vec3> benchPose;
    auto drive=[&](bool wet){
        r.reset();r.paused=false;
        evidence::Drive pilot(wet);
        pilot.route={terraceGates[0]};
        if(wet){pilot.route.push_back(terraceMarker);}
        else {pilot.route.push_back({-.28f,-1.27f,.40f,"bench crown"});pilot.route.push_back({1.45f,-1.16f,.40f,"bench descent"});}
        pilot.route.insert(pilot.route.end(),terraceGates.begin()+1,terraceGates.end());
        Input keys;float maxY=0;int wetTicks=0,up=0,down=0;
        for(int i=0;i<3500&&r.trial.end==End::Running;++i){
            auto c=pilot.input(r.trial);float phase=float((i*37)%100)/100.f;
            keys.key('W',c.drive>.1f);keys.key('S',c.drive<-.1f);
            keys.key('A',c.steer<0&&phase<-c.steer);keys.key('D',c.steer>0&&phase<c.steer);
            keys.key(VK_SPACE,c.brake);r.advance(keys.controls());
            if(!wet){benchInputs.push_back(keys.controls());benchSpeed.push_back(r.trial.velocity);benchPose.push_back(r.trial.pos);}
            maxY=std::max(maxY,r.trial.pos.y);wetTicks+=r.ground.wetFraction>.5f;up+=r.ground.grade>.08f;down+=r.ground.grade<-.08f;
            if((wet&&i==180)||(!wet&&i==115))capture(wet?"terrace-clay.bmp":"terrace-climb.bmp",false,true);
        }
        capture(wet?"terrace-clay-finish.bmp":"terrace-bench-finish.bmp",true,false);
        report<<(wet?"clay":"bench")<<" end="<<int(r.trial.end)<<" gates="<<r.trial.next<<" survey="<<r.trial.surveyed<<" ticks="<<r.ticks
            <<" maxY="<<maxY<<" wetTicks="<<wetTicks<<" uphillTicks="<<up<<" downhillTicks="<<down
            <<" grade_range="<<r.minGrade<<","<<r.maxGrade<<" bed_range="<<r.minBed<<","<<r.maxBed<<" bad="<<r.sim.stats().badParticles<<" pos="<<r.trial.pos.x<<","<<r.trial.pos.z<<"\n";
        report.flush();
        return r.trial.end==End::Complete&&r.trial.next==4&&r.trial.surveyed==wet&&maxY>.39f&&up>10&&down>10&&!r.sim.stats().badParticles;
    };
    bool bench=drive(false),clay=drive(true);
    std::vector<ParticleSample> displaced,still,restarted;
    int duration=r.ticks;r.sim.snapshot(displaced,true);
    r.reset();r.paused=false;for(int i=0;i<duration;++i)r.advance({});r.sim.snapshot(still,true);
    size_t moved=0,pins=0;
    for(size_t i=0;i<displaced.size();++i){
        if(displaced[i].id!=still[i].id)return 21;
        auto a=displaced[i].position,b=still[i].position;
        float delta=std::hypot(a.x-b.x,a.z-b.z)+std::abs(a.y-b.y);
        if(displaced[i].material==1&&delta>.08f)++moved;
        if(displaced[i].material>=2&&delta>1e-5f)++pins;
    }
    report<<"clay_moved_gt8cm="<<moved<<" moved_pins="<<pins<<" stationary_gates="<<r.trial.next<<"\n";
    const bool idle=r.trial.next==0;
    // Exact recorded bench control sequence with only slope influence removed:
    // measured soil moisture and vertical support still affect the proxy.
    r.reset();r.slopeInfluence=false;r.paused=false;
    float speedDiff=0,positionDiff=0;
    for(size_t i=0;i<benchInputs.size();++i){
        r.advance(benchInputs[i]);
        speedDiff=std::max(speedDiff,std::abs(r.trial.velocity-benchSpeed[i]));
        positionDiff=std::max(positionDiff,std::hypot(r.trial.pos.x-benchPose[i].x,r.trial.pos.z-benchPose[i].z));
    }
    r.slopeInfluence=true;
    report<<"grade_only_disabled_max_speed_delta="<<speedDiff<<" planar_delta="<<positionDiff<<"\n";
    r.reset();r.sim.snapshot(restarted,true);size_t mismatch=0;
    for(size_t i=0;i<restarted.size();++i){auto a=restarted[i].position,b=r.initial[i].position;mismatch+=restarted[i].id!=r.initial[i].id||std::hypot(a.x-b.x,a.z-b.z)+std::abs(a.y-b.y)>1e-6f;}
    // Brake, reverse and restart from the actual slope, not a teleported fixture.
    r.paused=false;Input keys;keys.key('W',true);
    for(int i=0;i<120&&r.trial.end==End::Running;++i)r.advance(keys.controls());
    float atSlope=r.trial.pos.x,slopeY=r.trial.pos.y;keys.release();keys.key(VK_SPACE,true);
    for(int i=0;i<55;++i)r.advance(keys.controls());
    float brakeVelocity=r.trial.velocity,brakedX=r.trial.pos.x;
    keys.release();keys.key('S',true);for(int i=0;i<85;++i)r.advance(keys.controls());
    float reverseX=r.trial.pos.x;bool recover=std::abs(brakeVelocity)<.02f&&reverseX<brakedX-.30f&&r.trial.end==End::Running&&slopeY>.40f;
    capture("terrace-reverse.bmp",false,true);
    report<<"brake_speed="<<brakeVelocity<<" slopeX="<<atSlope<<" slopeY="<<slopeY<<" brakeX="<<brakedX<<" reverseX="<<reverseX<<" recovery="<<recover<<"\n";
    r.reset();r.paused=false;keys.release();keys.key('W',true);keys.key('A',true);
    for(int i=0;i<400&&r.trial.end==End::Running;++i)r.advance(keys.controls());
    bool wrong=r.trial.end==End::Boundary;
    capture("terrace-edge.bmp",false,false);
    r.select(Course::Overburden);bool first=r.scene.pos.size()!=count&&r.trial.course==Course::Overburden&&r.trial.next==0&&r.paused;
    r.select(Course::Terrace);bool back=r.scene.pos.size()==count&&r.trial.course==Course::Terrace&&r.trial.next==0&&r.paused;
    report<<"reset_mismatch="<<mismatch<<" particles="<<count<<" boundary="<<wrong<<" switch="<<(first&&back)<<"\n";
    return bench&&clay&&idle&&moved>100&&!pins&&!mismatch&&recover&&wrong&&first&&back&&speedDiff>.10f&&positionDiff>.10f?0:22;
}
int relapWitness(){
    setFatalQuiet(true);Run r;Bitmap bmp(1280,820);std::ofstream log("mudlark-relap-witness.txt");
    auto capture=[&](const char* path,bool close){render(bmp,r,false,close);if(!bmp.save(path))throw std::runtime_error("capture write");};
    auto drive=[&](){
        r.paused=false;evidence::Drive pilot(true); Input keys;
        for(int i=0;i<1500&&r.trial.end==End::Running;++i){
            auto c=pilot.input(r.trial);float phase=float((i*37)%100)/100.f;
            keys.key('W',c.drive>.1f);keys.key('S',c.drive<-.1f);
            keys.key('A',c.steer<0&&phase<-c.steer);keys.key('D',c.steer>0&&phase<c.steer);keys.key(VK_SPACE,c.brake);
            r.advance(keys.controls());
            if(r.lap==2&&i==220)capture("relap-second-cut.bmp",true);
        }
        return r.trial.end==End::Complete&&r.trial.next==4&&r.trial.surveyed&&!r.sim.stats().badParticles;
    };
    auto diff=[](const std::vector<ParticleSample>& a,const std::vector<ParticleSample>& b,float tolerance,bool mudOnly){
        if(a.size()!=b.size())return size_t(-1);
        size_t n=0;for(size_t i=0;i<a.size();++i){
            if(a[i].id!=b[i].id)return size_t(-1);
            auto p=a[i].position,q=b[i].position;
            if((!mudOnly||a[i].material==1)&&std::hypot(p.x-q.x,p.z-q.z)+std::abs(p.y-q.y)>tolerance)++n;
        }return n;
    };
    bool premature=!r.repeat(),first=drive();int firstTicks=r.ticks;
    std::vector<ParticleSample> firstGround,staged,secondGround,fresh;
    r.sim.snapshot(firstGround,true);capture("relap-first-finish.bmp",false);
    bool accepted=r.repeat();r.sim.snapshot(staged,true);
    bool metadata=r.lap==2&&r.previousTicks==unsigned(firstTicks)&&r.paused&&r.ticks==0&&r.trial.next==0&&
        !r.trial.surveyed&&r.params.ballFrom.x==r.params.ballTo.x&&r.trial.pos.x==start.x;
    capture("relap-staged-ruts.bmp",false);
    size_t preserved=diff(firstGround,staged,0,false),scarred=diff(staged,r.initial,.08f,true);
    bool second=drive();int secondTicks=r.ticks;
    r.sim.snapshot(secondGround,true);capture("relap-second-finish.bmp",false);
    size_t further=diff(staged,secondGround,.08f,true);
    r.reset();r.sim.snapshot(fresh,true);size_t restored=diff(fresh,r.initial,1e-6f,false);
    log<<"first="<<first<<" ticks="<<firstTicks<<" second="<<second<<" ticks="<<secondTicks
       <<" premature_rejected="<<premature<<" accepted="<<accepted<<" stage_metadata="<<metadata
       <<" stage_changed_particles="<<preserved<<" retained_mud_shift_gt8cm="<<scarred
       <<" subsequent_mud_shift_gt8cm="<<further<<" reset_changed="<<restored
       <<" reset_lap="<<r.lap<<" reset_previous="<<r.previousTicks<<"\n";
    return premature&&first&&accepted&&metadata&&!preserved&&scarred>100&&second&&further>100&&!restored&&r.lap==1&&!r.previousTicks?0:41;
}
int rangeWitness(){
    setFatalQuiet(true);Run r;Bitmap bmp(1280,820);std::ofstream log("mudlark-range-witness.txt");
    auto stage=[&](bool dry){
        r.reset();r.trial.pos={-2.18f,.29f,dry?-1.19f:.18f};r.params.ballFrom=r.params.ballTo=r.trial.pos;
        r.paused=false;
    };
    struct Result {float peak=0,advance=0,velocity=0,early=0,earlySpeed=0;unsigned loaded=0,bad=0;};
    auto run=[&](bool dry,bool low,bool influences){
        stage(dry);r.lowRange=low;r.rimInfluence=influences;
        Result v;float startX=r.trial.pos.x;
        Input keys;keys.key('W',true);
        for(int i=0;i<160&&r.trial.end==End::Running;++i){
            r.advance(keys.controls());v.peak=std::max(v.peak,r.effort);v.loaded+=r.effort>.25f;
            if(i==40){v.early=r.trial.pos.x-startX;v.earlySpeed=r.trial.velocity;}
            if(i==40||i==90){log<<"arm "<<dry<<low<<influences<<" tick "<<i<<" x "<<r.trial.pos.x<<" v "<<r.trial.velocity<<" wet "<<r.ground.wetFraction<<" front "<<r.ground.frontRise<<" rear "<<r.ground.rearRise<<" load "<<r.effort<<'\n';}
            if(!dry&&influences&&i==90){render(bmp,r,false,true);bmp.save(low?"range-low.bmp":"range-high.bmp");}
        }
        v.advance=r.trial.pos.x-startX;v.velocity=r.trial.velocity;v.bad=r.sim.stats().badParticles;
        log<<"result "<<dry<<low<<influences<<" peak "<<v.peak<<" loaded "<<v.loaded<<" dx "<<v.advance<<" speed "<<v.velocity<<" bad "<<v.bad<<'\n';log.flush();return v;
    };
    auto high=run(false,false,true),low=run(false,true,true),off=run(false,false,false),dry=run(true,false,true);
    r.reset();log<<"reset low "<<r.lowRange<<" effort "<<r.effort<<'\n';
    return high.peak>.1f&&high.loaded>0&&off.peak==0&&dry.peak<high.peak&&high.advance<off.advance&&low.advance>.5f&&low.early>high.early+.04f&&low.earlySpeed>high.earlySpeed+.15f&&!high.bad&&!low.bad&&!off.bad&&!dry.bad&&!r.lowRange&&r.effort==0?0:51;
}
int frostWitness(){
    setFatalQuiet(true);Run r;Bitmap bmp(1280,820);std::ofstream report("mudlark-frost-witness.txt");
    auto capture=[&](const char* name,bool top,bool close){render(bmp,r,top,close);if(!bmp.save(name))throw std::runtime_error("capture write");};
    r.select(Course::Frost);capture("frost-start.bmp",false,false);
    size_t count=r.initial.size();
    auto drive=[&](bool drift){
        r.reset();r.paused=false;evidence::Drive pilot(drift);
        pilot.route={frostGates[0]};
        if(drift){pilot.route.push_back(frostGates[1]);pilot.route.push_back(frostMarker);pilot.route.push_back(frostGates[2]);}
        else {pilot.route.push_back({-1.1f,-1.22f,.18f,"firm shoulder"});pilot.route.push_back({-.75f,-1.20f,.16f,"gully shoulder"});pilot.route.push_back({1.45f,-.65f,.18f,"runout shoulder"});}
        pilot.route.push_back(frostGates[3]);
        Input keys;float peak=0,firstY=r.trial.pos.y,minY=firstY;int snowTicks=0,down=0;
        for(int i=0;i<1500&&r.trial.end==End::Running;++i){
            auto c=pilot.input(r.trial);float phase=float((i*37)%100)/100.f;
            keys.key('W',c.drive>.1f);keys.key('S',c.drive<-.1f);keys.key('A',c.steer<0&&phase<-c.steer);keys.key('D',c.steer>0&&phase<c.steer);keys.key(VK_SPACE,c.brake);
            r.advance(keys.controls());peak=std::max(peak,r.trial.velocity);minY=std::min(minY,r.trial.pos.y);snowTicks+=r.ground.wetFraction>.5f;down+=r.ground.grade<-.05f;
            if(i==100)capture(drift?"frost-drift.bmp":"frost-descent.bmp",false,true);
        }
        capture(drift?"frost-drift-finish.bmp":"frost-gravel-finish.bmp",true,false);
        report<<(drift?"drift":"gravel")<<" end="<<int(r.trial.end)<<" gates="<<r.trial.next<<" survey="<<r.trial.surveyed<<" ticks="<<r.ticks<<" peak="<<peak<<" drop="<<firstY-minY<<" snowTicks="<<snowTicks<<" downhillTicks="<<down<<" bad="<<r.sim.stats().badParticles<<" pos="<<r.trial.pos.x<<","<<r.trial.pos.z<<"\n";
        report.flush();return r.trial.end==End::Complete&&r.trial.next==4&&r.trial.surveyed==drift&&firstY-minY>.15f&&peak>2.45f&&down>20&&(drift?snowTicks>80:snowTicks<60)&&!r.sim.stats().badParticles;
    };
    bool gravel=drive(false),drift=drive(true);
    std::vector<ParticleSample> moved,idle,reset;int duration=r.ticks;r.sim.snapshot(moved,true);
    r.reset();r.paused=false;for(int i=0;i<duration;++i)r.advance({});r.sim.snapshot(idle,true);
    size_t shifted=0,pins=0;for(size_t i=0;i<moved.size();++i){
        if(moved[i].id!=idle[i].id)return 31;
        auto a=moved[i].position,b=idle[i].position;float d=std::hypot(a.x-b.x,a.z-b.z)+std::abs(a.y-b.y);
        if(moved[i].material==1&&d>.08f)++shifted;if(moved[i].material>=2&&d>1e-5f)++pins;
    }
    bool idlePass=r.trial.next==0;
    r.reset();r.paused=false;Input keys;keys.key('W',true);
    for(int i=0;i<70&&r.trial.end==End::Running;++i)r.advance(keys.controls());
    float speed=r.trial.velocity;keys.release();keys.key(VK_SPACE,true);
    for(int i=0;i<55;++i)r.advance(keys.controls());
    float stopped=r.trial.velocity,brakedX=r.trial.pos.x;keys.release();keys.key('S',true);
    for(int i=0;i<55;++i)r.advance(keys.controls());
    float reverseX=r.trial.pos.x;bool recovery=speed>2.f&&std::abs(stopped)<.02f&&reverseX<brakedX-.2f;
    capture("frost-recovery.bmp",false,true);
    r.reset();r.paused=false;keys.release();keys.key('W',true);keys.key('A',true);
    for(int i=0;i<200&&r.trial.end==End::Running;++i)r.advance(keys.controls());
    bool fail=r.trial.end==End::Boundary;
    r.reset();r.sim.snapshot(reset,true);size_t mismatch=0;for(size_t i=0;i<reset.size();++i){auto a=reset[i].position,b=r.initial[i].position;mismatch+=reset[i].id!=r.initial[i].id||std::hypot(a.x-b.x,a.z-b.z)+std::abs(a.y-b.y)>1e-6f;}
    r.select(Course::Terrace);bool first=r.trial.course==Course::Terrace;r.select(Course::Overburden);bool second=r.trial.course==Course::Overburden;r.select(Course::Frost);bool back=r.scene.pos.size()==count&&r.trial.course==Course::Frost&&r.paused;
    report<<"snow_shifted_gt8cm="<<shifted<<" pins="<<pins<<" idle="<<idlePass<<" brake_start="<<speed<<" stopped="<<stopped<<" reverse="<<brakedX<<","<<reverseX<<" recovery="<<recovery<<" boundary="<<fail<<" reset_mismatch="<<mismatch<<" switch="<<(first&&second&&back)<<" particles="<<count<<"\n";
    return gravel&&drift&&shifted>80&&!pins&&idlePass&&recovery&&fail&&!mismatch&&first&&second&&back?0:32;
}
}
int WINAPI wWinMain(HINSTANCE inst,HINSTANCE,PWSTR args,int show)try {
    if(std::wstring(args)==L"--range-witness")return rangeWitness();
    if(std::wstring(args)==L"--witness")return witness();
    if(std::wstring(args)==L"--terrace-witness")return terraceWitness();
    if(std::wstring(args)==L"--frost-witness")return frostWitness(); if(std::wstring(args)==L"--relap-witness")return relapWitness();
    Window v;WNDCLASSW cls{};cls.hInstance=inst;cls.lpfnWndProc=proc;
    cls.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));cls.lpszClassName=L"MudlarkTrial";
    if(!RegisterClassW(&cls))return 1;
    HWND wnd=CreateWindowExW(0,cls.lpszClassName,L"MUDLARK - Terrain Trials",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,1280,820,nullptr,nullptr,inst,&v);
    if(!wnd)return 2;ShowWindow(wnd,show);SetTimer(wnd,1,16,nullptr);
    MSG m{};while(GetMessageW(&m,nullptr,0,0)>0){TranslateMessage(&m);DispatchMessageW(&m);}return int(m.wParam);
}catch(const std::exception& e){if(std::wstring(args)!=L"--range-witness"&&std::wstring(args)!=L"--witness"&&std::wstring(args)!=L"--terrace-witness"&&std::wstring(args)!=L"--frost-witness"&&std::wstring(args)!=L"--relap-witness")MessageBoxA(nullptr,e.what(),"MUDLARK startup error",MB_OK|MB_ICONERROR);return 3;}
