// GPL-3.0-only.
#include "mudlark_records.h"
#include <sstream>
#include <iostream>
using namespace mudlark;
int main(){
    CourseRecords records;
    Trial t;t.course=Course::Frost;t.vehicle=Vehicle::MarshCrawler;t.goal=TrialGoal::Survey;
    t.next=4;t.end=End::Complete;t.surveyed=true;t.ticks=200;t.splits={40,80,120,200};
    if(!records.finish(t))return 1;
    std::stringstream s;if(!writeRecords(s,records))return 2;
    CourseRecords fresh;if(!readRecords(s,fresh)||fresh.best!=records.best)return 3;
    if(fresh.time(t.course,t.vehicle,t.goal)!=200||fresh.time(t.course,t.vehicle)!=0)return 4;
    if(fresh.finish(t))return 5;
    t.ticks=190;t.splits.back()=190;t.workshop=true;if(fresh.finish(t))return 6;
    t.workshop=false;if(!fresh.finish(t))return 7;
    auto prior=fresh.best;
    std::stringstream legacy;legacy<<"MUDLARK_RECORDS 1\n";
    for(size_t i=0;i<6;++i)for(const auto& v:fresh.best[i])for(const auto& g:v)for(int a:g)legacy<<a<<"\n";
    CourseRecords migrated;if(!readRecords(legacy,migrated)||migrated.best!=fresh.best)return 11;
    t.course=Course::SiltSwitchback;if(!migrated.finish(t))return 12;
    std::stringstream updated;writeRecords(updated,migrated);CourseRecords all;
    if(!readRecords(updated,all)||all.best!=migrated.best||all.time(Course::SiltSwitchback,t.vehicle,t.goal)!=190)return 13;
    for(const char* invalid:{"MUDLARK_RECORDS 2","MUDLARK_RECORDS 1 -1","MUDLARK_RECORDS 1 4500","MUDLARK_RECORDS 1 0"}){
        std::istringstream bad(invalid);if(readRecords(bad,fresh)||fresh.best!=prior)return 8;
    }
    std::stringstream trail;writeRecords(trail,fresh);trail<<"garbage";if(readRecords(trail,fresh)||fresh.best!=prior)return 9;
    auto impossible=fresh;impossible.best[0][1][0][1]=30;std::stringstream illegal;writeRecords(illegal,impossible);if(readRecords(illegal,fresh)||fresh.best!=prior)return 10;
    // The PB trace belongs to one best finish, not a mix of faster sectors.
    if(fresh.paceReference(t)!=CheckpointTrace{})return 14; // different course
    t.course=Course::Frost;
    if(fresh.paceReference(t)!=CheckpointTrace{40,80,120,190})return 15;
    const auto reference=fresh.paceReference(t);
    Trial active=t;active.next=2;active.ticks=91;active.end=End::Running;active.splits={35,87,0,0};
    if(checkpointPaceDelta(active,reference)!=7)return 16;
    active.next=1;if(checkpointPaceDelta(active,reference)!=-5)return 17;
    active.next=0;if(checkpointPaceDelta(active,reference))return 18;
    active.next=2;active.workshop=true;if(checkpointPaceDelta(active,reference)||fresh.paceReference(active)!=CheckpointTrace{})return 19;
    active.workshop=false;active.splits[1]=34;if(checkpointPaceDelta(active,reference))return 20;
    if(migrated.paceReference(t)!=CheckpointTrace{}||migrated.time(t.course,t.vehicle,t.goal)!=190)return 21;
    // v2 time-only migration retains every total and never invents sector data.
    std::stringstream v2;v2<<"MUDLARK_RECORDS 2\n";
    for(const auto& c:fresh.best)for(const auto& v:c)for(const auto& g:v)for(int b:g)v2<<b<<"\n";
    CourseRecords legacy2;if(!readRecords(v2,legacy2)||legacy2.best!=fresh.best||legacy2.paceReference(t)!=CheckpointTrace{})return 22;
    if(legacy2.finish(t)||legacy2.paceReference(t)!=CheckpointTrace{})return 23;
    t.ticks=180;t.splits={45,82,122,180};
    if(!fresh.finish(t)||fresh.paceReference(t)!=t.splits||reference!=CheckpointTrace{40,80,120,190})return 24;
    // Slower overall despite a faster first checkpoint cannot replace any trace.
    Trial slower=t;slower.ticks=185;slower.splits={30,70,110,185};
    if(fresh.finish(slower)||fresh.paceReference(t)!=t.splits)return 25;
    t.retainedTerrain=true;t.vehicle=Vehicle::SurveyBall;t.ticks=191;t.splits={50,90,130,191};
    if(fresh.paceReference(t)!=CheckpointTrace{}||!fresh.finish(t)||fresh.paceReference(t)!=t.splits)return 26;
    auto different=t;different.retainedTerrain=false;
    if(fresh.paceReference(different)!=CheckpointTrace{})return 27;
    different=t;different.goal=TrialGoal::Race;
    if(fresh.paceReference(different)!=CheckpointTrace{})return 28;
    std::stringstream roundTrip;if(!writeRecords(roundTrip,fresh)||!roundTrip.str().starts_with("MUDLARK_RECORDS 3\n"))return 29;
    CourseRecords round;if(!readRecords(roundTrip,round)||round.best!=fresh.best||round.trace!=fresh.trace)return 30;
    const auto saved=round;
    for(auto badTrace:{CheckpointTrace{0,90,130,191},CheckpointTrace{50,90,90,191},CheckpointTrace{50,90,130,190},CheckpointTrace{-1,90,130,191}}){
        auto bad=round;bad.trace[size_t(t.course)][size_t(t.vehicle)][size_t(t.goal)][1]=badTrace;
        std::stringstream f;writeRecords(f,bad);if(readRecords(f,round)||round.best!=saved.best||round.trace!=saved.trace)return 31;
    }
    auto orphan=round;orphan.trace[0][0][0][0]={1,2,3,4};std::stringstream orphanFile;writeRecords(orphanFile,orphan);
    if(readRecords(orphanFile,round)||round.best!=saved.best||round.trace!=saved.trace)return 32;
    std::cout<<"record rules and frozen PB checkpoint pace PASS (v1/v2/v3, exact trace and refusal)\n";
}
