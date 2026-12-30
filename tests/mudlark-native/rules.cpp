#include "drive.h"
#include <cstdio>
#include <stdexcept>
static void require(bool p,const char* what){if(!p) throw std::runtime_error(what);}
int main() try {
    using namespace mudlark;
    SimParams p; Trial t;
    t.pos={gates.back().x,start.y,gates.back().z};
    for(int i=0;i<90;++i) t.advance({},p);
    require(t.next==0 && t.end==End::Running,"finish must not count out of order");
    t={}; t.pos.x=maxX;
    t.advance({1,0,false},p);
    require(t.end==End::Boundary,"edge must fail");
    t={}; for(int i=0;i<4500;++i) t.advance({},p);
    require(t.end==End::Timeout && t.next==0,"idle timeout");
    for(bool wet:{false,true}){
        t={}; evidence::Drive drive(wet);
        while(t.end==End::Running) t.advance(drive.input(t),p);
        printf("%s: %d ticks, %d gates, %d wet ticks, survey %d at %f,%f\n",wet?"cut":"road",t.ticks,t.next,t.spoilTicks,t.surveyed,t.pos.x,t.pos.z);
        require(t.end==End::Complete && t.next==4 && t.surveyed==wet,"route did not finish with intended survey state");
        require(t.splits[0]<t.splits[1] && t.splits[1]<t.splits[2] && t.splits[2]<t.splits[3],"gates must be sequential");
    }
    return 0;
} catch(const std::exception& x){fprintf(stderr,"%s\n",x.what()); return 1;}
