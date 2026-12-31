// GPL-3.0-only. Bounded scenario authoring; no live solver snapshots or scores.
#pragma once
#include "mudlark.h"
#include <iomanip>
#include <istream>
#include <limits>
#include <locale>
#include <ostream>
#include <sstream>
#include <string>
namespace mudlark {
inline bool writeWorkshop(std::ostream& stream,const WorkshopRoute& route){
    if(!route.valid())return false;
    std::ostringstream out;out.imbue(std::locale::classic());
    out<<"MUDLARK_ROUTE_3\n"<<std::setprecision(std::numeric_limits<float>::max_digits10);
    for(unsigned i=0;i<5;++i){const auto& g=route.at(i);out<<g.x<<" "<<g.z<<" "<<g.radius<<"\n";}
    for(const auto& p:route.patches)out<<p.x<<" "<<p.z<<" "<<p.radius<<" "<<int(p.material)<<" "<<p.layers<<" "<<int(p.shape)<<"\n";
    stream<<out.str();return bool(stream);
}
inline bool readWorkshop(std::istream& stream,WorkshopRoute& route){
    // Read at most 1024 bytes; malformed/truncated/extra data leaves the current
    // layout untouched. Names and order are fixed by the design, not file input.
    std::string bytes;char c;
    while(stream.get(c)){if(bytes.size()>=1024)return false;bytes+=c;}
    if(stream.bad()||!stream.eof())return false;
    std::istringstream in(bytes);in.imbue(std::locale::classic());
    std::string version;
    if(!(in>>version)||(version!="MUDLARK_ROUTE_1"&&version!="MUDLARK_ROUTE_2"&&version!="MUDLARK_ROUTE_3"))return false;
    WorkshopRoute candidate;
    for(unsigned i=0;i<5;++i){auto& g=candidate.at(i);if(!(in>>g.x>>g.z>>g.radius))return false;}
    if(version!="MUDLARK_ROUTE_1")for(auto& p:candidate.patches){
        int material;
        if(!(in>>p.x>>p.z>>p.radius>>material>>p.layers)||material<0||material>2)return false;
        p.material=static_cast<PatchMaterial>(material);
        if(version=="MUDLARK_ROUTE_3"){
            int shape;
            if(!(in>>shape)||shape<0||shape>4)return false;
            p.shape=static_cast<PatchProfile>(shape);
        }
    }
    in>>std::ws;
    if(!in.eof()||!candidate.valid())return false;
    route=candidate;return true;
}
}
