#pragma once
// Optional Rut Ascent technique objective. Uses only actual controller movement
// and the same sampled ground measurements; never feeds back into physics or PBs.
#include "mudlark.h"
namespace mudlark {
struct BankRun {
    static constexpr float climbGoal=.20f, sprintGoal=.85f;
    bool active=false, complete=false, missed=false;
    float climb=0, sprint=0, streak=0, frontier=start.x;
    int tick=0;
    static bool eligible(const Trial& t){
        return t.course==Course::RutAscent&&t.vehicle==Vehicle::SurveyBall&&!t.workshop&&!t.retainedTerrain&&t.goal==TrialGoal::Race;
    }
    void reset(const Trial& t){*this={};active=eligible(t);frontier=t.pos.x;}
    void observe(Vec3 before,int priorGate,const Trial& t,const Controls& c,const GroundFeedback* f){
        if(!active||complete||missed||!eligible(t)||t.ticks!=tick+1)return;
        tick=t.ticks;
        const float dx=t.pos.x-before.x,dz=t.pos.z-before.z;
        const float ahead=dx*std::cos(t.heading)+dz*std::sin(t.heading);
        const float distance=std::hypot(dx,dz);
        const bool driven=f&&f->samples>=8&&c.drive>.05f&&!c.brake&&
            std::isfinite(distance)&&ahead>0&&distance<=3.f*stepTime;
        if(priorGate==0){
            // Only new forward progress counts; repeated back-and-forth cannot
            // collect the same bank twice. Shallow/dry steps advance frontier too.
            const float fresh=std::max(0.f,t.pos.x-std::max(before.x,frontier));
            if(driven&&c.lowRange&&rutResistance(*f,c.drive)>=.12f)
                climb=std::min(climbGoal,climb+fresh);
            frontier=std::max(frontier,t.pos.x);
        }
        if(priorGate>=1&&climb>=climbGoal&&sprint<sprintGoal){
            if(driven&&!c.lowRange&&f->wetFraction<=.15f&&std::abs(t.velocity)>=1.4f){
                streak+=distance;sprint=std::min(sprintGoal,std::max(sprint,streak));
            }else streak=0;
        }
        if(t.end==End::Complete) {
            complete=t.next==4&&climb>=climbGoal&&sprint>=sprintGoal;
            missed=!complete;
        } else if(t.end!=End::Running||(t.next>=1&&climb<climbGoal)) missed=true;
    }
};
}
