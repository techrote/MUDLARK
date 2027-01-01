#include "drive.h"
#include "fatal.h"
#include <cstdio>
#include <stdexcept>
static void require(bool p,const char* what){if(!p) throw std::runtime_error(what);}
int main() try {
    using namespace mudlark;
    setFatalQuiet(true);
    const auto scene=overburden();
    Sim sim;
    sim.load(scene,true);
    std::vector<ParticleSample> original, cut, still, reset;
    sim.snapshot(original,true);
    const auto restore=[&]{sim.reset();};
    const auto frames=[&](bool driveCut,int duration){
        Trial t; auto p=settings(scene);
        evidence::Drive pilot(true);
        for(int i=0;i<duration;++i){
            if(driveCut && t.end==End::Running) t.advance(pilot.input(t),p);
            else p.ballFrom=p.ballTo=t.pos;
            sim.step(p,scene.substeps);
        }
        if(driveCut) require(t.end==End::Complete && t.surveyed,"native trial input did not finish");
    };
    constexpr int duration=580;
    restore(); frames(false,duration); sim.snapshot(still,true);
    restore(); frames(true,duration); sim.snapshot(cut,true);
    restore(); sim.snapshot(reset,true);
    require(cut.size()==still.size() && reset.size()==cut.size() && original.size()==cut.size(),"particle count changed");
    size_t altered=0, changedDepth=0, disturbedAnchor=0, resetMismatch=0;
    double heightDelta=0;
    for(size_t i=0;i<cut.size();++i){
        const auto& a=still[i]; const auto& b=cut[i]; const auto& before=original[i]; const auto& after=reset[i];
        require(a.id==b.id && before.id==after.id,"lost particle identity");
        const double lateral=std::hypot(a.position.x-b.position.x,a.position.z-b.position.z);
        const double delta=std::abs(a.position.y-b.position.y);
        require(std::isfinite(lateral+delta),"non-finite native terrain");
        if(a.material==1){altered+=lateral>.08; changedDepth+=delta>.035; heightDelta+=delta;}
        if(a.material>=2 && lateral+delta>1e-5) ++disturbedAnchor;
        if(std::hypot(before.position.x-after.position.x,before.position.z-after.position.z)+std::abs(before.position.y-after.position.y)>1e-6) ++resetMismatch;
    }
    printf("%zu grains; %zu wet grains displaced >8 cm; %zu height changes >3.5 cm; aggregate wet depth delta %.3f m; %zu moved pins; %zu reset mismatches\n",
        cut.size(),altered,changedDepth,heightDelta,disturbedAnchor,resetMismatch);
    require(altered>100 && changedDepth>100,"no persistent native rut above baseline drift");
    require(!disturbedAnchor && !resetMismatch,"anchors or retry changed");
    return 0;
} catch(const std::exception& x){fprintf(stderr,"%s\n",x.what()); return 1;}
