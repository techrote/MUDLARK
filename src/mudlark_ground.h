// GPL-3.0-only. See LICENSING.md.
#pragma once
#include "mudlark.h"

namespace mudlark {
// An inexpensive, bounded footprint measurement from the solver snapshot.
// This is support/traction feedback for a kinematic ball, not a rigid-body force solve.
inline GroundFeedback measureGround(const std::vector<ParticleSample>& particles,Vec3 position){
    float top[9]{}; unsigned count=0, wet=0;
    constexpr float reach=.23f;
    for (const auto& p: particles) {
        if(p.material>2) continue; // ignore survey lamps and posts
        const float dx=p.position.x-position.x,dz=p.position.z-position.z;
        if(dx*dx+dz*dz>reach*reach || p.position.y>position.y+.075f) continue;
        int ix=std::clamp(int((dx+reach)/(2*reach)*3),0,2), iz=std::clamp(int((dz+reach)/(2*reach)*3),0,2);
        top[iz*3+ix]=std::max(top[iz*3+ix],p.position.y+p.radius);
        ++count; wet+=p.material==1;
    }
    std::sort(std::begin(top),std::end(top));
    // Median of 3x3 local maxima rejects a single thrown grain.
    float moisture=count?float(wet)/count:0.f;
    float surface=std::clamp(top[4],0.f,.30f);
    const float sink=.018f+.065f*moisture;
    return {std::clamp(radius+surface-sink,.255f,.44f),moisture,surface,count};
}

inline GroundFeedback measureTerrace(const std::vector<ParticleSample>& particles,Vec3 position,float heading){
    float top[9]{},ahead[18]{},behind[18]{};
    unsigned count=0,wet=0;
    constexpr float reach=.23f, offset=.31f;
    float hx=std::cos(heading),hz=std::sin(heading);
    auto bin=[=](float dx,float dz){return std::clamp(int((dx+reach)/(2*reach)*3),0,2)+3*std::clamp(int((dz+reach)/(2*reach)*3),0,2);};
    for(auto& p:particles){
        if(p.material>2||p.position.y>position.y+.14f)continue;
        float x=p.position.x-position.x,z=p.position.z-position.z,y=p.position.y+p.radius;
        if(x*x+z*z<=reach*reach){top[bin(x,z)]=std::max(top[bin(x,z)],y);++count;wet+=p.material==1;}
        // Estimate heading grade using both shoulders, not the centre rut gouged by the proxy.
        for(int side=0;side<2;++side){
            float lat=(side?1.f:-1.f)*.25f;
            float sx=x+hz*lat,sz=z-hx*lat;
            float ax=sx-hx*offset,az=sz-hz*offset,bx=sx+hx*offset,bz=sz+hz*offset;
            if(ax*ax+az*az<=reach*reach){int k=side*9+bin(ax,az);ahead[k]=std::max(ahead[k],y);}
            if(bx*bx+bz*bz<=reach*reach){int k=side*9+bin(bx,bz);behind[k]=std::max(behind[k],y);}
        }
    }
    std::sort(std::begin(top),std::end(top));std::sort(std::begin(ahead),std::end(ahead));std::sort(std::begin(behind),std::end(behind));
    float moisture=count?float(wet)/count:0.f;
    float surface=std::clamp(top[4],0.f,.46f);
    return {std::clamp(radius+surface-.018f-.065f*moisture,.255f,.65f),moisture,surface,count,
        std::clamp((ahead[9]-behind[9])/(2*offset),-.45f,.45f)};
}
}
