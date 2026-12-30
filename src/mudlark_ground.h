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
}
