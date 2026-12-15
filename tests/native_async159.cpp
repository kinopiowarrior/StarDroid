#define STARDROID_ASYNC159_TEST
#include "async_fixture159.h"
#include <future>
#include <iostream>
#include <stdexcept>
namespace hd=stardroid::remastered::live;
namespace fixture=async_fixture159;
static unsigned checks=0;
static void need(bool value,const char* why){++checks;if(!value)throw std::runtime_error(why);}
struct Gate {
    std::mutex mutex;std::condition_variable cv;bool blocked=false,entered=false;
    void pause(){std::lock_guard<std::mutex> lock(mutex);blocked=true;entered=false;}
    void arrive(){std::unique_lock<std::mutex> lock(mutex);if(!blocked)return;entered=true;cv.notify_all();cv.wait(lock,[&]{return !blocked;});}
    void wait(){std::unique_lock<std::mutex> lock(mutex);if(!cv.wait_for(lock,std::chrono::seconds(5),[&]{return entered;}))throw std::runtime_error("Worker did not enter gate");}
    void resume(){std::lock_guard<std::mutex> lock(mutex);blocked=false;cv.notify_all();}
} gate;
static void decode_gate(){gate.arrive();}
int main(int argc,char**argv){try{
    need(argc==2,"Usage: async159 WORKDIR");const std::filesystem::path work=argv[1];
    fixture::generation(work/"one");fixture::generation(work/"two",0xf800);fixture::generation(work/"bad",0,true);
    hd::active_memory_profile133.store(hd::BASE133);hd::async_render159.store(true);hd::async_decode_hook159=decode_gate;
    auto p=hd::read_pack((work/"one").string());p->source[6]=5;
    const auto reference=p->get(5,0,false);need(bool(reference),"Synchronous API changed");
    gate.pause();p->prefetch159(5,1,true,true);gate.wait();
    // Render hits AND misses must return while an actual decode is suspended.
    auto render=std::async(std::launch::async,[&]{return std::make_pair(p->get_for_render159(5,0,false),p->get_for_render159(5,1,true));});
    const bool responsive=render.wait_for(std::chrono::seconds(1))==std::future_status::ready;
    if(!responsive)gate.resume();need(responsive,"Renderer blocked on worker decode");
    const auto result=render.get();need(result.first==reference&&!result.second,"Cold/warm render lookup contract failed");
    for(unsigned i=0;i<200;++i)p->prefetch159(6,1,true,true);
    for(unsigned f=2;f<204;++f)p->prefetch159(5,f,true,false);
    auto busy=p->async_stats159();need(busy.queued==128&&busy.inflight==1&&busy.deduplicated>=200&&busy.dropped>0,"Queue/dedup bounds failed");
    p->prefetch159(5,201,true,true);need(p->async_stats159().queued==128,"Urgent admission exceeded bound");
    gate.resume();need(p->drain_async159(),"Prefetch drain timed out");
    auto first=p->get_for_render159(5,1,true);auto alias=p->get_for_render159(6,1,true);
    need(first&&alias==first,"Alias did not share decoded frame");
    auto expected=hd::decode_body(*p->animations[5],hd::bodies[5],1,true);
    need(fixture::equal(*first,*expected),"Worker changed authored layers/geometry");
    need(p->get_for_render159(5,201,true)!=nullptr,"Current visible request starved behind predictions");
    auto stats=p->async_stats159();need(stats.queue_peak<=128&&!stats.reserved&&stats.peak_reserved<=64u*1024u*1024u,"Worker reservation bound failed");
    need(p->memory_stats133().decoded_bytes<=hd::memory_limits133(hd::BASE133).sprite_bytes,"Decoded cache exceeded profile");
    // Optional material upgrade retains old HD art and its lease throughout.
    gate.pause();auto baked=p->get_for_render159(5,0,true);gate.wait();
    need(baked==reference&&baked->material.empty(),"Upgrade dropped or mutated baked art");
    need(p->get_for_render159(5,0,true)==baked,"Pending upgrade lost old frame");
    gate.resume();need(p->drain_async159(),"Upgrade did not finish");auto lit=p->get_for_render159(5,0,true);
    need(lit&&!lit->material.empty()&&reference->material.empty(),"Published upgrade mutated borrowed art");
    need(lit->poses[0].gpu_identity!=reference->poses[0].gpu_identity,"Upgrade reused stale GPU identity");
    // Trim invalidates queued and in-flight publication; a new epoch reopens
    // through the generation descriptor and retains outstanding frame leases.
    gate.pause();p->prefetch159(0,1,true,true);gate.wait();const auto leased=lit;
    p->release_memory133();need(!p->memory_stats133().decoded_bytes&&!p->memory_stats133().mapped_count,"Trim retained cache/mapping");
    need(!p->get_for_render159(5,2,true),"Trim returned stale cache");
    stardroid::remastered::FramePlacement place;
    need(!p->frame_placement133(5,2,place),"Cold async geometry performed synchronous map");
    gate.resume();need(p->drain_async159(),"Post-trim reload failed");
    need(p->async_stats159().canceled>0&&p->get_for_render159(5,2,true),"Stale worker result published or reload missing");
    need(fixture::equal(*leased,*hd::decode_body(*p->animations[5],hd::bodies[5],0,true)),"Trim invalidated borrowed pixels");
    need(p->frame_placement133(5,2,place),"Ready metadata unavailable after worker publication");
    // Empty HD frames remain successful empty art; unavailable inputs do not
    // decode every render frame after a permanent format failure.
    p->prefetch159(5,203,true,true);need(p->drain_async159(),"Empty prefetch failed");
    auto empty=p->get_for_render159(5,203,true);need(empty&&empty->poses[0].empty(),"Intentional empty frame fell back");
    need(!p->get_for_render159(999,0)&&!p->get_for_render159(5,204),"Bounds accepted invalid frame");
    auto bad=hd::read_pack((work/"bad").string());bad->prefetch159(5,1,true,true);need(bad->drain_async159(),"Invalid asset worker did not finish");
    const auto bad_count=bad->async_stats159().requested;
    for(int i=0;i<100;++i)need(!bad->get_for_render159(5,1,true),"Malformed diffuse accepted");
    need(bad->async_stats159().requested==bad_count,"Malformed frame retried every draw");
    // Diffuse-only assets stay warm without useless material requests each
    // frame, for both synchronously seeded and asynchronously loaded crops.
    fixture::generation(work/"plain",0x7bef,false,false);
    auto plain=hd::read_pack((work/"plain").string());
    auto plain_seed=plain->get(5,0,false);plain->prefetch159(5,1,true,true);
    need(plain->drain_async159(),"Diffuse-only prefetch did not settle");
    const auto plain_requests=plain->async_stats159().requested;
    for(int i=0;i<20;++i){
        plain->prefetch159(5,0,true,true);plain->prefetch159(5,1,true,true);
        need(plain->get_for_render159(5,0,true)==plain_seed&&plain->get_for_render159(5,1,true),"Diffuse-only frame disappeared");
    }
    need(plain->drain_async159()&&plain->async_stats159().requested==plain_requests,"Absent material layer requested every draw");
    // Cache pressure is transient: protect borrowed art, admit diffuse if
    // optional materials do not fit, and retry once a pinned reservation ends.
    {
        auto pressure=hd::read_pack((work/"one").string());
        const auto diffuse=hd::decode_body(*pressure->animations[5],hd::bodies[5],1,false);
        auto reservation=std::make_shared<hd::Sprite>();
        reservation->bytes=hd::memory_limits133(hd::BASE133).sprite_bytes-diffuse->bytes-32;
        pressure->recent.push_front(999999);pressure->cache.emplace(999999,hd::Pack::Cached{reservation,pressure->recent.begin()});pressure->bytes=reservation->bytes;
        pressure->prefetch159(5,1,true,true);need(pressure->drain_async159(),"Pinned diffuse admission stalled");
        auto reduced=pressure->get_for_render159(5,1,true);
        need(reduced&&reduced->material.empty()&&fixture::equal(*reduced,*diffuse),"Pressure lost valid diffuse fallback");
        need(pressure->cache.count(999999)&&pressure->bytes<=hd::memory_limits133(hd::BASE133).sprite_bytes,"Worker evicted borrowed art or exceeded bound");
        const auto done=pressure->async_stats159().requested;
        for(int i=0;i<20;++i)need(pressure->get_for_render159(5,1,true)==reduced,"Pressure fallback did not remain visible");
        need(pressure->async_stats159().requested==done,"Impossible material upgrade retried every draw");
        pressure->release_memory133();reservation=std::make_shared<hd::Sprite>();reservation->bytes=hd::memory_limits133(hd::BASE133).sprite_bytes;
        pressure->recent.push_front(999999);pressure->cache.emplace(999999,hd::Pack::Cached{reservation,pressure->recent.begin()});pressure->bytes=reservation->bytes;
        pressure->prefetch159(5,1,true,true);need(pressure->drain_async159(),"Pinned full pressure stalled");
        need(pressure->async_stats159().completed==1,"Full pinned cache admitted an extra frame");
        reservation.reset();pressure->prefetch159(5,1,true,true);need(pressure->drain_async159(),"Pressure recovery failed to finish");
        need(pressure->get_for_render159(5,1,true)&&!pressure->get_for_render159(5,1,true)->material.empty(),"Transient pressure permanently blocked HD frame");
    }
    // Classic/HD and replacement-generation transitions while work is active.
    need(hd::select_mode((work/"one").string(),true)==2,"Mode activation failed");
    auto old=std::atomic_load(&hd::active_pack);gate.pause();old->prefetch159(5,0,true,true);gate.wait();
    need(hd::select_mode((work/"two").string(),true)==2,"Generation replacement failed");auto newer=std::atomic_load(&hd::active_pack);
    gate.resume();need(old->drain_async159(),"Old generation did not cancel");need(old->memory_stats133().decoded_entries==0,"Old generation repopulated cache");
    newer->prefetch159(5,0,true,true);need(newer->drain_async159(),"New generation failed");auto red=newer->get_for_render159(5,0,true);
    need(red&&!fixture::equal(*red,*lit),"Generation reused old pixels");
    gate.pause();newer->prefetch159(5,1,true,true);gate.wait();
    need(hd::select_mode((work/"two").string(),false)==2,"Classic transition failed");
    gate.resume();need(newer->drain_async159()&&!newer->memory_stats133().decoded_bytes,"Classic worker repopulated HD art");
    need(!newer->get_for_render159(5,1,true)&&newer->async_stats159().queued==0,"Classic scheduled HD work");
    need(hd::select_mode((work/"two").string(),true)==2,"HD return failed");newer->prefetch159(5,1,true,true);
    need(newer->drain_async159()&&newer->get_for_render159(5,1,true),"HD return did not resume worker");
    hd::select_mode("",false);hd::active_memory_profile133.store(hd::BASE133);
    // Destructor must join the worker before releasing its directory/mappings.
    auto dying=hd::read_pack((work/"one").string());gate.pause();dying->prefetch159(5,1,true,true);gate.wait();
    auto destroy=std::async(std::launch::async,[owned=std::move(dying)]()mutable{owned.reset();});
    need(destroy.wait_for(std::chrono::milliseconds(20))==std::future_status::timeout,"Destructor failed to join active decode");
    gate.resume();need(destroy.wait_for(std::chrono::seconds(5))==std::future_status::ready,"Destructor join deadlocked");destroy.get();
    // Repeated camera/mode-pressure-style cycles with concurrent warm reads.
    std::atomic<bool> run{true};auto reader=std::async(std::launch::async,[&]{while(run.load())p->get_for_render159(5,0,true);});
    for(unsigned step=0;step<64;++step){p->prefetch159(5,step%85,true,true);if(step%4==0)p->release_memory133();}
    run.store(false);reader.get();need(p->drain_async159(),"Concurrent pressure did not settle");
    p->prefetch159(5,17,true,true);need(p->drain_async159(),"Final visible frame did not settle");
    need(fixture::equal(*p->get_for_render159(5,17,true),*hd::decode_body(*p->animations[5],hd::bodies[5],17,true)),"Stress changed final output");
    std::cout<<"RESULT {\"passed\":true,\"checks\":"<<checks<<",\"queueLimit\":128,\"queuePeak\":"<<stats.queue_peak<<",\"exactLayers\":7,\"phonePerformanceEvidence\":false}\n";
}catch(const std::exception& e){gate.resume();std::cerr<<e.what()<<'\n';return 1;}}
