// GPL-3.0-only. Separate targeted CUDA assay; no replay of the legacy routes.
#include "mudlark_workshop.h"
#include "mudlark_roster.h"
#include "fatal.h"
#include <cstdio>
#include <stdexcept>

static void require(bool value,const char* why){if(!value)throw std::runtime_error(why);}
int main() try{
    using namespace mudlark;
    setFatalQuiet(true);
    WorkshopRoute layout;
    require(layout.setPatch(0,{-1.42f,-1.13f,.70f,PatchMaterial::Clay,5}),"author clay bank");
    std::stringstream data;require(writeWorkshop(data,layout)&&readWorkshop(data,layout),"reopen authored native start");
    for(auto vehicle:{Vehicle::SurveyBall,Vehicle::MarshCrawler}){
        auto scene=workshopScene(layout);addVehicle(scene,vehicle,Course::Overburden);
        Sim sim;sim.load(scene,true);
        std::vector<ParticleSample> initial,particles,reset;
        sim.snapshot(initial,true);
        Trial t;t.vehicle=vehicle;t.workshop=true;t.route=layout;
        auto params=settings(scene);params.ballFrom=params.ballTo=t.pos;setVehiclePose(params,t);
        float maxWet=0,maxBed=0;
        for(int i=0;i<150&&t.end==End::Running;++i){
            sim.snapshot(particles);
            auto g=vehicle==Vehicle::MarshCrawler?measureTracks(particles,t):measureGround(particles,t.pos,t.heading);
            if(t.pos.x>-2.2f&&t.pos.x<-.6f){maxWet=std::max(maxWet,g.wetFraction);maxBed=std::max(maxBed,g.surface);}
            t.advance({1,0,false},params,&g);setVehiclePose(params,t);
            sim.step(params,scene.substeps);
        }
        sim.snapshot(particles,true);
        require(particles.size()==initial.size(),"finite authored stock");
        size_t shifted=0;
        for(size_t i=0;i<initial.size();++i){
            auto& a=initial[i];auto& b=particles[i];
            require(a.id==b.id&&std::isfinite(b.position.x+b.position.y+b.position.z),"valid native particle");
            if(a.material==1&&layout.patches[0].covers(a.position.x,a.position.z))
                shifted+=std::hypot(a.position.x-b.position.x,a.position.z-b.position.z)>.06f;
        }
        sim.reset();sim.snapshot(reset,true);
        require(reset.size()==initial.size(),"reset stock count");
        for(size_t i=0;i<initial.size();++i){
            auto& a=initial[i];auto& b=reset[i];
            require(a.id==b.id&&a.material==b.material&&std::hypot(a.position.x-b.position.x,a.position.z-b.position.z)+std::abs(a.position.y-b.position.y)<1e-6f,"authored reset mismatch");
        }
        printf("vehicle %d: %zu particles, x %.3f, sampled patch clay %.3f bed %.3f, %zu authored grains shifted\n",int(vehicle),initial.size(),t.pos.x,maxWet,maxBed,shifted);
        require(t.pos.x>-2.2f&&maxWet>.4f&&shifted>0,"actual native approach did not encounter authored material");
    }
    return 0;
}catch(const std::exception& e){fprintf(stderr,"%s\n",e.what());return 1;}
