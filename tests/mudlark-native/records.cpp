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
    std::cout<<"record rules PASS\n";
}
