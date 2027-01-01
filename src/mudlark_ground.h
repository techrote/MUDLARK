// GPL-3.0-only. See LICENSING.md.
#pragma once
#include "mudlark.h"

namespace mudlark {
// An inexpensive, bounded footprint measurement from the solver snapshot.
// This is support/traction feedback for a kinematic ball, not a rigid-body force solve.
// Near-front/rear broad elevated occupancy; bound the influence of isolated flying grains.
inline void measureClearance(GroundFeedback& g,const std::vector<ParticleSample>& particles,Vec3 position,float heading){
    unsigned hits[2][6]{};
    const float c=std::cos(heading),sn=std::sin(heading);
    for(const auto& p:particles){
        if(!groundMaterial(p.material)||p.position.y+p.radius<.23f||p.position.y-p.radius>1.2f)continue;
        const float dx=p.position.x-position.x,dz=p.position.z-position.z;
        if(std::abs(dx)>1.f||std::abs(dz)>1.f)continue;
        const float f=dx*c+dz*sn,l=dz*c-dx*sn,d=std::abs(f);
        if(d<.24f||d>.78f||std::abs(l)>.32f)continue;
        const int i=f<0?1:0,k=(d>.51f?3:0)+std::clamp(int((l+.32f)/.64f*3),0,2);
        ++hits[i][k];
    }
    auto occupied=[&](int d){float sum=0;for(int k=0;k<6;++k)sum+=std::min(1.f,hits[d][k]/4.f);return sum/6.f;};
    g.frontObstruction=occupied(0);g.rearObstruction=occupied(1);
}
inline GroundFeedback measureGround(const std::vector<ParticleSample>& particles,Vec3 position,float heading=0){
    float top[9]{},rim[2][9]{}; unsigned count=0, wet=0;
    const float hx=std::cos(heading),hz=std::sin(heading);
    constexpr float reach=.23f;
    for (const auto& p: particles) {
        if(!groundMaterial(p.material)) continue; // ignore survey lamps, posts and held tread
        const float dx=p.position.x-position.x,dz=p.position.z-position.z;
        if(dx*dx+dz*dz>.49f*.49f||p.position.y>position.y+.075f)continue;
        const float forward=dx*hx+dz*hz,lateral=dz*hx-dx*hz;
        // Sample a close sector in each direction. The median of nine bins
        // rejects a single airborne grain and reports a broad bank, not a spike.
        for(int i=0;i<2;++i){
            float d=(i? -forward:forward)-.29f;
            if(std::abs(d)<.15f&&std::abs(lateral)<.18f){
                int k=std::clamp(int((d+.15f)/.30f*3),0,2)+3*std::clamp(int((lateral+.18f)/.36f*3),0,2);
                rim[i][k]=std::max(rim[i][k],p.position.y+p.radius);
            }
        }
        if(dx*dx+dz*dz>reach*reach) continue;
        int ix=std::clamp(int((dx+reach)/(2*reach)*3),0,2), iz=std::clamp(int((dz+reach)/(2*reach)*3),0,2);
        top[iz*3+ix]=std::max(top[iz*3+ix],p.position.y+p.radius);
        ++count; wet+=softGroundMaterial(p.material);
    }
    std::sort(std::begin(top),std::end(top));
    // Median of 3x3 local maxima rejects a single thrown grain.
    float moisture=count?float(wet)/count:0.f;
    float surface=std::clamp(top[4],0.f,.30f);
    const float sink=.018f+.065f*moisture;
    std::sort(std::begin(rim[0]),std::end(rim[0]));std::sort(std::begin(rim[1]),std::end(rim[1]));
    return {std::clamp(radius+surface-sink,.255f,.44f),moisture,surface,count,0,
        std::max(0.f,rim[0][4]-surface),std::max(0.f,rim[1][4]-surface)};
}

inline GroundFeedback measureTerrace(const std::vector<ParticleSample>& particles,Vec3 position,float heading){
    float top[9]{},ahead[18]{},behind[18]{};
    unsigned count=0,wet=0;
    constexpr float reach=.23f, offset=.31f;
    float hx=std::cos(heading),hz=std::sin(heading);
    auto bin=[=](float dx,float dz){return std::clamp(int((dx+reach)/(2*reach)*3),0,2)+3*std::clamp(int((dz+reach)/(2*reach)*3),0,2);};
    for(auto& p:particles){
        if(!groundMaterial(p.material)||p.position.y>position.y+.14f)continue;
        float x=p.position.x-position.x,z=p.position.z-position.z,y=p.position.y+p.radius;
        if(x*x+z*z<=reach*reach){top[bin(x,z)]=std::max(top[bin(x,z)],y);++count;wet+=softGroundMaterial(p.material);}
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
        std::clamp((ahead[9]-behind[9])/(2*offset),-.45f,.45f),
        std::max(0.f,ahead[9]-surface),std::max(0.f,behind[9]-surface)};
}
}
