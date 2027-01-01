// GPL-3.0-only. Bounded scenario authoring; no live solver snapshots or scores.
#pragma once
#include "mudlark.h"
#include <iomanip>
#include <istream>
#include <limits>
#include <locale>
#include <ostream>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
namespace mudlark {
// A playable starting recipe, editable through the existing workshop. It is
// unscored and never silently writes a user's saved route.
inline WorkshopRoute bankSurveySample(){
    WorkshopRoute sample;
    if(!sample.place(4,-1.22f,-1.13f,.42f) ||
       !sample.place(1,2.33f,-.72f,.70f) ||
       !sample.setPatch(0,{-1.42f,-1.13f,.70f,PatchMaterial::Clay,5,PatchProfile::RiseEast}))
        throw std::logic_error("invalid Bank Survey example");
    return sample;
}

inline bool writeWorkshop(std::ostream& stream,const WorkshopRoute& route){
    if(!route.valid())return false;
    std::ostringstream out;out.imbue(std::locale::classic());
    // Keep old exports byte-compatible unless a newer material or shape is used.
    const bool snow=std::any_of(route.patches.begin(),route.patches.end(),[](const auto& p){return p.material==PatchMaterial::Snow;});
    const bool channel=std::any_of(route.patches.begin(),route.patches.end(),[](const auto& p){return channelProfile(p.shape);});
    const bool footprint=std::any_of(route.patches.begin(),route.patches.end(),[](const auto& p){return p.footprint!=PatchFootprint::Round;});
    const bool radial=std::any_of(route.patches.begin(),route.patches.end(),[](const auto& p){return radialProfile(p.shape);});
    out<<(radial?"MUDLARK_ROUTE_9\n":footprint?"MUDLARK_ROUTE_8\n":channel?"MUDLARK_ROUTE_7\n":snow?"MUDLARK_ROUTE_6\n":"MUDLARK_ROUTE_5\n")<<std::setprecision(std::numeric_limits<float>::max_digits10);
    for(unsigned i=0;i<5;++i){const auto& g=route.at(i);out<<g.x<<" "<<g.z<<" "<<g.radius<<"\n";}
    for(const auto& p:route.patches){out<<p.x<<" "<<p.z<<" "<<p.radius<<" "<<int(p.material)<<" "<<p.layers<<" "<<int(p.shape);if(footprint||radial)out<<" "<<int(p.footprint);out<<"\n";}
    out<<route.spawnX<<" "<<route.spawnZ<<" "<<route.spawnFacing<<"\n";
    out<<int(route.surveyRule)<<"\n";
    stream<<out.str();return bool(stream);
}
// History stores authored recipes only, never live solver state or results.
inline bool sameWorkshop(const WorkshopRoute& a,const WorkshopRoute& b){
    if(a.spawnX!=b.spawnX||a.spawnZ!=b.spawnZ||a.spawnFacing!=b.spawnFacing||a.surveyRule!=b.surveyRule)return false;
    for(unsigned i=0;i<5;++i){
        const auto& x=a.at(i);const auto& y=b.at(i);
        if(x.x!=y.x||x.z!=y.z||x.radius!=y.radius)return false;
    }
    for(unsigned i=0;i<a.patches.size();++i){
        const auto& x=a.patches[i];const auto& y=b.patches[i];
        if(x.x!=y.x||x.z!=y.z||x.radius!=y.radius||x.material!=y.material||x.layers!=y.layers||x.shape!=y.shape||x.footprint!=y.footprint)return false;
    }
    return true;
}
// Select only visible authored objects. Closest centre wins inside its
// actual ring, exact ties favor the current selection (otherwise first).
inline Gate pointerTarget(const WorkshopRoute& r,unsigned i){
    if(i<5)return r.at(i);
    if(i<8){const auto& p=r.patches[i-5];return {p.x,p.z,p.radius,"PATCH"};}
    return {r.spawnX,r.spawnZ,.43f,"START"};
}
inline std::optional<unsigned> workshopPick(const WorkshopRoute& r,unsigned selected,float x,float z){
    if(!std::isfinite(x)||!std::isfinite(z))return std::nullopt;
    std::optional<unsigned> best;float distance=std::numeric_limits<float>::infinity();
    for(unsigned i=0;i<9;++i){
        if(i>=5&&i<8&&r.patches[i-5].material==PatchMaterial::Off&&i!=selected)continue;
        const auto g=pointerTarget(r,i);const float d=std::hypot(x-g.x,z-g.z);
        if((i>=5&&i<8?r.patches[i-5].contains(x,z):d<=g.radius)&&(d<distance||(d==distance&&i==selected))){best=i;distance=d;}
    }
    return best;
}
// Pure preview and click share the exact same validated recipe proposal.
// No history, saved file, stock, simulation or scoring mutation here.
inline std::optional<WorkshopRoute> pointerPlacement(const WorkshopRoute& r,unsigned selected,float x,float z){
    if(selected>=9)return std::nullopt;
    auto next=r;bool valid=false;
    if(selected==8)valid=next.placeSpawn(x,z,r.spawnFacing);
    else if(selected>=5){auto p=r.patches[selected-5];p.x=x;p.z=z;valid=next.setPatch(selected-5,p);}
    else valid=next.place(selected,x,z,r.at(selected).radius);
    if(!valid)return std::nullopt;
    return next;
}
// A recipe stamp copies authored settings, not the source location or
// live grain positions. Apply at the selected destination and validate the
// complete recipe: an oversized stamp cannot overlap another active patch.
inline std::optional<WorkshopRoute> pastePatchRecipe(const WorkshopRoute& route,unsigned destination,const TerrainPatch& source){
    if(destination>=route.patches.size()||source.material==PatchMaterial::Off)return std::nullopt;
    auto next=route;auto patch=source;
    patch.x=route.patches[destination].x;patch.z=route.patches[destination].z;
    if(!next.setPatch(destination,patch))return std::nullopt;
    return next;
}
class WorkshopHistory {
    static constexpr size_t capacity=33;
    std::vector<WorkshopRoute> states{WorkshopRoute{}};
    size_t cursor=0;
    WorkshopRoute saved{};
public:
    bool canUndo()const{return cursor>0;}
    bool canRedo()const{return cursor+1<states.size();}
    bool dirty()const{return !sameWorkshop(states[cursor],saved);}
    const WorkshopRoute& current()const{return states[cursor];}
    bool apply(const WorkshopRoute& candidate){
        if(!candidate.valid()||sameWorkshop(candidate,current()))return false;
        states.resize(cursor+1);
        states.push_back(candidate);
        if(states.size()>capacity)states.erase(states.begin());
        cursor=states.size()-1;
        return true;
    }
    bool undo(){if(!canUndo())return false;--cursor;return true;}
    bool redo(){if(!canRedo())return false;++cursor;return true;}
    void markSaved(){saved=current();}
};
inline bool readWorkshop(std::istream& stream,WorkshopRoute& route){
    // Read at most 1024 bytes; malformed/truncated/extra data leaves the current
    // layout untouched. Names and order are fixed by the design, not file input.
    std::string bytes;char c;
    while(stream.get(c)){if(bytes.size()>=1024)return false;bytes+=c;}
    if(stream.bad()||!stream.eof())return false;
    std::istringstream in(bytes);in.imbue(std::locale::classic());
    std::string version;
    if(!(in>>version)||(version!="MUDLARK_ROUTE_1"&&version!="MUDLARK_ROUTE_2"&&version!="MUDLARK_ROUTE_3"&&version!="MUDLARK_ROUTE_4"&&version!="MUDLARK_ROUTE_5"&&version!="MUDLARK_ROUTE_6"&&version!="MUDLARK_ROUTE_7"&&version!="MUDLARK_ROUTE_8"&&version!="MUDLARK_ROUTE_9"))return false;
    const bool v9=version=="MUDLARK_ROUTE_9";
    WorkshopRoute candidate;
    for(unsigned i=0;i<5;++i){auto& g=candidate.at(i);if(!(in>>g.x>>g.z>>g.radius))return false;}
    if(version!="MUDLARK_ROUTE_1")for(auto& p:candidate.patches){
        int material;
        if(!(in>>p.x>>p.z>>p.radius>>material>>p.layers)||material<0||material>((version=="MUDLARK_ROUTE_6"||version=="MUDLARK_ROUTE_7"||version=="MUDLARK_ROUTE_8"||v9)?3:2))return false;
        p.material=static_cast<PatchMaterial>(material);
        if(version=="MUDLARK_ROUTE_3"||version=="MUDLARK_ROUTE_4"||version=="MUDLARK_ROUTE_5"||version=="MUDLARK_ROUTE_6"||version=="MUDLARK_ROUTE_7"||version=="MUDLARK_ROUTE_8"||v9){
            int shape;
            if(!(in>>shape)||shape<0||shape>(v9?8:(version=="MUDLARK_ROUTE_7"||version=="MUDLARK_ROUTE_8")?6:4))return false;
            p.shape=static_cast<PatchProfile>(shape);
            if(version=="MUDLARK_ROUTE_8"||v9){int footprint;if(!(in>>footprint)||footprint<0||footprint>2)return false;p.footprint=static_cast<PatchFootprint>(footprint);}
        }
    }
    if((version=="MUDLARK_ROUTE_4"||version=="MUDLARK_ROUTE_5"||version=="MUDLARK_ROUTE_6"||version=="MUDLARK_ROUTE_7"||version=="MUDLARK_ROUTE_8"||v9)&&!(in>>candidate.spawnX>>candidate.spawnZ>>candidate.spawnFacing))return false;
    if(version=="MUDLARK_ROUTE_5"||version=="MUDLARK_ROUTE_6"||version=="MUDLARK_ROUTE_7"||version=="MUDLARK_ROUTE_8"||v9){
        int rule;if(!(in>>rule)||rule<0||rule>2)return false;
        candidate.surveyRule=static_cast<SurveyRule>(rule);
    }
    in>>std::ws;
    if(!in.eof()||!candidate.valid())return false;
    route=candidate;return true;
}
}
