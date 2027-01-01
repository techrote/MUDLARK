#include "drive.h"
#include "mudlark_roster.h"
#include "mudlark_workshop.h"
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
    // Local measurements distinguish dry shallow stock, wet raised stock and a tall pinned marker.
    std::vector<ParticleSample> pile;
    for(int z=-1;z<=1;++z)for(int x=-1;x<=1;++x)
        pile.push_back({unsigned(pile.size()),{x*.10f,.026f,z*.10f},{0,0,0},.026f,0,0});
    auto dry=measureGround(pile,{0,.29f,0});
    for(auto& g:pile){g.position.y=.20f;g.material=1;}
    pile.push_back({99,{0,.9f,0},{0,0,0},.026f,5,0});
    auto clay=measureGround(pile,{0,.29f,0});
    require(dry.samples==9 && clay.samples==9 && dry.wetFraction==0 && clay.wetFraction==1,"ground measurement material filter");
    require(clay.targetY>dry.targetY+.08f && clay.surface>dry.surface+.14f,"ground height feedback");
    Trial dryT,clayT; dryT.pos={0,.29f,0};clayT=dryT;
    for(int i=0;i<12;++i){dryT.advance({1,0,false},p,&dry);clayT.advance({1,0,false},p,&clay);}
    require(dryT.velocity>clayT.velocity && clayT.pos.y>dryT.pos.y,"measured handling response");
    printf("ground feedback: dry %.3f m, wet %.3f m; dry/wet speed %.3f/%.3f\n",dry.targetY,clay.targetY,dryT.velocity,clayT.velocity);
    // One broad forward lip produces a directional measured load in loose stock.
    std::vector<ParticleSample> rut;
    for(int z=-2;z<=2;++z)for(int x=-2;x<=2;++x)
        rut.push_back({unsigned(rut.size()),{x*.08f,.026f,z*.08f},{0,0,0},.026f,1,0});
    for(int z=-1;z<=1;++z)for(int x=-1;x<=1;++x)
        rut.push_back({unsigned(rut.size()),{.29f+x*.10f,.20f,z*.12f},{0,0,0},.026f,1,0});
    auto bank=measureGround(rut,{0,.29f,0},0);
    require(bank.frontRise>.14f&&bank.rearRise<.03f,"directional native rim sampler");
    require(rutResistance(bank,1)>.7f&&rutResistance(bank,-1)==0,"forward and reverse load");
    Trial high,low;for(int i=0;i<60;++i){high.advance({1,0,false,false},p,&bank);low.advance({1,0,false,true},p,&bank);}
    require(low.velocity>high.velocity+.15f&&low.velocity<=.95f,"crawl under bank load");
    bank.wetFraction=0;
    high={};low={};for(int i=0;i<60;++i){high.advance({1,0,false,false},p,&bank);low.advance({1,0,false,true},p,&bank);}
    require(high.velocity>low.velocity+1.f&&rutResistance(bank,1)==0,"dry speed tradeoff");
    // Workshop only: author a genuinely different, complete route; neither
    // editing nor test runs can write ranked/built-in session records.
    WorkshopRoute workshop;
    require(workshop.valid(),"default workshop valid");
    require(workshop.place(0,-2.64f,-1.08f,.59f)&&workshop.place(1,2.22f,-.71f,.63f),"move two objectives");
    require(workshop.place(4,-.18f,-.09f,.36f),"move optional survey");
    auto layout=workshop;
    require(!workshop.place(2,maxX,0,.67f)&&!workshop.place(2,layout.points[0].x,layout.points[0].z,.6f)&&!workshop.place(2,start.x,start.z,.6f)&&!workshop.place(4,0,0,std::numeric_limits<float>::quiet_NaN()),"reject invalid authoring");
    require(workshop.points[2].x==layout.points[2].x&&workshop.survey.x==layout.survey.x,"invalid placement is transactional");
    std::stringstream file;
    require(writeWorkshop(file,workshop),"serialize edited workshop");
    const auto serialized=file.str();
    WorkshopRoute restored;
    require(readWorkshop(file,restored),"reopen authored workshop");
    for(unsigned i=0;i<5;++i){
        require(restored.at(i).x==layout.at(i).x&&restored.at(i).z==layout.at(i).z&&restored.at(i).radius==layout.at(i).radius,"exact route round-trip");
        require(std::string(restored.at(i).name)==layout.at(i).name,"fixed objective identity");
    }
    for(const std::string& bad:{std::string("MUDLARK_ROUTE_2\n"),serialized.substr(0,30),serialized+"extra",std::string(1025,'x'),std::string("MUDLARK_ROUTE_1\n0 0 nan\n")}) {
        std::istringstream invalid(bad);require(!readWorkshop(invalid,restored),"reject corrupt file");
        require(restored.points[0].x==layout.points[0].x,"invalid open retains previous layout");
    }
    const auto nativeOld=overburden(),nativeCustom=workshopScene(restored);
    require(nativeOld.pos.size()==nativeCustom.pos.size()&&nativeOld.phase==nativeCustom.phase,"native census and pins unchanged");
    unsigned movedPosts=0,movedGround=0,movedSurvey=0;
    for(size_t i=0;i<nativeOld.pos.size();++i){
        const auto a=nativeOld.pos[i],b=nativeCustom.pos[i];const auto mat=nativeOld.phase[i]&255u;
        if(a.x==b.x&&a.y==b.y&&a.z==b.z)continue;
        if(mat<3)++movedGround;else if(mat==5)++movedSurvey;else ++movedPosts;
    }
    require(movedGround==0&&movedPosts==48&&movedSurvey==30,"actual authored post and survey locations, finite stock unchanged");
    CourseRecords assay;
    for(auto vehicle:{Vehicle::SurveyBall,Vehicle::MarshCrawler}){
        Trial routeRun;routeRun.workshop=true;routeRun.route=restored;routeRun.vehicle=vehicle;
        evidence::Drive drive(true);
        drive.route={restored.points[0],restored.survey,restored.points[1],restored.points[2],restored.points[3]};
        while(routeRun.end==End::Running){
            auto c=drive.input(routeRun);
            if(vehicle==Vehicle::MarshCrawler){
                const auto g=drive.route[drive.target];
                const float e=std::remainder(std::atan2(g.z-routeRun.pos.z,g.x-routeRun.pos.x)-routeRun.heading,6.2831853f);
                c.brake=false; c.drive=std::abs(e)>.38f?0.f:.72f;
                c.steer=std::clamp(2.4f*e,-1.f,1.f);
            }
            routeRun.advance(c,p);
        }
        printf("edited workshop vehicle %d: %d ticks, %d gates, survey %d\n",int(vehicle),routeRun.ticks,routeRun.next,routeRun.surveyed);
        require(routeRun.end==End::Complete&&routeRun.next==4&&routeRun.surveyed,"complete edited workshop via ordinary host controls");
        require(!assay.finish(routeRun)&&assay.time(Course::Overburden,vehicle)==0,"workshop never changes built-in records");
    }
    Trial wrong;wrong.workshop=true;wrong.route=restored;
    wrong.pos={restored.points[3].x,.29f,restored.points[3].z};
    for(int i=0;i<10;++i)wrong.advance({1,0,false},p);
    require(wrong.next==0,"edited finish cannot skip gates");
    printf("workshop native authored scene: %zu stock, %u posts + %u survey pins relocated; no terrain changes\n",nativeCustom.pos.size(),movedPosts,movedSurvey);
    // Authored alternate start and heading: exact recipe, finite ground stock
    // untouched, both real held-contact geometries rotate with the chassis.
    WorkshopRoute spawn;
    require(spawn.placeSpawn(-3.55f,.85f,6),"clear dry alternate north-facing start");
    require(spawn.spawnPosition().x==-3.55f&&spawn.spawnPosition().z==.85f&&spawn.spawnFacing==6,"authored pose");
    const auto savedStart=spawn;
    require(!spawn.placeSpawn(maxX,0,0)&&!spawn.placeSpawn(0,.20f,0)&&
            !spawn.placeSpawn(spawn.points[0].x,spawn.points[0].z,0)&&
            !spawn.placeSpawn(-3.55f,.85f,8)&&!spawn.placeSpawn(NAN,.85f,6)&&sameWorkshop(spawn,savedStart),
            "reject boundary/wet/goal/invalid facing transactionally");
    TerrainPatch onStart{spawn.spawnX,spawn.spawnZ,.55f,PatchMaterial::Clay,3};
    require(!spawn.setPatch(0,onStart)&&sameWorkshop(spawn,savedStart),"active patch cannot overlap authored start");
    std::stringstream spawnFile;require(writeWorkshop(spawnFile,spawn),"write v5 start");
    require(spawnFile.str().starts_with("MUDLARK_ROUTE_5\n"),"version 5");
    WorkshopRoute spawnRead;require(readWorkshop(spawnFile,spawnRead)&&sameWorkshop(spawnRead,spawn),"v5 pose roundtrip");
    std::istringstream legacyStart("MUDLARK_ROUTE_3\n-2.56 -1.15 .64\n2.59 -.48 .70\n3.50 1 .67\n.41 1.20 .72\n-.16 .03 .4\n-1.42 -1.13 .55 0 3 0\n.95 -.85 .55 0 3 0\n1.45 .95 .55 0 3 0\n");
    WorkshopRoute older;require(readWorkshop(legacyStart,older)&&older.defaultSpawn(),"v3 original pose compatibility");
    auto malformedPose=spawnFile.str();malformedPose.replace(malformedPose.rfind('6'),1,"8");
    std::istringstream malformedStart(malformedPose);require(!readWorkshop(malformedStart,spawnRead)&&sameWorkshop(spawnRead,spawn),"malformed v5 pose transactional");
    WorkshopHistory spawnHistory;require(spawnHistory.apply(spawn)&&spawnHistory.dirty(),"start in history");
    spawnHistory.markSaved();require(spawnHistory.undo()&&spawnHistory.current().defaultSpawn()&&spawnHistory.dirty(),"undo start");
    require(spawnHistory.redo()&&sameWorkshop(spawnHistory.current(),spawn)&&!spawnHistory.dirty(),"redo start");
    const auto nativeStartBase=workshopScene(WorkshopRoute{}), nativeStartMoved=workshopScene(spawn);
    require(nativeStartBase.phase==nativeStartMoved.phase&&nativeStartBase.pos.size()==nativeStartMoved.pos.size(),"start does not modify terrain census");
    for(size_t i=0;i<nativeStartBase.pos.size();++i){
        const auto a=nativeStartBase.pos[i],b=nativeStartMoved.pos[i];
        require(a.x==b.x&&a.y==b.y&&a.z==b.z&&a.w==b.w,"authored start leaves every ground and pin position unchanged");
    }
    for(auto vehicle:{Vehicle::RidgeBuggy,Vehicle::MarshCrawler}){
        auto baseScene=nativeStartBase,movedScene=nativeStartMoved;
        addVehicle(baseScene,vehicle,Course::Overburden);addVehicle(movedScene,vehicle,Course::Overburden,&spawn);
        require(baseScene.phase==movedScene.phase&&baseScene.grips.size()==movedScene.grips.size(),"same held stock/IDs/grips");
        const float ch=std::cos(spawn.spawnHeading()),sh=std::sin(spawn.spawnHeading());
        for(size_t i=nativeStartBase.pos.size();i<baseScene.pos.size();++i){
            const auto a=baseScene.pos[i],b=movedScene.pos[i];const float x=a.x-start.x,z=a.z-start.z;
            require(std::abs(b.x-(spawn.spawnX+ch*x-sh*z))<2e-6f&&std::abs(b.z-(spawn.spawnZ+sh*x+ch*z))<2e-6f&&a.y==b.y&&a.w==b.w,"actual held tire/pad rigid start transform");
        }
        Trial t;t.vehicle=vehicle;t.pos=spawn.spawnPosition();t.heading=spawn.spawnHeading();
        SimParams params;setVehiclePose(params,t);
        for(int i=0;i<params.gripCount;++i){
            const auto a=params.grips[i],b=movedScene.grips[i];
            require(a.center.x==b.center.x&&a.center.y==b.center.y&&a.center.z==b.center.z&&
              a.rotation.x==b.rotation.x&&a.rotation.y==b.rotation.y&&a.rotation.z==b.rotation.z&&a.rotation.w==b.rotation.w,"initial runtime grip pose exact");
        }
    }
    std::vector<ParticleSample> startSamples;
    for(size_t i=0;i<nativeStartMoved.pos.size();++i){const auto a=nativeStartMoved.pos[i];startSamples.push_back({unsigned(i+1),{a.x,a.y,a.z},{0,0,0},a.w,nativeStartMoved.phase[i]&255u,0});}
    for(auto vehicle:{Vehicle::SurveyBall,Vehicle::RidgeBuggy,Vehicle::MarshCrawler}){
        for(int facing:{2,6}){
            WorkshopRoute recipe=spawn;require(recipe.placeSpawn(spawn.spawnX,spawn.spawnZ,facing),"matched opposite heading");
            Trial t;t.workshop=true;t.route=recipe;t.vehicle=vehicle;t.pos=recipe.spawnPosition();t.heading=recipe.spawnHeading();
            for(int i=0;i<40;++i){
                const auto ground=vehicle==Vehicle::MarshCrawler?measureTracks(startSamples,t):profile(vehicle).wheels?measureWheels(startSamples,t):measureGround(startSamples,t.pos,t.heading);
                t.advance({1,0,false},p,&ground);
            }
            require(t.next==0&&t.end==End::Running&&std::abs(t.pos.x-recipe.spawnX)<.05f&&
              (t.pos.z-recipe.spawnZ)*(facing==2?1.f:-1.f)>.25f,"ordinary drive follows authored heading, no checkpoint award");
            printf("authored start vehicle %d heading %d: x/z %.3f/%.3f, no gate\n",int(vehicle),facing,t.pos.x,t.pos.z);
        }
    }
    // A real authored terrain source (no fabricated ground samples): shallow
    // packed control vs a thicker clay mound on the same haul line.
    WorkshopRoute custom=restored;
    TerrainPatch clayPatch{-1.42f,-1.13f,.70f,PatchMaterial::Clay,5};
    TerrainPatch packedPatch=clayPatch;packedPatch.material=PatchMaterial::Packed;packedPatch.layers=1;
    require(custom.setPatch(0,clayPatch),"author actual raised wet stock");
    auto badPatch=clayPatch;badPatch.x=start.x;
    require(!custom.setPatch(0,badPatch)&&custom.patches[0].x==clayPatch.x,"start protection");
    require(!custom.setPatch(1,clayPatch)&&!custom.setPatch(3,clayPatch),"overlap and index refusal");
    badPatch=clayPatch;badPatch.layers=6;
    require(!custom.setPatch(0,badPatch)&&custom.patches[0].layers==5,"bounded finite depth");
    std::stringstream scenario;require(writeWorkshop(scenario,custom),"write terrain scenario");
    WorkshopRoute reopened;require(readWorkshop(scenario,reopened),"reopen terrain scenario");
    require(reopened.patches[0].material==PatchMaterial::Clay&&reopened.patches[0].layers==5&&
            reopened.patches[0].radius==clayPatch.radius,"exact terrain edit roundtrip");
    std::istringstream legacy("MUDLARK_ROUTE_1\n-2.56 -1.15 .64\n2.59 -.48 .70\n3.50 1 .67\n.41 1.20 .72\n-.16 .03 .40\n");
    WorkshopRoute old;require(readWorkshop(legacy,old)&&old.patches[0].material==PatchMaterial::Off,"legacy route remains terrain-inert");
    WorkshopRoute control=custom;require(control.setPatch(0,packedPatch),"matched packed control");
    const auto raisedScene=workshopScene(reopened), packedScene=workshopScene(control), resetScene=workshopScene(reopened);
    auto equalGrain=[](const auto& a,const auto& b){return a.x==b.x&&a.y==b.y&&a.z==b.z&&a.w==b.w;};
    require(raisedScene.pos.size()>packedScene.pos.size()+1000&&raisedScene.phase==resetScene.phase,"actual finite stock count & deterministic reset");
    for(size_t i=0;i<raisedScene.pos.size();++i)require(equalGrain(raisedScene.pos[i],resetScene.pos[i]),"exact fresh terrain coordinates");
    auto pinned=[](const Scene& scene){
        std::vector<std::pair<decltype(scene.pos)::value_type,uint32_t>> out;
        for(size_t i=0;i<scene.pos.size();++i)if(scene.phase[i]&kFlagPinned)out.emplace_back(scene.pos[i],scene.phase[i]);
        return out;
    };
    auto a=pinned(raisedScene),b=pinned(packedScene);
    require(a.size()==b.size(),"pins unchanged");
    for(size_t i=0;i<a.size();++i)require(equalGrain(a[i].first,b[i].first)&&a[i].second==b[i].second,"all pins exact");
    auto samples=[](const Scene& scene){
        std::vector<ParticleSample> out;out.reserve(scene.pos.size());
        for(size_t i=0;i<scene.pos.size();++i){auto p=scene.pos[i];out.push_back({unsigned(i+1),{p.x,p.y,p.z},{0,0,0},p.w,scene.phase[i]&255u,0});}
        return out;
    };
    const auto wetSamples=samples(raisedScene),drySamples=samples(packedScene);
    for(auto vehicle:{Vehicle::SurveyBall,Vehicle::MarshCrawler}){
        auto measure=[&](const auto& grains,const Trial& t){return vehicle==Vehicle::MarshCrawler?measureTracks(grains,t):measureGround(grains,t.pos,t.heading);};
        Trial wetTrial,dryTrial;wetTrial.vehicle=dryTrial.vehicle=vehicle;
        wetTrial.pos=dryTrial.pos={clayPatch.x,.36f,clayPatch.z};
        const auto wet=measure(wetSamples,wetTrial),dry=measure(drySamples,dryTrial);
        require(wet.wetFraction>.90f&&dry.wetFraction<.1f&&wet.surface>dry.surface+.08f,"actual authored start grain sampler distinguishes material and depth");
        for(int i=0;i<40;++i){wetTrial.advance({1,0,false},p,&wet);dryTrial.advance({1,0,false},p,&dry);}
        require(dryTrial.velocity>wetTrial.velocity,"matched sampled kinematic response");
        printf("terrain patch vehicle %d: wet/dry %.2f/%.2f, height %.3f/%.3f, speed %.3f/%.3f\n",int(vehicle),wet.wetFraction,dry.wetFraction,wet.surface,dry.surface,wetTrial.velocity,dryTrial.velocity);
    }
    printf("terrain scene wet/packed stock %zu/%zu, unchanged pins %zu\n",raisedScene.pos.size(),packedScene.pos.size(),a.size());
    // New mixed-material authored stock. Same geometry as its matched
    // packed control; only the intended column material changes.
    WorkshopRoute snowRoute;
    TerrainPatch snowPatch{-1.42f,-1.13f,.70f,PatchMaterial::Snow,4,PatchProfile::RiseEast};
    require(snowRoute.setPatch(0,snowPatch)&&snowRoute.setPatch(1,{.95f,-.85f,.55f,PatchMaterial::Clay,3}),"independent mixed clay/snow workshop patches");
    const auto mixed=workshopScene(snowRoute);const auto nativeFrost=frost();
    const auto& snowMat=mixed.mat[workshopSnowMaterial];const auto& frostMat=nativeFrost.mat[1];
    require(mixed.matCount==8&&snowMat.model==Model::Snow&&snowMat.friction==frostMat.friction&&snowMat.density==frostMat.density&&
      snowMat.rolling==frostMat.rolling&&snowMat.stick==frostMat.stick&&snowMat.stickBreak==frostMat.stickBreak,"real existing native Snow constitutive material");
    auto snowControl=snowRoute;auto packedSnow=snowPatch;packedSnow.material=PatchMaterial::Packed;
    require(snowControl.setPatch(0,packedSnow),"matched packed recipe");
    const auto packedSame=workshopScene(snowControl),mixedAgain=workshopScene(snowRoute);
    require(packedSame.matCount==6&&mixed.pos.size()==packedSame.pos.size()&&mixed.phase==mixedAgain.phase,"no-snow material domain, equal depth stock, fresh snow phases");
    unsigned snowCount=0,clayCount=0,pinsCount=0;
    for(size_t i=0;i<mixed.pos.size();++i){
        require(equalGrain(mixed.pos[i],packedSame.pos[i])&&equalGrain(mixed.pos[i],mixedAgain.pos[i]),"unchanged geometry and exact fresh recipe");
        if((mixed.phase[i]&255u)==workshopSnowMaterial){
            require((packedSame.phase[i]&255u)==0&&(mixed.phase[i]&~255u)==(packedSame.phase[i]&~255u)&&!(mixed.phase[i]&kFlagPinned),"snow replaces loose packed only");
            ++snowCount;
        }else require(mixed.phase[i]==packedSame.phase[i],"other phases and pins exact");
        if((mixed.phase[i]&255u)==1)++clayCount;
        if(mixed.phase[i]&kFlagPinned)++pinsCount;
    }
    require(snowCount>500&&clayCount>0&&pinsCount>0,"finite mixed stock");
    std::stringstream snowSave;require(writeWorkshop(snowSave,snowRoute)&&snowSave.str().starts_with("MUDLARK_ROUTE_6\n"),"snow recipe version 6");
    WorkshopRoute snowLoaded;require(readWorkshop(snowSave,snowLoaded)&&sameWorkshop(snowRoute,snowLoaded),"snow exact reopen");
    auto mislabeled=snowSave.str();mislabeled[14]='5';std::istringstream falseV5(mislabeled);
    require(!readWorkshop(falseV5,snowLoaded)&&sameWorkshop(snowRoute,snowLoaded),"old schema refuses snow transactionally");
    std::stringstream packedSave;require(writeWorkshop(packedSave,snowControl)&&packedSave.str().starts_with("MUDLARK_ROUTE_5\n"),"legacy material write unchanged");
    WorkshopHistory snowHistory;require(snowHistory.apply(snowControl)&&snowHistory.apply(snowRoute)&&snowHistory.undo()&&sameWorkshop(snowControl,snowHistory.current())&&
      snowHistory.redo()&&sameWorkshop(snowRoute,snowHistory.current()),"snow edit reversible");
    const auto snowSamples=samples(mixed),packedSamples=samples(packedSame);
    for(auto vehicle:{Vehicle::SurveyBall,Vehicle::RidgeBuggy,Vehicle::MarshCrawler}){
        Trial snowTrial,firmTrial;snowTrial.vehicle=firmTrial.vehicle=vehicle;
        snowTrial.pos=firmTrial.pos={snowPatch.x,.36f,snowPatch.z};
        auto take=[&](const auto& grains,const Trial& trial){return vehicle==Vehicle::MarshCrawler?measureTracks(grains,trial):vehicle==Vehicle::RidgeBuggy?measureWheels(grains,trial):measureGround(grains,trial.pos,trial.heading);};
        const auto snowG=take(snowSamples,snowTrial),firmG=take(packedSamples,firmTrial);
        require(snowG.samples>8&&snowG.samples==firmG.samples&&snowG.wetFraction>.9f&&firmG.wetFraction==0,"all three samplers recognize snow as soft stock, never discard");
        for(int i=0;i<40;++i){snowTrial.advance({1,0,false},p,&snowG);firmTrial.advance({1,0,false},p,&firmG);}
        require(firmTrial.velocity>snowTrial.velocity,"matched soft stock traction proxy response");
        auto withVehicle=mixed;addVehicle(withVehicle,vehicle,Course::Overburden,&snowRoute);
        require(withVehicle.matCount==8&&withVehicle.mat[workshopSnowMaterial].model==Model::Snow&&
          (vehicle==Vehicle::SurveyBall||withVehicle.mat[tireMaterial].model!=Model::Snow),"snow never aliases held tread");
        printf("mixed snow vehicle %d: soft %.2f vs %.2f, speed %.3f/%.3f\n",int(vehicle),snowG.wetFraction,firmG.wetFraction,snowTrial.velocity,firmTrial.velocity);
    }
    printf("mixed snow actual authored stock: %zu, snow %u clay %u pins %u\n",mixed.pos.size(),snowCount,clayCount,pinsCount);
    // Actual loose native ramp columns, not a visual sloping mesh. The flat
    // control retains a uniform depth; mirrored stock should reverse the live
    // sampler's high lip without modifying unrelated pins or vehicle policy.
    WorkshopRoute rampRoute=restored;
    TerrainPatch ramp{-.95f,-.70f,.55f,PatchMaterial::Clay,5};
    ramp.shape=PatchProfile::RiseEast;
    require(ramp.depthAt(ramp.x-ramp.radius,ramp.z)==1&&ramp.depthAt(ramp.x+ramp.radius,ramp.z)==5,"ramp endpoints");
    require(rampRoute.setPatch(0,ramp),"directional ramp authoring");
    std::stringstream rampFile;require(writeWorkshop(rampFile,rampRoute),"write v3 ramp");
    WorkshopRoute reopenedRamp;require(readWorkshop(rampFile,reopenedRamp)&&reopenedRamp.patches[0].shape==PatchProfile::RiseEast,"ramp v3 roundtrip");
    auto corrupted=ramp;corrupted.shape=static_cast<PatchProfile>(9);
    require(!reopenedRamp.setPatch(0,corrupted)&&reopenedRamp.patches[0].shape==PatchProfile::RiseEast,"invalid ramp is transactional");
    std::istringstream v2("MUDLARK_ROUTE_2\n-2.56 -1.15 .64\n2.59 -.48 .70\n3.50 1 .67\n.41 1.20 .72\n-.16 .03 .40\n-.95 -.70 .55 2 5\n.95 -.85 .55 0 3\n1.45 .95 .55 0 3\n");
    WorkshopRoute oldV2;require(readWorkshop(v2,oldV2)&&oldV2.patches[0].shape==PatchProfile::Flat&&oldV2.patches[0].material==PatchMaterial::Clay&&oldV2.patches[0].layers==5,"v2 flat compatibility");
    std::istringstream badV3("MUDLARK_ROUTE_3\n-2.56 -1.15 .64\n2.59 -.48 .70\n3.50 1 .67\n.41 1.20 .72\n-.16 .03 .40\n-.95 -.70 .55 2 5 9\n.95 -.85 .55 0 3 0\n1.45 .95 .55 0 3 0\n");
    require(!readWorkshop(badV3,reopenedRamp)&&reopenedRamp.patches[0].shape==PatchProfile::RiseEast,"malformed v3 retains valid layout");
    const auto rampScene=workshopScene(reopenedRamp);
    const auto rampReset=workshopScene(reopenedRamp);
    require(rampScene.pos.size()==rampReset.pos.size()&&rampScene.phase==rampReset.phase,"ramp fresh reset identical phase");
    for(size_t i=0;i<rampScene.pos.size();++i)require(equalGrain(rampScene.pos[i],rampReset.pos[i]),"ramp exact fresh geometry");
    auto rampPins=pinned(rampScene);
    require(rampPins.size()==a.size(),"ramp pins count");
    for(size_t i=0;i<a.size();++i)require(equalGrain(rampPins[i].first,a[i].first)&&rampPins[i].second==a[i].second,"ramp all pins identical");
    const Vec3 centre{ramp.x,.36f,ramp.z};
    std::array<GroundFeedback,4> directional{};
    for(int direction=0;direction<4;++direction){
        ramp.shape=static_cast<PatchProfile>(direction+1);
        require(rampRoute.setPatch(0,ramp),"quad ramp orientation");
        auto rampParticles=samples(workshopScene(rampRoute));
        const float heading=direction*1.57079632679f;
        auto facing=measureGround(rampParticles,centre,heading);
        auto turning=measureGround(rampParticles,centre,heading+3.14159265359f);
        directional[direction]=measureGround(rampParticles,centre,0);
        printf("ramp profile %d: native stock %zu, uphill front/rear %.3f/%.3f, downhill %.3f/%.3f\n",direction+1,rampParticles.size(),facing.frontRise,facing.rearRise,turning.frontRise,turning.rearRise);
        require(facing.wetFraction>.90f&&facing.frontRise>facing.rearRise+.03f,"actual rise ahead in authored direction");
        require(turning.rearRise>turning.frontRise+.03f,"actual rise behind on reverse heading");
    }
    const auto flatParticles=samples(workshopScene(oldV2));
    const auto flatRamp=measureGround(flatParticles,centre,0);
    require(std::abs(flatRamp.frontRise-flatRamp.rearRise)<.03f,"flat native control has no directional lip");
    Trial riseTrial,fallTrial;riseTrial.pos=fallTrial.pos=centre;
    for(int i=0;i<40;++i){riseTrial.advance({1,0,false},p,&directional[0]);fallTrial.advance({1,0,false},p,&directional[2]);}
    printf("matched ramp sampler drive: rise/fall %.3f/%.3f m/s\n",riseTrial.velocity,fallTrial.velocity);
    require(fallTrial.velocity>riseTrial.velocity+.08f,"reversed real native ramp sample changes drive response");
    const Scene stepped=terrace();
    require(stepped.pos.size()>20000&&std::abs(terraceBed(0,-1.25f)-terraceBed(-4.05f,-1.25f))>.15f,"native raised terrace geometry");
    Trial uphill,downhill;uphill.course=downhill.course=Course::Terrace;
    GroundFeedback up=dry,dn=dry;up.grade=.2f;dn.grade=-.2f;
    for(int i=0;i<60;++i){uphill.advance({1,0,false},p,&up);downhill.advance({1,0,false},p,&dn);}
    require(downhill.velocity>uphill.velocity+.5f,"slope traction directional effect");
    require(terraceGates[0].x!=gates[0].x,"course gate identities");
    printf("terrace grains %zu, slope positive/negative speeds %.3f/%.3f\n",stepped.pos.size(),uphill.velocity,downhill.velocity);
    const Scene ice=frost();
    require(ice.pos.size()>25000&&ice.mat[1].model==Model::Snow&&ice.mat[1].density<ice.mat[0].density,"native frost stock");
    require(frostBed(-4,-1.1f)-frostBed(3.5f,.9f)>.25f&&courseStart(Course::Frost).y>start.y+.25f,"physical frost descent");
    Trial gravelRun,snowRun;gravelRun.course=snowRun.course=Course::Frost;
    gravelRun.pos=snowRun.pos=courseStart(Course::Frost);
    GroundFeedback gravel=dn,snow=dn;snow.wetFraction=1;
    for(int i=0;i<60;++i){gravelRun.advance({1,0,false},p,&gravel);snowRun.advance({1,0,false},p,&snow);}
    require(gravelRun.velocity>snowRun.velocity+.85f,"native material specific rolling response");
    require(frostGates[3].x>3&&courseMarker(Course::Frost).z!=marker.z,"distinct frost finish and survey");
    printf("frost grains %zu, matched downhill gravel/snow speeds %.3f/%.3f\n",ice.pos.size(),gravelRun.velocity,snowRun.velocity);
    const Scene baseline=overburden();
    const Scene ascent=rutAscent(),freshAscent=rutAscent();
    require(ascent.pos.size()>baseline.pos.size()&&ascent.pos.size()==freshAscent.pos.size()&&ascent.phase==freshAscent.phase,"finite authored rut stock is deterministic");
    size_t raised=0,dryShoulder=0;
    for(size_t i=0;i<ascent.pos.size();++i){
        auto q=ascent.pos[i];unsigned mat=ascent.phase[i]&255u;
        if(q.x>start.x+.25f&&q.x<start.x+1.27f&&std::abs(q.z-start.z)<.56f&&q.y>.14f&&mat==1)++raised;
        if(q.x>start.x+.25f&&q.x<start.x+1.27f&&q.z>start.z+.60f&&q.z<start.z+1.f&&mat==0)++dryShoulder;
        if(i<baseline.pos.size()&&(baseline.phase[i]&kFlagPinned))require(ascent.phase[i]==baseline.phase[i],"rut authoring preserves pinned stock");
    }
    require(raised>150&&dryShoulder>50&&courseGates(Course::RutAscent)[0].x==gates[0].x,"actual raised loose clay and usable dry shoulder with unchanged gates");
    printf("rut ascent authored grains %zu, elevated clay %zu, dry shoulder %zu\n",ascent.pos.size(),raised,dryShoulder);

    const Scene spill=spillApron();
    require(spill.pos.size()>baseline.pos.size()+3000&&courseGates(Course::SpillApron)[0].x!=gates[0].x,"Spill Apron authored loose stock and distinct gates");
    std::vector<ParticleSample> obstruction;
    for(int i=0;i<6;++i)for(int j=0;j<4;++j)obstruction.push_back({unsigned(obstruction.size()),{i<3?.40f:.65f,.29f+j*.03f,(i%3-1)*.20f},{0,0,0},grain,0,0});
    GroundFeedback measured;measureClearance(measured,obstruction,{0,.29f,0},0);
    require(measured.frontObstruction>.99f&&measured.rearObstruction==0,"directional native physical occupancy");
    GroundFeedback flipped;measureClearance(flipped,obstruction,{0,.29f,0},3.14159265f);
    require(flipped.frontObstruction==0&&flipped.rearObstruction>.99f,"reverse directional clearance");
    require(obstructionScale(measured,1,false)<.05f&&obstructionScale(measured,-1,false)==1&&obstructionScale(measured,1,true)>.3f,"bounded clearance response");
    Trial blocked,unblocked,legacyClear;blocked.course=Course::SpillApron;unblocked=blocked;legacyClear.course=Course::Overburden;
    GroundFeedback noObstruction=measured;noObstruction.frontObstruction=0;
    for(int i=0;i<60;++i){blocked.advance({1,0,false},p,&measured);unblocked.advance({1,0,false},p,&noObstruction);legacyClear.advance({1,0,false},p,&measured);}
    require(blocked.velocity<.12f&&unblocked.velocity>1.5f&&legacyClear.velocity==unblocked.velocity,"Spill-only feedback and retained legacy handling");
    Scene buggy=baseline;addVehicle(buggy,Vehicle::RidgeBuggy,Course::Overburden);
    require(buggy.grips.size()==4&&buggy.pos.size()==baseline.pos.size()+216,"actual native tread setup");
    for(size_t i=baseline.pos.size();i<buggy.pos.size();++i){
        require((buggy.phase[i]&255u)==tireMaterial&&(buggy.phase[i]&kFlagPinned),"held tyre identity");
    }
    Trial fast,ball;fast.vehicle=Vehicle::RidgeBuggy;
    GroundFeedback flat=dry,slurry=clay;slurry.support=.5f;slurry.frontRise=.15f;
    Trial stuck=fast;
    for(int i=0;i<60;++i){fast.advance({1,0,false},p,&flat);ball.advance({1,0,false},p,&flat);stuck.advance({1,0,false},p,&slurry);}
    require(fast.velocity>ball.velocity+.5f&&fast.velocity>stuck.velocity+.8f,"buggy dry fast / wet traction");
    setVehiclePose(p,fast);require(!p.ball&&p.gripCount==4,"only four native contact grips");
    setVehiclePose(p,ball);require(p.ball&&p.gripCount==0,"legacy contact intact");
    Trial stationary;stationary.vehicle=Vehicle::RidgeBuggy;for(int i=0;i<30;++i)stationary.advance({0,1,false},p,&flat);
    require(std::abs(stationary.heading)<.001f&&stationary.steerAngle>.4f,"steering rack rather than in-place yaw");
    printf("roster: legacy %.2f, buggy dry %.2f wet %.2f, 4 tire grips\n",ball.velocity,fast.velocity,stuck.velocity);
    // Real produced road stock, actual roster sampler and production contact poses.
    // This is controller/start-stock coverage, not a moving-grain/native force claim.
    const auto roadSamples=samples(baseline);
    Trial rolling;rolling.vehicle=Vehicle::RidgeBuggy;
    rolling.pos={-2.f,.31f,-1.1f};
    auto road=measureWheels(roadSamples,rolling);
    require(road.samples>=8&&road.support>=.50f&&road.wetFraction<.80f&&road.rearTreadSample&&road.rearTreadContact>=.5f,"actual buggy road supports rear brake");
    for(int i=0;i<28;++i)rolling.advance({1,0,false},p,&road);
    require(rolling.velocity>.65f&&rolling.wheelTurn==rolling.rearWheelTurn,"legacy front/rear phase identical before rear brake");
    Trial corner=rolling, rearBrake=rolling;
    const float originalRear=rolling.rearWheelTurn;
    Controls curl{1,.8f,false,false,false,true,true};
    Controls normal=curl;normal.handbrake=false;
    SimParams normalPose,brakePose;
    for(int i=0;i<12;++i){
        corner.advance(normal,normalPose,&road);
        rearBrake.advance(curl,brakePose,&road);
        require(rearBrake.handbrakeActive&&rearBrake.rearWheelTurn==originalRear,"real rear tread phase held under requested brake");
        require(rearBrake.velocity<=rolling.velocity&&rearBrake.velocity>=0,"rear brake consumes forward speed only");
    }
    require(rearBrake.velocity<corner.velocity&&rearBrake.heading>corner.heading+.025f,"rear brake materially tightens ordinary steering while trading speed");
    require(std::abs(rearBrake.wheelTurn-originalRear)>.05f,"front tread still rolls");
    setVehiclePose(brakePose,rearBrake);
    Trial allRolling=rearBrake;allRolling.rearWheelTurn=allRolling.wheelTurn;
    auto heldRear=tirePose(rearBrake,2),unlockedRear=tirePose(allRolling,2);
    auto heldFront=tirePose(rearBrake,0),unlockedFront=tirePose(allRolling,0);
    require(brakePose.gripCount==4&&std::abs(heldRear.rotation.z-unlockedRear.rotation.z)>.01f,"native rear grip rotation changed, not mere HUD");
    require(heldFront.rotation.z==unlockedFront.rotation.z,"front native grip unchanged by independent rear phase");
    rearBrake.advance({1,0,false},p,&road);
    require(!rearBrake.handbrakeActive&&rearBrake.rearWheelTurn!=originalRear,"release permits rolling again");
    Trial parked=rolling;parked.velocity=0;
    for(int i=0;i<40;++i)parked.advance(curl,p,&road);
    require(parked.velocity==0&&parked.heading==rolling.heading&&parked.rearWheelTurn==rolling.rearWheelTurn,"held rear brake prevents launch and in-place spin");
    Trial unsupportedBrake=rolling, unsupportedNormal=rolling;
    auto unsupportedRoad=measureWheels({},rolling);
    unsupportedBrake.advance(curl,p,&unsupportedRoad);unsupportedNormal.advance(normal,p,&unsupportedRoad);
    require(!unsupportedBrake.handbrakeActive&&unsupportedBrake.velocity==unsupportedNormal.velocity&&unsupportedBrake.heading==unsupportedNormal.heading,"unsupported rear brake cannot add turning");
    Trial flying=rolling;flying.pos.y=.85f;
    auto airborneRoad=measureWheels(roadSamples,flying);
    require(airborneRoad.rearTreadSample&&airborneRoad.rearTreadContact==0,"distant stock below airborne wheels does not qualify rear tread contact");
    flying.advance(curl,p,&airborneRoad);require(!flying.handbrakeActive,"airborne rear brake cannot tighten turn");
    Trial muddy=rolling;muddy.pos={clayPatch.x,.39f,clayPatch.z};
    const auto clayRoad=measureWheels(wetSamples,muddy);
    require(clayRoad.wetFraction>.80f,"authored clay negative witness");
    auto muddyControl=muddy;
    muddy.advance(curl,p,&clayRoad);muddyControl.advance(normal,p,&clayRoad);
    require(!muddy.handbrakeActive&&muddy.velocity==muddyControl.velocity&&muddy.heading==muddyControl.heading,"deep wet stock keeps ordinary traction");
    for(int arm=0;arm<3;++arm){
        Trial x=rolling,y=rolling;Controls a=curl,b=normal;
        if(arm==0){a.brake=b.brake=true;}else if(arm==1){a.lowRange=b.lowRange=true;}else{a.drive=b.drive=-1;}
        x.advance(a,p,&road);y.advance(b,p,&road);
        require(!x.handbrakeActive&&x.velocity==y.velocity&&x.heading==y.heading&&x.rearWheelTurn==y.rearWheelTurn,"ordinary brake, low range and reverse override");
    }
    for(auto v:{Vehicle::SurveyBall,Vehicle::MarshCrawler}){
        Trial x=rolling,y=rolling;x.vehicle=y.vehicle=v;
        x.advance(curl,p,&road);y.advance(normal,p,&road);
        require(!x.handbrakeActive&&x.velocity==y.velocity&&x.heading==y.heading,"other roster handling unaffected");
    }
    printf("rear brake on original road: %u samples / %.2f support / %.2f rear contact, ordinary yaw %.3f vs rear brake %.3f, speed %.3f vs %.3f\n",
            road.samples,road.support,road.rearTreadContact,corner.heading,rearBrake.heading,corner.velocity,rearBrake.velocity);
    Scene crawler=baseline;addVehicle(crawler,Vehicle::MarshCrawler,Course::Overburden);
    require(crawler.grips.size()==8&&crawler.pos.size()==baseline.pos.size()+120,"eight native tread pads");
    Trial skid;skid.vehicle=Vehicle::MarshCrawler;
    for(int i=0;i<50;++i)skid.advance({0,1,false},p,&flat);
    require(skid.heading>.5f&&std::abs(skid.velocity)<.001f&&skid.leftTrack>0&&skid.rightTrack<0,"opposed track pivot");
    setVehiclePose(p,skid);require(p.gripCount==8&&!p.ball,"track grips");
    std::vector<ParticleSample> lanes;
    Trial split;split.vehicle=Vehicle::MarshCrawler;split.pos={0,.30f,0};
    for(int x=-4;x<=4;++x)for(int side:{-1,1})for(int k=-1;k<=1;++k)
        lanes.push_back({unsigned(lanes.size()),{x*.09f,.026f,side*.28f+k*.05f},{0,0,0},.026f,unsigned(side<0?1:0),0});
    auto lane=measureTracks(lanes,split);
    require(lane.leftWet>.99f&&lane.rightWet<.01f&&lane.leftSupport>.99f&&lane.rightSupport>.99f,"full distinct side lane coverage");
    Trial highSide=split,lowSide=split,controlSide=split;auto neutral=lane;neutral.trackSample=false;
    for(int i=0;i<60;++i){highSide.advance({1,0,false,false},p,&lane);lowSide.advance({1,0,false,true},p,&lane);controlSide.advance({1,0,false,false},p,&neutral);}
    require(highSide.heading<-.2f&&std::abs(lowSide.heading)<std::abs(highSide.heading)&&std::abs(controlSide.heading)<.001f,"side load and low-range recovery policy");
    // Track-pad support is distinct from the corridor occupancy proxy.
    // A held crawler above any terrain cannot claim contact from an empty sample.
    Trial suspended=split;suspended.pos.y=.8f;
    auto noContact=measureTracks({},suspended);
    require(noContact.contactSample&&noContact.leftContact==0&&noContact.rightContact==0,"unsupported pad contact rejected");
    auto buriedLanes=measureTracks(lanes,suspended);
    require(buriedLanes.leftSupport>.95f&&buriedLanes.rightSupport>.95f&&buriedLanes.leftContact==0&&buriedLanes.rightContact==0,"occupied bed below airborne tracks is not contact");
    std::vector<ParticleSample> overhead;
    auto p0=trackPose(suspended,0).center;
    overhead.push_back({0,{p0.x,p0.y+.045f,p0.z},{0,0,0},.026f,0,0});
    require(measureTracks(overhead,suspended).leftContact==0,"overhead grain cannot support underside");
    auto grounded=measureTracks(lanes,split);
    require(grounded.contactSample&&grounded.leftContact>0&&grounded.rightContact>0,"actual near pad underside support");
    Trial scrub=split,hold=split,off=split;
    for(int i=0;i<30;++i){
        scrub.advance({1,0,false,false,true},p,&grounded);
        off.advance({1,0,false,false,true,false},p,&grounded);
        hold.advance({1,0,false,false,true},p,&noContact);
    }
    require(scrub.scrubActive&&scrub.velocity<=.421f&&std::abs(scrub.leftTravel-off.leftTravel)>.35f,"bounded slow scrub and independent tread motion");
    require(std::abs(hold.velocity)<.001f,"no support no artificial scrub drive");
    scrub.advance({1,0,true,false,true},p,&grounded);
    require(!scrub.scrubActive,"brake overrides scrub");
    Trial elevated; elevated.course=Course::BenchCollapse;
    elevated.pos={benchGates[0].x,.49f,benchGates[0].z};elevated.velocity=.5f;
    auto unsupported=elevated;
    GroundFeedback benchHigh;benchHigh.surface=.29f;benchHigh.targetY=.51f;benchHigh.samples=20;
    GroundFeedback benchLow;benchLow.surface=.08f;benchLow.targetY=.31f;benchLow.samples=20;
    elevated.advance({1,0,false},p,&benchHigh);unsupported.advance({1,0,false},p,&benchLow);
    require(elevated.next==1&&unsupported.next==0,"bench gate measures live elevation");
    auto loose=benchCollapse(),fixed=benchCollapse(true);
    require(loose.pos.size()==fixed.pos.size(),"held bench is identical stock");
    int stock=0;
    for(size_t j=0;j<loose.pos.size();++j)if((loose.phase[j]&255u)==0)++stock;
    require(stock==2116,"bench native stock census");
    CourseRecords records;
    Trial finish;finish.course=Course::SpillApron;finish.vehicle=Vehicle::MarshCrawler;
    finish.ticks=400;finish.next=3;finish.splits={80,180,280,400};
    require(!records.finish(finish)&&records.time(finish.course,finish.vehicle)==0,"partial trial cannot set record");
    finish.next=4;finish.end=End::Boundary;
    require(!records.finish(finish),"boundary cannot set record");
    finish.end=End::Complete;finish.splits={80,180,180,400};
    require(!records.finish(finish),"non-increasing splits cannot set record");
    finish.splits={80,180,280,400};
    require(records.finish(finish)&&records.time(finish.course,finish.vehicle)==400,"completed trial sets session record");
    require(!records.finish(finish),"duplicate finish cannot improve record");
    auto slower=finish;slower.ticks=420;slower.splits[3]=420;
    require(!records.finish(slower)&&records.time(finish.course,finish.vehicle)==400,"slower finish retains record");
    auto faster=finish;faster.ticks=380;faster.splits[3]=380;
    require(records.finish(faster)&&records.time(finish.course,finish.vehicle)==380,"faster finish improves record");
    require(records.time(Course::Terrace,finish.vehicle)==0&&records.time(finish.course,Vehicle::RidgeBuggy)==0,"records isolated by course and vehicle");
    // The technical goal is an ordinary opt-in drive, not a score multiplier.
    // Follow the established fast road through its real finish; it must fail
    // only in Survey mode, then permit physical return to the marker.
    Trial race,survey;
    require(survey.chooseGoal(TrialGoal::Survey)&&survey.needsSurvey(),"select technical goal before start");
    evidence::Drive roadPilot(false);
    while(race.end==End::Running){
        auto c=roadPilot.input(race);
        race.advance(c,p); survey.advance(c,p);
        require(race.pos.x==survey.pos.x&&race.pos.z==survey.pos.z&&race.velocity==survey.velocity,"goal cannot alter handling");
    }
    require(race.end==End::Complete&&race.ticks==429&&!race.surveyed,"optional survey keeps ordinary race unchanged");
    require(survey.end==End::Running&&survey.next==3&&!survey.surveyed&&survey.needsSurvey(),"fast road fails technical finish");
    require(!survey.chooseGoal(TrialGoal::Race),"cannot change goal during attempt");
    evidence::Drive returnPilot(true);returnPilot.route={marker,gates.back()};
    while(survey.end==End::Running)survey.advance(returnPilot.input(survey),p);
    require(survey.end==End::Complete&&survey.next==4&&survey.surveyed&&survey.ticks>race.ticks,"actual drive back to marker then finish");
    Trial directSurvey;
    require(directSurvey.chooseGoal(TrialGoal::Survey),"select direct survey alternate");
    evidence::Drive surveyPilot(true);
    while(directSurvey.end==End::Running)directSurvey.advance(surveyPilot.input(directSurvey),p);
    require(directSurvey.end==End::Complete&&directSurvey.ticks==552&&directSurvey.surveyed,"direct survey line remains valid under mandatory goal");
    CourseRecords goalRecords;
    require(goalRecords.finish(race)&&goalRecords.finish(survey),"both actual goal completions set separate bests");
    require(goalRecords.time(race.course,race.vehicle)==race.ticks&&goalRecords.time(survey.course,survey.vehicle,TrialGoal::Survey)==survey.ticks,"goal-keyed bests");
    auto retained=race;retained.retainedTerrain=true;retained.ticks-=10;retained.splits.back()=retained.ticks;
    require(goalRecords.finish(retained)&&goalRecords.time(race.course,race.vehicle)==race.ticks&&goalRecords.time(race.course,race.vehicle,TrialGoal::Race,true)==retained.ticks,"retained retry or lap cannot affect fresh record");
    auto forged=survey;forged.surveyed=false;
    require(!goalRecords.finish(forged),"reject unsurveyed technical completion");
    Trial workshopGoal;workshopGoal.workshop=true;
    require(!workshopGoal.chooseGoal(TrialGoal::Survey),"workshop goal cannot be changed during trial");
    require(goalRecords.time(survey.course,survey.vehicle,TrialGoal::Survey,true)==0,"survey retained best independent");
    printf("fresh race %d ticks; technical road refused then marker+finish %d ticks; retained best %d ticks\n",race.ticks,survey.ticks,retained.ticks);
    const auto bankSample=bankSurveySample();
    require(bankSample.valid()&&bankSample.points[1].x==2.33f&&bankSample.survey.x==-1.22f&&bankSample.patches[0].shape==PatchProfile::RiseEast,"playable Bank Survey template");
    const auto sampleScene=workshopScene(bankSample);
    require(sampleScene.pos.size()!=baseline.pos.size(),"sample native loose stock differs");
    // Exercise the actual saved example against native authored start-stock
    // samples (controller and sampling only; no CPU simulation of moving grains).
    Trial sampleRun;sampleRun.workshop=true;sampleRun.route=bankSample;
    evidence::Drive samplePilot(true);
    samplePilot.route={bankSample.points[0],bankSample.survey,bankSample.points[1],bankSample.points[2],bankSample.points[3]};
    const auto sampleParticles=samples(sampleScene);
    unsigned sampledBankTicks=0;float sampleWet=0;
    while(sampleRun.end==End::Running){
        auto f=measureGround(sampleParticles,sampleRun.pos,sampleRun.heading);
        if(bankSample.patches[0].covers(sampleRun.pos.x,sampleRun.pos.z)){++sampledBankTicks;sampleWet=std::max(sampleWet,f.wetFraction);}
        sampleRun.advance(samplePilot.input(sampleRun),p,&f);
    }
    printf("Bank Survey sample controller: %d ticks, %d gates, survey %d, %u bank ticks, clay %.2f\n",sampleRun.ticks,sampleRun.next,sampleRun.surveyed,sampledBankTicks,sampleWet);
    require(sampleRun.end==End::Complete&&sampleRun.next==4&&sampleRun.surveyed&&sampledBankTicks>0&&sampleWet>.4f,"sample full route with native authored static stock sampling");
    CourseRecords sampleScores;
    require(!sampleScores.finish(sampleRun)&&sampleScores.time(Course::Overburden,sampleRun.vehicle)==0,"sample remains unscored");
    WorkshopHistory sampleHistory;
    require(sampleHistory.apply(bankSample)&&sampleHistory.dirty()&&sampleHistory.canUndo(),"sample is ordinary undoable edit");
    require(!sampleHistory.apply(bankSample)&&sampleHistory.undo()&&sameWorkshop(sampleHistory.current(),WorkshopRoute{}),"sample no-op and undo");
    require(sampleHistory.redo()&&sameWorkshop(sampleHistory.current(),bankSample),"sample redo");
    // Author a mandatory FIELD inspection, distinct from the built-in goal.
    // Starting stock and steering are paired against an optional route.
    WorkshopRoute optionalRoute;
    require(optionalRoute.place(4,-3.15f,.10f,.35f),"field survey relocation");
    auto fieldRoute=optionalRoute;fieldRoute.surveyRule=SurveyRule::AfterBench;
    auto finishRoute=optionalRoute;finishRoute.surveyRule=SurveyRule::BeforeFinish;
    require(fieldRoute.valid()&&finishRoute.valid(),"valid authored survey rules");
    const auto optScene=workshopScene(optionalRoute), fieldScene=workshopScene(fieldRoute), finishScene=workshopScene(finishRoute);
    require(optScene.phase==fieldScene.phase&&optScene.phase==finishScene.phase&&optScene.pos.size()==fieldScene.pos.size()&&optScene.pos.size()==finishScene.pos.size(),"goal policy leaves finite stock/pins unchanged");
    for(size_t i=0;i<optScene.pos.size();++i){
        auto a=optScene.pos[i],b=fieldScene.pos[i],c=finishScene.pos[i];
        require(a.x==b.x&&a.y==b.y&&a.z==b.z&&a.w==b.w&&a.x==c.x&&a.y==c.y&&a.z==c.z&&a.w==c.w,"identical authored stock under policy");
    }
    WorkshopHistory goalHistory;
    require(goalHistory.apply(optionalRoute)&&goalHistory.apply(finishRoute)&&goalHistory.apply(fieldRoute),"goal authored as independent history edit");
    goalHistory.markSaved();
    require(goalHistory.undo()&&sameWorkshop(goalHistory.current(),finishRoute)&&goalHistory.dirty(),"undo field to finish mode");
    require(goalHistory.redo()&&sameWorkshop(goalHistory.current(),fieldRoute)&&!goalHistory.dirty(),"redo field and exact saved baseline");
    auto invalidRule=fieldRoute;invalidRule.surveyRule=static_cast<SurveyRule>(3);
    require(!invalidRule.valid()&&!goalHistory.apply(invalidRule)&&sameWorkshop(goalHistory.current(),fieldRoute),"reject invalid goal without history mutation");
    std::ostringstream invalidWrite;
    require(!writeWorkshop(invalidWrite,invalidRule)&&invalidWrite.str().empty(),"invalid goal cannot serialize");
    for(const auto* recipe:{&optionalRoute,&finishRoute,&fieldRoute}){
        std::stringstream file;WorkshopRoute reopened;
        require(writeWorkshop(file,*recipe)&&readWorkshop(file,reopened)&&sameWorkshop(*recipe,reopened),"all authored policy modes saved and reopened exactly");
    }
    std::stringstream goalFile;require(writeWorkshop(goalFile,fieldRoute),"write v5 field recipe");
    WorkshopRoute fieldReopened;
    require(readWorkshop(goalFile,fieldReopened)&&sameWorkshop(fieldReopened,fieldRoute),"saved field goal roundtrip");
    auto badGoal=goalFile.str();badGoal.replace(badGoal.size()-2,1,"9");
    std::istringstream badRule(badGoal);
    require(!readWorkshop(badRule,fieldReopened)&&sameWorkshop(fieldReopened,fieldRoute),"invalid saved goal transactional");
    auto v4=goalFile.str();v4.replace(v4.find("MUDLARK_ROUTE_5"),15,"MUDLARK_ROUTE_4");v4.resize(v4.size()-2);
    std::istringstream priorRoute(v4);WorkshopRoute v4Read;
    require(readWorkshop(priorRoute,v4Read)&&sameWorkshop(v4Read,optionalRoute),"v4 preserves optional rule and exact geometry");
    auto stockSamples=samples(fieldScene);
    Trial optionalRun,fieldRun,finishRun;
    optionalRun.workshop=fieldRun.workshop=finishRun.workshop=true;
    optionalRun.route=optionalRoute;fieldRun.route=fieldReopened;finishRun.route=finishRoute;
    // Visit the marker too early, then drive normal BENCH/CUT line. FIELD
    // must refuse the early inspection although the geometry is identical.
    evidence::Drive early(false);early.route={optionalRoute.survey,optionalRoute.points[0],{1.72f,-1.25f,.28f,"road"},optionalRoute.points[1]};
    bool earlyReached=false;
    while(optionalRun.end==End::Running&&optionalRun.next<2){
        auto c=early.input(optionalRun);
        auto feedback=measureGround(stockSamples,optionalRun.pos,optionalRun.heading);
        optionalRun.advance(c,p,&feedback);fieldRun.advance(c,p,&feedback);finishRun.advance(c,p,&feedback);
        require(optionalRun.pos.x==fieldRun.pos.x&&optionalRun.pos.z==fieldRun.pos.z&&optionalRun.velocity==fieldRun.velocity&&
                optionalRun.pos.x==finishRun.pos.x&&optionalRun.pos.z==finishRun.pos.z,"authored goal never changes driving dynamics");
        if(optionalRun.surveyed&&optionalRun.next==0)earlyReached=true;
    }
    require(earlyReached&&optionalRun.next==2&&finishRun.next==2&&finishRun.surveyed,
            "early inspection reached and optional/finish-policy CUT accepted normally");
    require(fieldRun.end==End::Running&&fieldRun.next==1&&!fieldRun.surveyed&&fieldRun.lockedGate(1)&&within(fieldRun.pos,fieldRoute.points[1]),
            "FIELD refuses early inspection and locks actual CUT");
    require(!fieldRun.chooseGoal(TrialGoal::Race),"authored route cannot be bypassed by built-in mode toggle");
    const int lockedTick=fieldRun.ticks;
    // Real controls from locked CUT back to marker, then ordinary ordered return.
    evidence::Drive fieldReturn(true);fieldReturn.route={fieldRoute.survey,fieldRoute.points[1],fieldRoute.points[2],fieldRoute.points[3]};
    int inspectTick=0;
    while(fieldRun.end==End::Running){
        auto f=measureGround(stockSamples,fieldRun.pos,fieldRun.heading);
        fieldRun.advance(fieldReturn.input(fieldRun),p,&f);
        if(!inspectTick&&fieldRun.surveyed)inspectTick=fieldRun.ticks;
    }
    require(fieldRun.end==End::Complete&&fieldRun.next==4&&fieldRun.surveyed&&inspectTick>lockedTick&&inspectTick<fieldRun.splits[1],
            "FIELD recovery completes all gates only after in-order inspection");
    require(!sampleScores.finish(fieldRun)&&sampleScores.time(Course::Overburden,Vehicle::SurveyBall)==0,
            "authored field completion remains unscored");
    printf("Workshop FIELD policy: early visit rejected, CUT locked at tick %d, actual inspection tick %d, completed %d ticks\n",
           lockedTick,inspectTick,fieldRun.ticks);
    Trial endLock,ordinary;
    endLock.workshop=ordinary.workshop=true;
    endLock.route=finishRoute;ordinary.route=optionalRoute;
    evidence::Drive endPilot(false);
    while(ordinary.end==End::Running){
        auto c=endPilot.input(ordinary);auto f=measureGround(stockSamples,ordinary.pos,ordinary.heading);
        ordinary.advance(c,p,&f);endLock.advance(c,p,&f);
        require(ordinary.pos.x==endLock.pos.x&&ordinary.pos.z==endLock.pos.z,"finish survey policy preserves ordinary steering");
    }
    require(ordinary.end==End::Complete&&!ordinary.surveyed&&endLock.end==End::Running&&endLock.next==3&&endLock.lockedGate(3)&&!endLock.surveyed,
            "authored before-finish mode refuses unsurveyed actual finish");
    const int endLockedTick=endLock.ticks;
    evidence::Drive endReturn(true);endReturn.route={finishRoute.survey,finishRoute.points[3]};
    while(endLock.end==End::Running){auto f=measureGround(stockSamples,endLock.pos,endLock.heading);endLock.advance(endReturn.input(endLock),p,&f);}
    require(endLock.end==End::Complete&&endLock.next==4&&endLock.surveyed&&endLock.ticks>endLockedTick&&!sampleScores.finish(endLock),
            "authored before-finish recovery completes, still unscored");
    printf("Workshop SURVEY policy: FINISH locked at %d; actual survey return completed %d ticks\n",endLockedTick,endLock.ticks);
    WorkshopRoute cursor;
    require(workshopPick(cursor,0,cursor.at(1).x,cursor.at(1).z)==1,"pointer selects actual gate");
    require(workshopPick(cursor,0,cursor.spawnX,cursor.spawnZ)==8,"pointer selects actual start");
    const auto hidden=cursor.patches[1];require(!workshopPick(cursor,0,hidden.x,hidden.z),"pointer excludes hidden OFF patch");
    require(workshopPick(cursor,6,hidden.x,hidden.z)==6,"pointer admits visible selected OFF patch");
    auto proposal=pointerPlacement(cursor,8,-3.55f,.85f);
    require(proposal&&proposal->spawnX==-3.55f&&proposal->spawnZ==.85f&&cursor.defaultSpawn(),"pure pointer placement agrees without mutating recipe");
    require(!pointerPlacement(cursor,8,0,.2f)&&!pointerPlacement(cursor,0,maxX,0)&&!pointerPlacement(cursor,9,0,0),"invalid pointer placements refuse");
    require(pointerPlacement(cursor,1,cursor.at(1).x,cursor.at(1).z)&&sameWorkshop(*pointerPlacement(cursor,1,cursor.at(1).x,cursor.at(1).z),cursor),"pointer no-op deterministic");
    auto patchProposal=pointerPlacement(cursor,5,-1.15f,-1.05f);
    require(patchProposal&&patchProposal->patches[0].x==-1.15f&&patchProposal->patches[0].material==PatchMaterial::Off,"patch placement retains shape/material");
    WorkshopHistory hist;WorkshopRoute initialHistory=hist.current();
    auto variant=initialHistory;require(variant.setPatch(0,TerrainPatch{-1.42f,-1.13f,.7f,PatchMaterial::Clay,5,PatchProfile::RiseEast}),"history patch valid");
    require(!hist.dirty()&&!hist.canUndo()&&!hist.canRedo(),"history baseline");
    require(hist.apply(variant)&&hist.dirty()&&hist.canUndo(),"history edit");
    hist.markSaved();require(!hist.dirty(),"history save");
    require(hist.undo()&&hist.dirty()&&sameWorkshop(hist.current(),initialHistory),"history undo exact");
    require(hist.redo()&&!hist.dirty()&&sameWorkshop(hist.current(),variant),"history redo exact");
    require(!hist.apply(variant)&&!hist.dirty(),"history no-op");
    require(hist.undo(),"history branch point");
    auto malformed=variant;malformed.patches[0].layers=8;
    require(!hist.apply(malformed)&&hist.canRedo(),"invalid edit preserves redo");
    variant.patches[0].shape=PatchProfile::RiseWest;
    require(hist.apply(variant)&&!hist.canRedo()&&hist.dirty(),"history branch");
    for(int i=0;i<40;++i){variant.patches[0].shape=i%2?PatchProfile::RiseEast:PatchProfile::RiseNorth;require(hist.apply(variant),"bounded history edit");}
    unsigned undoCount=0;while(hist.undo())++undoCount;
    require(undoCount==32,"history bounded to 32 undo steps");
    return 0;
} catch(const std::exception& x){fprintf(stderr,"%s\n",x.what()); return 1;}
