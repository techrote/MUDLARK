// GPL-3.0-only. Local built-in trial records.
#pragma once
#include "mudlark.h"
#include <istream>
#include <ostream>
#include <string>
namespace mudlark {
inline bool writeRecords(std::ostream& out,const CourseRecords& records){
    out<<"MUDLARK_RECORDS 3\n";
    for(size_t c=0;c<records.best.size();++c)for(size_t v=0;v<3;++v)for(size_t g=0;g<2;++g)for(size_t r=0;r<2;++r){
        out<<records.best[c][v][g][r];
        for(int tick:records.trace[c][v][g][r])out<<' '<<tick;
        out<<'\n';
    }
    return bool(out);
}
inline bool readRecords(std::istream& in,CourseRecords& records){
    std::string key;int version=0;
    if(!(in>>key>>version)||key!="MUDLARK_RECORDS"||(version!=1&&version!=2&&version!=3))return false;
    CourseRecords candidate;
    for(size_t c=0;c<(version==1?6:candidate.best.size());++c)for(size_t v=0;v<3;++v)for(size_t g=0;g<2;++g)for(size_t r=0;r<2;++r){
        auto& total=candidate.best[c][v][g][r];
        auto& trace=candidate.trace[c][v][g][r];
        if(!(in>>total)||total<0||total>=60*75)return false;
        if(version==3)for(auto& tick:trace)if(!(in>>tick))return false;
        if(!validCheckpointTrace(total,trace))return false;
    }
    for(const auto& c:candidate.best)for(unsigned v=1;v<3;++v)for(const auto& g:c[v])if(g[1])return false;
    in>>std::ws;if(!in.eof())return false;
    records=candidate;return true;
}
}
