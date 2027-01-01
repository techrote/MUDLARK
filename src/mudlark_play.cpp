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
#include <optional>
#include <filesystem>
#include <string>
#include <vector>
#include <stdexcept>
#include "mudlark_roster.h"
#include "mudlark_workshop.h"
#include "mudlark_records.h"
#include "mudlark_recovery.h"
#include "mudlark_bank_run.h"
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
    Vehicle vehicle=Vehicle::SurveyBall;
    Scene scene=overburden();
    Sim sim;
    Trial trial;
    RecoveryHold recovery;
    CourseRecords records;
    FieldCircuit circuit;
    BankRun bankRun;
    TrialGoal priorCircuitGoal=TrialGoal::Race;
    CheckpointTrace paceReference{}; // frozen before the run, even if it sets a new best
    bool recordFiles=false,recordBlocked=false,recordSaveFailed=false;
    static constexpr const wchar_t* recordFile=L"mudlark-records-v1.txt";
    static constexpr const wchar_t* recordTemp=L"mudlark-records-v1.tmp";
    void enableRecordFiles(){
        recordFiles=true;
        std::error_code ec;bool present=std::filesystem::exists(recordFile,ec);
        if(ec){recordBlocked=true;return;}if(!present)return;
        std::ifstream in(std::filesystem::path(recordFile),std::ios::binary);
        if(!in||!readRecords(in,records))recordBlocked=true;
        else if(trial.ticks==0)paceReference=records.paceReference(trial);
    }
    void saveRecords(){
        if(!recordFiles||recordBlocked)return;
        std::ofstream out(std::filesystem::path(recordTemp),std::ios::binary|std::ios::trunc);
        bool ok=out&&writeRecords(out,records);out.close();ok=ok&&bool(out);
        if(ok)ok=MoveFileExW(recordTemp,recordFile,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=0;
        if(!ok)DeleteFileW(recordTemp);
        recordSaveFailed=!ok;
    }
    TrialGoal selectedGoal=TrialGoal::Race;
    bool workshop=false;
    WorkshopRoute layout;
    bool newBest=false;
    SimParams params;
    std::vector<ParticleSample> particles,initial;
    GroundFeedback ground{};
    bool paused=true, feedback=true, slopeInfluence=true, lowRange=false, rimInfluence=true, sideInfluence=true;
    float effort=0; bool scrubSpin=true, clearanceInfluence=true;
    unsigned ticks=0, lap=1, previousTicks=0, retries=0;
    float minWet=1,maxWet=0,minBed=1,maxBed=0,minGrade=1,maxGrade=-1;
    Run(){select(Course::Overburden);}
    void select(Course c,bool heldBench=false){
        exitCircuit();workshop=false;course=c;rebuild(heldBench);
    }
    void selectWorkshop(){exitCircuit();workshop=true;course=Course::Overburden;rebuild();}
    void rebuild(bool heldBench=false){
        scene=workshop?workshopScene(layout):course==Course::SiltSwitchback?siltSwitchback():course==Course::BenchCollapse?benchCollapse(heldBench):course==Course::Frost?frost():course==Course::Terrace?terrace():course==Course::RutAscent?rutAscent():course==Course::SpillApron?spillApron():overburden();
        addVehicle(scene,vehicle,course,workshop?&layout:nullptr);sim.load(scene,true);sim.snapshot(initial,true);reset();
    }
    void exitCircuit(){
        if(circuit.active)selectedGoal=priorCircuitGoal;
        circuit.cancel();
    }
    void selectVehicle(Vehicle v){exitCircuit();vehicle=v;rebuild();}
    void stageCircuit(){
        // Fresh native stock on every stage; the actual existing route and
        // race/survey rules, record identity, and vehicle remain authoritative.
        workshop=false;vehicle=Vehicle::SurveyBall;
        course=circuitStages[circuit.stage].course;
        selectedGoal=circuitStages[circuit.stage].goal;
        rebuild();
    }
    bool circuitKey(){
        if(workshop)return false;
        if(!circuit.active||circuit.complete()||trial.end==End::Boundary||trial.end==End::Timeout){
            if(!circuit.active)priorCircuitGoal=selectedGoal;
            circuit.start();stageCircuit();return true;
        }
        if(trial.end==End::Complete&&circuit.next()){stageCircuit();return true;}
        return false;
    }
    void freshKey(){if(circuit.active){circuit.start();stageCircuit();}else reset();}
    GroundFeedback sample() const { auto g=vehicle==Vehicle::MarshCrawler?measureTracks(particles,trial):profile(vehicle).wheels?measureWheels(particles,trial):(course==Course::BenchCollapse||course==Course::Terrace||course==Course::Frost)?measureTerrace(particles,trial.pos,trial.heading):measureGround(particles,trial.pos,trial.heading); if(course==Course::SpillApron)measureClearance(g,particles,trial.pos,trial.heading); return g; }
    void reset(){
        sim.reset();lap=1;previousTicks=0;retries=0;stage();
    }
    // A completed lap may be staged again without touching the finite native stock.
    // Both sweep endpoints move together: no invisible bulldozer sweep across the map.
    bool repeat(){
        // Moving tire grips would otherwise sweep the whole map between laps.
        // Until a no-sweep relocation is proven, persist ground only in the original mode.
        if(circuit.active||trial.end!=End::Complete || profile(vehicle).wheels)return false;
        previousTicks=ticks;++lap;stage();return true;
    }
    // A failed survey-ball attempt may restart using the exact disturbed terrain.
    // Tire relocation remains unsupported until no-sweep staging is proven.
    bool retry(){
        if(circuit.active||(trial.end!=End::Boundary&&trial.end!=End::Timeout)||profile(vehicle).wheels)return false;
        ++retries;stage();return true;
    }
    void releaseRecovery(){recovery.clear();trial.winchActive=false;trial.winchSpeed=0;}
    void stage(){
        releaseRecovery();
        newBest=false;trial={};trial.course=course;trial.vehicle=vehicle;trial.pos=workshop?layout.spawnPosition():courseStart(course);trial.heading=workshop?layout.spawnHeading():0;trial.workshop=workshop;trial.goal=workshop?TrialGoal::Race:selectedGoal;trial.retainedTerrain=lap>1||retries>0;trial.route=layout;
        paceReference=records.paceReference(trial);
        bankRun.reset(trial);
        params=settings(scene);params.ballFrom=params.ballTo=trial.pos;setVehiclePose(params,trial);ticks=0;paused=true;lowRange=false;effort=0;
        minWet=1;maxWet=0;minBed=1;maxBed=0;minGrade=1;maxGrade=-1;
        sim.snapshot(particles);ground=sample();
    }
    bool toggleGoal(){
        if(circuit.active||!paused)return false;
        const auto nextGoal=selectedGoal==TrialGoal::Race?TrialGoal::Survey:TrialGoal::Race;
        if(!trial.chooseGoal(nextGoal))return false;
        selectedGoal=nextGoal;paceReference=records.paceReference(trial);bankRun.reset(trial);return true;
    }
    void advance(Controls controls){
        if(paused||trial.end!=End::Running){releaseRecovery();return;}
        ground=sample();
        minWet=std::min(minWet,ground.wetFraction);maxWet=std::max(maxWet,ground.wetFraction);
        minBed=std::min(minBed,ground.surface);maxBed=std::max(maxBed,ground.surface);
        minGrade=std::min(minGrade,ground.grade);maxGrade=std::max(maxGrade,ground.grade);
        auto effective=ground;if(!slopeInfluence)effective.grade=0;
        if(!rimInfluence)effective.frontRise=effective.rearRise=0;
        if(!sideInfluence)effective.trackSample=false;
        if(!clearanceInfluence)effective.frontObstruction=effective.rearObstruction=0;
        controls.lowRange=lowRange;controls.scrubSpin=scrubSpin;
        effort=rutResistance(effective,controls.drive);
        const Vec3* anchor=recovery.update(scene,particles,trial,controls);
        const auto before=trial.pos;const int priorGate=trial.next;
        trial.advance(controls,params,feedback?&effective:nullptr,anchor);
        bankRun.observe(before,priorGate,trial,controls,feedback?&effective:nullptr);
        setVehiclePose(params,trial);
        sim.step(params,scene.substeps);++ticks;sim.snapshot(particles);
        if(trial.end==End::Complete){circuit.accept(trial);newBest=records.finish(trial);if(newBest)saveRecords();}
    }
};
std::wstring decimal(float f,int digits=1){
    wchar_t buf[48]{};swprintf_s(buf,L"%.*f",digits,f);return buf;
}
struct PointerGhost {float x,z,radius;bool valid,changed;float ratioX=1.f,ratioZ=1.f;};
void render(Bitmap& b,const Run& r,bool top,bool close,unsigned selected=0,const std::wstring& note=L"",const std::wstring& slotHeader=L"",std::optional<PointerGhost> ghost=std::nullopt){
    int w=b.w,h=b.h; b.clear(RGB(15,21,24));
    Projection a{w,h,top,close,close?r.trial.pos:Vec3{0,0,0}};
    auto p=[&](float x,float y,float z){return a.point({x,y,z});};
    b.polygon({p(minX,0,minZ),p(maxX,0,minZ),p(maxX,0,maxZ),p(minX,0,maxZ)},RGB(52,47,42),RGB(106,100,87));
    // All visible terrain and landmarks are the actual solver particles.
    struct Entry{float depth;const ParticleSample* grain;};
    std::vector<Entry> draw;draw.reserve(r.particles.size()+1);
    for(auto& g:r.particles)draw.push_back({a.depth(g.position),&g});
    draw.push_back({a.depth(r.trial.pos)+(profile(r.vehicle).wheels?.07f:0.f),nullptr});
    std::sort(draw.begin(),draw.end(),[](auto x,auto y){return x.depth<y.depth;});
    GdiFlush();
    for(auto e:draw){
        if(!e.grain){
            if(profile(r.vehicle).wheels){
                // Simple body silhouette above the four real native tread rings.
                // This shell is visual only; only the four grip tires contact grains.
                auto& t=r.trial;
                auto at=[&](float f,float l,float h){
                    const float c=std::cos(t.heading),s=std::sin(t.heading);
                    return a.point({t.pos.x+c*f-s*l,t.pos.y+h+f*std::tan(t.pitch)+l*std::tan(t.roll),t.pos.z+s*f+c*l});
                };
                b.polygon({at(-.36f,-.18f,.04f),at(.36f,-.18f,.04f),at(.36f,.18f,.04f),at(-.36f,.18f,.04f)},r.vehicle==Vehicle::MarshCrawler?RGB(103,145,73):RGB(188,115,48),RGB(61,50,36));
                b.polygon({at(-.16f,-.13f,.06f),at(.14f,-.13f,.11f),at(.14f,.13f,.11f),at(-.16f,.13f,.06f)},RGB(64,101,108),RGB(33,51,57));
                b.line(at(.24f,-.14f,.05f),at(.24f,.14f,.05f),RGB(251,191,91),2);
                GdiFlush(); continue;
            }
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
    if(r.workshop&&!r.paused&&r.recovery.anchor){
        const auto anchor=r.recovery.anchor->position;
        const auto q=a.point(anchor);
        const auto body=a.point(r.trial.pos);
        const auto col=r.trial.winchActive?RGB(255,215,120):RGB(182,181,151);
        b.line(body,q,col,2);b.text(q.x+5,q.y-16,L"ANCHOR",col,13,FW_BOLD);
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
        auto& g=r.trial.activeGates()[i];COLORREF c=int(i)<r.trial.next?RGB(84,170,122):int(i)==r.trial.next?RGB(255,218,129):RGB(148,139,113);
        const bool locked=r.trial.lockedGate(int(i));
        if(locked)c=RGB(250,108,91);
        ring(g,c);if(r.workshop&&r.paused&&i==selected)ring({g.x,g.z,g.radius+.06f,g.name},RGB(255,255,255));auto q=p(g.x,.38f,g.z);
        b.text(q.x-25,q.y-32,std::to_wstring(i+1)+L" "+std::wstring(g.name,g.name+strlen(g.name))+(locked?L" LOCKED":L""),c,13,FW_BOLD);
    }
    auto marker=r.trial.activeMarker();
    ring(marker,r.trial.surveyed?RGB(84,170,122):r.trial.surveyAvailable()?RGB(113,192,247):RGB(100,112,122));
    if(r.workshop&&r.paused&&selected==4)ring({marker.x,marker.z,marker.radius+.06f,marker.name},RGB(255,255,255));
    if(r.workshop&&r.paused)for(unsigned i=0;i<r.layout.patches.size();++i){
        const auto& patch=r.layout.patches[i];
        if(patch.material==PatchMaterial::Off&&selected!=i+5)continue;
        const COLORREF color=selected==i+5?RGB(255,255,255):patch.material==PatchMaterial::Snow?RGB(180,225,247):patch.material==PatchMaterial::Clay?RGB(219,139,100):RGB(222,194,122);
        if(patch.footprint==PatchFootprint::Round)ring({patch.x,patch.z,patch.radius,"PATCH"},color);
        else {
            POINT q=p(patch.x+patch.radiusX(),.05f,patch.z);
            for(int k=1;k<=50;++k){const float a=6.2831853f*k/50;POINT n=p(patch.x+patch.radiusX()*std::cos(a),.05f,patch.z+patch.radiusZ()*std::sin(a));b.line(q,n,color,1);q=n;}
        }
        auto q=p(patch.x,.38f,patch.z);
        if(channelProfile(patch.shape)){
            const bool ew=patch.shape==PatchProfile::ChannelEastWest;
            const float span=(ew?patch.radiusX():patch.radiusZ())*.72f,offset=(ew?patch.radiusZ():patch.radiusX())*.28f;
            for(float sign:{-1.f,1.f}){
                auto a=p(patch.x+(ew?-span:sign*offset),.38f,patch.z+(ew?sign*offset:-span));
                auto z=p(patch.x+(ew? span:sign*offset),.38f,patch.z+(ew?sign*offset: span));
                b.line(a,z,color,2);
            }
        }else if(radialProfile(patch.shape)){
            // Outer ring already shows footprint; a pair of contour rings
            // and a centre label distinguish the two opposing depth profiles.
            for(float fraction:{.34f,.67f}){
                POINT prev=p(patch.x+fraction*patch.radiusX(),.22f,patch.z);
                for(int k=1;k<=36;++k){const float a=6.2831853f*k/36;
                    POINT next=p(patch.x+fraction*patch.radiusX()*std::cos(a),.22f,patch.z+fraction*patch.radiusZ()*std::sin(a));
                    b.line(prev,next,color,1);prev=next;
                }
            }
            b.text(q.x-18,q.y-12,patch.shape==PatchProfile::Crown?L"HIGH":L"LOW",color,13,FW_BOLD);
        }else if(patch.shape!=PatchProfile::Flat){
            const auto d=patch.riseDirection();const float span=(d[0]?patch.radiusX():patch.radiusZ())*.65f;
            auto low=p(patch.x-d[0]*span,.38f,patch.z-d[1]*span);
            auto high=p(patch.x+d[0]*span,.38f,patch.z+d[1]*span);
            auto left=p(patch.x+d[0]*span*.65f-d[1]*span*.25f,.38f,patch.z+d[1]*span*.65f+d[0]*span*.25f);
            auto right=p(patch.x+d[0]*span*.65f+d[1]*span*.25f,.38f,patch.z+d[1]*span*.65f-d[0]*span*.25f);
            b.line(low,high,color,2);b.line(high,left,color,2);b.line(high,right,color,2);
        }
        b.text(q.x-32,q.y+20,L"PATCH "+std::to_wstring(i+1),color,13,FW_BOLD);
    }
    if(r.workshop&&r.paused){
        const auto pos=r.layout.spawnPosition();const float dir=r.layout.spawnHeading(),c=std::cos(dir),s=std::sin(dir);
        const COLORREF color=selected==8?RGB(255,255,255):RGB(101,230,170);
        ring({pos.x,pos.z,.43f,"START"},color);
        const auto center=p(pos.x,.38f,pos.z),tip=p(pos.x+.58f*c,.38f,pos.z+.58f*s);
        b.line(center,tip,color,3);
        b.line(tip,p(pos.x+.39f*c-.13f*s,.38f,pos.z+.39f*s+.13f*c),color,3);
        b.line(tip,p(pos.x+.39f*c+.13f*s,.38f,pos.z+.39f*s-.13f*c),color,3);
        b.text(center.x-24,center.y+24,L"START",color,13,FW_BOLD);
    }
    if(ghost&&r.workshop&&r.paused&&top&&!close){
        const auto& g=*ghost;
        const COLORREF color=g.valid?RGB(110,244,175):RGB(255,100,92);
        const POINT center=p(g.x,.38f,g.z);
        POINT last=p(g.x+g.radius*g.ratioX,.38f,g.z);
        for(int i=1;i<=48;++i){
            const float t=6.2831853f*i/48;const POINT q=p(g.x+g.radius*g.ratioX*std::cos(t),.38f,g.z+g.radius*g.ratioZ*std::sin(t));
            if(i%2)b.line(last,q,color,2);last=q;
        }
        b.line({center.x-7,center.y},{center.x+7,center.y},color,2);
        b.line({center.x,center.y-7},{center.x,center.y+7},color,2);
        const std::wstring label=!g.valid?L"REFUSED":g.changed?L"FIT / CLICK":L"UNCHANGED";
        b.text(std::clamp<int>(int(center.x)+9,5,std::max(5,w-110)),std::clamp<int>(int(center.y)+11,88,std::max(88,h-158)),label,color,13,FW_BOLD);
    }
    auto mq=p(marker.x,.38f,marker.z);b.text(mq.x-27,mq.y-25,L"SURVEY",RGB(113,192,247),13,FW_BOLD);
    int y=h-137;
    b.fill(0,0,w,87,RGB(20,28,32));b.line({0,86},{w,86},RGB(70,86,89));
    b.text(18,10,r.workshop?L"MUDLARK / TERRAIN WORKSHOP (UNSCORED)":r.course==Course::SiltSwitchback?L"MUDLARK / SILT SWITCHBACK":r.course==Course::BenchCollapse?L"MUDLARK / BENCH COLLAPSE":r.course==Course::Frost?L"MUDLARK / FROST RUNOUT":r.course==Course::Terrace?L"MUDLARK / TERRACE CUT":r.course==Course::SpillApron?L"MUDLARK / SPILL APRON":r.course==Course::RutAscent?L"MUDLARK / RUT ASCENT":L"MUDLARK / OVERBURDEN RUN",RGB(218,233,233),24,FW_BOLD);
    if(r.workshop)b.text(std::max(w-264,20),11,r.layout.surveyRule==SurveyRule::AfterBench?L"FIELD INSPECTION":r.layout.surveyRule==SurveyRule::BeforeFinish?L"SURVEY / BEFORE FINISH":L"RACE / OPTIONAL",RGB(240,194,100),13,FW_BOLD);
    else b.text(std::max(w-264,20),11,
        std::wstring(r.trial.goal==TrialGoal::Survey?L"SURVEY":L"RACE")+(r.trial.retainedTerrain?L" / RETAINED":L" / FRESH"),RGB(240,194,100),16,FW_BOLD);
    b.text(18,42,r.workshop&&r.paused?L"F3/F4 Route slot   F5 Save   F9 Open   9 Sample   M Goal   Y/U Copy/Paste   Z/X Undo/Redo   Enter test":r.workshop?L"W/S Drive  A/D Steer  Space Brake  G Range  B Scrub/Pivot  H Rear brake  E Ball winch  Tab/C View":L"W/S Drive   A/D Steer   Space Brake   G Range   B Scrub/Pivot   H Rear brake (buggy)   Tab View   C Close   M Goal",RGB(165,190,190),15);
    if(r.workshop&&r.paused&&!slotHeader.empty())b.text(std::max(w-210,20),41,slotHeader,RGB(240,194,100),15,FW_BOLD);
    b.text(18,62,r.workshop?L"Right-click / J/K Select   Click Place   +/- Size/Facing   F6 Material   F7 Shape   F8 Footprint   [/] Depth   R Fresh":L"1-7 Courses   V Vehicle   N 3-stage field circuit (ball)   Enter Run/Pause   R Fresh   T Retry   P Workshop   Esc",RGB(165,190,190),15);
    b.fill(0,y,w,137,RGB(20,28,32));b.line({0,y},{w,y},RGB(70,86,89));
    auto e=r.trial.end;
    std::wstring status=e==End::Complete?(profile(r.vehicle).wheels?L"TRIAL COMPLETE / R TO RESET":L"TRIAL COMPLETE / L TO RE-LAP"):e==End::Boundary?(profile(r.vehicle).wheels?L"OUT OF BOUNDS / R FRESH":L"OUT OF BOUNDS / T RETRY"):
        e==End::Timeout?(profile(r.vehicle).wheels?L"TRIAL EXPIRED / R FRESH":L"TRIAL EXPIRED / T RETRY"):r.paused?(r.lap>1?L"RUTS RETAINED / ENTER":L"READY / ENTER"):L"RUNNING";
    if(r.circuit.active){
        if(r.circuit.complete())status=L"FIELD CIRCUIT COMPLETE / N RESTART";
        else if(e==End::Complete)status=L"STAGE CLEARED / N NEXT";
        else if(e!=End::Running)status=L"CIRCUIT FAILED / N RESTART";
        else status=(r.paused?L"READY / ENTER  ":L"RUNNING  ")+std::wstring(L"STAGE ")+std::to_wstring(r.circuit.stage+1)+L"/3";
    }
    COLORREF c=e==End::Complete?RGB(101,230,170):e!=End::Running?RGB(250,108,91):RGB(240,194,100);
    b.text(18,y+9,status,c,20,FW_BOLD);
    const auto& gs=r.trial.activeGates(); std::wstring next=e==End::Running?std::wstring(gs[r.trial.next].name,gs[r.trial.next].name+strlen(gs[r.trial.next].name)):L"---";
    b.text(18,y+38,L"Gates "+std::to_wstring(r.trial.next)+L"/4   Next "+next+L"    Survey "+(r.trial.surveyed?L"FOUND":!r.trial.surveyAvailable()?L"after BENCH":r.trial.needsSurvey()?L"REQUIRED":L"optional")+L"    Lap "+std::to_wstring(r.lap)+L"  "+decimal(r.trial.ticks*stepTime)+L" s   Retry "+std::to_wstring(r.retries),RGB(207,220,220),16);
    std::wstring workshopNote=note;
    if(r.workshop&&r.paused&&selected>=5&&selected<8){
        const auto& patch=r.layout.patches[selected-5];
        constexpr const wchar_t* shapes[]={L"FLAT",L"RISE E",L"RISE S",L"RISE W",L"RISE N",L"CHANNEL E-W",L"CHANNEL N-S",L"CROWN",L"BOWL"};
        constexpr const wchar_t* footprints[]={L"ROUND",L"LONG E-W",L"LONG N-S"};
        workshopNote=L"Patch "+std::to_wstring(selected-4)+L": "+(patch.material==PatchMaterial::Off?L"OFF":patch.material==PatchMaterial::Packed?L"PACKED":patch.material==PatchMaterial::Snow?L"SNOW":L"CLAY")+L" / "+shapes[int(patch.shape)]+L" / "+footprints[int(patch.footprint)]+L" / "+std::to_wstring(patch.layers)+L" max layers. "+note;
    }
    if(r.workshop&&r.paused&&selected==8)
        workshopNote=L"START: click clear dry ground; +/- rotate 45 degrees. "+std::to_wstring(r.layout.spawnFacing*45)+L" deg. "+note;
    if(!(r.workshop&&!r.paused&&r.vehicle==Vehicle::SurveyBall&&r.recovery.held))b.text(18,y+65,r.workshop?(r.paused?(workshopNote.empty()?L"Paused edit: white ring marks selection. Edits reset terrain.":workshopNote):(r.trial.lockedGate(r.trial.next)?L"Gate locked: visit the blue survey marker, then return.":r.layout.surveyRule==SurveyRule::AfterBench?L"FIELD: BENCH, survey, CUT, then finish. Unscored.":r.layout.surveyRule==SurveyRule::BeforeFinish?L"Survey before FINISH. Unscored.":L"Test drive: ordered gates and optional survey. Unscored.")):r.trial.needsSurvey()&&r.trial.next==3?L"Finish locked: return to the blue survey marker, then finish.":r.course==Course::BenchCollapse?(r.trial.next?L"High bench cleared. Continue through haul, turn and finish.":L"High bench needs 21cm live bed & 43cm centre height. Reverse/steer onto raised shoulder."):r.course==Course::Frost?L"Gravel descent or snow survey: manage speed; brake before the runout.":r.course==Course::Terrace?L"Raised shale bench vs slow clay shortcut; brake on descent, reverse if bogged.":r.course==Course::SiltSwitchback?L"Twin loose banks: alternate shoulders, then cut across the silt.":r.course==Course::SpillApron?L"Loose stock blocks the direct haul line. Steer around or back out and crawl.":r.course==Course::RutAscent?(r.bankRun.active? (r.bankRun.complete?L"BANK RUN COMPLETE / normal finish still counts":r.bankRun.missed?L"BANK RUN MISSED / normal race still counts":r.bankRun.climb<BankRun::climbGoal?L"BANK RUN: G low range, wet lip "+decimal(r.bankRun.climb,2)+L"/.20m":r.bankRun.sprint<BankRun::sprintGoal?L"BANK RUN: after BENCH, G high range dry "+decimal(r.bankRun.sprint,2)+L"/.85m":L"BANK RUN: technique clear; finish all four gates"):L"Wet lip: try scrub then low range, or steer around the mound."):L"Return through your own displaced trail. Ground contact is sampled from live grains.",RGB(144,177,178),14);
    if(r.workshop&&!r.paused&&r.vehicle==Vehicle::SurveyBall&&r.recovery.held){
        b.text(18,y+65,r.trial.winchActive?L"WINCH: fixed basalt / release E to detach":r.recovery.anchor?L"WINCH: stopped or unsupported / release E":L"WINCH: aim at nearby basalt, stop, release and hold E",RGB(250,194,100),14,FW_BOLD);
    }
    auto name=profile(r.vehicle).name;
    const auto delta=checkpointPaceDelta(r.trial,r.paceReference);
    if(delta){
        const std::wstring pace=std::wstring(name,name+strlen(name))+L" / Prior PB pace G"+std::to_wstring(r.trial.next)+L" "+
            (*delta>=0?L"+":L"")+decimal(*delta*stepTime,2)+L"s"+(r.trial.retainedTerrain?L" (retained)":L"");
        b.text(18,y+87,pace,*delta<0?RGB(101,230,170):*delta>0?RGB(250,194,100):RGB(164,211,204),14,FW_BOLD);
    }else
    b.text(18,y+87,std::wstring(name,name+strlen(name))+(r.vehicle==Vehicle::MarshCrawler?L" / cycling tread pads / V switches fresh":profile(r.vehicle).wheels?L" / four real kinematic tires / V switches fresh":L" / L retains terrain after finish"),RGB(252,191,100),14,FW_BOLD);
    std::wstring times=L"Splits";
    int last=0;
    for(int i=0;i<r.trial.next;++i){
        times+=L"    "+std::to_wstring(i+1)+L": "+decimal((r.trial.splits[i]-last)*stepTime)+L"s";
        last=r.trial.splits[i];
    }
    if(r.circuit.active){
        times=L"Overburden > Terrace survey > Frost   / Banked "+decimal(r.circuit.total()*stepTime,2)+L"s";
        for(size_t i=0;i<r.circuit.finishes.size();++i)
            if(r.circuit.finishes[i])times+=L"   "+std::to_wstring(i+1)+L": "+decimal(r.circuit.finishes[i]*stepTime,2)+L"s";
    }
    b.text(18,y+111,times,RGB(164,211,204),14);
    const int record=r.records.time(r.course,r.vehicle,r.trial.goal,r.trial.retainedTerrain);
    if(!r.workshop&&(r.recordBlocked||r.recordSaveFailed))b.text(std::max(w-264,20),y+111,L"RECORD NOT SAVED / SESSION ONLY",RGB(250,194,100),12,FW_BOLD);
    else if(record&&!r.workshop)b.text(std::max(w-264,20),y+111,(r.newBest?L"NEW BEST  ":(r.recordFiles&&!r.recordBlocked&&!r.recordSaveFailed?L"LOCAL BEST  ":L"SESSION BEST  "))+decimal(record*stepTime)+L"s",RGB(101,230,170),14,FW_BOLD);
    int bx=std::max(w-264,20);b.text(bx,y+10,(r.trial.winchActive?L"WINCH ":L"SPEED ")+decimal(r.trial.winchActive?r.trial.winchSpeed:std::abs(r.trial.velocity),2)+L" m/s",RGB(180,223,223),16,FW_BOLD);
    b.text(bx,y+37,(r.workshop?std::wstring(L"Soft stock "):r.course==Course::Frost?std::wstring(L"Snow "):std::wstring(L"Clay "))+decimal(r.ground.wetFraction*100,0)+L"%    Bed "+decimal(r.ground.surface*100,0)+L" cm",RGB(189,173,150),14);
    b.text(bx,y+84,(r.trial.handbrakeActive?L"REAR BRAKE  ":r.trial.pivotScrubActive?L"PIVOT SCRUB  ":r.trial.scrubActive?L"SCRUB  ":r.lowRange?L"LOW RANGE  ":L"HIGH RANGE  ")+std::wstring(L"Bank ")+decimal(r.effort*100,0)+L"%",r.lowRange?RGB(250,194,100):RGB(156,198,199),13,FW_BOLD);
    if(r.course==Course::BenchCollapse)b.text(bx,y+63,r.trial.next?L"HIGH BENCH CLEARED":(r.ground.samples>=8&&r.ground.surface>=.21f&&r.trial.pos.y>=.43f?L"SUPPORT OK":L"LOW SUPPORT / SHOULDER"),r.trial.next?RGB(101,230,170):RGB(250,194,100),13,FW_BOLD);else if(r.course==Course::SpillApron)b.text(bx,y+63,L"Spoil F "+decimal(r.ground.frontObstruction*100,0)+L"% / R "+decimal(r.ground.rearObstruction*100,0)+L"%",RGB(176,201,204),13);else if(r.vehicle==Vehicle::MarshCrawler)b.text(bx,y+63,(r.workshop?std::wstring(L"Soft/Pad L "):std::wstring(L"Clay/Pad L "))+decimal(r.ground.leftWet*100,0)+L"%/"+decimal(r.ground.leftContact*4,0)+L" R "+decimal(r.ground.rightWet*100,0)+L"%/"+decimal(r.ground.rightContact*4,0),RGB(176,201,204),13); else if(r.previousTicks)b.text(bx,y+63,L"Prior "+decimal(r.previousTicks*stepTime)+L" s"+(r.course==Course::Overburden?L"":L"   Grade "+decimal(r.ground.grade*100,0)+L"%"),RGB(176,201,204),13); else if(r.course!=Course::Overburden)b.text(bx,y+63,L"Grade "+decimal(r.ground.grade*100,0)+L"%",RGB(176,201,204),13);
    else { b.fill(bx,y+62,220,6,RGB(49,58,60));b.fill(bx,y+62,int(220*r.ground.wetFraction),6,RGB(151,92,49)); }
}
struct Input{
    bool up=false,down=false,left=false,right=false,brake=false,scrub=false,handbrake=false,winch=false;
    void release(){*this={};}
    void key(WPARAM k,bool held){
        switch(k){case 'W':case VK_UP:up=held;break;case 'S':case VK_DOWN:down=held;break;
        case 'A':case VK_LEFT:left=held;break;case 'D':case VK_RIGHT:right=held;break;case VK_SPACE:brake=held;break;case 'B':scrub=held;break;case 'H':handbrake=held;break;case 'E':winch=held;break;}
    }
    Controls controls()const{return{float(up)-float(down),float(right)-float(left),brake,false,scrub,true,handbrake,winch};}
};
struct Window{
    Run run;Input input; bool top=false,close=false;
    unsigned selected=0;std::wstring note;WorkshopHistory history;
    std::optional<std::array<float,2>> pointer;
    bool pointerEnabled()const{return run.workshop&&run.paused&&top&&!close;}
    bool pickAt(float x,float z){
        if(!pointerEnabled())return false;
        auto hit=workshopPick(run.layout,selected,x,z);
        if(!hit)return false;
        selected=*hit;note=L"Selected by map; green ghost fits, red refuses.";return true;
    }
    std::optional<PointerGhost> ghost()const{
        if(!pointerEnabled()||!pointer)return std::nullopt;
        const float x=(*pointer)[0],z=(*pointer)[1];
        const auto candidate=pointerPlacement(run.layout,selected,x,z);
        PointerGhost ghost{x,z,pointerTarget(run.layout,selected).radius,bool(candidate),candidate&&!sameWorkshop(*candidate,run.layout)};
        if(selected>=5&&selected<8){const auto& p=run.layout.patches[selected-5];ghost.ratioX=p.radiusX()/p.radius;ghost.ratioZ=p.radiusZ()/p.radius;}
        return ghost;
    }
    bool placeAt(float x,float z){
        if(!pointerEnabled())return false;
        auto candidate=pointerPlacement(run.layout,selected,x,z);
        if(!candidate){note=L"Placement refused: bounds, start, objective or patch overlap.";return false;}
        if(!history.apply(*candidate)){note=L"Placement unchanged.";return false;}
        restoreRecipe();note=L"Placement accepted; fresh native stock rebuilt.";return true;
    }
    // Slots are distinct recipe files, not live stock snapshots. Switching targets
    // does not change the active world or the existing authoring undo/redo tree.
    unsigned routeSlot=0;
    std::optional<WorkshopRoute> slotRecipe;
    bool slotInvalid=false;
    static constexpr const wchar_t* routeFiles[]={L"mudlark-workshop-v1.txt",L"mudlark-workshop-slot2.txt",L"mudlark-workshop-slot3.txt",L"mudlark-workshop-slot4.txt"};
    static constexpr const wchar_t* tempFiles[]={L"mudlark-workshop-v1.tmp",L"mudlark-workshop-slot2.tmp",L"mudlark-workshop-slot3.tmp",L"mudlark-workshop-slot4.tmp"};
    void inspectSlot(){
        slotRecipe.reset();slotInvalid=false;
        std::error_code ec;const bool present=std::filesystem::exists(routeFiles[routeSlot],ec);
        if(ec){slotInvalid=true;return;}
        if(!present)return;
        std::ifstream in(std::filesystem::path(routeFiles[routeSlot]),std::ios::binary);
        WorkshopRoute saved;if(in&&readWorkshop(in,saved))slotRecipe=saved;else slotInvalid=true;
    }
    bool changeSlot(bool forward){
        if(!run.workshop||!run.paused)return false;
        routeSlot=(routeSlot+(forward?1:3))%4;inspectSlot();
        note=L"Target changed only. F5 saves here; F9 opens.";
        return true;
    }
    std::wstring slotLabel()const{
        return L"SLOT "+std::to_wstring(routeSlot+1)+(slotInvalid?L" INVALID":!slotRecipe?L" EMPTY":sameWorkshop(*slotRecipe,run.layout)?L" SAVED":L" DIFFERENT");
    }
    std::wstring displayNote()const{return std::wstring(history.canUndo()?L"Z Undo ":L"")+(history.canRedo()?L"X Redo | ":L"| ")+note;}
    void restoreRecipe(){run.layout=history.current();run.rebuild();input.release();}
    void stepHistory(bool forward){
        if(!run.workshop||!run.paused)return;
        if(forward?history.redo():history.undo()){restoreRecipe();note=forward?L"Redo: fresh authored stock.":L"Undo: fresh authored stock.";}
        else note=forward?L"No redo available.":L"No undo available.";
    }
    void enterWorkshop(){run.selectWorkshop();input.release();top=true;close=false;selected=0;pointer.reset();inspectSlot();note=L"Workshop: edit route; M cycles goal; Enter test drive.";}
    bool loadBankSurvey(){
        if(!run.workshop||!run.paused)return false;
        if(!history.apply(bankSurveySample())){note=L"Bank Survey sample already selected.";return false;}
        restoreRecipe();selected=5;top=true;close=false;
        note=L"Bank Survey example: clay ramp, relocated survey and CUT. Editable; F5 saves.";
        return true;
    }

    bool editSurveyRule(){
        if(!run.workshop||!run.paused)return false;
        auto next=run.layout;
        next.surveyRule=static_cast<SurveyRule>((int(next.surveyRule)+1)%3);
        if(!history.apply(next))return false;
        restoreRecipe();
        note=next.surveyRule==SurveyRule::AfterBench?L"FIELD: visit survey AFTER BENCH; CUT locks until inspected.":next.surveyRule==SurveyRule::BeforeFinish?L"Survey required before FINISH.":L"Race: optional survey.";
        return true;
    }

    // Session-local recipe clipboard, never a live terrain/score snapshot.
    std::optional<TerrainPatch> patchClipboard;
    bool copyPatch(){
        if(!run.workshop||!run.paused||selected<5||selected>=8)return false;
        const auto& p=run.layout.patches[selected-5];
        if(p.material==PatchMaterial::Off){note=L"Select an active patch to copy.";return false;}
        patchClipboard=p;note=L"Patch recipe copied. Select destination, U to paste.";return true;
    }
    bool pastePatch(){
        if(!run.workshop||!run.paused||selected<5||selected>=8)return false;
        if(!patchClipboard){note=L"Y copies the selected active patch first.";return false;}
        auto next=pastePatchRecipe(run.layout,selected-5,*patchClipboard);
        if(!next){note=L"Paste refused: bounds, start or active patch overlap.";return false;}
        if(!history.apply(*next)){note=L"Patch unchanged.";return false;}
        restoreRecipe();note=L"Patch pasted at destination; Z undoes one edit.";return true;
    }
    bool editPatch(TerrainPatch candidate){
        if(!run.workshop||!run.paused||selected<5||selected>=8)return false;
        auto next=run.layout;
        if(!next.setPatch(selected-5,candidate)){note=L"Patch refused (bounds, start, overlap or depth).";return false;}
        if(!history.apply(next)){note=L"Patch unchanged.";return false;}
        restoreRecipe();note=L"Fresh finite stock rebuilt.";return true;
    }
    bool editSpawn(float x,float z,int facing){
        if(!run.workshop||!run.paused||selected!=8)return false;
        auto next=run.layout;
        if(!next.placeSpawn(x,z,facing)){note=L"Start refused: clear dry footprint, bounds, objectives and active patches.";return false;}
        if(!history.apply(next)){note=L"Start unchanged.";return false;}
        restoreRecipe();note=L"Start placed; fresh native vehicle and stock rebuilt.";return true;
    }
    void edit(float x,float z,float radius){
        if(!run.workshop||!run.paused)return;
        if(selected==8){editSpawn(x,z,run.layout.spawnFacing);return;}
        if(selected>=5){auto patch=run.layout.patches[selected-5];patch.x=x;patch.z=z;patch.radius=radius;editPatch(patch);return;}
        auto next=run.layout;
        if(!next.place(selected,x,z,radius)){note=L"Placement refused: keep clear of boundaries, start and other objectives.";return;}
        if(!history.apply(next)){note=L"Objective unchanged.";return;}
        restoreRecipe();note=L"Objective placed; native posts and fresh stock rebuilt.";
    }
    void save(){
        if(!run.workshop||!run.paused)return;
        const wchar_t* file=routeFiles[routeSlot],*temp=tempFiles[routeSlot];
        std::ofstream out(std::filesystem::path(temp),std::ios::binary|std::ios::trunc);
        bool ok=out&&writeWorkshop(out,run.layout);out.close();ok=ok&&bool(out);
        if(ok)ok=MoveFileExW(temp,file,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=0;
        if(!ok)DeleteFileW(temp);
        if(ok)history.markSaved();
        inspectSlot();
        note=ok?L"Scenario saved to selected slot.":L"Route save failed; existing route file retained.";
    }
    void open(){
        if(!run.workshop||!run.paused)return;
        inspectSlot();
        if(!slotRecipe){note=L"Route open refused: missing, invalid or unsupported file.";return;}
        WorkshopRoute candidate=*slotRecipe;
        history.apply(candidate);history.markSaved();restoreRecipe();note=L"Selected scenario reopened with authored native terrain.";
    }
    double carry=0;std::chrono::steady_clock::time_point last=std::chrono::steady_clock::now();
    void update(){
        auto now=std::chrono::steady_clock::now();float dt=std::chrono::duration<float>(now-last).count();last=now;
        if(run.paused||run.trial.end!=End::Running){run.releaseRecovery();carry=0;return;}carry+=std::min(.07f,dt);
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
            if(rc.right>=700&&rc.bottom>=500){Bitmap b(rc.right,rc.bottom);render(b,v->run,v->top,v->close,v->selected,v->run.workshop?v->displayNote():v->note,v->run.workshop?v->slotLabel():L"",v->ghost());BitBlt(target,0,0,b.w,b.h,b.dc,0,0,SRCCOPY);}
            EndPaint(wnd,&ps);return 0;
        }
        case WM_GETMINMAXINFO:reinterpret_cast<MINMAXINFO*>(lp)->ptMinTrackSize={920,620};return 0;
        case WM_TIMER:v->update();InvalidateRect(wnd,nullptr,FALSE);return 0;
        case WM_MOUSELEAVE:v->pointer.reset();return 0;
        case WM_SIZE:v->pointer.reset();return 0;
        case WM_MOUSEMOVE:
        case WM_RBUTTONDOWN:
        case WM_LBUTTONDOWN:{
            v->pointer.reset();
            if(v->pointerEnabled()){
                RECT rc{};GetClientRect(wnd,&rc);
                const short mx=short(LOWORD(lp)),my=short(HIWORD(lp));
                if(mx>=0&&mx<rc.right&&my>87&&my<rc.bottom-137){
                    Projection a{int(rc.right),int(rc.bottom),true,false,{0,0,0}};
                    const float x=(mx-a.w*.5f)/a.scale(),z=(my-a.h*.50f)/a.scale();
                    v->pointer=std::array<float,2>{x,z};
                    if(msg==WM_RBUTTONDOWN)v->pickAt(x,z);
                    else if(msg==WM_LBUTTONDOWN)v->placeAt(x,z);
                    TRACKMOUSEEVENT tracking{sizeof(TRACKMOUSEEVENT),TME_LEAVE,wnd,0};TrackMouseEvent(&tracking);
                }
            }return 0;
        }
        case WM_KEYDOWN:
            v->input.key(wp,true);if(!(lp&(1LL<<30))){
                v->pointer.reset();
                if(wp=='P'){v->enterWorkshop();return 0;}
                if(v->run.workshop&&v->run.paused){
                    if(wp=='9'){v->loadBankSurvey();return 0;}
                    if(wp=='M'){v->editSurveyRule();return 0;}
                    if(wp=='Y'||wp=='U'){if(wp=='Y')v->copyPatch();else v->pastePatch();return 0;}
                    if(wp=='Z'||wp=='X'){v->stepHistory(wp=='X');return 0;}
                    if(wp=='J'||wp=='K'){v->selected=(v->selected+(wp=='J'?8:1))%9;v->note.clear();return 0;}
                    if(wp==VK_OEM_PLUS||wp==VK_ADD||wp==VK_OEM_MINUS||wp==VK_SUBTRACT){float d=(wp==VK_OEM_PLUS||wp==VK_ADD)?.05f:-.05f;
                        if(v->selected==8){const auto& r=v->run.layout;v->editSpawn(r.spawnX,r.spawnZ,(r.spawnFacing+(d>0?1:7))%8);}
                        else if(v->selected<5){auto g=v->run.layout.at(v->selected);v->edit(g.x,g.z,g.radius+d);}
                        else{auto p=v->run.layout.patches[v->selected-5];p.radius+=d;v->editPatch(p);}return 0;}
                    if(v->selected>=5&&v->selected<8&&(wp==VK_F6||wp==VK_F7||wp==VK_F8||wp==VK_OEM_4||wp==VK_OEM_6)){
                        auto p=v->run.layout.patches[v->selected-5];
                        if(wp==VK_F6)p.material=static_cast<PatchMaterial>((int(p.material)+1)%4);
                        else if(wp==VK_F7){p.shape=nextPatchProfile(p.shape);p.layers=std::min(p.layers,patchMaxLayers(p.shape));}
                        else if(wp==VK_F8)p.footprint=nextPatchFootprint(p.footprint);
                        else p.layers+=wp==VK_OEM_4?-1:1;
                        v->editPatch(p);return 0;
                    }
                    if(wp==VK_F3||wp==VK_F4){v->changeSlot(wp==VK_F4);return 0;}
                    if(wp==VK_F5){v->save();return 0;}if(wp==VK_F9){v->open();return 0;}
                }
                if(wp=='N'&&v->run.circuitKey()){v->input.release();return 0;}
                if(wp=='M'&&v->run.toggleGoal()){v->input.release();return 0;}
                if(wp==VK_RETURN){v->run.paused=!v->run.paused;v->run.releaseRecovery();if(v->run.workshop){v->input.release();if(v->run.paused){v->top=true;v->close=false;}}}
                if(wp=='V'){v->run.selectVehicle(nextVehicle(v->run.vehicle));v->input.release();}
                if(wp==VK_TAB)v->top=!v->top;if(wp=='C')v->close=!v->close;if(wp=='G')v->run.lowRange=!v->run.lowRange;
                if(wp=='1'||wp=='2'||wp=='3'||wp=='4'||wp=='5'||wp=='6'||wp=='7'){v->run.select(wp=='7'?Course::SiltSwitchback:wp=='6'?Course::BenchCollapse:wp=='5'?Course::SpillApron:wp=='4'?Course::RutAscent:wp=='3'?Course::Frost:wp=='2'?Course::Terrace:Course::Overburden);v->input.release();}if(wp=='L'&&v->run.repeat()){v->input.release();}if(wp=='T'&&v->run.retry()){v->input.release();}if(wp=='R'){v->run.freshKey();v->input.release();}if(wp==VK_ESCAPE)DestroyWindow(wnd);
            }return 0;
        case WM_KEYUP:v->input.key(wp,false);if(wp=='E')v->run.releaseRecovery();return 0;
        case WM_KILLFOCUS:v->pointer.reset();v->input.release();v->run.releaseRecovery();v->run.paused=true;return 0;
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
int rutScrubWitness(){
    setFatalQuiet(true);Run r;Bitmap bmp(1280,820);std::ofstream log("mudlark-rut-witness.txt");
    struct Result{float dx=0,retreat=0,contact=0,bed=0,grade=0,gpu=0;unsigned moving=0,movedLip=0,awake=0,bad=0,samples=0,total=0;};
    auto run=[&](bool spin){
        r.vehicle=Vehicle::MarshCrawler;r.course=Course::Overburden;r.scene=rutAscent();
        addVehicle(r.scene,r.vehicle,r.course);r.sim.load(r.scene,true);r.sim.snapshot(r.initial,true);r.reset();
        const auto stock=r.initial.size()-trackPadCount*grainsPerPad;
        r.paused=false;r.scrubSpin=spin;Result v;v.total=unsigned(r.initial.size());
        for(int i=0;i<100&&r.trial.end==End::Running;++i){
            r.advance({1,0,false,false,true});
            v.contact+=r.ground.leftContact+r.ground.rightContact;
            v.bed=std::max(v.bed,r.ground.surface);v.grade=std::max(v.grade,r.ground.grade);
            const auto stat=r.sim.stats();v.awake=std::max(v.awake,stat.awake);if(stat.gpuMs>0){v.gpu+=stat.gpuMs;++v.samples;}
        }
        v.dx=r.trial.pos.x-start.x;
        std::vector<ParticleSample> dug;r.sim.snapshot(dug,true);
        for(size_t i=0;i<stock;++i){
            const auto& a=r.initial[i];const auto& b=dug[i];
            if(a.material!=1)continue;
            float dist=std::hypot(b.position.x-a.position.x,b.position.z-a.position.z);
            if(dist>.08f){++v.moving;if(a.position.y>.075f&&a.position.x>start.x+.25f&&a.position.x<start.x+1.2f&&std::abs(a.position.z-start.z)<.56f)++v.movedLip;}
        }
        render(bmp,r,false,true);bmp.save(spin?"rut-scrub.bmp":"rut-control.bmp");
        for(int i=0;i<30;++i)r.advance({0,0,true});
        float from=r.trial.pos.x;r.lowRange=true;
        for(int i=0;i<55&&r.trial.end==End::Running;++i)r.advance({-1,0,false});
        v.retreat=from-r.trial.pos.x;v.bad=r.sim.stats().badParticles;
        log<<"spin "<<spin<<" dx "<<v.dx<<" contact_mean "<<v.contact/100.f<<" max_bed "<<v.bed<<" grade "<<v.grade<<" moved_wet "<<v.moving<<" moved_lip "<<v.movedLip<<" reverse "<<v.retreat<<" awake "<<v.awake<<" particles "<<v.total<<" mean_gpu_ms "<<(v.samples?v.gpu/v.samples:0)<<" bad "<<v.bad<<std::endl;return v;
    };
    auto control=run(false),scrub=run(true);
    return scrub.contact>20&&scrub.moving>control.moving&&scrub.movedLip>control.movedLip&&scrub.retreat>.15f&&!control.bad&&!scrub.bad?0:79;
}

int workshopFieldWitness(){
    if(std::filesystem::exists(L"mudlark-workshop-v1.txt")||std::filesystem::exists(L"mudlark-workshop-v1.tmp"))return 4;
    setFatalQuiet(true);Window w;Bitmap bmp(1280,820);std::ofstream log("mudlark-workshop-field-witness.txt");
    auto require=[&](bool ok,const char* why){log<<(ok?"PASS ":"FAIL ")<<why<<std::endl;if(!ok)throw std::runtime_error(why);};
    auto dist=[](Vec3 a,Vec3 b){return std::hypot(a.x-b.x,a.z-b.z)+std::abs(a.y-b.y);};
    auto exact=[&](auto const& a,auto const& b){
        if(a.size()!=b.size())return false;
        for(size_t n=0;n<a.size();++n)if(a[n].id!=b[n].id||a[n].material!=b[n].material||dist(a[n].position,b[n].position)>1e-6f)return false;
        return true;
    };
    w.enterWorkshop();w.selected=4;w.edit(-3.15f,.10f,.35f);
    const auto optional=w.run.layout;const auto authored=w.run.initial;
    require(optional.survey.x==-3.15f,"relocated ordinary marker");
    require(w.editSurveyRule()&&w.run.layout.surveyRule==SurveyRule::BeforeFinish,"author required FINISH");
    require(w.editSurveyRule()&&w.run.layout.surveyRule==SurveyRule::AfterBench&&exact(authored,w.run.initial),"author FIELD policy without stock mutation");
    const auto field=w.run.layout;w.save();require(!w.history.dirty(),"persist v5 FIELD");
    w.stepHistory(false);require(w.run.layout.surveyRule==SurveyRule::BeforeFinish&&w.history.dirty(),"undo to FINISH rule");
    w.open();require(sameWorkshop(w.run.layout,field)&&exact(authored,w.run.initial)&&!w.history.dirty(),"reopen FIELD and exact native stock");
    auto& r=w.run;
    auto capture=[&](const char* name){render(bmp,r,true,false,w.selected,w.displayNote());require(bmp.save(name),"offscreen GDI capture");};
    capture("field-authored.bmp");
    auto advance=[&](evidence::Drive& pilot,Input& keys){
        auto c=pilot.input(r.trial);float phase=float((r.ticks*37)%100)/100.f;
        keys.key('W',c.drive>.1f);keys.key('S',c.drive<-.1f);
        keys.key('A',c.steer<0&&phase<-c.steer);keys.key('D',c.steer>0&&phase<c.steer);
        keys.key(VK_SPACE,c.brake);r.advance(keys.controls());
    };
    auto early=[&](bool mandatory){
        Input keys;evidence::Drive pilot(false);
        pilot.route={field.survey,field.points[0],{1.72f,-1.25f,.28f,"road"},field.points[1]};
        r.paused=false;require(!w.editSurveyRule(),"active drive editor rule change refused");
        bool earlyReached=false;unsigned earlyTick=0,peakAwake=0;
        for(unsigned i=0;i<1000&&r.trial.end==End::Running;++i){
            advance(pilot,keys);peakAwake=std::max(peakAwake,r.sim.stats().awake);
            if(r.trial.next==0&&within(r.trial.pos,field.survey)&&!earlyReached){
                earlyReached=true;earlyTick=r.ticks;
                require(r.trial.surveyed!=mandatory,"early inspection accepted only in optional arm");
            }
            if(earlyReached&&r.trial.next>=1&&within(r.trial.pos,field.points[1]))break;
        }
        log<<"arm "<<mandatory<<" early "<<earlyTick<<" cut "<<r.ticks<<" next "<<r.trial.next<<" surveyed "<<r.trial.surveyed<<" locked "<<r.trial.lockedGate(1)<<" stock "<<r.initial.size()<<" awake "<<peakAwake<<" bad "<<r.sim.stats().badParticles<<" x/z "<<r.trial.pos.x<<"/"<<r.trial.pos.z<<std::endl;
        require(earlyReached&&within(r.trial.pos,field.points[1])&&r.trial.end==End::Running&&r.trial.next==(mandatory?1:2)&&r.trial.surveyed!=mandatory&&r.trial.lockedGate(1)==mandatory&&!r.sim.stats().badParticles,"actual CUT eligibility, no bad stock");
    };
    early(true);const auto lockedTick=r.ticks;capture("field-locked-cut.bmp");
    Input keys;evidence::Drive back(true);back.route={field.survey,field.points[1],field.points[2],field.points[3]};
    unsigned inspectTick=0,peakAwake=0;
    for(unsigned i=0;i<2500&&r.trial.end==End::Running;++i){
        advance(back,keys);peakAwake=std::max(peakAwake,r.sim.stats().awake);
        if(r.trial.surveyed&&!inspectTick){inspectTick=r.ticks;capture("field-inspected.bmp");}
        if(i%200==0)log<<"recovery "<<r.ticks<<" gates "<<r.trial.next<<" x/z "<<r.trial.pos.x<<"/"<<r.trial.pos.z<<" target "<<back.target<<std::endl;
    }
    log<<"finish "<<int(r.trial.end)<<" tick "<<r.ticks<<" inspected "<<inspectTick<<" splits ";
    for(int t:r.trial.splits)log<<t<<",";
    log<<" awake "<<peakAwake<<" bad "<<r.sim.stats().badParticles<<std::endl;
    require(r.trial.end==End::Complete&&r.trial.next==4&&r.trial.surveyed&&inspectTick>lockedTick&&inspectTick<unsigned(r.trial.splits[1])&&!r.newBest&&r.records.time(Course::Overburden,r.vehicle)==0&&!r.sim.stats().badParticles,"complete after ordinary backtrack, unscored");
    capture("field-finished.bmp");
    std::vector<ParticleSample> moved,reset;r.sim.snapshot(moved,true);
    require(moved.size()==authored.size(),"finite native census");
    unsigned movedLoose=0,pins=0;bool identities=true;
    for(size_t i=0;i<moved.size();++i){
        identities=identities&&moved[i].id==authored[i].id&&moved[i].material==authored[i].material&&std::isfinite(moved[i].position.x+moved[i].position.y+moved[i].position.z);
        const float d=dist(moved[i].position,authored[i].position);
        if(authored[i].material>=2)pins+=d>1e-5f;else movedLoose+=d>.06f;
    }
    log<<"moved loose gt6cm "<<movedLoose<<" moved pins "<<pins<<" identities "<<identities<<std::endl;
    require(movedLoose>0&&!pins&&identities,"loose stock moves, structural pins stay and identities finite");
    r.reset();r.sim.snapshot(reset,true);require(exact(authored,reset)&&sameWorkshop(r.layout,field),"exact reset after completion");
    require(w.editSurveyRule()&&sameWorkshop(r.layout,optional)&&exact(authored,r.initial),"optional control only changes policy");
    early(false);capture("field-optional-cut.bmp");
    r.reset();r.sim.snapshot(reset,true);require(exact(authored,reset),"optional arm exact reset");
    log<<"qualified=1"<<std::endl;return 0;
}

// Opt-in native witness for the separate unscored recovery experiment. A
// real hidden Win32 window sends E/Enter/R, never foreground input.
int workshopWinchWitness(){
    for(unsigned i=0;i<4;++i)if(std::filesystem::exists(Window::routeFiles[i])||std::filesystem::exists(Window::tempFiles[i]))return 4;
    setFatalQuiet(true);Window w;Bitmap bmp(1280,820);std::ofstream log("mudlark-workshop-winch-witness.txt");
    unsigned checks=0;auto require=[&](bool ok,const char* why){log<<(ok?"PASS ":"FAIL ")<<why<<std::endl;if(!ok)throw std::runtime_error(why);++checks;};
    auto dist=[](Vec3 a,Vec3 b){return std::hypot(a.x-b.x,a.z-b.z);};
    auto same=[&](const auto& a,const auto& b){if(a.size()!=b.size())return false;for(size_t i=0;i<a.size();++i)if(a[i].id!=b[i].id||a[i].material!=b[i].material||dist(a[i].position,b[i].position)+std::abs(a[i].position.y-b[i].position.y)>1e-6f)return false;return true;};
    WNDCLASSW cls{};cls.hInstance=GetModuleHandleW(nullptr);cls.lpfnWndProc=proc;cls.lpszClassName=L"MudlarkWinchWitness";
    require(RegisterClassW(&cls)!=0,"register actual hidden Win32 editor");
    HWND wnd=CreateWindowExW(0,cls.lpszClassName,L"MUDLARK winch witness",WS_OVERLAPPEDWINDOW,0,0,1280,820,nullptr,nullptr,cls.hInstance,&w);
    require(wnd!=nullptr&&!IsWindowVisible(wnd),"isolated window never shown");
    auto key=[&](WPARAM code){SendMessageW(wnd,WM_KEYDOWN,code,0);SendMessageW(wnd,WM_KEYUP,code,0);};
    auto capture=[&](const char* name){render(bmp,w.run,true,false,w.selected,w.displayNote(),w.slotLabel(),w.ghost());require(bmp.save(name),"native GDI capture");};
    key('P');w.selected=8;require(w.editSpawn(-3.80f,-.60f,6),"actual authored north-facing dry start");
    auto& r=w.run;const auto authored=r.initial;const auto start=r.trial.pos;
    const auto selected=chooseRecoveryAnchor(r.scene,r.particles,r.trial);
    require(selected&&selected->id&&dist(start,selected->position)>1.f,"attached candidate on actual fixed native basalt");
    key(VK_RETURN);require(!r.paused,"Enter starts live test drive");
    SendMessageW(wnd,WM_KEYDOWN,'E',0);unsigned active=0,peak=0;
    for(unsigned i=0;i<220;++i){const auto prior=r.trial.pos;r.advance(w.input.controls());active+=r.trial.winchActive;peak=std::max(peak,r.sim.stats().awake);
        require(dist(prior,r.trial.pos)<=.65f*stepTime+1e-5f,"bounded actual sweep per tick");
        if(i==30)capture("winch-pulling.bmp");}
    const auto finish=r.trial.pos;const float finalDistance=dist(finish,selected->position);
    require(active>40&&finalDistance>=Trial::winchStop-.001f&&finalDistance<.78f,"actual bounded pull toward static anchor");
    require(!r.trial.next&&!r.trial.surveyed&&!r.newBest&&r.trial.end==End::Running,"unscored winch does not award objectives");
    SendMessageW(wnd,WM_KEYUP,'E',0);require(!r.recovery.anchor&&!r.trial.winchActive,"ordinary release clears immediately");
    capture("winch-released.bmp");
    std::vector<ParticleSample> moved,idle,reset;r.sim.snapshot(moved,true);
    require(!r.sim.stats().badParticles,"no bad particles during aided run");
    key('R');r.sim.snapshot(reset,true);require(same(authored,reset),"reset exact initial native stock");
    key(VK_RETURN);for(unsigned i=0;i<220;++i)r.advance(w.input.controls());r.sim.snapshot(idle,true);
    require(dist(start,r.trial.pos)<1e-5f&&!r.trial.next,"same-duration no-hold vehicle stationary");
    unsigned pinsMoved=0,looseDifferent=0;bool ids=moved.size()==authored.size()&&idle.size()==authored.size();
    for(size_t i=0;i<moved.size()&&i<idle.size()&&i<authored.size();++i){const auto& a=authored[i];const auto& b=moved[i];const auto& c=idle[i];ids=ids&&a.id==b.id&&a.id==c.id&&a.material==b.material&&a.material==c.material&&std::isfinite(b.position.x+b.position.y+b.position.z);if(a.material>=2)pinsMoved+=dist(a.position,b.position)+std::abs(a.position.y-b.position.y)>1e-5f;else looseDifferent+=dist(b.position,c.position)>.04f;}
    log<<"stock "<<authored.size()<<" anchor "<<selected->id<<" start distance "<<dist(start,selected->position)<<" final "<<finalDistance<<" active "<<active<<" awake "<<peak<<" pins moved "<<pinsMoved<<" loose differed vs idle "<<looseDifferent<<std::endl;
    require(ids&&!pinsMoved&&!r.sim.stats().badParticles&&looseDifferent>0,"finite native identities and actual ground change versus idle");
    key('R');r.sim.snapshot(reset,true);require(same(authored,reset),"final exact reset");
    DestroyWindow(wnd);log<<"checks="<<checks<<std::endl;return 0;
}

int workshopEllipseWitness(){
    for(unsigned i=0;i<4;++i)if(std::filesystem::exists(Window::routeFiles[i])||std::filesystem::exists(Window::tempFiles[i]))return 4;
    setFatalQuiet(true);Window w;Bitmap bmp(1280,820);std::ofstream log("mudlark-workshop-ellipse-witness.txt");
    unsigned checks=0;auto require=[&](bool ok,const char* why){log<<(ok?"PASS ":"FAIL ")<<why<<std::endl;if(!ok)throw std::runtime_error(why);++checks;};
    auto dist=[](Vec3 a,Vec3 b){return std::hypot(std::hypot(a.x-b.x,a.z-b.z),a.y-b.y);};
    auto equal=[&](const auto& a,const auto& b){
        if(a.size()!=b.size())return false;
        for(size_t i=0;i<a.size();++i)if(a[i].id!=b[i].id||a[i].material!=b[i].material||dist(a[i].position,b[i].position)>1e-6f)return false;
        return true;
    };
    WNDCLASSW cls{};cls.hInstance=GetModuleHandleW(nullptr);cls.lpfnWndProc=proc;cls.lpszClassName=L"MudlarkEllipseWitness";
    require(RegisterClassW(&cls)!=0,"register actual hidden Win32 editor");
    HWND wnd=CreateWindowExW(0,cls.lpszClassName,L"MUDLARK offscreen workshop witness",WS_OVERLAPPEDWINDOW,0,0,1280,820,nullptr,nullptr,cls.hInstance,&w);
    require(wnd!=nullptr&&!IsWindowVisible(wnd),"isolated window never shown");
    auto key=[&](WPARAM code){SendMessageW(wnd,WM_KEYDOWN,code,0);SendMessageW(wnd,WM_KEYUP,code,0);};
    auto capture=[&](const char* name){render(bmp,w.run,true,false,w.selected,w.displayNote(),w.slotLabel(),w.ghost());require(bmp.save(name),"native GDI capture");};
    key('P');for(int i=0;i<5;++i)key('K');
    require(w.run.workshop&&w.selected==5&&w.run.paused,"ordinary workshop and patch selection");
    TerrainPatch bank{-1.42f,-1.13f,.78f,PatchMaterial::Clay,5,PatchProfile::RiseEast};
    require(w.editPatch(bank),"author fixed clay/rise fixture");
    const auto round=w.run.initial;const auto roundRecipe=w.run.layout;capture("ellipse-round.bmp");
    key(VK_F8);const auto east=w.run.initial;const auto eastRecipe=w.run.layout;
    require(eastRecipe.patches[0].footprint==PatchFootprint::LongEastWest&&!equal(round,east),"F8 east-west actual native rebuild");capture("ellipse-ew.bmp");
    key(VK_F8);const auto north=w.run.initial;const auto northRecipe=w.run.layout;
    require(northRecipe.patches[0].footprint==PatchFootprint::LongNorthSouth&&!equal(east,north),"F8 north-south actual native rebuild");capture("ellipse-ns.bmp");
    require(round.size()>east.size()&&round.size()>north.size(),"rotated bank finite stock changes");
    auto pins=[](const auto& stock){std::vector<Vec3> p;for(auto& a:stock)if(a.material>=2)p.push_back(a.position);return p;};
    auto a=pins(round),b=pins(east),c=pins(north);bool same=a.size()==b.size()&&a.size()==c.size();
    for(size_t i=0;i<a.size()&&same;++i)same=dist(a[i],b[i])<1e-6f&&dist(a[i],c[i])<1e-6f;
    require(same&&a.size()==5116,"all native structural pin positions unchanged");
    key(VK_F5);require(!w.history.dirty()&&w.slotRecipe&&sameWorkshop(*w.slotRecipe,northRecipe),"F5 saves selected elliptical recipe");
    key(VK_F8);require(sameWorkshop(w.run.layout,roundRecipe)&&equal(round,w.run.initial),"F8 returns to exact round stock");
    key('Z');require(sameWorkshop(w.run.layout,northRecipe)&&equal(north,w.run.initial),"ordinary undo restores elliptical stock");
    key('X');require(equal(round,w.run.initial),"ordinary redo restores round stock");
    key(VK_F9);require(!w.history.dirty()&&sameWorkshop(w.run.layout,northRecipe)&&equal(north,w.run.initial),"ordinary F9 opens exact elliptical stock");
    key(VK_RETURN);require(!w.run.paused,"Enter drives ordinary test mode");
    key(VK_F8);require(sameWorkshop(w.run.layout,northRecipe)&&equal(north,w.run.initial),"live F8 cannot mutate authored stock");
    auto& r=w.run;Input keys;evidence::Drive pilot(false);pilot.route={{-2.2f,-.6f,.22f,"approach"},{bank.x,bank.z,.25f,"bank"}};
    const auto start=r.trial.pos;unsigned peak=0;
    for(unsigned i=0;i<240&&r.trial.end==End::Running&&pilot.target<pilot.route.size();++i){
        auto q=pilot.input(r.trial);float phase=float((r.ticks*37)%100)/100.f;
        keys.key('W',q.drive>.1f);keys.key('S',q.drive<-.1f);keys.key('A',q.steer<0&&phase<-q.steer);keys.key('D',q.steer>0&&phase<q.steer);keys.key(VK_SPACE,q.brake);
        r.advance(keys.controls());peak=std::max(peak,r.sim.stats().awake);
    }
    std::vector<ParticleSample> moved,reset;r.sim.snapshot(moved,true);unsigned loose=0,pinsMoved=0;bool ids=moved.size()==north.size();
    for(size_t i=0;i<moved.size()&&i<north.size();++i){ids=ids&&moved[i].id==north[i].id&&moved[i].material==north[i].material&&std::isfinite(moved[i].position.x+moved[i].position.y+moved[i].position.z);float delta=dist(moved[i].position,north[i].position);if(north[i].material>=2)pinsMoved+=delta>1e-5f;else loose+=delta>.06f;}
    log<<"stock round/EW/NS "<<round.size()<<"/"<<east.size()<<"/"<<north.size()<<" pins "<<a.size()<<" ticks "<<r.ticks<<" distance "<<dist(start,r.trial.pos)<<" final x/z "<<r.trial.pos.x<<"/"<<r.trial.pos.z<<" target "<<pilot.target<<" peak awake "<<peak<<" loose moved "<<loose<<" pins moved "<<pinsMoved<<" bad "<<r.sim.stats().badParticles<<std::endl;
    require(dist(start,r.trial.pos)>.5f&&loose>0&&ids&&!pinsMoved&&!r.sim.stats().badParticles,"ordinary actual CUDA drive with finite moving stock and unchanged pins");
    capture("ellipse-driven.bmp");key('R');r.sim.snapshot(reset,true);
    require(equal(north,reset)&&sameWorkshop(r.layout,northRecipe),"ordinary reset exact selected authored stock");
    DestroyWindow(wnd);log<<"checks="<<checks<<std::endl;return 0;
}

int workshopStartWitness(){
    if(std::filesystem::exists(L"mudlark-workshop-v1.txt")||std::filesystem::exists(L"mudlark-workshop-v1.tmp"))return 4;
    setFatalQuiet(true);Window w;Bitmap bmp(1280,820);
    std::ofstream log("mudlark-workshop-start-witness.txt");
    auto require=[](bool ok,const char* why){if(!ok)throw std::runtime_error(why);};
    auto dist=[](Vec3 a,Vec3 b){return std::hypot(a.x-b.x,a.z-b.z)+std::abs(a.y-b.y);};
    auto equal=[&](const auto& a,const auto& b){
        if(a.size()!=b.size())return false;
        for(size_t i=0;i<a.size();++i)if(a[i].id!=b[i].id||a[i].material!=b[i].material||dist(a[i].position,b[i].position)>1e-6f)return false;
        return true;
    };
    w.enterWorkshop();w.selected=8;
    auto baseline=w.run.initial;
    require(w.editSpawn(-3.55f,.85f,6)&&w.history.dirty(),"author start");
    const auto recipe=w.run.layout;require(equal(baseline,w.run.initial),"relocation must not edit ground stock");
    auto exact=w.run.initial;require(!w.editSpawn(0,.2f,6)&&!w.editSpawn(maxX,0,0)&&sameWorkshop(w.run.layout,recipe)&&equal(exact,w.run.initial),"wet/bounds refuse");
    w.save();require(!w.history.dirty(),"saved authored start");
    require(w.editSpawn(recipe.spawnX,recipe.spawnZ,2)&&w.history.dirty(),"rotate start");
    w.open();require(sameWorkshop(w.run.layout,recipe)&&!w.history.dirty()&&equal(exact,w.run.initial),"exact reopen");
    w.stepHistory(false);require(w.run.layout.spawnFacing==2&&equal(exact,w.run.initial),"undo open");
    w.stepHistory(true);require(sameWorkshop(w.run.layout,recipe)&&equal(exact,w.run.initial),"redo open");
    render(bmp,w.run,true,false,w.selected,w.displayNote());require(bmp.save("workshop-start-editor.bmp"),"editor capture");
    auto& r=w.run;
    for(auto vehicle:{Vehicle::SurveyBall,Vehicle::RidgeBuggy,Vehicle::MarshCrawler}){
        r.selectVehicle(vehicle);
        for(int facing:{2,6}){
            if(r.layout.spawnFacing!=facing)require(w.editSpawn(recipe.spawnX,recipe.spawnZ,facing),"opposite start");
            require(r.vehicle==vehicle&&r.trial.heading==r.layout.spawnHeading()&&dist(r.trial.pos,r.layout.spawnPosition())<1e-6f,"runtime starts at authored pose");
            const auto startStock=r.initial;
            require(startStock.size()==r.scene.pos.size(),"native initial sorted count");
            const size_t groundCount=baseline.size();
            require(groundCount<=startStock.size(),"ground and held count");
            unsigned held=0;float initialError=0;
            for(size_t i=0;i<startStock.size();++i){
                const auto p=r.scene.pos[i];
                initialError=std::max(initialError,dist(startStock[i].position,{p.x,p.y,p.z}));
                if(i<groundCount)require(startStock[i].id==baseline[i].id&&startStock[i].material==baseline[i].material&&dist(startStock[i].position,baseline[i].position)<1e-6f,"start leaves native ground exactly unchanged");
                else {require(startStock[i].material==tireMaterial,"actual held identity");held++;}
            }
            require(initialError<1e-6f&&held==(vehicle==Vehicle::RidgeBuggy?216u:vehicle==Vehicle::MarshCrawler?120u:0u),"actual held start pose/census");
            r.paused=false;require(!w.editSpawn(recipe.spawnX,recipe.spawnZ,facing==2?6:2),"running edit refused");
            Input keys;keys.key('W',true);
            for(int i=0;i<32;++i)r.advance(keys.controls());
            keys.release();const float dx=r.trial.pos.x-recipe.spawnX,dz=r.trial.pos.z-recipe.spawnZ;
            require(r.ticks==32&&r.trial.end==End::Running&&r.trial.next==0&&!r.trial.surveyed&&std::abs(dx)<.08f&&dz*(facing==2?1.f:-1.f)>.25f,"actual ordinary signed drive, no checkpoint award");
            std::vector<ParticleSample> moved,reset;r.sim.snapshot(moved,true);
            require(moved.size()==startStock.size(),"finite stock");
            unsigned pinsMoved=0;for(size_t i=0;i<groundCount;++i){
                require(moved[i].id==startStock[i].id&&moved[i].material==startStock[i].material,"ground identity remains");
                pinsMoved+=moved[i].material>=2&&dist(moved[i].position,startStock[i].position)>1e-5f;
            }
            const auto bad=r.sim.stats().badParticles;require(!pinsMoved&&!bad,"no pins moved or bad particles");
            if(facing==6){render(bmp,r,false,true);require(bmp.save("workshop-start-drive-"+std::to_string(int(vehicle))+".bmp"),"drive capture");}
            r.reset();r.sim.snapshot(reset,true);
            require(r.paused&&!r.ticks&&r.trial.heading==r.layout.spawnHeading()&&dist(r.trial.pos,r.layout.spawnPosition())<1e-6f&&equal(startStock,reset),"exact authored reset");
            log<<"vehicle "<<int(vehicle)<<" heading "<<facing<<" stock "<<startStock.size()<<" held "<<held
               <<" initial_error "<<initialError<<" dx "<<dx<<" dz "<<dz<<" pins_moved "<<pinsMoved<<" bad "<<bad<<" exact_reset 1\n";log.flush();
        }
    }
    log<<"qualified=1\n";return 0;
}
int siltWitness(){
    setFatalQuiet(true);Run r;Bitmap bmp(1280,820);std::ofstream log("mudlark-silt-witness.txt");
    unsigned checks=0,awake=0,bad=0;auto req=[&](bool q,const char* why){log<<(q?"PASS ":"FAIL ")<<why<<std::endl;if(!q)throw std::runtime_error(why);++checks;};
    const auto base=r.initial.size();r.select(Course::SiltSwitchback);
    req(r.initial.size()>base+2500,"high stock course");
    render(bmp,r,true,false);req(bmp.save("silt-start.bmp"),"native start image");
    r.paused=false;Input keys;
    const size_t firstAdded=base;
    auto drive=[&](Gate target,int limit){
        for(int n=0;n<limit&&r.trial.end==End::Running;++n){
            float e=std::remainder(std::atan2(target.z-r.trial.pos.z,target.x-r.trial.pos.x)-r.trial.heading,6.2831853f);
            float phase=float((r.ticks*37)%100)/100.f;
            keys.key('W',std::abs(e)<.50f&&phase<.8f);keys.key('A',e<0&&phase<std::min(1.f,-e*3.f));keys.key('D',e>0&&phase<std::min(1.f,e*3.f));
            keys.key(VK_SPACE,std::abs(e)>.9f);
            r.advance(keys.controls());awake=std::max(awake,r.sim.stats().awake);bad=std::max(bad,r.sim.stats().badParticles);
            if(within(r.trial.pos,target))break;
        }
        log<<"target "<<target.name<<" next="<<r.trial.next<<" ticks="<<r.ticks<<" x/z="<<r.trial.pos.x<<"/"<<r.trial.pos.z<<std::endl;
        return within(r.trial.pos,target);
    };
    // Try the south bank before valid entry: physical proximity does not award it.
    req(drive({-3.75f,.45f,.25f,"south bypass"},500),"bypass entry physically");
    req(drive(siltGates[1],700)&&r.trial.next==0&&!r.newBest,"out of order gate refused");
    render(bmp,r,true,false);req(bmp.save("silt-shortcut.bmp"),"native missed gate image");
    req(drive(siltGates[0],900)&&r.trial.next==1,"backtrack clears entry");
    req(drive(siltGates[1],900)&&r.trial.next==2,"south bank in order");
    req(drive(siltGates[2],1200)&&r.trial.next==3,"north cut in order");
    req(drive(siltGates[3],900)&&r.trial.end==End::Complete&&r.trial.next==4,"actual finish all gates");
    unsigned moved=0,pins=0;std::vector<ParticleSample> after;r.sim.snapshot(after,true);
    for(size_t i=0;i<after.size();++i){
        const auto a=r.initial[i],b=after[i];const auto delta=std::hypot(a.position.x-b.position.x,a.position.z-b.position.z)+std::abs(a.position.y-b.position.y);
        if(i>=firstAdded&&delta>.08f)++moved;
        if(i<firstAdded&&a.material>=2&&delta>1e-5f)++pins;
        if(a.id!=b.id)throw std::runtime_error("stock identity changed");
    }
    log<<"stock="<<after.size()<<" peak_awake="<<awake<<" bank_moved="<<moved<<" pins_moved="<<pins<<" bad="<<bad<<" finish_ticks="<<r.ticks<<std::endl;
    req(moved>200&&!pins&&!bad,"finite bank displacement without pin movement or invalid stock");
    render(bmp,r,true,false);req(bmp.save("silt-finish.bmp"),"native finish image");
    const auto completed=r.trial.ticks;
    req(r.records.time(Course::SiltSwitchback,Vehicle::SurveyBall)==completed&&r.records.time(Course::Overburden,Vehicle::SurveyBall)==0,"new course has independent best");
    r.reset();r.paused=false;
    for(int n=0;n<completed;++n)r.advance({0,0,true});
    std::vector<ParticleSample> idle;r.sim.snapshot(idle,true);
    unsigned bankDifference=0;for(size_t i=firstAdded;i<idle.size();++i){
        if(after[i].id!=idle[i].id)throw std::runtime_error("matched idle stock identity changed");
        if(std::hypot(after[i].position.x-idle[i].position.x,after[i].position.z-idle[i].position.z)>.10f)++bankDifference;
    }
    log<<"matched_idle_ticks="<<r.ticks<<" bank_horizontal_difference="<<bankDifference<<" gates="<<r.trial.next<<" bad="<<r.sim.stats().badParticles<<std::endl;
    req(r.trial.next==0&&bankDifference>100&&!r.sim.stats().badParticles,"driven stock differs from matched idle settling");
    r.select(Course::Overburden);req(r.initial.size()==base,"old course preserved");
    log<<"checks="<<checks<<std::endl;return 0;
}
int recordsWitness(){
    if(std::filesystem::exists(Run::recordFile)||std::filesystem::exists(Run::recordTemp))return 88;
    setFatalQuiet(true);Run r;std::ofstream log("mudlark-records-witness.txt");
    int count=0;auto require=[&](bool ok,const char* label){log<<label<<" "<<(ok?"PASS":"FAIL")<<std::endl;if(!ok)throw std::runtime_error(label);++count;};
    r.enableRecordFiles();require(!r.recordBlocked&&!std::filesystem::exists(Run::recordFile),"fresh profile no file yet");
    r.paused=false;Input keys;evidence::Drive pilot(true);unsigned bad=0,awake=0;
    while(r.trial.end==End::Running){
        auto c=pilot.input(r.trial);float phase=float((r.ticks*37)%100)/100.f;
        keys.key('W',c.drive>.1f);keys.key('S',c.drive<-.1f);
        keys.key('A',c.steer<0&&phase<-c.steer);keys.key('D',c.steer>0&&phase<c.steer);
        keys.key(VK_SPACE,c.brake);r.advance(keys.controls());
        bad=std::max(bad,r.sim.stats().badParticles);awake=std::max(awake,r.sim.stats().awake);
        if(r.ticks==1)require(!std::filesystem::exists(Run::recordFile),"partial trial has no file");
    }
    const int pb=r.trial.ticks;
    log<<"ticks="<<pb<<" gates="<<r.trial.next<<" peakAwake="<<awake<<" stock="<<r.initial.size()<<" bad="<<bad<<std::endl;
    require(r.trial.end==End::Complete&&r.newBest&&r.records.time(r.course,r.vehicle)==pb&&!bad,"actual completion earns best");
    require(std::filesystem::exists(Run::recordFile)&&!r.recordSaveFailed,"actual file saved");
    auto completed=r.trial;r.reset();require(r.records.time(r.course,r.vehicle)==pb,"reset retains best");
    CourseRecords fresh;std::ifstream in(std::filesystem::path(Run::recordFile),std::ios::binary);
    require(readRecords(in,fresh)&&fresh.time(r.course,r.vehicle)==pb,"fresh load restores exact time");in.close();
    r.records={};r.enableRecordFiles();require(r.records.time(r.course,r.vehicle)==pb&&!r.recordBlocked,"production startup reload restores best");
    require(fresh.time(r.course,Vehicle::RidgeBuggy)==0&&fresh.time(r.course,r.vehicle,TrialGoal::Survey)==0&&fresh.time(r.course,r.vehicle,TrialGoal::Race,true)==0,"independent keys");
    require(!fresh.finish(completed),"equal result not ranked");completed.workshop=true;require(!fresh.finish(completed),"workshop remains unranked");
    Bitmap bmp(1280,820);render(bmp,r,false,false);require(bmp.save("records-local-best.bmp"),"native local best HUD");
    {std::ofstream malformed(std::filesystem::path(Run::recordFile),std::ios::trunc);malformed<<"bad record";}
    r.enableRecordFiles();require(r.recordBlocked,"malformed file refused");
    r.saveRecords();std::ifstream malformed(std::filesystem::path(Run::recordFile),std::ios::binary);std::string raw((std::istreambuf_iterator<char>(malformed)),{});
    require(raw=="bad record","malformed file unchanged");render(bmp,r,false,false);require(bmp.save("records-unavailable.bmp"),"failed persistence HUD");log<<"checks="<<count<<std::endl;return 0;
}

int workshopPointerWitness(){
    setFatalQuiet(true);Window w;Bitmap full(1280,820),compact(904,580);
    std::ofstream log("mudlark-workshop-pointer-witness.txt");
    int passed=0;
    auto require=[&](bool q,const char* why){log<<(q?"PASS ":"FAIL ")<<why<<'\n';log.flush();if(!q)throw std::runtime_error(why);++passed;};
    auto equal=[](const auto& a,const auto& b){if(a.size()!=b.size())return false;
        for(size_t i=0;i<a.size();++i)if(a[i].id!=b[i].id||a[i].material!=b[i].material||
          a[i].position.x!=b[i].position.x||a[i].position.y!=b[i].position.y||a[i].position.z!=b[i].position.z)return false;return true;};
    w.enterWorkshop();w.run.selectVehicle(Vehicle::MarshCrawler);const auto base=w.run.initial;const auto recipe=w.run.layout;
    require(w.pickAt(recipe.at(1).x,recipe.at(1).z)&&w.selected==1,"right pick CUT");
    require(w.pickAt(recipe.survey.x,recipe.survey.z)&&w.selected==4,"right pick SURVEY");
    require(w.pickAt(recipe.spawnX,recipe.spawnZ)&&w.selected==8,"right pick START");
    require(!w.pickAt(4.54f,2.14f)&&w.selected==8,"blank right pick leaves selection");
    require(!w.history.canUndo()&&sameWorkshop(recipe,w.run.layout)&&equal(base,w.run.initial),"all right picks preserve native recipe and stock");
    w.pointer=std::array<float,2>{-3.55f,.85f};auto good=w.ghost();
    require(good&&good->valid&&good->changed,"dry START preview valid");
    render(full,w.run,true,false,w.selected,w.displayNote(),w.slotLabel(),good);require(full.save("workshop-pointer-fit.bmp"),"fit native GDI");
    w.pointer=std::array<float,2>{0,.2f};auto bad=w.ghost();
    require(bad&&!bad->valid&&!bad->changed,"wet START preview refused");
    render(compact,w.run,true,false,w.selected,w.displayNote(),w.slotLabel(),bad);require(compact.save("workshop-pointer-refused.bmp"),"refused compact native GDI");
    require(!w.placeAt(0,.2f)&&equal(base,w.run.initial)&&!w.history.canUndo(),"refused click non-mutating");
    require(w.placeAt(-3.55f,.85f)&&w.history.canUndo(),"valid preview agrees with click");
    const auto moved=w.run.initial;const auto placed=w.run.layout;
    require(placed.spawnX==-3.55f&&placed.spawnZ==.85f&&w.run.trial.pos.x==placed.spawnX&&w.run.trial.pos.z==placed.spawnZ&&base.size()==moved.size(),"actual native start moved");
    unsigned movedPads=0;bool otherIntact=true;
    for(size_t i=0;i<base.size();++i){
        const bool same=base[i].position.x==moved[i].position.x&&base[i].position.y==moved[i].position.y&&base[i].position.z==moved[i].position.z;
        if(base[i].id!=moved[i].id||base[i].material!=moved[i].material)otherIntact=false;
        if(base[i].material==tireMaterial){if(!same)++movedPads;}else if(!same)otherIntact=false;
    }
    require(otherIntact&&movedPads==120,"only 120 native tread pads moved; all finite terrain exact");
    w.stepHistory(false);require(equal(base,w.run.initial)&&w.history.canRedo(),"one undo restores exact stock");
    w.pointer=std::array<float,2>{recipe.spawnX,recipe.spawnZ};
    auto unchanged=w.ghost();require(unchanged&&unchanged->valid&&!unchanged->changed,"unchanged preview");
    require(!w.placeAt(recipe.spawnX,recipe.spawnZ)&&w.history.canRedo(),"no-op click preserves redo");
    w.stepHistory(true);require(equal(moved,w.run.initial)&&sameWorkshop(placed,w.run.layout),"one redo restores exact stock");
    w.selected=5;auto patch=w.run.layout.patches[0];patch.material=PatchMaterial::Clay;
    require(w.editPatch(patch),"active patch fixture");
    require(w.pickAt(patch.x,patch.z)&&w.selected==5,"right pick active patch");
    w.selected=0;const auto off=w.run.layout.patches[1];require(!w.pickAt(off.x,off.z),"hidden OFF patch not picked");
    w.run.paused=false;require(!w.pickAt(recipe.at(1).x,recipe.at(1).z)&&!w.ghost()&&!w.placeAt(-3.55f,.85f),"live pointer cannot edit");
    log<<"checks="<<passed<<" base="<<base.size()<<" moved="<<moved.size()<<"\n";return 0;
}
int workshopSlotsWitness(){
    for(unsigned i=0;i<4;++i)if(std::filesystem::exists(Window::routeFiles[i])||std::filesystem::exists(Window::tempFiles[i]))return 4;
    setFatalQuiet(true);Window w;Bitmap bmp(1280,820);std::ofstream log("mudlark-workshop-slots-witness.txt");
    int passed=0;
    auto require=[&](bool q,const char* why){log<<(q?"PASS ":"FAIL ")<<why<<'\n';log.flush();if(!q)throw std::runtime_error(why);++passed;};
    auto equal=[](const auto& a,const auto& b){
        if(a.size()!=b.size())return false;
        for(size_t i=0;i<a.size();++i)if(a[i].id!=b[i].id||a[i].material!=b[i].material||
            std::abs(a[i].position.x-b[i].position.x)+std::abs(a[i].position.y-b[i].position.y)+std::abs(a[i].position.z-b[i].position.z)>1e-6f)return false;
        return true;
    };
    auto bytes=[](const wchar_t* n){std::ifstream in(std::filesystem::path(n),std::ios::binary);return std::string(std::istreambuf_iterator<char>(in),{});};
    w.enterWorkshop();const auto baseline=w.run.layout;const auto base=w.run.initial;
    require(w.routeSlot==0&&!w.slotRecipe&&!w.slotInvalid,"legacy slot1 initially EMPTY");
    w.save();const auto slot1=bytes(Window::routeFiles[0]);
    require(!slot1.empty()&&w.slotRecipe&&sameWorkshop(*w.slotRecipe,baseline)&&!w.history.dirty(),"slot1 saves legacy filename and recipe");
    w.selected=5;
    const TerrainPatch clay{-1.42f,-1.13f,.7f,PatchMaterial::Clay,5,PatchProfile::RiseEast};
    require(w.editPatch(clay),"author distinct finite clay bank");
    const auto clayRecipe=w.run.layout;const auto clayStock=w.run.initial;
    require(!equal(base,clayStock)&&w.slotLabel()==L"SLOT 1 DIFFERENT","actual distinct stock and selected target differs");
    require(w.changeSlot(true)&&w.routeSlot==1&&!w.slotRecipe&&w.slotLabel()==L"SLOT 2 EMPTY"&&equal(clayStock,w.run.initial)&&w.history.canUndo(),"target next preserves world and history");
    w.open();require(w.routeSlot==1&&sameWorkshop(w.run.layout,clayRecipe)&&equal(clayStock,w.run.initial),"missing open leaves world intact");
    w.save();const auto slot2=bytes(Window::routeFiles[1]);
    require(!slot2.empty()&&slot1!=slot2&&bytes(Window::routeFiles[0])==slot1&&w.slotLabel()==L"SLOT 2 SAVED","distinct independent slot2 save");
    require(w.changeSlot(false)&&w.routeSlot==0&&w.slotLabel()==L"SLOT 1 DIFFERENT"&&equal(clayStock,w.run.initial),"return target no silent load");
    w.open();require(equal(base,w.run.initial)&&sameWorkshop(w.run.layout,baseline)&&w.slotLabel()==L"SLOT 1 SAVED","explicit open exact original native stock");
    w.stepHistory(false);require(equal(clayStock,w.run.initial)&&sameWorkshop(w.run.layout,clayRecipe)&&w.history.canRedo()&&w.slotLabel()==L"SLOT 1 DIFFERENT","undo across slot open restores exact prior stock");
    require(w.changeSlot(false)&&w.routeSlot==3&&w.slotLabel()==L"SLOT 4 EMPTY"&&w.history.canRedo(),"previous wraps and preserves redo");
    require(w.changeSlot(true)&&w.routeSlot==0&&w.history.canRedo(),"next wraps and preserves redo");
    w.stepHistory(true);require(equal(base,w.run.initial)&&w.slotLabel()==L"SLOT 1 SAVED","redo restores exact original native stock");
    w.changeSlot(true);w.open();require(equal(clayStock,w.run.initial)&&w.slotLabel()==L"SLOT 2 SAVED"&&sameWorkshop(clayRecipe,w.run.layout),"slot2 reopen regenerates exact clay stock");
    w.changeSlot(true);{std::ofstream invalid(Window::routeFiles[2],std::ios::binary);invalid<<"invalid route";}
    w.open();require(w.slotInvalid&&w.slotLabel()==L"SLOT 3 INVALID"&&equal(clayStock,w.run.initial)&&bytes(Window::routeFiles[2])=="invalid route","invalid open refused and file untouched");
    w.stepHistory(false);require(w.history.canRedo(),"redo available after invalid open");
    const auto before=w.run.initial;const auto routeBefore=w.run.layout;w.open();
    require(w.history.canRedo()&&equal(before,w.run.initial)&&sameWorkshop(routeBefore,w.run.layout),"invalid open preserves redo branch");
    w.run.paused=false;const auto sel=w.routeSlot;require(!w.changeSlot(true)&&w.routeSlot==sel,"live slot switch refused");
    w.save();w.open();require(bytes(Window::routeFiles[2])=="invalid route"&&sameWorkshop(w.run.layout,routeBefore),"live save/open refused");
    w.run.paused=true;w.changeSlot(false);w.open();require(equal(clayStock,w.run.initial)&&w.slotLabel()==L"SLOT 2 SAVED","return from invalid target");
    render(bmp,w.run,true,false,w.selected,w.displayNote(),w.slotLabel());require(bmp.save("workshop-slots-editor.bmp"),"offscreen capture");
    Bitmap compact(904,580);render(compact,w.run,true,false,w.selected,w.displayNote(),w.slotLabel());require(compact.save("workshop-slots-compact.bmp"),"compact offscreen capture");
    require(bytes(Window::routeFiles[0])==slot1&&bytes(Window::routeFiles[1])==slot2,"both durable slot bytes unchanged");
    log<<"checks="<<passed<<" base="<<base.size()<<" clay="<<clayStock.size()<<"\n";return 0;
}
int workshopHistoryWitness(){
    if(std::filesystem::exists(L"mudlark-workshop-v1.txt")||std::filesystem::exists(L"mudlark-workshop-v1.tmp"))return 4;
    setFatalQuiet(true); Window w;Bitmap bmp(1280,820);
    std::ofstream log("mudlark-history-witness.txt");
    auto require=[](bool p,const char* why){if(!p)throw std::runtime_error(why);};
    auto equal=[](const auto& a,const auto& b){
        if(a.size()!=b.size())return false;
        for(size_t i=0;i<a.size();++i)if(a[i].id!=b[i].id||a[i].material!=b[i].material||
            std::abs(a[i].position.x-b[i].position.x)+std::abs(a[i].position.y-b[i].position.y)+std::abs(a[i].position.z-b[i].position.z)>1e-6f)return false;
        return true;
    };
    w.enterWorkshop();auto base=w.run.initial;w.selected=5;
    TerrainPatch clay{-1.42f,-1.13f,.7f,PatchMaterial::Clay,5,PatchProfile::RiseEast};
    require(w.editPatch(clay)&&w.history.dirty(),"first edit");auto changed=w.run.initial;
    w.save();require(!w.history.dirty()&&w.history.canUndo(),"saved recipe");
    w.selected=1;w.edit(2.4f,-.8f,.7f);
    require(w.history.dirty()&&w.history.canUndo(),"second edit");auto moved=w.run.initial;
    require(!equal(changed,moved),"relocated actual stock");
    w.stepHistory(false);require(equal(changed,w.run.initial)&&!w.history.dirty()&&w.history.canRedo(),"undo restored saved stock");
    w.stepHistory(false);require(equal(base,w.run.initial)&&w.history.dirty(),"undo restored baseline");
    w.stepHistory(true);require(equal(changed,w.run.initial)&&!w.history.dirty(),"redo saved stock");
    w.stepHistory(true);require(equal(moved,w.run.initial)&&w.history.dirty(),"redo moved stock");
    w.open();require(equal(changed,w.run.initial)&&!w.history.dirty(),"open saved stock");
    w.stepHistory(false);require(equal(moved,w.run.initial)&&w.history.dirty(),"undo open recovered edited stock");
    w.selected=5;auto invalid=clay;invalid.layers=8;
    require(!w.editPatch(invalid)&&w.history.canRedo()&&equal(moved,w.run.initial),"invalid edit preserves redo and stock");
    clay.shape=PatchProfile::RiseWest;require(w.editPatch(clay)&&!w.history.canRedo(),"branch discards redo");
    w.run.selectVehicle(Vehicle::MarshCrawler);auto crawler=w.run.initial;
    w.stepHistory(false);w.stepHistory(true);require(equal(crawler,w.run.initial),"vehicle profile remains through undo redo");
    w.run.paused=false;w.stepHistory(false);require(equal(crawler,w.run.initial)&&w.history.dirty(),"running history refused");
    w.run.paused=true;
    render(bmp,w.run,true,false,w.selected,w.displayNote());require(bmp.save("history-editor.bmp"),"capture");
    log<<"base "<<base.size()<<" clay "<<changed.size()<<" moved "<<moved.size()<<" crawler "<<crawler.size()
       <<" exact-stock undo/redo/open, redo branch, refused invalid/running, profile preservation passed\n";
    return 0;
}
int workshopBankWitness(){
    // Use the actual editor persistence path, but never replace an existing route.
    if(std::filesystem::exists(L"mudlark-workshop-v1.txt")||std::filesystem::exists(L"mudlark-workshop-v1.tmp"))return 4;
    setFatalQuiet(true); Window w; Bitmap bmp(1280,820);
    std::ofstream log("mudlark-bank-witness.txt");
    auto dist=[](Vec3 a,Vec3 b){return std::hypot(std::hypot(a.x-b.x,a.z-b.z),a.y-b.y);};
    auto require=[](bool p,const char* why){if(!p)throw std::runtime_error(why);};
    w.enterWorkshop();w.selected=5;
    TerrainPatch bank{-1.42f,-1.13f,.70f,PatchMaterial::Clay,5,PatchProfile::RiseEast};
    require(w.editPatch(bank),"edit graded clay bank");
    auto before=w.run.initial;
    auto wrong=bank;wrong.radius=20;
    require(!w.editPatch(wrong)&&w.run.layout.patches[0].radius==bank.radius,"invalid editor edit changed recipe");
    w.save(); require(w.note.find(L"Scenario saved")==0,"editor save");
    auto other=bank;other.shape=PatchProfile::RiseWest;
    require(w.editPatch(other),"editor alternate orientation");
    w.open();require(w.run.layout.patches[0].shape==bank.shape,"editor reopen shape");
    auto checkEqual=[&](const auto& a,const auto& b){
        require(a.size()==b.size(),"stock count");
        for(size_t i=0;i<a.size();++i) require(a[i].id==b[i].id&&a[i].material==b[i].material
            &&dist(a[i].position,b[i].position)<1e-6f,"exact reset mismatch");
    };
    checkEqual(before,w.run.initial);
    render(bmp,w.run,true,false,w.selected,w.note);require(bmp.save("bank-editor.bmp"),"editor capture");
    for(auto vehicle:{Vehicle::SurveyBall,Vehicle::MarshCrawler}){
        auto& r=w.run;r.selectVehicle(vehicle);
        std::vector<ParticleSample> idle,drive,reset,settled;
        float maxWet=0,maxBed=0,maxLip=0;
        auto sample=[&](bool driving){
            r.reset();r.paused=false;
            for(int i=0;i<65;++i)r.advance({0,0,true});
            if(driving)r.sim.snapshot(settled,true);
            for(int i=0;i<150&&r.trial.end==End::Running;++i){
                if(driving&&r.trial.pos.x>-2.2f&&r.trial.pos.x<-.6f){
                    maxWet=std::max(maxWet,r.ground.wetFraction);
                    maxBed=std::max(maxBed,r.ground.surface);
                    maxLip=std::max(maxLip,r.ground.frontRise);
                }
                r.advance(driving?Controls{1,0,false}:Controls{0,0,true});
            }
            r.sim.snapshot(driving?drive:idle,true);
        };
        sample(false);sample(true);
        require(idle.size()==drive.size()&&drive.size()==r.initial.size(),"finite stock");
        size_t changed=0,settledChanged=0,bankGrains=0,pins=0;
        float e=0,we=0;unsigned ec=0,wc=0;
        for(size_t i=0;i<drive.size();++i){
            const auto& a=r.initial[i];const auto& b=drive[i];
            require(a.id==b.id&&a.id==idle[i].id&&a.id==settled[i].id&&a.material==b.material&&
                std::isfinite(b.position.x+b.position.y+b.position.z),"native grain identity");
            if(a.material==1&&bank.covers(a.position.x,a.position.z)){
                ++bankGrains;changed+=dist(b.position,idle[i].position)>.06f;
                settledChanged+=dist(settled[i].position,a.position)>.06f;
                if(a.position.x>bank.x){e+=settled[i].position.y;++ec;}else{we+=settled[i].position.y;++wc;}
            }
            if(a.material>=2&&a.material!=tireMaterial&&dist(a.position,b.position)>1e-5f)++pins;
        }
        log<<"vehicle "<<int(vehicle)<<" particles "<<drive.size()<<" bank "<<bankGrains
           <<" settled displaced "<<settledChanged<<" high/low origin mean heights "<<e/std::max(1u,ec)<<"/"<<we/std::max(1u,wc)
           <<" x "<<r.trial.pos.x<<" sampled wet "<<maxWet<<" bed "<<maxBed<<" lip "<<maxLip
           <<" changed vs matched idle "<<changed<<" moved pins "<<pins<<" bad "<<r.sim.stats().badParticles<<std::endl;
        require(r.trial.pos.x>-2.2f&&maxWet>.4f&&changed>0&&maxLip>.02f&&ec&&wc&&e/ec-we/wc>.015f&&!pins&&!r.sim.stats().badParticles,"native encounter not demonstrated");
        render(bmp,r,false,true,w.selected,w.note);
        require(bmp.save(vehicle==Vehicle::SurveyBall?"bank-ball.bmp":"bank-crawler.bmp"),"drive capture");
        r.reset();r.sim.snapshot(reset,true);checkEqual(r.initial,reset);
        log<<"exact reset passed"<<std::endl;
    }
    return 0;
}

int workshopSurveyWitness(){
    if(std::filesystem::exists(L"mudlark-workshop-v1.txt")||std::filesystem::exists(L"mudlark-workshop-v1.tmp"))return 4;
    setFatalQuiet(true);Window w;Bitmap bmp(1280,820);
    std::ofstream log("mudlark-workshop-survey-witness.txt");
    auto require=[](bool p,const char* why){if(!p)throw std::runtime_error(why);};
    auto distance=[](Vec3 a,Vec3 b){return std::hypot(std::hypot(a.x-b.x,a.z-b.z),a.y-b.y);};
    auto sameStock=[&](const auto& a,const auto& b){
        if(a.size()!=b.size())return false;
        for(size_t i=0;i<a.size();++i)if(a[i].id!=b[i].id||a[i].material!=b[i].material||distance(a[i].position,b[i].position)>1e-6f)return false;
        return true;
    };
    w.enterWorkshop();const auto old=w.run.initial;
    require(w.loadBankSurvey(),"load editable sample");
    const auto authored=w.run.initial;const auto sample=w.run.layout;
    require(sample.valid()&&sample.patches[0].material==PatchMaterial::Clay&&authored.size()!=old.size()&&w.history.dirty(),"native editable sample");
    require(!w.loadBankSurvey(),"no-op sample reload");
    w.save();require(!w.history.dirty()&&w.note.find(L"Scenario saved")==0,"sample explicit save");
    w.selected=4;w.edit(-.16f,.03f,.40f);require(w.history.dirty(),"independent edit");
    w.open();require(sameWorkshop(w.run.layout,sample)&&sameStock(authored,w.run.initial)&&!w.history.dirty(),"exact reopened recipe and stock");
    auto& r=w.run;render(bmp,r,true,false,w.selected,w.displayNote());require(bmp.save("workshop-survey-start.bmp"),"start capture");
    r.paused=false;require(!w.loadBankSurvey(),"running sample switch refused");
    Input keys; evidence::Drive pilot(true);
    pilot.route={sample.points[0],sample.survey,sample.points[1],sample.points[2],sample.points[3]};
    unsigned bad=0,peakAwake=0,bankTicks=0,markerTick=0;float maxBankWet=0,maxBankLip=0;
    for(int i=0;i<1500&&r.trial.end==End::Running;++i){
        const auto c=pilot.input(r.trial);
        float phase=float((i*37)%100)/100.f;
        keys.key('W',c.drive>.1f);keys.key('S',c.drive<-.1f);
        keys.key('A',c.steer<0&&phase<-c.steer);keys.key('D',c.steer>0&&phase<c.steer);
        keys.key(VK_SPACE,c.brake);
        r.advance(keys.controls());
        bad=std::max(bad,r.sim.stats().badParticles);peakAwake=std::max(peakAwake,r.sim.stats().awake);
        if(sample.patches[0].covers(r.trial.pos.x,r.trial.pos.z)){++bankTicks;maxBankWet=std::max(maxBankWet,r.ground.wetFraction);maxBankLip=std::max(maxBankLip,r.ground.frontRise);}
        if(r.trial.surveyed&&!markerTick){markerTick=r.ticks;render(bmp,r,false,true);require(bmp.save("workshop-survey-bank.bmp"),"bank capture");}
        if(i%100==0)log<<"step "<<r.ticks<<" gates "<<r.trial.next<<" survey "<<r.trial.surveyed<<" x/z "<<r.trial.pos.x<<"/"<<r.trial.pos.z<<" target "<<pilot.target<<" heading "<<r.trial.heading<<std::endl;
    }
    const unsigned duration=r.ticks;
    bool complete=r.trial.end==End::Complete&&r.trial.next==4&&r.trial.surveyed&&markerTick>unsigned(r.trial.splits[0])&&markerTick<unsigned(r.trial.splits[1]);
    bool unscored=!r.newBest&&r.records.time(Course::Overburden,r.vehicle)==0;
    log<<"finish "<<int(r.trial.end)<<" gates "<<r.trial.next<<" survey_tick "<<markerTick<<" splits ";for(int t:r.trial.splits)log<<t<<",";
    log<<" duration "<<duration<<" stock "<<authored.size()<<" bank_ticks "<<bankTicks<<" bank_wet "<<maxBankWet<<" bank_lip "<<maxBankLip<<" peak_awake "<<peakAwake<<" bad "<<bad<<" unscored "<<unscored<<std::endl;
    render(bmp,r,true,false);require(bmp.save("workshop-survey-finish.bmp"),"finish capture");
    std::vector<ParticleSample> driven,idle,reset;r.sim.snapshot(driven,true);
    r.reset();r.paused=false;
    for(unsigned i=0;i<duration;++i)r.advance({0,0,true});
    r.sim.snapshot(idle,true);
    require(driven.size()==idle.size()&&driven.size()==authored.size(),"finite stock count");
    unsigned clay=0,changed=0,pins=0;bool identities=true;
    for(size_t i=0;i<authored.size();++i){
        auto a=authored[i],b=driven[i],c=idle[i];identities=identities&&a.id==b.id&&a.id==c.id&&a.material==b.material&&a.material==c.material&&std::isfinite(b.position.x+b.position.y+b.position.z);
        if(a.material==1&&sample.patches[0].covers(a.position.x,a.position.z)){++clay;changed+=distance(b.position,c.position)>.06f;}
        if(a.material>=2&&distance(a.position,b.position)>1e-5f)++pins;
    }
    bool stationary=r.trial.next==0&&!r.trial.surveyed&&r.ticks==duration;
    bad=std::max(bad,r.sim.stats().badParticles);
    r.reset();r.sim.snapshot(reset,true);bool resetOK=sameStock(authored,reset)&&sameWorkshop(r.layout,sample)&&r.paused&&r.trial.next==0&&!r.trial.surveyed;
    log<<"matched_idle "<<stationary<<" clay_stock "<<clay<<" changed_gt6cm "<<changed<<" moved_pins "<<pins<<" identities "<<identities<<" exact_reset "<<resetOK<<" bad "<<bad<<std::endl;
    return complete&&unscored&&bankTicks>0&&maxBankWet>.4f&&maxBankLip>.02f&&clay>0&&changed>0&&!pins&&identities&&stationary&&resetOK&&!bad?0:89;
}

int benchWitness(){
    setFatalQuiet(true);Run r;Bitmap bmp(1280,820);std::ofstream log("mudlark-bench-witness.txt");
    struct Result{int gates=0;unsigned moved=0,bad=0,total=0,awake=0;float height=0,after=0,x=0,z=0,gateSurface=0;};
    auto run=[&](const char* name,bool held,bool bypass){
        r.select(Course::BenchCollapse,held);r.paused=false;Result v;v.total=unsigned(r.initial.size());
        for(int i=0;i<65;++i){r.advance({0,0,true});v.awake=std::max(v.awake,r.sim.stats().awake);}
        std::vector<ParticleSample> settled;r.sim.snapshot(settled,true);
        if(settled.size()!=r.initial.size())throw std::runtime_error("stock missing");
        for(size_t i=0;i<settled.size();++i){
            auto a=r.initial[i],b=settled[i];
            if(a.material!=0)continue;
            v.height=std::max(v.height,a.position.y);v.after=std::max(v.after,b.position.y);
            v.moved+=std::abs(a.position.y-b.position.y)>.08f;v.bad+=a.id!=b.id||!std::isfinite(b.position.y);
        }
        auto turn=[&](float target){
            for(int i=0;i<180;++i){
                float e=std::remainder(target-r.trial.heading,6.2831853f);if(std::abs(e)<.03f)break;
                r.advance({0,std::clamp(e*2.f,-1.f,1.f),false});
            }
        };
        if(bypass){turn(1.44f);for(int i=0;i<115&&r.trial.pos.z<-.27f;++i)r.advance({.7f,0,false});
            for(int i=0;i<20;++i)r.advance({0,0,true});turn(0);}
        for(int i=0;i<160&&r.trial.end==End::Running&&r.trial.pos.x<-.65f;++i){
            r.advance({.65f,0,false});
            if(within(r.trial.pos,benchGates[0]))v.gateSurface=std::max(v.gateSurface,r.ground.surface);
        }
        v.gates=r.trial.next;v.x=r.trial.pos.x;v.z=r.trial.pos.z;v.bad+=r.sim.stats().badParticles;
        render(bmp,r,false,true);bmp.save(std::string("bench-")+name+".bmp");
        log<<name<<" height="<<v.height<<"->"<<v.after<<" moved="<<v.moved<<" gateSurface="<<v.gateSurface<<" gates="<<v.gates<<" x,z="<<v.x<<","<<v.z<<" total="<<v.total<<" awake="<<v.awake<<" bad="<<v.bad<<std::endl;
        return v;
    };
    auto direct=run("collapsed",false,false),control=run("held",true,false),alternate=run("shoulder",false,true);
    return direct.moved>100&&direct.height>direct.after+.09f&&direct.gates==0&&control.gates>=1&&alternate.gates>=1&&!direct.bad&&!control.bad&&!alternate.bad?0:84;
}
int benchRecoveryWitness(){
    setFatalQuiet(true);Run r;Bitmap bmp(1280,820);std::ofstream log("mudlark-bench-recovery-witness.txt");
    auto capture=[&](const char* path){render(bmp,r,false,true);bmp.save(path);};
    auto drive=[&](float throttle,float untilX,int limit){
        for(int i=0;i<limit&&r.trial.end==End::Running&&(throttle>0?r.trial.pos.x<untilX:r.trial.pos.x>untilX);++i)
            r.advance({throttle,0,false});
    };
    auto stop=[&](){for(int i=0;i<25&&r.trial.end==End::Running;++i)r.advance({0,0,true});};
    auto turn=[&](float angle){for(int i=0;i<210&&r.trial.end==End::Running;++i){float err=std::remainder(angle-r.trial.heading,6.2831853f);if(std::abs(err)<.025f)break;r.advance({0,std::clamp(err*2.f,-1.f,1.f),false});}};
    auto shoulder=[&](){
        turn(1.44f);for(int i=0;i<115&&r.trial.end==End::Running&&r.trial.pos.z<-.27f;++i)r.advance({.7f,0,false});
        stop();turn(0);drive(.65f,-.65f,200);
    };
    auto finish=[&](){
        evidence::Drive pilot(false);
        pilot.route={benchGates[1],benchGates[2],benchGates[3]};
        Input keys;
        for(int i=0;i<2000&&r.trial.end==End::Running;++i){
            auto c=pilot.input(r.trial);float phase=float((i*37)%100)/100.f;
            keys.key('W',c.drive>.1f);keys.key('S',c.drive<-.1f);
            keys.key('A',c.steer<0&&phase<-c.steer);keys.key('D',c.steer>0&&phase<c.steer);keys.key(VK_SPACE,c.brake);
            r.advance(keys.controls());
        }
        capture("bench-recovered-finish.bmp");
        log<<"finish="<<int(r.trial.end)<<" gates="<<r.trial.next<<" ticks="<<r.trial.ticks<<" pos="<<r.trial.pos.x<<","<<r.trial.pos.z<<" splits=";
        for(auto split:r.trial.splits)log<<split<<",";
        log<<" bad="<<r.sim.stats().badParticles<<std::endl;
        return r.trial.end==End::Complete&&r.trial.next==4&&!r.sim.stats().badParticles;
    };
    r.select(Course::BenchCollapse);r.paused=false;
    bool premature=!r.retry();
    for(int i=0;i<65;++i)r.advance({0,0,true});
    drive(.65f,-.65f,180);stop();
    const float missedX=r.trial.pos.x;
    bool missed=r.trial.next==0&&r.trial.end==End::Running&&missedX>-.8f;
    capture("bench-recovery-missed.bmp");
    drive(-.75f,-3.70f,280);stop();
    const float reverseX=r.trial.pos.x;
    shoulder();const int cleared=r.trial.next;
    capture("bench-recovery-shoulder.bmp");
    log<<"missed="<<missed<<" x="<<missedX<<" backed_to="<<reverseX<<" shoulder_gates="<<cleared<<" shoulder_position="<<r.trial.pos.x<<","<<r.trial.pos.z<<std::endl;
    bool complete=finish();
    // Actual driven boundary failure; retry stages the original start without resetting the collapsed native stock.
    r.reset();r.paused=false;
    for(int i=0;i<65;++i)r.advance({0,0,true});
    drive(.8f,4.6f,500);
    bool boundary=r.trial.end==End::Boundary;
    std::vector<ParticleSample> prior,retained,after;
    r.sim.snapshot(prior,true);
    bool retry=r.retry();r.sim.snapshot(retained,true);
    size_t mismatches=0,disturbed=0;
    if(prior.size()!=retained.size()||prior.size()!=r.initial.size())throw std::runtime_error("retry stock mismatch");
    for(size_t i=0;i<prior.size();++i){
        const auto &a=prior[i],&b=retained[i],&c=r.initial[i];
        mismatches+=a.id!=b.id||a.material!=b.material||a.position.x!=b.position.x||a.position.y!=b.position.y||a.position.z!=b.position.z;
        if(c.material==0)disturbed+=std::abs(a.position.y-c.position.y)>.08f;
    }
    bool staged=retry&&r.paused&&r.trial.next==0&&r.ticks==0&&r.retries==1&&r.trial.end==End::Running;
    capture("bench-recovery-retry.bmp");
    r.paused=false;shoulder();bool again=finish();
    r.reset();r.sim.snapshot(after,true);size_t resetMismatch=0;
    for(size_t i=0;i<after.size();++i){const auto a=after[i].position,b=r.initial[i].position;resetMismatch+=after[i].id!=r.initial[i].id||std::hypot(a.x-b.x,a.z-b.z)+std::abs(a.y-b.y)>1e-6f;}
    log<<"premature_refused="<<premature<<" boundary="<<boundary<<" retry="<<staged<<" retained_differences="<<mismatches<<" displaced_deck="<<disturbed<<" reset_mismatch="<<resetMismatch<<" stock="<<prior.size()<<std::endl;
    return premature&&missed&&reverseX<missedX-2.f&&cleared>=1&&complete&&boundary&&staged&&!mismatches&&disturbed>100&&again&&!resetMismatch?0:86;
}
int spillWitness(){
    setFatalQuiet(true);Run r;Bitmap bmp(1280,820);std::ofstream log("mudlark-spill-witness.txt");
    struct Result {float x=0,z=0,load=0,retreat=0;float beforeHeight=0,afterHeight=0;unsigned bad=0,stockMoved=0,settleMoved=0,peakGates=0,loaded=0,total=0,awake=0,resetMismatch=0;};
    auto run=[&](const char* name,bool influence,bool alternate){
        r.selectVehicle(Vehicle::MarshCrawler);r.select(Course::SpillApron);r.clearanceInfluence=influence;
        Result v;v.total=unsigned(r.initial.size());r.paused=false;
        render(bmp,r,true,false);if(influence&&!alternate)bmp.save("spill-start.bmp");
        for(int i=0;i<65;++i){r.advance({0,0,true});v.awake=std::max(v.awake,r.sim.stats().awake);}
        std::vector<ParticleSample> settled;r.sim.snapshot(settled,true);
        const size_t first=overburden().pos.size(),last=spillApron().pos.size();
        if(settled.size()!=r.initial.size())throw std::runtime_error("lost stock");
        for(size_t i=first;i<last;++i){
            auto a=r.initial[i].position,b=settled[i].position;
            v.beforeHeight=std::max(v.beforeHeight,a.y);v.afterHeight=std::max(v.afterHeight,b.y);
            float d=std::hypot(a.x-b.x,a.z-b.z)+std::abs(a.y-b.y);
            v.settleMoved+=d>.08f;
        }
        if(influence&&!alternate){render(bmp,r,false,true);bmp.save("spill-settled.bmp");}
        if(alternate){
            // A simple witness driver uses ordinary controls, based on visible pose.
            auto turn=[&](float target){
                for(int i=0;i<120&&r.trial.end==End::Running;++i){
                    float error=std::remainder(target-r.trial.heading,6.2831853f);
                    if(std::abs(error)<.045f)break;
                    r.advance({0,std::clamp(error*2.f,-1.f,1.f),false});
                }
                for(int i=0;i<12;++i)r.advance({0,0,true});
            };
            turn(1.40f);
            for(int i=0;i<100&&r.trial.pos.z<-.06f&&r.trial.end==End::Running;++i)r.advance({.7f,0,false});
            for(int i=0;i<18;++i)r.advance({0,0,true});
            log<<"bypass shoulder "<<r.trial.pos.x<<","<<r.trial.pos.z<<" heading="<<r.trial.heading<<" end="<<int(r.trial.end)<<"\n";
            turn(-.12f);
            log<<"bypass turn "<<r.trial.pos.x<<","<<r.trial.pos.z<<" heading="<<r.trial.heading<<" end="<<int(r.trial.end)<<"\n";
        }
        for(int i=0;i<115&&r.trial.end==End::Running;++i){
            r.advance({1,0,false});v.load=std::max(v.load,r.ground.frontObstruction);v.loaded+=r.ground.frontObstruction>.55f;v.awake=std::max(v.awake,r.sim.stats().awake);
        }
        v.x=r.trial.pos.x;v.z=r.trial.pos.z;v.peakGates=r.trial.next;
        std::vector<ParticleSample> snap;r.sim.snapshot(snap,true);
        if(snap.size()!=r.initial.size())throw std::runtime_error("lost stock");
        for(size_t i=0;i<snap.size();++i){
            const auto& a=settled[i];const auto& b=snap[i];
            if(a.id!=b.id)++v.bad;
            float d=std::hypot(a.position.x-b.position.x,a.position.z-b.position.z)+std::abs(a.position.y-b.position.y);
            if(!std::isfinite(d)||b.id!=r.initial[i].id)++v.bad;
            if(i>=first&&i<last)v.stockMoved+=d>.08f;
        }
        render(bmp,r,false,true);bmp.save(std::string("spill-")+name+".bmp");
        for(int i=0;i<20;++i)r.advance({0,0,true});
        float from=r.trial.pos.x;r.lowRange=true;
        for(int i=0;i<45;++i)r.advance({-1,0,false});
        v.retreat=from-r.trial.pos.x;v.bad+=r.sim.stats().badParticles;
        r.reset();std::vector<ParticleSample> reset;r.sim.snapshot(reset,true);
        if(reset.size()!=r.initial.size())throw std::runtime_error("reset stock");
        for(size_t i=0;i<reset.size();++i){
            auto a=r.initial[i].position,b=reset[i].position;
            v.resetMismatch+=reset[i].id!=r.initial[i].id||std::hypot(a.x-b.x,a.z-b.z)+std::abs(a.y-b.y)>1e-6f;
        }
        log<<name<<" x="<<v.x<<" z="<<v.z<<" loaded="<<v.loaded<<" load="<<v.load<<" gates="<<v.peakGates
           <<" stockMoved="<<v.stockMoved<<" settleMoved="<<v.settleMoved<<" height="<<v.beforeHeight<<"->"<<v.afterHeight<<" awake="<<v.awake<<" retreat="<<v.retreat<<" bad="<<v.bad<<" resetMismatch="<<v.resetMismatch<<" particles="<<v.total<<"\n";
        return v;
    };
    auto direct=run("direct",true,false),control=run("control",false,false),alternate=run("bypass",true,true);
    return direct.load>.5f&&direct.loaded>10&&control.x>direct.x+.25f&&direct.retreat>.2f&&
        alternate.x>direct.x+.4f&&alternate.peakGates>=1&&control.stockMoved>0&&
        direct.settleMoved>100&&direct.beforeHeight>direct.afterHeight+.02f&&
        !direct.resetMismatch&&!control.resetMismatch&&!alternate.resetMismatch&&
        !direct.bad&&!control.bad&&!alternate.bad?0:83;
}
int crawlerCourseWitness(){
    setFatalQuiet(true);Run r;Bitmap bmp(1280,820);std::ofstream log("mudlark-crawler-course-witness.txt");
    auto capture=[&](const char* name){render(bmp,r,false,false);if(!bmp.save(name))throw std::runtime_error("capture");};
    r.selectVehicle(Vehicle::MarshCrawler);r.select(Course::SpillApron);
    Input keys;
    r.paused=false;
    unsigned peakAwake=0,bad=0;float maxLoad=0;
    auto tick=[&](float throttle,float steer,bool brake,int n){
        for(int i=0;i<n&&r.trial.end==End::Running;++i){
            float phase=float((r.ticks*37)%100)/100.f;
            keys.key('W',throttle>0&&phase<std::abs(throttle));
            keys.key('S',throttle<0&&phase<std::abs(throttle));
            keys.key('A',steer<0&&phase<std::abs(steer));keys.key('D',steer>0&&phase<std::abs(steer));
            keys.key(VK_SPACE,brake);r.advance(keys.controls());
            peakAwake=std::max(peakAwake,r.sim.stats().awake);bad=std::max(bad,r.sim.stats().badParticles);
            maxLoad=std::max(maxLoad,r.ground.frontObstruction);
        }
    };
    auto pose=[&](const char* label){log<<label<<" tick="<<r.ticks<<" gates="<<r.trial.next<<" end="<<int(r.trial.end)<<" pos="<<r.trial.pos.x<<","<<r.trial.pos.z<<" heading="<<r.trial.heading<<" speed="<<r.trial.velocity<<std::endl;};
    auto turn=[&](float angle){for(int i=0;i<300&&r.trial.end==End::Running;++i){float e=std::remainder(angle-r.trial.heading,6.2831853f);if(std::abs(e)<.04f)break;tick(0,std::clamp(e*2.f,-1.f,1.f),false,1);}tick(0,0,true,15);};
    bool noRecord=r.records.time(r.course,r.vehicle)==0;
    tick(0,0,true,65);tick(1,0,false,115);tick(0,0,true,20);
    const float missedX=r.trial.pos.x;bool blocked=r.trial.next==0&&maxLoad>.5f&&r.trial.end==End::Running;
    pose("blocked");capture("crawler-course-blocked.bmp");
    r.lowRange=true;for(int i=0;i<70&&r.trial.end==End::Running&&r.trial.pos.x>-4.02f;++i)tick(-1,0,false,1);tick(0,0,true,20);
    const float reverse=r.trial.pos.x;pose("reverse");capture("crawler-course-reverse.bmp");
    r.lowRange=false;turn(1.40f);
    for(int i=0;i<160&&r.trial.end==End::Running&&r.trial.pos.z<-.06f;++i)tick(.7f,0,false,1);
    tick(0,0,true,18);turn(-.12f);pose("shoulder");
    for(int i=0;i<180&&r.trial.end==End::Running&&r.trial.next==0;++i)tick(1,0,false,1);
    pose("first gate");capture("crawler-course-shoulder.bmp");
    // Offscreen witness only, ordinary W/A/D/Space decisions. Remaining
    // gates are selected by the unchanged live trial and actual pose.
    for(int i=0;i<2200&&r.trial.end==End::Running;++i){
        const auto g=courseGates(r.course)[r.trial.next];
        float error=std::remainder(std::atan2(g.z-r.trial.pos.z,g.x-r.trial.pos.x)-r.trial.heading,6.2831853f);
        float steer=std::clamp(error*2.f,-1.f,1.f);
        tick(std::abs(error)>.36f?0.f:.8f,steer,false,1);
        if(i%200==0)pose("course");
    }
    pose("finish");capture("crawler-course-finish.bmp");
    const int completed=r.trial.ticks,pb=r.records.time(r.course,r.vehicle);
    bool result=r.trial.end==End::Complete&&r.trial.next==4&&pb==completed&&r.newBest;
    log<<"splits=";for(int t:r.trial.splits)log<<t<<",";
    log<<" best="<<pb<<" maxLoad="<<maxLoad<<" reverse="<<missedX-reverse<<" stock="<<r.initial.size()<<" peakAwake="<<peakAwake<<" bad="<<bad<<std::endl;
    r.reset();std::vector<ParticleSample> after;r.sim.snapshot(after,true);
    size_t mismatch=0;if(after.size()!=r.initial.size())throw std::runtime_error("reset stock");
    for(size_t i=0;i<after.size();++i){auto a=after[i],b=r.initial[i];mismatch+=a.id!=b.id||a.material!=b.material||std::hypot(a.position.x-b.position.x,a.position.z-b.position.z)+std::abs(a.position.y-b.position.y)>1e-6f;}
    bool retained=r.records.time(r.course,r.vehicle)==pb&&!r.newBest;
    r.selectVehicle(Vehicle::RidgeBuggy);bool isolated=!r.records.time(r.course,r.vehicle);
    r.selectVehicle(Vehicle::MarshCrawler);retained=retained&&r.records.time(r.course,r.vehicle)==pb;
    log<<"retained="<<retained<<" profileIsolated="<<isolated<<" freshMismatch="<<mismatch<<std::endl;
    return noRecord&&blocked&&reverse<missedX-.30f&&result&&!bad&&!mismatch&&retained&&isolated?0:87;
}

int recoveryWitness(){
    setFatalQuiet(true);Run r;Bitmap bmp(1280,820);std::ofstream log("mudlark-recovery-witness.txt");
    struct Result { float prep=0,advance=0,highest=0,retreat=0; unsigned bad=0,total=0,firstGate=0; };
    auto run=[&](Vehicle vehicle,bool spin){
        r.selectVehicle(vehicle);r.select(Course::RutAscent);
        r.paused=false;r.scrubSpin=spin;Result v;v.total=unsigned(r.initial.size());
        render(bmp,r,true,false);if(spin)bmp.save("recovery-start.bmp");
        for(int i=0;i<100&&r.trial.end==End::Running;++i)r.advance({1,0,false,false,vehicle==Vehicle::MarshCrawler});
        v.prep=r.trial.pos.x-start.x;
        float from=r.trial.pos.x;r.lowRange=true;
        for(int i=0;i<150&&r.trial.end==End::Running;++i){
            r.advance({1,0,false});
            v.highest=std::max(v.highest,r.ground.surface);
        }
        v.advance=r.trial.pos.x-from;v.firstGate=r.trial.next?r.trial.splits[0]:0;
        render(bmp,r,false,true);bmp.save(vehicle==Vehicle::RidgeBuggy?"recovery-buggy.bmp":spin?"recovery-scrub.bmp":"recovery-control.bmp");
        for(int i=0;i<30;++i)r.advance({0,0,true});
        from=r.trial.pos.x;
        for(int i=0;i<55&&r.trial.end==End::Running;++i)r.advance({-1,0,false});
        v.retreat=from-r.trial.pos.x;v.bad=r.sim.stats().badParticles;
        log<<profile(vehicle).name<<" spin "<<spin<<" prep "<<v.prep<<" forward "<<v.advance<<" first_gate_from_start "<<v.firstGate<<" post_prep_peak_surface "<<v.highest<<" reverse "<<v.retreat<<" particles "<<v.total<<" bad "<<v.bad<<std::endl;
        return v;
    };
    auto control=run(Vehicle::MarshCrawler,false),scrub=run(Vehicle::MarshCrawler,true),buggy=run(Vehicle::RidgeBuggy,false);
    return !control.bad&&!scrub.bad&&!buggy.bad&&control.firstGate&&scrub.firstGate&&buggy.firstGate&&
        std::abs(control.prep-scrub.prep)<.015f&&control.highest>scrub.highest+.005f&&
        std::abs(control.advance-scrub.advance)<.10f&&buggy.firstGate<scrub.firstGate&&scrub.retreat>.15f?0:82;
}
int sideLoadWitness(){
    setFatalQuiet(true);Run r;Bitmap bmp(1280,820);std::ofstream log("mudlark-side-witness.txt");
    struct Result{float heading=0,dx=0,peakSplit=0,sideDiff=0,speed=0,returnDist=0;unsigned bad=0,total=0,awake=0,loaded=0;};
    auto run=[&](bool mirror,bool low,bool influence,bool dry){
        r.vehicle=Vehicle::MarshCrawler;r.course=Course::Overburden;r.scene=overburden();
        // Native asymmetric lane fixture at the normal start, with equal geometric
        // stock in mirrored and dry controls. Material only changes one strip.
        for(size_t i=0;i<r.scene.pos.size();++i){
            auto q=r.scene.pos[i];float z=q.z-start.z;
            if((r.scene.phase[i]&255u)==0&&q.x<-.8f&&std::abs(z)<.80f){
                bool soft=mirror?z>0:z<0;
                if(!dry&&soft)r.scene.phase[i]=(r.scene.phase[i]&~255u)|1u;
            }
        }
        addVehicle(r.scene,r.vehicle,r.course);r.sim.load(r.scene,true);r.sim.snapshot(r.initial,true);r.reset();
        r.paused=false;r.lowRange=low;r.sideInfluence=influence;
        Result v;v.total=unsigned(r.initial.size());
        for(int i=0;i<65&&r.trial.end==End::Running;++i){
            r.advance({1,0,false});float d=r.ground.leftWet-r.ground.rightWet;
            if(std::abs(d)>std::abs(v.peakSplit))v.peakSplit=d;
            v.sideDiff=std::max(v.sideDiff,std::abs(r.trial.leftTrack-r.trial.rightTrack));v.loaded+=std::abs(d)>.35f;
            v.awake=std::max(v.awake,r.sim.stats().awake);
        }
        v.heading=r.trial.heading;v.dx=r.trial.pos.x-start.x;v.speed=r.trial.velocity;
        if(!dry&&influence){render(bmp,r,false,true);bmp.save(mirror?"side-mirror.bmp":low?"side-low.bmp":"side-high.bmp");}
        // Ordinary brake and reverse in low range to recover distance from the pocket.
        for(int i=0;i<45&&r.trial.end==End::Running;++i)r.advance({0,0,true});
        float from=r.trial.pos.x;r.lowRange=true;
        for(int i=0;i<50&&r.trial.end==End::Running;++i)r.advance({-1,0,false});
        v.returnDist=from-r.trial.pos.x;v.bad=r.sim.stats().badParticles;
        log<<"arm "<<mirror<<low<<influence<<dry<<" yaw "<<v.heading<<" dx "<<v.dx<<" speed "<<v.speed<<" wet_split "<<v.peakSplit<<" side_speed_diff "<<v.sideDiff<<" loaded_ticks "<<v.loaded<<" recovered "<<v.returnDist<<" particles "<<v.total<<" awake "<<v.awake<<" bad "<<v.bad<<std::endl;
        return v;
    };
    auto high=run(false,false,true,false),low=run(false,true,true,false),mirror=run(true,false,true,false),off=run(false,false,false,false),dry=run(false,false,true,true);
    return high.peakSplit>.5f&&mirror.peakSplit<-.5f&&high.heading<-.08f&&mirror.heading>.08f&&std::abs(low.heading)<std::abs(high.heading)&&std::abs(off.heading)<.01f&&std::abs(dry.heading)<.05f&&high.returnDist>.25f&&!high.bad&&!low.bad&&!mirror.bad&&!off.bad&&!dry.bad?0:78;
}
int crawlerWitness(){
    setFatalQuiet(true);Run r;Bitmap bmp(1280,820);std::ofstream log("mudlark-crawler-witness.txt");
    r.select(Course::Terrace);r.selectVehicle(Vehicle::MarshCrawler);const auto stock=r.initial.size()-trackPadCount*grainsPerPad;
    bool fresh=r.params.gripCount==8&&!r.params.ball&&r.paused;
    r.paused=false;for(int i=0;i<50;++i)r.advance({0,1,false});
    float pivot=r.trial.heading,drift=std::hypot(r.trial.pos.x-start.x,r.trial.pos.z-start.z),left=r.trial.leftTrack,right=r.trial.rightTrack;
    render(bmp,r,false,true);bmp.save("crawler-pivot.bmp");
    for(int i=0;i<60;++i)r.advance({0,-1,false});
    for(int i=0;i<30;++i)r.advance({0,0,true});
    float wet=0;for(int i=0;i<120&&r.trial.end==End::Running;++i){r.advance({1,0,false});wet=std::max(wet,r.ground.wetFraction);}
    render(bmp,r,false,true);bmp.save("crawler-drive.bmp");
    std::vector<ParticleSample> moved,idle,reset;r.sim.snapshot(moved,true);
    float distance=std::hypot(r.trial.pos.x-start.x,r.trial.pos.z-start.z),v=r.trial.velocity;
    unsigned bad=r.sim.stats().badParticles,elapsed=r.ticks;
    float poseError=0;for(int i=0;i<8;++i){Vec3 avg{};for(int j=0;j<grainsPerPad;++j){auto q=moved[stock+i*grainsPerPad+j].position;avg.x+=q.x;avg.y+=q.y;avg.z+=q.z;}
        auto q=trackPose(r.trial,i).center;poseError=std::max(poseError,std::hypot(avg.x/grainsPerPad-q.x,avg.z/grainsPerPad-q.z)+std::abs(avg.y/grainsPerPad-q.y));}
    r.reset();r.paused=false;for(unsigned i=0;i<elapsed;++i)r.advance({});r.sim.snapshot(idle,true);
    unsigned displaced=0,pins=0;for(size_t i=0;i<stock;++i){auto a=moved[i].position,b=idle[i].position;float d=std::hypot(a.x-b.x,a.z-b.z)+std::abs(a.y-b.y);displaced+=moved[i].material<=1&&d>.08f;pins+=moved[i].material>=2&&d>1e-5f;}
    r.reset();r.sim.snapshot(reset,true);unsigned mismatch=0;for(size_t i=0;i<reset.size();++i){auto a=reset[i].position,b=r.initial[i].position;mismatch+=std::hypot(a.x-b.x,a.z-b.z)+std::abs(a.y-b.y)>1e-6f;}
    r.selectVehicle(Vehicle::RidgeBuggy);r.paused=false;for(int i=0;i<50;++i)r.advance({0,1,false});float buggyPivot=r.trial.heading;
    r.selectVehicle(Vehicle::SurveyBall);bool legacy=r.params.ball&&r.params.gripCount==0;
    log<<"fresh="<<fresh<<" particles="<<moved.size()<<" pivot="<<pivot<<" drift="<<drift<<" opposing="<<left<<","<<right<<" buggy_pivot="<<buggyPivot<<" distance="<<distance<<" speed="<<v<<" wet="<<wet<<" displaced="<<displaced<<" pins="<<pins<<" bad="<<bad<<" pose_error="<<poseError<<" reset_mismatch="<<mismatch<<" legacy="<<legacy<<" ticks="<<elapsed<<std::endl;
    return fresh&&pivot>.5f&&drift<.01f&&left>.2f&&right<-.2f&&std::abs(buggyPivot)<.01f&&distance>1&&displaced>50&&!pins&&!bad&&poseError<.003f&&!mismatch&&legacy?0:77;
}
int rearBrakeWitness(){
    setFatalQuiet(true);Run r;Bitmap bmp(1280,820);std::ofstream log("mudlark-rear-brake-witness.txt");
    struct Result { float yaw=0,speed=0,initialSpeed=0,phaseError=0,gripError=0,frontDelta=0,rearDelta=0; unsigned active=0,supported=0,bad=0,stockMoved=0,pinsMoved=0; bool release=false,reset=false; };
    auto arm=[&](bool brake,bool low,const char* name){
        r.select(Course::Overburden);r.selectVehicle(Vehicle::RidgeBuggy);r.paused=false;
        Input keys;keys.key('W',true);
        for(int i=0;i<40;++i)r.advance(keys.controls());
        const auto initial=r.trial;const auto stock=r.initial.size()-216;
        const auto before=r.sim.stats().badParticles;std::vector<ParticleSample> a,b;
        r.sim.snapshot(a,true);r.lowRange=low;
        keys.key('D',true);keys.key('H',brake);Result result;result.initialSpeed=initial.velocity;
        for(int i=0;i<12;++i){r.advance(keys.controls());result.active+=r.trial.handbrakeActive;
            result.supported+=r.ground.rearTreadSample&&r.ground.rearTreadContact>=.5f&&r.ground.samples>=8&&r.ground.support>=.5f&&r.ground.wetFraction<.80f;}
        result.yaw=std::remainder(r.trial.heading-initial.heading,6.2831853f);result.speed=r.trial.velocity;
        result.frontDelta=std::abs(std::remainder(r.trial.wheelTurn-initial.wheelTurn,6.2831853f));
        result.rearDelta=std::abs(std::remainder(r.trial.rearWheelTurn-initial.rearWheelTurn,6.2831853f));
        r.sim.snapshot(b,true);result.bad=before+r.sim.stats().badParticles;
        for(int i=0;i<4;++i){const auto q=tirePose(r.trial,i);const auto& sample=b[stock+i*54+18];
            if(sample.material!=tireMaterial||sample.id!=a[stock+i*54+18].id)throw std::runtime_error("rear tread identity changed");
            const float h=r.trial.heading+(i<2?r.trial.steerAngle:0.f);
            const float x=(sample.position.x-q.center.x)*std::cos(h)+(sample.position.z-q.center.z)*std::sin(h);
            const float y=sample.position.y-q.center.y;
            const float phase=i<2?r.trial.wheelTurn:r.trial.rearWheelTurn;
            result.phaseError=std::max(result.phaseError,std::abs(std::remainder(std::atan2(y,x)+phase,6.2831853f)));
            const float ring=profile(r.vehicle).wheelRadius-tireGrain;
            result.gripError=std::max(result.gripError,std::abs(std::hypot(x,y)-ring));}
        for(size_t i=0;i<stock;++i){if(a[i].id!=b[i].id)throw std::runtime_error("stock identity changed");
            const auto x=a[i].position,y=b[i].position;const float d=std::hypot(x.x-y.x,x.z-y.z)+std::abs(x.y-y.y);
            if(b[i].material<=1&&d>.03f)++result.stockMoved;else if(b[i].material>=2&&d>1e-5f)++result.pinsMoved;}
        render(bmp,r,false,true);if(!bmp.save(std::string(name)+".bmp"))throw std::runtime_error("rear brake capture");
        keys.key('H',false);keys.key('D',false);float phase=r.trial.rearWheelTurn;
        for(int i=0;i<4;++i)r.advance(keys.controls());
        result.release=!r.trial.handbrakeActive&&r.trial.rearWheelTurn!=phase;
        r.reset();r.sim.snapshot(b,true);result.reset=b.size()==r.initial.size()&&r.trial.rearWheelTurn==0&&r.trial.wheelTurn==0&&!r.trial.handbrakeActive&&!r.ticks&&r.paused;
        for(size_t i=0;i<b.size()&&result.reset;++i){const auto x=b[i].position,y=r.initial[i].position;result.reset=b[i].id==r.initial[i].id&&std::hypot(x.x-y.x,x.z-y.z)+std::abs(x.y-y.y)<1e-6f;}
        log<<name<<" initialSpeed="<<result.initialSpeed<<" yaw="<<result.yaw<<" speed="<<result.speed<<" supported="<<result.supported<<" active="<<result.active<<" frontDelta="<<result.frontDelta<<" rearDelta="<<result.rearDelta<<" phaseError="<<result.phaseError<<" gripError="<<result.gripError<<" stockMoved="<<result.stockMoved<<" pinsMoved="<<result.pinsMoved<<" bad="<<result.bad<<" release="<<result.release<<" reset="<<result.reset<<"\n";log.flush();
        return result;
    };
    const auto rolling=arm(false,false,"rear-rolling"),held=arm(true,false,"rear-held"),lowRolling=arm(false,true,"rear-low-rolling"),lowHeld=arm(true,true,"rear-low-request");
    auto healthy=[](const Result& a){return a.initialSpeed>.65f&&a.phaseError<.25f&&a.gripError<.02f&&a.frontDelta>.05f&&!a.pinsMoved&&!a.bad&&a.release&&a.reset;};
    const bool ok=healthy(rolling)&&healthy(held)&&healthy(lowRolling)&&healthy(lowHeld)&&rolling.active==0&&held.active==12&&held.supported==12&&held.rearDelta<1e-5f&&held.speed<rolling.speed&&held.yaw>rolling.yaw+.015f&&rolling.rearDelta>.05f&&lowRolling.active==0&&lowHeld.active==0&&lowHeld.rearDelta>.05f&&std::abs(lowHeld.yaw-lowRolling.yaw)<.08f&&std::abs(lowHeld.speed-lowRolling.speed)<.30f;
    log<<"qualified="<<ok<<"\n";return ok?0:125;
}
int rosterWitness(){
    setFatalQuiet(true);Run r;Bitmap bmp(1280,820);std::ofstream log("mudlark-roster-witness.txt");
    auto capture=[&](const char* name){render(bmp,r,false,true);if(!bmp.save(name))throw std::runtime_error("roster capture");};
    const size_t stock=r.initial.size();Input keys;
    // Matched legacy and buggy acceleration from normal dry course start.
    auto straight=[&](){keys.release();keys.key('W',true);r.paused=false;for(int i=0;i<60;++i)r.advance(keys.controls());return r.trial.velocity;};
    float legacy=straight();
    r.selectVehicle(Vehicle::RidgeBuggy);
    bool fresh=r.paused&&r.ticks==0&&r.lap==1&&r.scene.grips.size()==4&&r.initial.size()==stock+216&&r.params.gripCount==4&&!r.params.ball;
    capture("roster-buggy-start.bmp");
    float buggy=straight(),turnStart=r.trial.heading;
    // Ordinary controls turn the front tires, arc the whole rig toward the
    // wet cut, and stop/reverse. No pose injection or forced goal completion.
    keys.key('D',true);for(int i=0;i<25;++i)r.advance(keys.controls());keys.key('D',false);
    float turn=r.trial.heading-turnStart;
    float peakWet=0;
    for(int i=0;i<28&&r.trial.end==End::Running;++i){r.advance(keys.controls());peakWet=std::max(peakWet,r.ground.wetFraction);}
    capture("roster-buggy-drive.bmp");
    keys.release();keys.key(VK_SPACE,true);float moving=r.trial.velocity;
    for(int i=0;i<65&&r.trial.end==End::Running;++i)r.advance(keys.controls());
    float stopped=r.trial.velocity,brakeX=r.trial.pos.x,brakeZ=r.trial.pos.z;
    keys.release();keys.key('S',true);
    for(int i=0;i<48&&r.trial.end==End::Running;++i)r.advance(keys.controls());
    float reverse=std::hypot(r.trial.pos.x-brakeX,r.trial.pos.z-brakeZ);
    capture("roster-buggy-reverse.bmp");
    std::vector<ParticleSample> moved,still,reset;r.sim.snapshot(moved,true);const unsigned duration=r.ticks;
    float gripError=0,turnAngle=r.trial.wheelTurn;
    for(int i=0;i<4;++i){
        Vec3 avg{};unsigned n=0;
        for(size_t at=stock+i*54;at<stock+(i+1)*54;++at){
            const auto& p=moved[at];
            if(p.material!=tireMaterial)return 72;
            avg.x+=p.position.x;avg.y+=p.position.y;avg.z+=p.position.z;++n;
        }
        avg.x/=n;avg.y/=n;avg.z/=n;
        auto q=tirePose(r.trial,i).center;
        gripError=std::max(gripError,std::hypot(avg.x-q.x,avg.z-q.z)+std::abs(avg.y-q.y));
    }
    const Vec3 end=r.trial.pos;const unsigned bad=r.sim.stats().badParticles;
    const unsigned gates=r.trial.next;const bool noRelap=!r.repeat();
    const bool running=r.trial.end==End::Running;
    r.reset();r.paused=false;for(unsigned i=0;i<duration;++i)r.advance({});
    r.sim.snapshot(still,true);unsigned shifted=0,wetShifted=0,pins=0;
    for(size_t i=0;i<stock;++i){if(moved[i].id!=still[i].id)return 73;const auto a=moved[i].position,b=still[i].position;
        float d=std::hypot(a.x-b.x,a.z-b.z)+std::abs(a.y-b.y);
        if(moved[i].material<=1&&d>.08f){++shifted;wetShifted+=moved[i].material==1;}
        if(moved[i].material>=2&&d>1e-5f)++pins;
    }
    r.reset();r.sim.snapshot(reset,true);unsigned mismatch=0;
    for(size_t i=0;i<reset.size();++i){const auto a=reset[i].position,b=r.initial[i].position;
        mismatch+=reset[i].id!=r.initial[i].id||std::hypot(a.x-b.x,a.z-b.z)+std::abs(a.y-b.y)>1e-6f;}
    bool resetState=r.trial.velocity==0&&r.trial.steerAngle==0&&r.trial.wheelTurn==0&&r.paused&&!r.ticks;
    r.select(Course::Terrace);bool t=r.trial.vehicle==Vehicle::RidgeBuggy&&r.params.gripCount==4;
    r.select(Course::Frost);bool f=r.trial.vehicle==Vehicle::RidgeBuggy&&r.params.gripCount==4;
    r.selectVehicle(Vehicle::SurveyBall);bool old=r.params.ball&&r.params.gripCount==0&&r.scene.grips.empty();
    r.select(Course::Overburden);bool original=r.initial.size()==stock&&r.params.ball;
    log<<"fresh="<<fresh<<" total="<<moved.size()<<" stock="<<stock<<" moving_tread=216 legacy_speed="<<legacy
       <<" buggy_speed="<<buggy<<" steer_yaw="<<turn<<" peak_wet="<<peakWet<<" moving="<<moving
       <<" stopped="<<stopped<<" reverse="<<reverse<<" gear_grip_error="<<gripError<<" wheel_turn="<<turnAngle
       <<" gates="<<gates<<" running="<<running<<" end_pos="<<end.x<<","<<end.y<<","<<end.z
       <<" stock_displaced_gt8cm="<<shifted<<" wet_displaced_gt8cm="<<wetShifted<<" moved_pins="<<pins<<" bad="<<bad
       <<" reset_mismatch="<<mismatch<<" reset_state="<<resetState<<" course_switch="<<(t&&f&&old&&original)
       <<" no_unsafe_repeat="<<noRelap<<" duration="<<duration<<"\n";
    // One genuinely new full buggy course, ordinary inputs from the authored Frost start.
    // The pilot exists only in the offscreen witness; gameplay is freely steerable.
    r.select(Course::Frost);r.selectVehicle(Vehicle::RidgeBuggy);r.paused=false;keys.release();
    float peak=0,wetMax=0,gradeMin=0,gpuSum=0;
    unsigned peakAwake=0,sampled=0,wetTicks=0;
    for(unsigned i=0;i<900&&r.trial.end==End::Running;++i){
        const auto g=courseGates(r.course)[r.trial.next];
        float heading=std::atan2(g.z-r.trial.pos.z,g.x-r.trial.pos.x);
        float error=std::remainder(heading-r.trial.heading,6.2831853f);
        float desire=std::clamp(error*2.0f,-1.f,1.f),phase=float((i*37)%100)/100.f;
        keys.key('A',desire<0&&phase<-desire);keys.key('D',desire>0&&phase<desire);
        // Keep enough speed to change heading, but ease up on a big approach error.
        float cap=std::abs(error)>.36f?2.1f:4.0f;
        keys.key('W',r.trial.velocity<cap);keys.key(VK_SPACE,r.trial.velocity>cap+.3f);
        r.advance(keys.controls());
        const auto stats=r.sim.stats();peakAwake=std::max(peakAwake,stats.awake);
        if(stats.gpuMs>0){gpuSum+=stats.gpuMs;++sampled;}
        peak=std::max(peak,r.trial.velocity);wetMax=std::max(wetMax,r.ground.wetFraction);
        gradeMin=std::min(gradeMin,r.ground.grade);wetTicks+=r.ground.wetFraction>.5f;
        if(i==110)capture("roster-buggy-frost.bmp");
    }
    capture("roster-buggy-frost-finish.bmp");
    bool finished=r.trial.end==End::Complete&&r.trial.next==4&&!r.sim.stats().badParticles;
    bool relapRejected=!r.repeat(); // Actual completed buggy attempt, not a mid-run rejection.
    log<<"frost_finished="<<finished<<" gates="<<r.trial.next<<" ticks="<<r.ticks<<" peak_speed="<<peak
       <<" wetMax="<<wetMax<<" wetTicks="<<wetTicks<<" min_grade="<<gradeMin<<" awakePeak="<<peakAwake
       <<" meanReportedGpuMs="<<(sampled?gpuSum/sampled:0)<<" gpuSamples="<<sampled<<" particles="<<r.particles.size()
       <<" bad="<<r.sim.stats().badParticles<<" relapAfterFinishRejected="<<relapRejected<<" end="<<int(r.trial.end)
       <<" pos="<<r.trial.pos.x<<","<<r.trial.pos.z<<"\n";
    return fresh&&buggy>legacy+.45f&&turn>.2f&&moving>.25f&&std::abs(stopped)<.05f&&reverse>.12f&&
        gripError<.035f&&shifted>40&&!pins&&!bad&&!mismatch&&resetState&&t&&f&&old&&original&&noRelap&&running&&finished&&relapRejected?0:71;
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
    if(std::wstring(args)==L"--silt-witness")return siltWitness();
    if(std::wstring(args)==L"--records-witness")return recordsWitness();
    if(std::wstring(args)==L"--workshop-pointer-witness")return workshopPointerWitness();
    if(std::wstring(args)==L"--workshop-slots-witness")return workshopSlotsWitness();
    if(std::wstring(args)==L"--workshop-field-witness")return workshopFieldWitness();
    if(std::wstring(args)==L"--workshop-winch-witness")return workshopWinchWitness();
    if(std::wstring(args)==L"--workshop-ellipse-witness")return workshopEllipseWitness();
    if(std::wstring(args)==L"--workshop-start-witness")return workshopStartWitness();
    if(std::wstring(args)==L"--workshop-survey-witness")return workshopSurveyWitness();
    if(std::wstring(args)==L"--workshop-history-witness")return workshopHistoryWitness();
    if(std::wstring(args)==L"--workshop-bank-witness")return workshopBankWitness();
    if(std::wstring(args)==L"--bench-recovery-witness")return benchRecoveryWitness();
    if(std::wstring(args)==L"--bench-witness")return benchWitness();
    if(std::wstring(args)==L"--crawler-course-witness")return crawlerCourseWitness();
    if(std::wstring(args)==L"--spill-witness")return spillWitness();
    if(std::wstring(args)==L"--recovery-witness")return recoveryWitness();
    if(std::wstring(args)==L"--rut-witness")return rutScrubWitness();
    if(std::wstring(args)==L"--side-witness")return sideLoadWitness();
    if(std::wstring(args)==L"--crawler-witness")return crawlerWitness();
    if(std::wstring(args)==L"--rear-brake-witness")return rearBrakeWitness();
    if(std::wstring(args)==L"--roster-witness")return rosterWitness();
    if(std::wstring(args)==L"--range-witness")return rangeWitness();
    if(std::wstring(args)==L"--witness")return witness();
    if(std::wstring(args)==L"--terrace-witness")return terraceWitness();
    if(std::wstring(args)==L"--frost-witness")return frostWitness(); if(std::wstring(args)==L"--relap-witness")return relapWitness();
    Window v;v.run.enableRecordFiles();WNDCLASSW cls{};cls.hInstance=inst;cls.lpfnWndProc=proc;
    cls.hCursor=LoadCursorW(nullptr,MAKEINTRESOURCEW(32512));cls.lpszClassName=L"MudlarkTrial";
    if(!RegisterClassW(&cls))return 1;
    HWND wnd=CreateWindowExW(0,cls.lpszClassName,L"MUDLARK - Terrain Trials",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,1280,820,nullptr,nullptr,inst,&v);
    if(!wnd)return 2;ShowWindow(wnd,show);SetTimer(wnd,1,16,nullptr);
    MSG m{};while(GetMessageW(&m,nullptr,0,0)>0){TranslateMessage(&m);DispatchMessageW(&m);}return int(m.wParam);
}catch(const std::exception& e){if(std::wstring(args)!=L"--workshop-winch-witness"&&std::wstring(args)!=L"--workshop-ellipse-witness"&&std::wstring(args)!=L"--silt-witness"&&std::wstring(args)!=L"--records-witness"&&std::wstring(args)!=L"--workshop-pointer-witness"&&std::wstring(args)!=L"--workshop-slots-witness"&&std::wstring(args)!=L"--workshop-field-witness"&&std::wstring(args)!=L"--workshop-start-witness"&&std::wstring(args)!=L"--rear-brake-witness"&&std::wstring(args)!=L"--workshop-survey-witness"&&std::wstring(args)!=L"--workshop-history-witness"&&std::wstring(args)!=L"--workshop-bank-witness"&&std::wstring(args)!=L"--crawler-course-witness"&&std::wstring(args)!=L"--bench-recovery-witness"&&std::wstring(args)!=L"--bench-witness"&&std::wstring(args)!=L"--spill-witness"&&std::wstring(args)!=L"--recovery-witness"&&std::wstring(args)!=L"--rut-witness"&&std::wstring(args)!=L"--side-witness"&&std::wstring(args)!=L"--crawler-witness"&&std::wstring(args)!=L"--roster-witness"&&std::wstring(args)!=L"--range-witness"&&std::wstring(args)!=L"--witness"&&std::wstring(args)!=L"--terrace-witness"&&std::wstring(args)!=L"--frost-witness"&&std::wstring(args)!=L"--relap-witness")MessageBoxA(nullptr,e.what(),"MUDLARK startup error",MB_OK|MB_ICONERROR);return 3;}
