// GPL-3.0-only. Vehicle profile helpers for the standalone native game.
#pragma once
#include "mudlark_ground.h"
namespace mudlark {
constexpr uint32_t tireMaterial=6;
constexpr float tireGrain=.036f;
constexpr int wheelCount=4;
inline Vec4 quatMultiply(Vec4 p,Vec4 q){
    return {p.w*q.x+p.x*q.w+p.y*q.z-p.z*q.y,
        p.w*q.y-p.x*q.z+p.y*q.w+p.z*q.x,
        p.w*q.z+p.x*q.y-p.y*q.x+p.z*q.w,
        p.w*q.w-p.x*q.x-p.y*q.y-p.z*q.z};
}
inline Vec4 yawQuat(float h){return {0,-std::sin(h*.5f),0,std::cos(h*.5f)};}
inline Vec4 rollQuat(float angle){return {0,0,-std::sin(angle*.5f),std::cos(angle*.5f)};}
inline Pose tirePose(const Trial& t,int i){
    const auto v=profile(t.vehicle);
    const float longitudinal=(i<2?1.f:-1.f)*v.wheelbase*.5f,lateral=(i%2?1.f:-1.f)*v.halfTrack;
    float c=std::cos(t.heading),s=std::sin(t.heading);
    Vec3 pos{t.pos.x+c*longitudinal-s*lateral,
             t.pos.y-v.wheelDrop+longitudinal*std::tan(t.pitch)+lateral*std::tan(t.roll),
             t.pos.z+s*longitudinal+c*lateral};
    return {pos,quatMultiply(yawQuat(t.heading+(i<2?t.steerAngle:0.f)),rollQuat(i<2?t.wheelTurn:t.rearWheelTurn)),0};
}
constexpr int trackPadCount=8, grainsPerPad=15;
inline Pose trackPose(const Trial& t,int i){
    const auto v=profile(t.vehicle);
    const float a=i%4*1.5707963f-(i<4?t.leftTravel:t.rightTravel)-1.5707963f;
    float x=.30f*std::cos(a),y=.125f*std::sin(a),z=i<4?-v.halfTrack:v.halfTrack;
    float c=std::cos(t.heading),sn=std::sin(t.heading);
    return {{t.pos.x+c*x-sn*z,t.pos.y-v.wheelDrop+y+x*std::tan(t.pitch)+z*std::tan(t.roll),t.pos.z+sn*x+c*z},
        quatMultiply(yawQuat(t.heading),rollQuat(-std::atan2(.125f*std::cos(a),-.30f*std::sin(a)))),0};
}
inline void addVehicle(Scene& s,Vehicle vehicle,Course course,const WorkshopRoute* route=nullptr){
    if(!profile(vehicle).wheels)return;
    Trial t;t.vehicle=vehicle;t.course=course;t.pos=route?route->spawnPosition():courseStart(course);t.heading=route?route->spawnHeading():0;
    const float ch=std::cos(t.heading),sh=std::sin(t.heading);
    auto heldPosition=[&](Pose p,float x,float y,float z){return Vec4{p.center.x+ch*x-sh*z,p.center.y+y,p.center.z+sh*x+ch*z,tireGrain};};
    const auto v=profile(vehicle);s.matCount=std::max(s.matCount,int(tireMaterial)+1);
    s.matName[tireMaterial]="Held tire tread";
    auto& m=s.mat[tireMaterial];m.friction=.90f;m.rolling=.30f;
    m.color[0]=.23f;m.color[1]=.29f;m.color[2]=.32f;
    s.gripped|=1u<<tireMaterial;
    if(vehicle==Vehicle::MarshCrawler){
        s.matName[tireMaterial]="Held crawler tread";m.friction=.98f;
        for(int i=0;i<trackPadCount;++i){
            Pose p=trackPose(t,i);s.grips.push_back(p);s.pulls.push_back({{},0});
            float a=i%4*1.5707963f-1.5707963f;
            float slope=std::atan2(.125f*std::cos(a),-.30f*std::sin(a));
            for(int x=-2;x<=2;++x)for(int z=-1;z<=1;++z){
                s.pos.push_back(heldPosition(p,x*.050f*std::cos(slope),x*.050f*std::sin(slope),z*.065f));
                s.vel.push_back({0,0,0,0});s.phase.push_back(makePhase(tireMaterial,heldBy(i),uint32_t(i*257+(x+2)*17+z+1)));
            }
        }return;
    }
    // Three overlapping tread rings: actual native particles pinned to four moving
    // grips, not a tyre texture or a hidden central collider.
    constexpr int ring=18;
    const float r=v.wheelRadius-tireGrain;
    for(int i=0;i<wheelCount;++i){
        Pose p=tirePose(t,i);s.grips.push_back(p);s.pulls.push_back({{},0});
        for(int band=-1;band<=1;++band)for(int j=0;j<ring;++j){
            const float a=j*(6.2831853f/ring)+band*.11f;
            s.pos.push_back(heldPosition(p,r*std::cos(a),r*std::sin(a),band*.044f));
            s.vel.push_back({0,0,0,0});
            s.phase.push_back(makePhase(tireMaterial,heldBy(i),uint32_t((i*131+j*37+(band+1)*17)&65535)));
        }
    }
}
inline void setVehiclePose(SimParams& p,const Trial& t){
    p.ball=!profile(t.vehicle).wheels;
    p.gripCount=p.ball?0:t.vehicle==Vehicle::MarshCrawler?trackPadCount:wheelCount;
    for(int i=0;i<p.gripCount;++i)p.grips[i]=t.vehicle==Vehicle::MarshCrawler?trackPose(t,i):tirePose(t,i);
}
inline GroundFeedback measureWheels(const std::vector<ParticleSample>& grains,const Trial& t){
    const auto v=profile(t.vehicle);std::array<Pose,wheelCount> poses{};
    for(int i=0;i<wheelCount;++i)poses[i]=tirePose(t,i);
    // Per-wheel local top bins reject isolated high grains; directional shoulder
    // and bank samples use the actual material rather than authored height maps.
    float top[wheelCount][9]{},forward[wheelCount][9]{},backward[wheelCount][9]{};
    unsigned count[wheelCount]{},wet=0,total=0;
    bool rearTouch[2]{};
    if(t.vehicle==Vehicle::RidgeBuggy){
        for(int i=2;i<4;++i)rearTouch[i-2]=poses[i].center.y-v.wheelRadius<=.012f;
    }
    const float reach=t.vehicle==Vehicle::MarshCrawler?.20f:.13f, offset=.16f;
    const float c=std::cos(t.heading),s=std::sin(t.heading);
    auto bin=[&](float x,float z){return std::clamp(int((x+reach)/(2*reach)*3),0,2)+3*std::clamp(int((z+reach)/(2*reach)*3),0,2);};
    for(const auto& p:grains){
        if(!groundMaterial(p.material) || std::abs(p.position.x-t.pos.x)>.75f || std::abs(p.position.z-t.pos.z)>.75f)continue;
        for(int i=0;i<wheelCount;++i){
            const auto q=poses[i].center;
            if(p.position.y>q.y+.10f)continue;
            const float dx=p.position.x-q.x,dz=p.position.z-q.z,y=p.position.y+p.radius;
            float x=dx*c+dz*s,z=dz*c-dx*s;
            // Match the actual 18 x 3 rear ring geometry used by addVehicle.
            // Only near underside neighbours qualify, not a distant occupied bed.
            if(t.vehicle==Vehicle::RidgeBuggy&&i>=2&&!rearTouch[i-2]){
                const float ay=p.position.y-q.y, ring=v.wheelRadius-tireGrain;
                const float reachContact=tireGrain+p.radius+.016f;
                if(ay<=.020f&&std::abs(x)<=v.wheelRadius+p.radius+.02f&&
                   std::abs(z)<=.044f+reachContact&&std::abs(std::hypot(x,ay)-ring)<=reachContact){
                    const float around=std::atan2(ay,x)+t.rearWheelTurn;
                    constexpr float step=6.2831853f/18.f;
                    for(int band=-1;band<=1;++band){
                        const float angle=std::round((around-band*.11f)/step)*step+band*.11f-t.rearWheelTurn;
                        const float lx=x-ring*std::cos(angle),ly=ay-ring*std::sin(angle),lz=z-band*.044f;
                        if(lx*lx+ly*ly+lz*lz<=reachContact*reachContact)rearTouch[i-2]=true;
                    }
                }
            }
            if(x*x+z*z<=reach*reach){top[i][bin(x,z)]=std::max(top[i][bin(x,z)],y);++count[i];++total;wet+=softGroundMaterial(p.material);}
            for(int dir:{-1,1}){
                const float f=x-dir*offset;
                if(f*f+z*z<=reach*reach){auto* b=dir>0?forward[i]:backward[i];int k=bin(f,z);b[k]=std::max(b[k],y);}
            }
        }
    }
    float h[wheelCount]{},front=0,rear=0;unsigned supported=0;
    for(int i=0;i<wheelCount;++i){
        std::sort(std::begin(top[i]),std::end(top[i]));std::sort(std::begin(forward[i]),std::end(forward[i]));std::sort(std::begin(backward[i]),std::end(backward[i]));
        // When the tyre pushes a wheel rut clear, shoulder measurements avoid
        // a spurious loss of support from one empty centre bin.
        h[i]=std::clamp(std::max(top[i][4],.68f*std::min(forward[i][4],backward[i][4])),0.f,.46f);
        supported+=count[i]>=4;
        front=std::max(front,forward[i][4]-h[i]);
        rear=std::max(rear,backward[i][4]-h[i]);
    }
    const float surface=(h[0]+h[1]+h[2]+h[3])*.25f;
    const float moisture=total?float(wet)/total:0.f;
    const float pitch=std::clamp(std::atan(((h[0]+h[1])-(h[2]+h[3]))/(2*v.wheelbase)),-.30f,.30f);
    const float roll=std::clamp(std::atan(((h[1]+h[3])-(h[0]+h[2]))/(4*v.halfTrack)),-.30f,.30f);
    float y=v.wheelRadius+v.wheelDrop+surface-.019f-.055f*moisture;
    GroundFeedback g{std::clamp(y,v.wheelRadius+v.wheelDrop,.70f),moisture,surface,total,std::tan(pitch),std::max(0.f,front),std::max(0.f,rear),pitch,roll,float(supported)/wheelCount};
    g.rearTreadSample=t.vehicle==Vehicle::RidgeBuggy;
    g.rearTreadContact=(float(rearTouch[0])+float(rearTouch[1]))*.5f;
    return g;
}
// Side lanes cover the full projected tread footprint, including the centre
// between the four old virtual wheel sampling points. Count each grain once.
// Support is occupied longitudinal bins, not a claim of resolved contact force.
inline GroundFeedback measureTracks(const std::vector<ParticleSample>& grains,const Trial& t){
    auto g=measureWheels(grains,t);
    const auto v=profile(t.vehicle);const float c=std::cos(t.heading),sn=std::sin(t.heading);
    unsigned count[2]{},wet[2]{},bins[2][5]{};
    std::array<Pose,trackPadCount> pads{};
    std::array<bool,trackPadCount> touching{};
    std::array<float,trackPadCount> slopes{};
    for(int i=0;i<trackPadCount;++i){
        pads[i]=trackPose(t,i);
        float a=i%4*1.5707963f-(i<4?t.leftTravel:t.rightTravel)-1.5707963f;
        slopes[i]=std::atan2(.125f*std::cos(a),-.30f*std::sin(a));
        // Actual five-by-three pad shape and native floor at y=0.
        touching[i]=pads[i].center.y-.10f*std::abs(std::sin(slopes[i]))-tireGrain<=.012f;
    }

    for(const auto& p:grains){
        if(!groundMaterial(p.material))continue;
        float dx=p.position.x-t.pos.x,dz=p.position.z-t.pos.z;
        if(std::abs(dx)>.75f||std::abs(dz)>.75f)continue;
        // Distance to the actual discrete native pad grains. Only underside
        // neighbors (not flying grains above the tread) qualify as support.
        for(int i=0;i<trackPadCount;++i){
            if(touching[i])continue;
            const auto q=pads[i].center;
            float ax=(p.position.x-q.x)*c+(p.position.z-q.z)*sn;
            float az=(p.position.z-q.z)*c-(p.position.x-q.x)*sn;
            float ay=p.position.y-q.y;
            if(std::abs(ax)>.21f||std::abs(az)>.17f||ay<-.21f||ay>.028f)continue;
            float sp=std::sin(slopes[i]),cp=std::cos(slopes[i]);
            int ix=std::clamp(int(std::round((ax*cp+ay*sp)/.050f)),-2,2);
            int iz=std::clamp(int(std::round(az/.065f)),-1,1);
            const float lx=ax-ix*.050f*cp,ly=ay-ix*.050f*sp,lz=az-iz*.065f;
            const float radius=tireGrain+p.radius+.014f;
            if(lx*lx+ly*ly+lz*lz<=radius*radius&&ly<=.028f)touching[i]=true;
        }
        if(p.position.y>t.pos.y-v.wheelDrop+.10f)continue;
        float x=dx*c+dz*sn,z=dz*c-dx*sn;
        if(std::abs(x)>.44f||std::abs(std::abs(z)-v.halfTrack)>.145f)continue;
        int i=z>0?1:0,k=std::clamp(int((x+.44f)/.88f*5),0,4);
        ++count[i];++bins[i][k];wet[i]+=softGroundMaterial(p.material);

    }
    float occupied[2]{};
    for(int i=0;i<2;++i)for(int k=0;k<5;++k)occupied[i]+=(bins[i][k]>=3)?.2f:0.f;
    g.leftWet=count[0]?float(wet[0])/count[0]:0;
    g.rightWet=count[1]?float(wet[1])/count[1]:0;
    g.leftSupport=occupied[0];g.rightSupport=occupied[1];g.trackSample=true;
    g.contactSample=true;
    for(int i=0;i<4;++i){g.leftContact+=touching[i]?.25f:0.f;g.rightContact+=touching[i+4]?.25f:0.f;}
    g.support=(occupied[0]+occupied[1])*.5f;
    g.wetFraction=count[0]+count[1]?float(wet[0]+wet[1])/(count[0]+count[1]):0;g.samples=count[0]+count[1];
    return g;
}

}
