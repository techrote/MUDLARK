// GPL-3.0-only. Separate targeted CUDA assay; no replay of the legacy routes.
#include "mudlark_workshop.h"
#include "mudlark_roster.h"
#include "fatal.h"
#include <cstdio>
#include <stdexcept>
#include <string_view>

static void require(bool value,const char* why){if(!value)throw std::runtime_error(why);}
static int snowWitness(){
    using namespace mudlark;
    WorkshopRoute layout;
    require(layout.setPatch(0,{-1.42f,-1.13f,.70f,PatchMaterial::Snow,4}),"author loose native snow");
    require(layout.setPatch(1,{.95f,-.85f,.55f,PatchMaterial::Clay,3}),"separate clay patch");
    auto packed=layout;auto patch=layout.patches[0];patch.material=PatchMaterial::Packed;
    require(packed.setPatch(0,patch),"matched packed recipe");
    std::stringstream data;WorkshopRoute reopened;
    require(writeWorkshop(data,layout)&&readWorkshop(data,reopened)&&sameWorkshop(layout,reopened),"reopen mixed native start");
    for(auto vehicle:{Vehicle::SurveyBall,Vehicle::MarshCrawler}){
        struct Result {std::vector<ParticleSample> initial,final;float soft=0;unsigned ticks=0;float x=0;};
        auto drive=[&](const WorkshopRoute& recipe,bool run){
            auto scene=workshopScene(recipe);addVehicle(scene,vehicle,Course::Overburden,&recipe);
            Sim sim;sim.load(scene,true);Result out;sim.snapshot(out.initial,true);
            Trial t;t.vehicle=vehicle;t.workshop=true;t.route=recipe;
            auto params=settings(scene);params.ballFrom=params.ballTo=t.pos;setVehiclePose(params,t);
            std::vector<ParticleSample> samples,reset;
            for(unsigned i=0;i<160;++i){
                sim.snapshot(samples);
                auto g=vehicle==Vehicle::MarshCrawler?measureTracks(samples,t):measureGround(samples,t.pos,t.heading);
                if(t.pos.x>-2.2f&&t.pos.x<-.65f)out.soft=std::max(out.soft,g.wetFraction);
                t.advance({run?1.f:0.f,0,false},params,&g);setVehiclePose(params,t);
                sim.step(params,scene.substeps);++out.ticks;
            }
            out.x=t.pos.x;sim.snapshot(out.final,true);require(!sim.stats().badParticles,"finite native solver");sim.reset();sim.snapshot(reset,true);
            require(out.final.size()==out.initial.size()&&reset.size()==out.initial.size(),"finite/reinitialized native stock");
            for(size_t i=0;i<reset.size();++i){
                const auto& a=out.initial[i];const auto& b=reset[i];const auto& c=out.final[i];
                require(a.id==b.id&&a.id==c.id&&a.material==b.material&&a.material==c.material&&
                    std::isfinite(c.position.x+c.position.y+c.position.z),"stable native identity");
                require(std::hypot(a.position.x-b.position.x,a.position.z-b.position.z)+std::abs(a.position.y-b.position.y)<1e-6f,"exact reset");
            }
            return out;
        };
        const auto driven=drive(reopened,true),idle=drive(reopened,false),firm=drive(packed,true);
        require(driven.ticks==idle.ticks&&driven.ticks==firm.ticks&&driven.initial.size()==firm.initial.size(),"matched duration and stock");
        unsigned snow=0,shifted=0,pins=0;
        for(size_t i=0;i<driven.initial.size();++i){
            const auto& a=driven.initial[i];const auto& b=driven.final[i];const auto& c=idle.final[i];
            if(a.material==workshopSnowMaterial){
                ++snow;shifted+=std::hypot(b.position.x-c.position.x,b.position.z-c.position.z)+std::abs(b.position.y-c.position.y)>.06f;
            }
            if(a.material>=2&&a.material<=5)
                pins+=std::hypot(a.position.x-b.position.x,a.position.z-b.position.z)+std::abs(a.position.y-b.position.y)>1e-5f;
        }
        printf("snow native vehicle %d: %zu stock; %u snow; %u moved vs idle; pins %u; drive x %.3f, firm x %.3f, soft %.3f/%.3f\n",
            int(vehicle),driven.initial.size(),snow,shifted,pins,driven.x,firm.x,driven.soft,firm.soft);
        require(snow>500&&shifted>0&&!pins&&driven.x>-2.2f&&driven.soft>.4f,"native drive encounters and displaces snow compared to idle");
    }
    return 0;
}
int main(int argc,char** argv) try{
    using namespace mudlark;
    setFatalQuiet(true);
    if(argc==2&&std::string_view(argv[1])=="--snow")return snowWitness();
    require(argc==1,"unknown witness option");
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
