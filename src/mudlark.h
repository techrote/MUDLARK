// GPL-3.0-only. See LICENSING.md for the section 7 runtime linking permission.
#pragma once
#include "sim.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <optional>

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
enum class Course { Overburden, Terrace, Frost, RutAscent, SpillApron, BenchCollapse, SiltSwitchback };
enum class Vehicle { SurveyBall, RidgeBuggy, MarshCrawler };
// Race remains the default; Survey is an opt-in technical trial.
enum class TrialGoal { Race, Survey };
// Authored, unscored survey timing; separate from the built-in goal toggle.
enum class SurveyRule { Optional, BeforeFinish, AfterBench };
inline constexpr Vehicle nextVehicle(Vehicle v){return v==Vehicle::SurveyBall?Vehicle::RidgeBuggy:v==Vehicle::RidgeBuggy?Vehicle::MarshCrawler:Vehicle::SurveyBall;}
struct DriveProfile {
    const char* name;
    float highSpeed, wetSpeedLoss, reverseSpeed, accel, brake, lowSpeed, yaw, wheelbase, halfTrack, wheelRadius, wheelDrop;
    bool wheels;
};
inline constexpr DriveProfile profile(Vehicle v) {
    return v==Vehicle::MarshCrawler ? DriveProfile{"MARSH CRAWLER",2.05f,.48f,1.35f,3.8f,6.8f,1.25f,1.45f,.62f,.28f,.164f,.075f,true} : v==Vehicle::RidgeBuggy ?
        DriveProfile{"RIDGE BUGGY",3.75f,2.10f,1.15f,4.8f,5.8f,1.10f,2.0f,.60f,.245f,.192f,.075f,true} :
        DriveProfile{"SURVEY BALL",2.42f,.99f,1.05f,3.5f,6.2f,.95f,2.28f,0,0,radius,0,false};
}
constexpr std::array<Gate,4> terraceGates{{
    {-2.78f,-1.15f,.59f,"RAMP"},
    { 2.46f,-.69f,.70f,"SPUR"},
    { 3.36f, 1.10f,.67f,"BERM"},
    { -.52f, 1.14f,.72f,"FINISH"}
}};
constexpr Gate terraceMarker{-.14f,.10f,.38f,"BOG SURVEY"};
constexpr std::array<Gate,4> frostGates{{
    {-3.02f,-1.10f,.58f,"CREST"},
    {-.75f,-.63f,.75f,"GULLY"},
    {1.48f,-.05f,.72f,"RUNOUT"},
    {3.65f,.88f,.74f,"FINISH"}
}};
constexpr Gate frostMarker{.15f,.39f,.41f,"DRIFT SURVEY"};
constexpr std::array<Gate,4> spillGates{{
    {-1.86f,-.55f,.67f,"APRON"}, {2.40f,-.80f,.70f,"HAUL"},
    {3.45f,1.f,.67f,"TURN"}, {-.38f,1.23f,.72f,"FINISH"}
}};
constexpr std::array<Gate,4> benchGates{{
    {-1.60f,-.62f,.95f,"HIGH BENCH"}, {2.40f,-.80f,.70f,"HAUL"},
    {3.45f,1.f,.67f,"TURN"}, {-.38f,1.23f,.72f,"FINISH"}
}};
constexpr std::array<Gate,4> siltGates{{
    {-2.56f,-1.15f,.64f,"ENTRY"}, {-1.05f,1.14f,.70f,"SOUTH BANK"},
    {2.59f,-.72f,.70f,"NORTH CUT"}, {3.52f,1.15f,.72f,"WEIGHBRIDGE"}
}};
constexpr Gate siltMarker{.06f,.28f,.4f,"SILT SURVEY"};
inline const auto& courseGates(Course c) { return c==Course::SiltSwitchback?siltGates:c==Course::BenchCollapse?benchGates:c==Course::SpillApron?spillGates:c==Course::Frost?frostGates:c==Course::Terrace?terraceGates:gates; }
inline Gate courseMarker(Course c) { return c==Course::SiltSwitchback?siltMarker:c==Course::Frost?frostMarker:c==Course::Terrace?terraceMarker:marker; }
// Workshop patches replace finite loose grain columns at authored starts.
// Disabled patches are inert; later slots would be ambiguous, so overlap is refused.
enum class PatchMaterial { Off, Packed, Clay, Snow };
// Slot 6 is reserved for existing held tread. Slot 7 fits the solver's
// eight-material domain and is allocated only for a workshop snow recipe.
constexpr uint32_t workshopSnowMaterial=7;
static_assert(workshopSnowMaterial<kMaxMaterials);
inline constexpr bool groundMaterial(uint32_t m){return m<=2||m==workshopSnowMaterial;}
inline constexpr bool softGroundMaterial(uint32_t m){return m==1||m==workshopSnowMaterial;}
// Direction is the high end of an authored finite loose-stock ramp.
enum class PatchProfile { Flat, RiseEast, RiseSouth, RiseWest, RiseNorth, ChannelEastWest, ChannelNorthSouth, Crown, Bowl };
inline constexpr bool channelProfile(PatchProfile p){return p==PatchProfile::ChannelEastWest||p==PatchProfile::ChannelNorthSouth;}
inline constexpr bool radialProfile(PatchProfile p){return p==PatchProfile::Crown||p==PatchProfile::Bowl;}
inline constexpr int patchMaxLayers(PatchProfile p){return channelProfile(p)||radialProfile(p)?10:5;}
inline constexpr PatchProfile nextPatchProfile(PatchProfile p){return static_cast<PatchProfile>((int(p)+1)%9);}

enum class PatchFootprint { Round, LongEastWest, LongNorthSouth };
inline constexpr PatchFootprint nextPatchFootprint(PatchFootprint p){return static_cast<PatchFootprint>((int(p)+1)%3);}

struct TerrainPatch {
    float x=0,z=0,radius=.55f;
    PatchMaterial material=PatchMaterial::Off;
    int layers=3;
    PatchProfile shape=PatchProfile::Flat;
    PatchFootprint footprint=PatchFootprint::Round;
    float radiusX()const{return radius*(footprint==PatchFootprint::LongNorthSouth?.45f:1.f);}
    float radiusZ()const{return radius*(footprint==PatchFootprint::LongEastWest?.45f:1.f);}
    bool contains(float px,float pz)const{
        if(footprint==PatchFootprint::Round)return std::hypot(px-x,pz-z)<=radius;
        return std::hypot((px-x)/radiusX(),(pz-z)/radiusZ())<=1.f;
    }
    // +X is east and +Z is south in the overhead map. One layer at the low edge,
    // up to the selected maximum at the high edge; deterministic integer columns.
    std::array<float,2> riseDirection()const {
        switch(shape){
        case PatchProfile::RiseEast:return {1,0};
        case PatchProfile::RiseSouth:return {0,1};
        case PatchProfile::RiseWest:return {-1,0};
        case PatchProfile::RiseNorth:return {0,-1};
        default:return {0,0};
        }
    }
    int depthAt(float px,float pz)const {
        if(shape==PatchProfile::Flat)return layers;
        if(channelProfile(shape)){
            // A low central lane and two finite loose shoulders; oriented
            // along the named axis. Nothing is pinned or added below the floor.
            const float cross=std::abs(shape==PatchProfile::ChannelEastWest?(pz-z)/radiusZ():(px-x)/radiusX());
            const float shoulder=std::clamp((cross-.20f)/.80f,0.f,1.f);
            return 1+int(std::floor(shoulder*(layers-1)+.5f));
        }
        if(radialProfile(shape)){
            // Normalized radius follows the authored ellipse. Crown high at
            // centre, Bowl high at the rim; low points remain one loose layer.
            const float r=std::clamp(std::hypot((px-x)/radiusX(),(pz-z)/radiusZ()),0.f,1.f);
            const float rise=shape==PatchProfile::Crown?1.f-r:r;
            return 1+int(std::floor(rise*(layers-1)+.5f));
        }
        const auto direction=riseDirection();
        const float along=footprint==PatchFootprint::Round?((px-x)*direction[0]+(pz-z)*direction[1])/radius:(px-x)*direction[0]/radiusX()+(pz-z)*direction[1]/radiusZ();
        const float fraction=std::clamp((along+1.f)*.5f,0.f,1.f);
        return 1+int(std::floor(fraction*(layers-1)+.5f));
    }
    bool covers(float px,float pz)const {
        return material!=PatchMaterial::Off && contains(px,pz);
    }
};
inline bool spoil(float x, float z) {
    const float a = (x+.16f)/2.42f, b = (z-.20f)/1.12f;
    return a*a+b*b < 1.f && z > -.70f;
}
inline bool overburdenRubble(float x,float z){
    const float road=std::abs(z+1.12f+.09f*std::sin(x*1.35f));
    return road>.55f&&(z< -1.65f||z>1.78f);
}
struct WorkshopRoute {
    std::array<Gate,4> points=gates;
    Gate survey{-.16f,.03f,.4f,marker.name};
    std::array<TerrainPatch,3> patches{{{-1.42f,-1.13f,.55f},{.95f,-.85f,.55f},{1.45f,.95f,.55f}}};
    float spawnX=start.x,spawnZ=start.z;
    int spawnFacing=0; // Eight authored headings, 0 = +X, +1 = +45° toward +Z.
    SurveyRule surveyRule=SurveyRule::Optional;
    Vec3 spawnPosition()const{return {spawnX,start.y,spawnZ};}
    float spawnHeading()const{return spawnFacing*0.7853981633974483f;}
    bool defaultSpawn()const{return spawnX==start.x&&spawnZ==start.z&&spawnFacing==0;}
    bool clearSpawn()const{
        if(!std::isfinite(spawnX)||!std::isfinite(spawnZ)||spawnFacing<0||spawnFacing>7)return false;
        // Preserve exact old recipe acceptance at the original spawn. All
        // authored alternatives are conservatively clear for all three rigs,
        // including the largest held tread footprint and the native terrain.
        if(defaultSpawn())return true;
        float c=std::cos(spawnHeading()),s=std::sin(spawnHeading());
        const float ex=.52f*std::abs(c)+.41f*std::abs(s),ez=.52f*std::abs(s)+.41f*std::abs(c);
        if(spawnX<minX+ex||spawnX>maxX-ex||spawnZ<minZ+ez||spawnZ>maxZ-ez)return false;
        // Same authored lattice and material predicates as overburden().
        // Keep wet and stationary rubble out of the padded starting tread
        // envelope; no hidden clearance collider or stock deletion.
        for(int iz=0;iz<82;++iz)for(int ix=0;ix<173;++ix){
            float x=minX+.10f+ix*.0518f,z=minZ+.09f+iz*.0518f;
            float dx=x-spawnX,dz=z-spawnZ;
            if(std::abs(dx*c+dz*s)<=.55f&&std::abs(dz*c-dx*s)<=.44f&&
               (spoil(x,z)||overburdenRubble(x,z)))return false;
        }
        return true;
    }
    bool placeSpawn(float x,float z,int facing){
        auto candidate=*this;candidate.spawnX=x;candidate.spawnZ=z;candidate.spawnFacing=facing;
        if(!candidate.valid())return false;
        *this=candidate;return true;
    }
    Gate& at(unsigned i){return i==4?survey:points.at(i);}
    const Gate& at(unsigned i)const{return i==4?survey:points.at(i);}
    bool valid()const {
        if(int(surveyRule)<0||int(surveyRule)>2||!clearSpawn())return false;
        const float startMargin=defaultSpawn()?.38f:.62f;
        for(unsigned i=0;i<5;++i) {
            const auto& g=at(i);
            if(!std::isfinite(g.x)||!std::isfinite(g.z)||!std::isfinite(g.radius)||
               g.radius<.25f||g.radius>.95f)return false;
            const float margin=g.radius+.16f;
            if(g.x<minX+margin||g.x>maxX-margin||g.z<minZ+margin||g.z>maxZ-margin)return false;
            if(std::hypot(g.x-spawnX,g.z-spawnZ)<g.radius+startMargin)return false;
            for(unsigned j=0;j<i;++j)
                if(std::hypot(g.x-at(j).x,g.z-at(j).z)<g.radius+at(j).radius+.12f)return false;
        }
        for(unsigned i=0;i<patches.size();++i){
            const auto& p=patches[i];
            if(!std::isfinite(p.x)||!std::isfinite(p.z)||!std::isfinite(p.radius)||
               p.radius<.25f||p.radius>1.05f||p.layers<1||p.layers>patchMaxLayers(p.shape)||
               int(p.material)<0||int(p.material)>3||int(p.shape)<0||int(p.shape)>8||int(p.footprint)<0||int(p.footprint)>2)return false;
            const float margin=p.radius+.18f;
            if(p.x<minX+margin||p.x>maxX-margin||p.z<minZ+margin||p.z>maxZ-margin||
               ((defaultSpawn()||p.material!=PatchMaterial::Off)&&
               std::hypot(p.x-spawnX,p.z-spawnZ)<p.radius+(defaultSpawn()?.48f:.62f)))return false;
            if(p.material!=PatchMaterial::Off)for(unsigned j=0;j<i;++j){
                const auto& other=patches[j];
                if(other.material!=PatchMaterial::Off&&
                   std::hypot(p.x-other.x,p.z-other.z)<p.radius+other.radius+.03f)return false;
            }
        }
        return true;
    }
    bool setPatch(unsigned i,const TerrainPatch& patch){
        if(i>=patches.size())return false;
        auto candidate=*this;candidate.patches[i]=patch;
        if(!candidate.valid())return false;
        *this=candidate;return true;
    }
    bool place(unsigned i,float x,float z,float r){
        if(i>4)return false;
        auto candidate=*this;
        auto& g=candidate.at(i);g.x=x;g.z=z;g.radius=r;
        if(!candidate.valid())return false;
        *this=candidate;return true;
    }
};
inline float frostBed(float x,float z) {
    // Actual pinned downslope support, with a shoulder ridge and smoother runout.
    float high=.32f*std::clamp((2.9f-x)/7.2f,0.f,1.f);
    float shoulder=.065f*std::max(0.f,1.f-std::abs(z+1.45f)/.62f);
    return .026f*std::floor((high+shoulder)/.026f+.5f);
}
inline bool frostSnow(float x,float z) {
    float a=(x+.14f)/2.5f,b=(z-.12f)/.95f;
    return a*a+b*b<1.f;
}
inline Vec3 courseStart(Course c) { return c==Course::Frost?Vec3{start.x,.64f,start.z}:start; }
// Authored terraces are physically built from pinned native grains, not a hidden collision map.
inline float terraceBed(float x,float z) {
    auto pulse=[](float v,float c,float r){return std::max(0.f,1.f-std::abs(v-c)/r);};
    float raised=.25f*pulse(x,-.15f,2.72f)*std::clamp((-z-.42f)/.65f,0.f,1.f);
    float berm=.18f*pulse(x,1.70f,2.7f)*std::clamp((z-.45f)/.68f,0.f,1.f);
    return .043f*std::floor((raised+berm)/.043f+.5f);
}
inline bool terraceMud(float x,float z) {
    const float a=(x+.12f)/2.35f,b=(z+.03f)/.80f;
    return a*a+b*b<1.f;
}

inline bool within(Vec3 p, Gate g) {
    return std::hypot(p.x-g.x, p.z-g.z) <= g.radius;
}

struct Controls {
    float drive=0, steer=0; // [-1,1]
    bool brake=false, lowRange=false, scrub=false, scrubSpin=true, handbrake=false, winch=false;
};
struct GroundFeedback { float targetY=.29f, wetFraction=0, surface=0; unsigned samples=0; float grade=0; float frontRise=0, rearRise=0; float pitch=0, roll=0, support=1; float leftWet=0,rightWet=0,leftSupport=1,rightSupport=1; bool trackSample=false; float leftContact=0,rightContact=0; bool contactSample=false; float frontObstruction=0,rearObstruction=0; float rearTreadContact=0; bool rearTreadSample=false; };
// Actual sampled clearance affects the kinematic drive policy, not a chassis force solve.
inline float obstructionScale(const GroundFeedback& g,float drive,bool lowRange){
    return 1.f-(lowRange?.65f:.96f)*std::clamp(drive<0?g.rearObstruction:g.frontObstruction,0.f,1.f);
}
inline float rutResistance(const GroundFeedback& g, float drive) {
    // Bounded terrain-sampled resistance, not a measured contact impulse.
    float lip=drive<0?g.rearRise:g.frontRise;
    return std::clamp((lip-.025f)/.15f,0.f,1.f)*std::clamp(g.wetFraction,0.f,1.f);
}
struct Trial {
    Vec3 pos=start;
    Course course=Course::Overburden;
    bool workshop=false;
    TrialGoal goal=TrialGoal::Race;
    bool retainedTerrain=false;
    WorkshopRoute route;
    bool needsSurvey()const{return !surveyed&&(workshop?route.surveyRule!=SurveyRule::Optional:goal==TrialGoal::Survey);}
    bool surveyAvailable()const{return !workshop||route.surveyRule!=SurveyRule::AfterBench||next>=1;}
    bool lockedGate(int i)const{
        if(!needsSurvey()||i!=next)return false;
        return workshop&&route.surveyRule==SurveyRule::AfterBench?i==1:i==int(gates.size())-1;
    }
    bool chooseGoal(TrialGoal nextGoal){
        if(workshop||ticks!=0||end!=End::Running||nextGoal==goal)return false;
        goal=nextGoal;return true;
    }
    const std::array<Gate,4>& activeGates()const{return workshop?route.points:courseGates(course);}
    Gate activeMarker()const{return workshop?route.survey:courseMarker(course);}
    Vehicle vehicle=Vehicle::SurveyBall;
    float pitch=0,roll=0,wheelTurn=0,rearWheelTurn=0,steerAngle=0;
    bool handbrakeActive=false,winchActive=false;
    float winchSpeed=0;
    static constexpr float winchReach=1.80f, winchStop=.66f;
    float leftTrack=0,rightTrack=0,leftTravel=0,rightTravel=0; bool scrubActive=false,pivotScrubActive=false;
    float heading=0, velocity=0; // +X, m/s
    int next=0, ticks=0, spoilTicks=0;
    bool surveyed=false;
    std::array<int,gates.size()> splits{};
    End end=End::Running;

    // Optional measured support/traction changes the kinematic driver; the default editor mode retains authored handling.
    void advance(Controls controls, SimParams& sim, const GroundFeedback* feedback=nullptr,const Vec3* winchAnchor=nullptr) {
        const auto v=profile(vehicle);
        sim.ball=!v.wheels;
        sim.ballRadius=radius;
        sim.ballFrom=sim.ballTo=pos;
        if(end!=End::Running) return;
        controls.drive=std::clamp(controls.drive,-1.f,1.f);
        controls.steer=std::clamp(controls.steer,-1.f,1.f);
        ++ticks;
        const bool wet=course==Course::Frost?frostSnow(pos.x,pos.z):course==Course::Terrace?terraceMud(pos.x,pos.z):spoil(pos.x,pos.z);
        const float drag=feedback ? std::clamp(feedback->wetFraction,0.f,1.f) : float(wet);
        spoilTicks+=wet;
        float desired=controls.brake ? 0.f :
            controls.drive * (controls.drive<0 ? 1.05f : (feedback ? 2.42f-.99f*drag : wet ? 1.43f : 2.42f));
        if(course==Course::Frost&&feedback&&!controls.brake){
            // Loose snow limits drive and steering; gravity assists descending firm ground.
            const float uphill=std::clamp(feedback->grade*(controls.drive<0?-1.f:1.f),-.30f,.45f);
            if(controls.drive>0)desired=controls.drive*(3.05f-1.35f*drag);
            desired*=std::clamp(1.f-1.7f*uphill,.52f,1.42f);
        }
        if(course==Course::Terrace&&feedback&&!controls.brake){
            const float uphill=std::clamp(feedback->grade*(controls.drive<0?-1.f:1.f),-.30f,.45f);
            // Bounded live ground effect: uphill is expensive; deep wet stock amplifies the loss.
            desired*=std::clamp(1.f-1.15f*uphill-.25f*drag,.40f,1.25f);
        }
        // Low range trades traversal speed for maintaining crawl at a measured loose bank.
        // Both ranges respond to the same live material and directional rim; no hidden collider.
        const float rim=feedback?rutResistance(*feedback,controls.drive):0.f;
        const float clearance=feedback&&course==Course::SpillApron?obstructionScale(*feedback,controls.drive,controls.lowRange):1.f;
        desired*=clearance;
        if(feedback&&!controls.brake){
            if(controls.lowRange)desired=std::clamp(desired,-.95f,.95f)*(1.f-.12f*rim);
            else desired*=1.f-.75f*rim;
        }
        const float accel=feedback ? (controls.lowRange?4.2f:3.5f)-1.1f*drag : wet ? 2.4f : 3.5f;
        scrubActive=false;pivotScrubActive=false;handbrakeActive=false;winchActive=false;winchSpeed=0;
        if(vehicle==Vehicle::MarshCrawler){
            float support=feedback?std::clamp(feedback->support,0.f,1.f):1.f;
            float cap=controls.lowRange?v.lowSpeed:v.highSpeed-v.wetSpeedLoss*drag;
            float steer=controls.steer*.79f;
            float grade=feedback?feedback->grade*(controls.drive<0?-1.f:1.f):0.f;
            float drive=controls.drive*cap*clearance*std::clamp(1.f-.65f*grade,.7f,1.15f)*(1.f-(controls.lowRange?.09f:.36f)*rim);
            float limit=controls.lowRange?1.45f:cap;
            // Deliberate slow tread scrub is independent of the speed range.
            // Only nearby actual pads (or the solver floor) permit scrub drive;
            // no support means no artificial forward bite.
            scrubActive=controls.scrub&&!controls.brake&&std::abs(controls.drive)>.05f&&feedback&&feedback->contactSample;
            // With B held and no throttle, steering requests a slow in-place
            // recovery scrub. Both actual pad lanes must touch; the weaker
            // contact sets the same magnitude for each opposed tread.
            const bool pivotRequested=controls.scrub&&!controls.brake&&
                std::abs(controls.drive)<=.05f&&std::abs(controls.steer)>.05f;
            pivotScrubActive=pivotRequested&&feedback&&feedback->contactSample&&
                feedback->leftContact>=.25f&&feedback->rightContact>=.25f;
            if(scrubActive){
                limit=.42f;
                drive=std::clamp(drive,-limit,limit);
                steer=std::clamp(steer,-.22f,.22f);
            }
            float grip=(.65f+.35f*support)*(1.f-.20f*drag);
            float rate=(controls.brake?v.brake:v.accel)*grip*stepTime;
            float l=controls.brake?0.f:std::clamp(drive+steer,-limit,limit);
            float r=controls.brake?0.f:std::clamp(drive-steer,-limit,limit);
            // Each side has its own live terrain load. Low range trades top speed
            // for a much smaller side-load loss; countersteer remains available.
            if(feedback&&feedback->trackSample){
                auto sideLoss=[&](float wet,float supported){
                    return (1.f-(controls.lowRange?.10f:.38f)*std::clamp(wet,0.f,1.f))*
                        (.62f+.38f*std::clamp(supported,0.f,1.f));
                };
                l*=sideLoss(feedback->leftWet,feedback->leftSupport);
                r*=sideLoss(feedback->rightWet,feedback->rightSupport);
            }
            if(scrubActive){
                l*=std::min(1.f,feedback->leftContact*4.f);
                r*=std::min(1.f,feedback->rightContact*4.f);
            }
            if(pivotRequested){
                // Refuse unsupported rotation rather than falling back to the
                // ordinary kinematic pivot. Apply no asymmetric translation.
                const float paired=pivotScrubActive?.30f*controls.steer*
                    std::min(feedback->leftContact,feedback->rightContact)*
                    (1.f-.30f*std::max(feedback->leftWet,feedback->rightWet)):0.f;
                l=paired;r=-paired;
            }
            leftTrack+=std::clamp(l-leftTrack,-rate,rate);rightTrack+=std::clamp(r-rightTrack,-rate,rate);
            velocity=(leftTrack+rightTrack)*.5f;
            heading=std::remainder(heading+std::clamp((leftTrack-rightTrack)/(2*v.halfTrack),-v.yaw,v.yaw)*grip*stepTime,6.2831853f);
            // B adds repeatable scrub to the real tread grips rather than boosting chassis speed.
            // Wheels and legacy sphere retain their own policy; brake overrides B.
            float lSpin=scrubActive&&controls.scrubSpin&&feedback->leftContact>0 ? controls.drive*1.8f : 0.f;
            float rSpin=scrubActive&&controls.scrubSpin&&feedback->rightContact>0 ? controls.drive*1.8f : 0.f;
            if(pivotScrubActive&&controls.scrubSpin){
                // Real existing tread grips countercycle at bounded rate;
                // spin is not added to the chassis translational velocity.
                lSpin=controls.steer*1.8f*std::min(feedback->leftContact,feedback->rightContact);
                rSpin=-lSpin;
            }
            leftTravel=std::remainder(leftTravel+(leftTrack*stepTime/.24f+lSpin*stepTime),6.2831853f);
            rightTravel=std::remainder(rightTravel+(rightTrack*stepTime/.24f+rSpin*stepTime),6.2831853f);
            if(feedback){pitch+=std::clamp(feedback->pitch-pitch,-.025f,.025f);roll+=std::clamp(feedback->roll-roll,-.025f,.025f);}
        }else if(v.wheels){
            // A different drive policy: speed and steering retain momentum; wheel-lane
            // wetness, broad bank and support loss trade speed for traction. Kinematic.
            const float support=feedback?std::clamp(feedback->support,0.f,1.f):1.f;
            const float grip=(1.f-.42f*drag)*(.40f+.60f*support);
            float target=controls.drive*(controls.drive<0?v.reverseSpeed:v.highSpeed-v.wetSpeedLoss*drag);
            if(feedback) {
                float grade=feedback->grade*(controls.drive<0?-1.f:1.f);
                target*=std::clamp(1.f-1.35f*grade,.48f,1.25f);
                if(controls.lowRange) target=std::clamp(target,-v.lowSpeed,v.lowSpeed)*(1.f-.18f*rim);
                else target*=1.f-.83f*rim;
            }
            target*=clearance;
            // Arcade rear-tread brake: only a supported buggy in high
            // range can trade forward momentum for a tighter turn. Holding it at rest prevents launch. No in-place spin,
            // free acceleration or unmeasured torque/impulse is asserted.
            handbrakeActive=controls.handbrake&&!controls.brake&&!controls.lowRange
                &&controls.drive>=0.f&&velocity>=0.f&&feedback
                &&feedback->rearTreadSample&&feedback->rearTreadContact>=.5f
                &&feedback->samples>=8&&support>=.50f&&drag<.80f;
            if(controls.brake||handbrakeActive)target=0;
            const float acceleration=(controls.lowRange?v.accel*1.12f:v.accel)*grip;
            const float delta=(controls.brake?v.brake*grip:handbrakeActive?3.0f*grip:acceleration)*stepTime;
            velocity+=std::clamp(target-velocity,-delta,delta);
            // Rack steering changes at a bounded rate. Forward speed and traction
            // drive yaw; unlike the sphere, turning in place is unavailable.
            const float wanted=controls.steer*.60f;
            steerAngle+=std::clamp(wanted-steerAngle,-2.8f*stepTime,2.8f*stepTime);
            const bool tightTurn=handbrakeActive&&velocity>.65f;
            const float turnGain=tightTurn?1.85f:1.f;
            const float yaw=std::clamp(turnGain*velocity*std::tan(steerAngle)/v.wheelbase,
                -v.yaw*(tightTurn?1.35f:1.f),v.yaw*(tightTurn?1.35f:1.f))*grip;
            heading=std::remainder(heading+yaw*stepTime,6.2831853f);
            const float treadStep=velocity*stepTime/v.wheelRadius;
            wheelTurn=std::remainder(wheelTurn+treadStep,6.2831853f);
            if(!handbrakeActive)rearWheelTurn=std::remainder(rearWheelTurn+treadStep,6.2831853f);
            if(feedback){
                pitch+=std::clamp(feedback->pitch-pitch,-.025f,.025f);
                roll+=std::clamp(feedback->roll-roll,-.025f,.025f);
            }
        }else{
            const float delta=(controls.brake ? 6.2f : accel)*stepTime;
            velocity+=std::clamp(desired-velocity,-delta,delta);
            const float yawRate=(feedback ? 2.28f-.73f*drag : wet ? 1.55f : 2.28f) * (.36f+.64f*std::min(1.f,std::abs(velocity)));
            heading=std::remainder(heading + controls.steer*yawRate*stepTime*(velocity<-.05f?-1.f:1.f),6.2831853f);
        }
        pos.x+=std::cos(heading)*velocity*stepTime;
        pos.z+=std::sin(heading)*velocity*stepTime;
        // Workshop Survey Ball recovery experiment. No hidden rigid cable force:
        // the same swept native collider advances a bounded, grounded planar
        // step toward a verified fixed basalt attachment. Never raise the ball
        // or advance a gate by winching, and never affect ranked course controls.
        if(workshop&&vehicle==Vehicle::SurveyBall&&controls.winch&&winchAnchor&&feedback&&
           !controls.brake&&std::abs(controls.drive)<.05f&&std::abs(controls.steer)<.05f&&
           std::abs(velocity)<.05f&&feedback->samples>=8&&
           pos.y<=feedback->targetY+.055f){
            const float dx=winchAnchor->x-pos.x,dz=winchAnchor->z-pos.z;
            const float d=std::hypot(dx,dz),rim=std::max(0.f,feedback->frontRise);
            if(d>winchStop&&d<=winchReach&&rim<.20f){
                const float amount=std::min(d-winchStop,.65f*stepTime*std::clamp(1.f-3.f*rim,.4f,1.f));
                const float x=pos.x+dx*amount/d,z=pos.z+dz*amount/d;
                if(x>=minX+.10f&&x<=maxX-.10f&&z>=minZ+.10f&&z<=maxZ-.10f){
                    pos.x=x;pos.z=z;winchActive=true;winchSpeed=amount/stepTime;
                }
            }
        }
        const float deck=feedback?feedback->targetY:spoil(pos.x,pos.z) ? .267f : .29f;
        pos.y+=std::clamp(deck-pos.y,-.035f,.035f)*.36f;
        sim.ballTo=pos;
        if(pos.x<minX+.10f || pos.x>maxX-.10f || pos.z<minZ+.1f || pos.z>maxZ-.10f) {
            end=End::Boundary; return;
        }
        if(ticks>=60*75) { end=End::Timeout; return; }
        if(controls.winch&&winchAnchor&&workshop&&vehicle==Vehicle::SurveyBall&&winchActive)return;
        if(std::abs(velocity)<.04f) return;
        if(surveyAvailable()&&within(pos,activeMarker())) surveyed=true;
        // The elevated checkpoint is valid only on sampled native terrain.
        // No scripted collapse timer, hidden floor, or completion by passing beneath it.
        const bool supported = course!=Course::BenchCollapse||next!=0||
            (feedback&&feedback->samples>=8&&feedback->surface>=.21f&&pos.y>=.43f);
        // A technical survey trial requires actually visiting its existing marker.
        // Reaching FINISH early leaves the trial running; the player can turn back.
        const bool goalReady=!lockedGate(next);
        if(goalReady&&supported&&within(pos,activeGates()[next])) {
            splits[next]=ticks;
            ++next;
            if(next==int(gates.size())) end=End::Complete;
        }
    }
};

// Session results are keyed by authored course, vehicle, objective and
// fresh/retained terrain. A disturbed retry or re-lap cannot improve a
// fresh-start record. Retained stock itself varies; this is a casual best,
// not deterministic replay or an equivalently conditioned competition.
using CheckpointTrace=std::array<int,gates.size()>;
inline bool validCheckpointTrace(int total,const CheckpointTrace& trace){
    // Older timing-only records deliberately leave every checkpoint unknown.
    if(trace==CheckpointTrace{})return total>=0;
    if(total<=0||trace.back()!=total)return false;
    int prior=0;
    for(int tick:trace){if(tick<=prior)return false;prior=tick;}
    return true;
}
inline std::optional<int> checkpointPaceDelta(const Trial& t,const CheckpointTrace& reference){
    if(t.workshop||t.next<=0||t.next>int(gates.size())||reference.back()<=0||
       !validCheckpointTrace(reference.back(),reference))return std::nullopt;
    int prior=0;
    for(int i=0;i<t.next;++i){if(t.splits[i]<=prior||t.splits[i]>t.ticks)return std::nullopt;prior=t.splits[i];}
    // Cumulative elapsed tick difference at the most recently reached gate.
    // Comparing a single completed PB, never stitching faster sectors.
    return t.splits[t.next-1]-reference[t.next-1];
}
// Optional three-stage fresh-ground expedition. Each stage is a genuine
// completed trial; no cross-course stock transfer or fabricated points.
// Session-only, independent of the ordinary local record file.
struct CircuitStage { Course course; TrialGoal goal; };
inline constexpr std::array<CircuitStage,3> circuitStages{{
    {Course::Overburden,TrialGoal::Race},
    {Course::Terrace,TrialGoal::Survey},
    {Course::Frost,TrialGoal::Race}
}};
struct FieldCircuit {
    bool active=false;
    size_t stage=0;
    std::array<int,circuitStages.size()> finishes{};
    void start(){*this={};active=true;}
    void cancel(){*this={};}
    bool complete()const{return active&&stage==circuitStages.size()-1&&finishes.back()>0;}
    int total()const{int ticks=0;for(int t:finishes)ticks+=t;return ticks;}
    bool accept(const Trial& t){
        if(!active||stage>=circuitStages.size()||finishes[stage]||t.workshop||t.retainedTerrain||
           t.vehicle!=Vehicle::SurveyBall||t.end!=End::Complete||t.next!=int(gates.size())||
           t.course!=circuitStages[stage].course||t.goal!=circuitStages[stage].goal||
           (t.goal==TrialGoal::Survey&&!t.surveyed)||t.ticks<=0||t.ticks>=60*75||
           !validCheckpointTrace(t.ticks,t.splits)||t.splits.back()!=t.ticks)return false;
        finishes[stage]=t.ticks;return true;
    }
    bool next(){
        if(!active||!finishes[stage]||stage+1>=circuitStages.size())return false;
        ++stage;return true;
    }
};
struct CourseRecords {
    std::array<std::array<std::array<std::array<int,2>,2>,3>,7> best{};
    std::array<std::array<std::array<std::array<CheckpointTrace,2>,2>,3>,7> trace{};
    CheckpointTrace paceReference(const Trial& t)const {
        if(t.workshop)return {};
        const auto& c=trace.at(static_cast<size_t>(t.course)).at(static_cast<size_t>(t.vehicle))
            .at(static_cast<size_t>(t.goal)).at(t.retainedTerrain);
        return validCheckpointTrace(time(t.course,t.vehicle,t.goal,t.retainedTerrain),c)?c:CheckpointTrace{};
    }
    int time(Course c, Vehicle v,TrialGoal g=TrialGoal::Race,bool retained=false) const {
        return best.at(static_cast<size_t>(c)).at(static_cast<size_t>(v)).at(static_cast<size_t>(g)).at(retained);
    }
    bool finish(const Trial& t) {
        if(t.workshop || t.needsSurvey() || t.end!=End::Complete || t.next!=int(gates.size()) || t.ticks<=0 ||
           t.splits.back()!=t.ticks)return false;
        int prior=0;
        for(int split:t.splits){if(split<=prior)return false;prior=split;}
        auto& b=best.at(static_cast<size_t>(t.course)).at(static_cast<size_t>(t.vehicle))
            .at(static_cast<size_t>(t.goal)).at(t.retainedTerrain);
        if(b!=0&&b<=t.ticks)return false;
        b=t.ticks;
        trace.at(static_cast<size_t>(t.course)).at(static_cast<size_t>(t.vehicle))
            .at(static_cast<size_t>(t.goal)).at(t.retainedTerrain)=t.splits;
        return true;
    }
};

inline Scene overburden(const WorkshopRoute* layout=nullptr) {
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
    if(layout&&std::any_of(layout->patches.begin(),layout->patches.end(),[](const auto& p){return p.material==PatchMaterial::Snow;})){
        s.matCount=int(workshopSnowMaterial)+1;
        s.matName[workshopSnowMaterial]="Snow drift";
        auto& snow=s.mat[workshopSnowMaterial];
        snow.model=Model::Snow;snow.friction=.54f;snow.rolling=.24f;snow.density=.40f;
        snow.stick=.08f;snow.stickBreak=.08f;
        snow.color[0]=.84f;snow.color[1]=.93f;snow.color[2]=.97f;
    }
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
        const bool rubble=overburdenRubble(x,z);
        int layers=soft?4+(std::cos(2*x-z)>.4f):rubble?2:1;
        const TerrainPatch* patch=nullptr;
        if(layout&&!rubble)for(const auto& p:layout->patches)if(p.covers(x,z)){patch=&p;break;}
        if(!patch){
            for(int l=0;l<layers;++l)
                add(x+((l&1)? .010f:0.f),grain+l*.046f,z,grain,soft?1:rubble?2:0,rubble);
        }else{
            // Consume original column's seed sequence even when replacing its
            // depth. Independent new seed keeps all untouched grains identical.
            for(int l=0;l<layers;++l)rng=rng*1664525u+1013904223u;
            int material=patch->material==PatchMaterial::Snow?int(workshopSnowMaterial):patch->material==PatchMaterial::Clay?1:0;
            const int depth=patch->depthAt(x,z);
            for(int l=0;l<depth;++l){
                s.pos.push_back({x+(l&1)*.010f,grain+l*.046f,z,grain});
                s.vel.push_back({0,0,0,0});
                s.phase.push_back(makePhase(material,0,unsigned((ix*193+iz*47+l*131)&65535)));
            }
        }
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

// Native physical landmarks follow edited objectives. Explicit active patches
// change only loose terrain columns; existing pins and fresh reset are preserved.
inline Scene workshopScene(const WorkshopRoute& route) {
    Scene s=overburden(&route);
    for(size_t i=0;i<s.pos.size();++i){
        auto& p=s.pos[i]; const auto mat=s.phase[i]&255u;
        if(mat==3||mat==4) {
            for(size_t j=0;j<gates.size();++j){
                const auto& old=gates[j];const auto& target=route.points[j];
                if(std::abs(p.x-old.x)<.001f){
                    p.x=target.x;p.z=target.z+std::copysign(target.radius+.08f,p.z-old.z);
                    break;
                }
            }
        }else if(mat==5){
            const float scale=(route.survey.radius+.10f)/.50f;
            p.x=route.survey.x+(p.x-marker.x)*scale;
            p.z=route.survey.z+(p.z-marker.z)*scale;
        }
    }
    return s;
}

// A selectable finite-stock wet lip and dry shoulder. Unlike a hidden
// obstacle, every loose grain can be displaced by vehicle grips.
inline Scene rutAscent() {
    Scene s=overburden();
    for(size_t i=0;i<s.pos.size();++i){
        auto q=s.pos[i];
        if((s.phase[i]&255u)==0&&q.x>start.x-.35f&&q.x<start.x+1.2f&&std::abs(q.z-start.z)<.56f)
            s.phase[i]=(s.phase[i]&~255u)|1u;
    }
    for(int x=0;x<20;++x)for(int z=-10;z<=10;++z){
        float px=start.x+.26f+x*.052f,pz=start.z+z*.052f;
        int layers=1+int(4*std::max(0.f,1.f-std::abs(x-6.f)/8.f));
        for(int y=0;y<layers;++y){
            s.pos.push_back({px+(y&1)*.012f,.078f+y*.050f,pz,grain});
            s.vel.push_back({0,0,0,0});s.phase.push_back(makePhase(1,0,unsigned((x*37+z*17+y*131)&65535)));
        }
    }
    return s;
}

// Tall finite loose dry stock: native pile falls/spreads in the haul lane.
inline Scene spillApron() {
    Scene s=overburden();s.matName[0]="Loose quarry spoil";
    s.mat[0].friction=.52f;s.mat[0].rolling=.20f;
    for(size_t i=0;i<s.pos.size();++i){
        const auto mat=s.phase[i]&255u;if(mat!=3&&mat!=4)continue;
        for(size_t j=0;j<gates.size();++j){
            const auto& g=gates[j];const auto& target=spillGates[j];
            if(std::abs(s.pos[i].x-g.x)<.001f){
                s.pos[i].x=target.x;s.pos[i].z=target.z+std::copysign(target.radius+.08f,s.pos[i].z-g.z);break;
            }
        }
    }
    for(int x=0;x<17;++x)for(int z=0;z<19;++z){
        const float px=-3.42f+x*.052f,pz=-1.86f+z*.052f;
        const int layers=10+int(3*std::max(0.f,1.f-std::abs(x-8.f)/8.f));
        for(int y=0;y<layers;++y){
            s.pos.push_back({px+(y&1)*.010f,.078f+y*.050f,pz,grain});
            s.vel.push_back({0,0,0,0});s.phase.push_back(makePhase(0,0,unsigned((x*193+z*47+y*131)&65535)));
        }
    }
    return s;
}
// Twin finite-stock banks leave alternating bypasses; the route crosses the
// central silt rather than extending a scripted obstacle or a hidden floor.
inline Scene siltSwitchback() {
    Scene s=overburden();
    for(size_t i=0;i<s.pos.size();++i){
        const auto m=s.phase[i]&255u;if(m!=3&&m!=4)continue;
        for(size_t j=0;j<gates.size();++j){
            const auto& g=gates[j];const auto& target=siltGates[j];
            if(std::abs(s.pos[i].x-g.x)<.001f){
                s.pos[i].x=target.x;s.pos[i].z=target.z+std::copysign(target.radius+.08f,s.pos[i].z-g.z);break;
            }
        }
    }
    for(int bank=0;bank<2;++bank)for(int ix=0;ix<17;++ix)for(int iz=0;iz<21;++iz){
        const float x=(bank?1.03f:-2.10f)+ix*.052f,z=(bank?.34f:-.73f)+iz*.052f;
        const float taper=std::min(1.f,std::min({ix/4.f,(16-ix)/4.f,iz/4.f,(20-iz)/4.f}));
        const int layers=1+int(7*taper);
        for(int y=0;y<layers;++y){
            const int material=bank?0:1;
            s.pos.push_back({x+(y&1)*.010f,.252f+y*.050f,z,grain});
            s.vel.push_back({0,0,0,0});
            s.phase.push_back(makePhase(material,0,unsigned((bank*8191+ix*193+iz*47+y*131)&65535)));
        }
    }
    return s;
}
// A sacrificial raised bench with a permanent adjacent inspection shoulder.
inline Scene benchCollapse(bool held=false) {
    Scene s=overburden();
    s.pos.clear();s.vel.clear();s.phase.clear();
    s.matName[0]="Unconsolidated deck";s.mat[0].friction=.48f;s.mat[0].rolling=.16f;
    auto add=[&](float x,float y,float z,int mat,bool pin){
        size_t i=s.pos.size();
        s.pos.push_back({x,y,z,grain});s.vel.push_back({0,0,0,0});
        s.phase.push_back(makePhase(mat,pin?kFlagPinned:0,unsigned((i*193+37)&65535)));
    };
    for(int z=0;z<82;++z)for(int x=0;x<173;++x){
        float px=minX+.10f+x*.0518f,pz=minZ+.09f+z*.0518f;
        add(px,grain,pz,2,true);
        // Both lines share an access ramp. The inspection shoulder is raised
        // with permanent support; the opposite lane has a finite loose bed.
        if(px>-4.05f&&px<-0.70f&&pz>-1.78f&&pz<.89f){
            float level=.285f*std::min(std::clamp((px+4.05f)/.84f,0.f,1.f),
                                      std::clamp((-.70f-px)/.68f,0.f,1.f));
            if(px<-3.2f||pz>-.58f){
                for(int l=1;l<=int(level/.052f);++l)add(px,grain+l*.052f,pz,2,true);
            }
        }
    }
    // Held control changes only the pin bit of this identical stock.
    for(int x=0;x<46;++x)for(int z=0;z<23;++z){
        float px=-3.18f+x*.0518f,pz=-1.79f+z*.0518f;
        for(int l=0;l<2;++l)add(px+(l&1)*.006f,.268f+l*.052f,pz,0,held);
    }
    for(size_t i=0;i<benchGates.size();++i){
        auto g=benchGates[i];for(float side:{-1.f,1.f})for(int h=0;h<12;++h)
            add(g.x,grain+h*.049f,g.z+side*(g.radius+.08f),i==3?4:3,true);
    }
    return s;
}
inline Scene terrace() {
    Scene s;
    s.boxMin={minX,0,minZ}; s.boxMax={maxX,2.1f,maxZ};
    s.substeps=20; s.matCount=6;
    constexpr const char* names[]={"Crushed shale","Wet clay","Basalt terrace","Survey stakes","Finish posts","Survey lamp"};
    constexpr float palette[][3]={{.73f,.58f,.39f},{.32f,.16f,.10f},{.25f,.30f,.31f},{.98f,.69f,.17f},{.33f,.86f,.76f},{.43f,.69f,.94f}};
    for(int i=0;i<s.matCount;++i){s.matName[i]=names[i];for(int j=0;j<3;++j)s.mat[i].color[j]=palette[i][j];}
    s.mat[0].friction=.72f;s.mat[0].rolling=.45f;
    auto& mud=s.mat[1]; mud.model=Model::Mud;mud.friction=.72f;mud.rolling=.27f;
    mud.density=1.18f;mud.yield=94.f;mud.stick=.18f;mud.stickBreak=.09f;
    uint32_t rng=0x399b52c3;
    auto add=[&](float x,float y,float z,float r,int mat,bool pinned){
        rng=rng*1664525u+1013904223u;
        s.pos.push_back({x,y,z,r});s.vel.push_back({0,0,0,0});
        s.phase.push_back(makePhase(mat,pinned?kFlagPinned:0,rng>>16));
    };
    for(int iz=0;iz<82;++iz)for(int ix=0;ix<173;++ix){
        const float x=minX+.10f+ix*.0518f,z=minZ+.09f+iz*.0518f;
        const float h=terraceBed(x,z);
        const bool wet=terraceMud(x,z);
        // Fixed bed and actual exposed basalt risers on the contour; loose cover is simulated.
        if(h>.001f){
            add(x,grain+h,z,grain,2,true);
            const float lower=std::min(terraceBed(x-.052f,z),terraceBed(x,z-.052f));
            if(h-lower>.035f)add(x,grain+h-.043f,z,grain,2,true);
        }
        const float y=grain+h+(h>.001f?.052f:0.f);
        const int layers=wet?4:1;
        for(int l=0;l<layers;++l)add(x+(l%2)*.010f,y+l*.046f,z,grain,wet?1:0,false);
    }
    for(size_t i=0;i<terraceGates.size();++i){
        auto g=terraceGates[i];int mat=i+1==terraceGates.size()?4:3;
        for(float side:{-1.f,1.f})for(int h=0;h<12;++h){
            const float z=g.z+side*(g.radius+.08f);
            add(g.x,grain+terraceBed(g.x,z)+h*.049f,z,grain,mat,true);
        }
    }
    for(int i=0;i<30;++i){
        float a=i*(6.2831853f/30);
        add(terraceMarker.x+.50f*std::cos(a),.065f,terraceMarker.z+.50f*std::sin(a),grain,5,true);
    }
    return s;
}
inline Scene frost() {
    Scene s; s.boxMin={minX,0,minZ};s.boxMax={maxX,2.1f,maxZ};s.substeps=20;s.matCount=6;
    constexpr const char* names[]={"Loose slate gravel","Snow drift","Frozen stone","Survey stakes","Finish posts","Survey lamp"};
    constexpr float palette[][3]={{.41f,.48f,.52f},{.84f,.93f,.97f},{.19f,.27f,.35f},{.98f,.69f,.17f},{.33f,.86f,.76f},{.43f,.69f,.94f}};
    for(int i=0;i<s.matCount;++i){s.matName[i]=names[i];for(int j=0;j<3;++j)s.mat[i].color[j]=palette[i][j];}
    s.mat[0].friction=.46f;s.mat[0].rolling=.12f;
    auto& snow=s.mat[1];snow.model=Model::Snow;snow.friction=.54f;snow.rolling=.24f;snow.density=.40f;snow.stick=.08f;snow.stickBreak=.08f;
    uint32_t rng=0x4c3f296a;
    auto add=[&](float x,float y,float z,float r,int mat,bool pinned){
        rng=rng*1664525u+1013904223u;s.pos.push_back({x,y,z,r});s.vel.push_back({0,0,0,0});
        s.phase.push_back(makePhase(mat,pinned?kFlagPinned:0,rng>>16));
    };
    for(int iz=0;iz<82;++iz)for(int ix=0;ix<173;++ix){
        float x=minX+.1f+ix*.0518f,z=minZ+.09f+iz*.0518f,h=frostBed(x,z);
        bool drift=frostSnow(x,z);
        if(h>.001f)add(x,grain+h,z,grain,2,true);
        int layers=drift?3:1;
        for(int l=0;l<layers;++l)add(x+(l&1)*.010f,grain+h+(h>.001f?.052f:0.f)+l*.046f,z,grain,drift?1:0,false);
    }
    for(size_t i=0;i<frostGates.size();++i){
        auto g=frostGates[i];int mat=i+1==frostGates.size()?4:3;
        for(float side:{-1.f,1.f})for(int h=0;h<12;++h){
            float z=g.z+side*(g.radius+.08f);
            add(g.x,grain+frostBed(g.x,z)+h*.049f,z,grain,mat,true);
        }
    }
    for(int i=0;i<30;++i){float a=i*(6.2831853f/30);
        float x=frostMarker.x+.50f*std::cos(a),z=frostMarker.z+.50f*std::sin(a);
        add(x,frostBed(x,z)+.075f,z,grain,5,true);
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
