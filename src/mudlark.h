// GPL-3.0-only. See LICENSING.md for the section 7 runtime linking permission.
#pragma once
#include "sim.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace mudlark {
constexpr float stepTime = 1.f / 60;
constexpr float radius = .255f;
constexpr float grain = .026f;
constexpr float minX = -4.55f, maxX = 4.55f, minZ = -2.15f, maxZ = 2.15f;
constexpr Vec3 start{-4.05f, .29f, -1.17f};
struct Gate { float x, z, radius; const char* name; };
constexpr std::array<Gate,4> gates{{
    {-2.56f,-1.15f,.64f,"BENCH"},
    { 2.59f,-.48f,.70f,"CUT"},
    { 3.50f, 1.0f,.67f,"TURN"},
    { .41f, 1.20f,.72f,"FINISH"}
}};
constexpr Gate marker{.06f,.28f,.4f,"SURVEY"};
enum class End { Running, Complete, Boundary, Timeout };

inline bool spoil(float x, float z) {
    const float a = (x+.16f)/2.42f, b = (z-.20f)/1.12f;
    return a*a+b*b < 1.f && z > -.70f;
}
inline bool within(Vec3 p, Gate g) {
    return std::hypot(p.x-g.x, p.z-g.z) <= g.radius;
}

struct Controls {
    float drive=0, steer=0; // [-1,1]
    bool brake=false;
};
struct GroundFeedback { float targetY=.29f, wetFraction=0, surface=0; unsigned samples=0; };
struct Trial {
    Vec3 pos=start;
    float heading=0, velocity=0; // +X, m/s
    int next=0, ticks=0, spoilTicks=0;
    bool surveyed=false;
    std::array<int,gates.size()> splits{};
    End end=End::Running;

    // Optional measured support/traction changes the kinematic driver; the default editor mode retains authored handling.
    void advance(Controls controls, SimParams& sim, const GroundFeedback* feedback=nullptr) {
        sim.ball=true;
        sim.ballRadius=radius;
        sim.ballFrom=sim.ballTo=pos;
        if(end!=End::Running) return;
        controls.drive=std::clamp(controls.drive,-1.f,1.f);
        controls.steer=std::clamp(controls.steer,-1.f,1.f);
        ++ticks;
        const bool wet=spoil(pos.x,pos.z);
        const float drag=feedback ? std::clamp(feedback->wetFraction,0.f,1.f) : float(wet);
        spoilTicks+=wet;
        const float desired=controls.brake ? 0.f :
            controls.drive * (controls.drive<0 ? 1.05f : (feedback ? 2.42f-.99f*drag : wet ? 1.43f : 2.42f));
        const float delta=(controls.brake ? 6.2f : (feedback ? 3.5f-1.1f*drag : wet ? 2.4f : 3.5f))*stepTime;
        velocity+=std::clamp(desired-velocity,-delta,delta);
        const float yawRate=(feedback ? 2.28f-.73f*drag : wet ? 1.55f : 2.28f) * (.36f+.64f*std::min(1.f,std::abs(velocity)));
        heading=std::remainder(heading + controls.steer*yawRate*stepTime*(velocity<-.05f?-1.f:1.f),6.2831853f);
        pos.x+=std::cos(heading)*velocity*stepTime;
        pos.z+=std::sin(heading)*velocity*stepTime;
        const float deck=feedback?feedback->targetY:spoil(pos.x,pos.z) ? .267f : .29f;
        pos.y+=std::clamp(deck-pos.y,-.035f,.035f)*.36f;
        sim.ballTo=pos;
        if(pos.x<minX+.10f || pos.x>maxX-.10f || pos.z<minZ+.1f || pos.z>maxZ-.10f) {
            end=End::Boundary; return;
        }
        if(ticks>=60*75) { end=End::Timeout; return; }
        if(std::abs(velocity)<.04f) return;
        if(within(pos,marker)) surveyed=true;
        if(within(pos,gates[next])) {
            splits[next]=ticks;
            ++next;
            if(next==int(gates.size())) end=End::Complete;
        }
    }
};

inline Scene overburden() {
    Scene s;
    s.boxMin={minX,0,minZ}; s.boxMax={maxX,2.1f,maxZ};
    s.substeps=20; s.matCount=6;
    constexpr const char* names[]={"Packed spoil","Wet clay","Basalt","Survey stakes","Finish posts","Survey lamp"};
    constexpr float palette[][3]={{.66f,.48f,.29f},{.36f,.19f,.105f},{.225f,.245f,.26f},{.98f,.69f,.17f},{.33f,.86f,.76f},{.43f,.69f,.94f}};
    for(int i=0;i<s.matCount;++i) {
        s.matName[i]=names[i];
        for(int j=0;j<3;++j) s.mat[i].color[j]=palette[i][j];
    }
    s.mat[0].friction=.68f; s.mat[0].rolling=.45f;
    auto& mud=s.mat[1]; mud.model=Model::Mud; mud.friction=.7f; mud.rolling=.3f;
    mud.density=1.18f; mud.yield=94.f; mud.stick=.18f; mud.stickBreak=.09f;
    uint32_t rng=0x68bce129;
    auto add=[&](float x,float y,float z,float r,int material,bool pinned){
        rng=rng*1664525u+1013904223u;
        s.pos.push_back({x,y,z,r}); s.vel.push_back({0,0,0,0});
        s.phase.push_back(makePhase(material,pinned ? kFlagPinned : 0,rng>>16));
    };
    // Authored banks and road differ in actual depth; base is solver floor.
    for(int iz=0;iz<82;++iz) for(int ix=0;ix<173;++ix) {
        float x=minX+.10f+ix*.0518f, z=minZ+.09f+iz*.0518f;
        bool soft=spoil(x,z);
        float road=std::abs(z+1.12f+.09f*std::sin(x*1.35f));
        const bool rubble=road>.55f && (z< -1.65f || z>1.78f);
        int layers=soft?4+(std::cos(2*x-z)>.4f):rubble?2:1;
        for(int l=0;l<layers;++l)
            add(x+((l&1)? .010f:0.f),grain+l*.046f,z,grain,
                soft?1:rubble?2:0,rubble);
    }
    for(size_t i=0;i<gates.size();++i) {
        auto g=gates[i]; int mat=i+1==gates.size()?4:3;
        for(float side:{-1.f,1.f}) for(int h=0;h<12;++h)
            add(g.x,grain+h*.049f,g.z+side*(g.radius+.08f),grain,mat,true);
    }
    // Blue collar around the survey target, outside the control proxy's path.
    for(int i=0;i<30;++i) {
        float a=i*(6.2831853f/30);
        add(marker.x+.50f*std::cos(a),.065f,marker.z+.50f*std::sin(a),grain,5,true);
    }
    return s;
}

inline SimParams settings(const Scene& s) {
    SimParams p; p.dt=stepTime/s.substeps;
    p.boxMin=s.boxMin; p.boxMax=s.boxMax; p.ball=true; p.ballRadius=radius;
    p.ballFrom=p.ballTo=start;
    std::copy(s.mat,s.mat+kMaxMaterials,p.mat);
    return p;
}
}
