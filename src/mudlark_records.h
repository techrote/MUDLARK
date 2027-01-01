// GPL-3.0-only. Local built-in trial records.
#pragma once
#include "mudlark.h"
#include <istream>
#include <ostream>
#include <string>
namespace mudlark {
inline bool writeRecords(std::ostream& out,const CourseRecords& records){
    out<<"MUDLARK_RECORDS 2\n";
    for(const auto& c:records.best)for(const auto& v:c)for(const auto& g:v)for(int t:g)out<<t<<"\n";
    return bool(out);
}
inline bool readRecords(std::istream& in,CourseRecords& records){
    std::string key;int version=0;
    if(!(in>>key>>version)||key!="MUDLARK_RECORDS"||(version!=1&&version!=2))return false;
    CourseRecords candidate;
    for(size_t i=0;i<(version==1?6:candidate.best.size());++i)for(auto& v:candidate.best[i])for(auto& g:v)for(auto& t:g)
        if(!(in>>t)||t<0||t>=60*75)return false;
    for(const auto& c:candidate.best)for(unsigned v=1;v<3;++v)for(const auto& g:c[v])if(g[1])return false;
    in>>std::ws;if(!in.eof())return false;
    records=candidate;return true;
}
}
