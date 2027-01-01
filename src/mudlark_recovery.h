// GPL-3.0-only. Workshop recovery: a fixed, scene-backed attachment, never a free target.
#pragma once
#include "mudlark.h"
#include <optional>
namespace mudlark {
struct RecoveryAnchor { uint32_t id=0; Vec3 position{}; };
// Sim::load initializes stable one-based IDs from Scene::pos. Require fixed
// basalt and matching live material/position; exclude loose basalt, held grips,
// gate stakes and marker lamps. Matching a static authored index alone is not enough.
inline bool recoveryAnchorValid(const Scene& scene,const ParticleSample& p){
    if(!p.id||p.id>scene.phase.size()||p.id>scene.pos.size()||p.material!=2)return false;
    const auto phase=scene.phase[p.id-1];
    if((phase&255u)!=2||(phase&0xff00u)!=kFlagPinned)return false;
    const auto q=scene.pos[p.id-1];
    return std::isfinite(p.position.x)&&std::isfinite(p.position.y)&&std::isfinite(p.position.z)&&
        std::hypot(p.position.x-q.x,p.position.z-q.z)<=.015f&&std::abs(p.position.y-q.y)<=.015f;
}
inline std::optional<RecoveryAnchor> chooseRecoveryAnchor(const Scene& scene,const std::vector<ParticleSample>& stock,const Trial& t){
    std::optional<RecoveryAnchor> best;
    float score=0;
    const float hx=std::cos(t.heading),hz=std::sin(t.heading);
    for(const auto& p:stock){
        const float dx=p.position.x-t.pos.x,dz=p.position.z-t.pos.z,d=std::hypot(dx,dz);
        if(!(d>Trial::winchStop+.05f&&d<=Trial::winchReach)||
           dx*hx+dz*hz<.80f*d||!recoveryAnchorValid(scene,p))continue;
        // Prefer well aligned stock at useful pulling distance, with deterministic ID ties.
        const float s=std::abs(d-1.45f)+1.5f*(1.f-(dx*hx+dz*hz)/d);
        if(!best||s<score||(s==score&&p.id<best->id)){best=RecoveryAnchor{p.id,p.position};score=s;}
    }
    return best;
}
struct RecoveryHold {
    bool held=false;
    std::optional<RecoveryAnchor> anchor;
    void clear(){held=false;anchor.reset();}
    // One selection per press. An invalid/lost attachment won't silently jump
    // to a different rock before the player releases and explicitly retries.
    const Vec3* update(const Scene& scene,const std::vector<ParticleSample>& stock,const Trial& t,const Controls& c){
        if(!c.winch){clear();return nullptr;}
        const bool eligible=t.workshop&&t.vehicle==Vehicle::SurveyBall&&t.end==End::Running&&!c.brake&&
            std::abs(c.drive)<.05f&&std::abs(c.steer)<.05f&&std::abs(t.velocity)<.05f;
        if(!held){held=true;if(eligible)anchor=chooseRecoveryAnchor(scene,stock,t);}
        if(!eligible){anchor.reset();return nullptr;}
        if(!anchor)return nullptr;
        auto found=std::find_if(stock.begin(),stock.end(),[&](const auto& p){return p.id==anchor->id;});
        if(found==stock.end()||!recoveryAnchorValid(scene,*found)||
           std::hypot(found->position.x-anchor->position.x,found->position.z-anchor->position.z)>.015f||
           std::abs(found->position.y-anchor->position.y)>.015f){anchor.reset();return nullptr;}
        return &anchor->position;
    }
};
}
