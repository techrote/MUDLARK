#pragma once
#include "mudlark.h"
#include <vector>
namespace evidence {
inline std::vector<mudlark::Gate> line(bool wet) {
    using namespace mudlark;
    std::vector<Gate> route{gates[0]};
    if(wet) route.push_back(marker);
    else route.push_back({1.72f,-1.25f,.28f,"road"});
    route.insert(route.end(),gates.begin()+1,gates.end());
    return route;
}
struct Drive {
    std::vector<mudlark::Gate> route;
    size_t target=0;
    explicit Drive(bool wet):route(line(wet)){}
    mudlark::Controls input(mudlark::Trial t) {
        if(target+1<route.size() && mudlark::within(t.pos,route[target])) ++target;
        const auto g=route[target];
        const float angle=std::atan2(g.z-t.pos.z,g.x-t.pos.x);
        float err=std::remainder(angle-t.heading,6.2831853f);
        return {std::abs(err)>.55f?0.f:.8f,std::clamp(err*3.f,-1.f,1.f),std::abs(err)>.9f};
    }
};
}
