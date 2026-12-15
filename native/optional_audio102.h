#pragma once
#include <unordered_map>

// Presentation-only cache. It owns no simulation fields and may be discarded
// on a resource change without changing trigger waits or playing voice PCM.
namespace optional_audio102 {
struct retained_clip {std::shared_ptr<naudio::Clip> clip;bwgame::a_string path;};
struct live_clip {std::weak_ptr<naudio::Clip> clip;bwgame::a_string path;};
static std::unordered_map<int,retained_clip> clips;
static std::unordered_map<int,live_clip> live_clips;
static uint64_t revision=uint64_t(-1),decode_attempts=0;
static size_t samples=0;
static constexpr size_t max_cached_samples=16u*1024u*1024u;

inline void clear() {clips.clear();live_clips.clear();samples=0;revision=uint64_t(-1);}
inline void warn(int index,const char* reason) {
    if(!g_ui)return;
    bwgame::a_string name=bwgame::format("sound string %d",index);
    auto it=g_mission_sound_paths102.find(index);
    if(it!=g_mission_sound_paths102.end())name=it->second;
    g_ui->note_audio_warning102(std::move(name),reason);
}
inline std::shared_ptr<naudio::Clip> clip(int index, const bwgame::a_string* captured_path=nullptr) {
    if(!g_campaign)return {};
    if(!g_campaign->game_st.eud_wide_strings95)index=int(uint32_t(index)&0xffffu);
    if(index<1)return {};
    try {
        const auto& bytes=captured_path ? mission_sound_path197(index,*captured_path) : mission_sound(index);
        if(revision!=g_mission_sound_revision102){clear();revision=g_mission_sound_revision102;}
        auto authored=g_mission_sound_paths102.find(index);
        if(authored==g_mission_sound_paths102.end())return {};
        const auto& path=authored->second;
        auto found=clips.find(index);
        if(found!=clips.end()) {
            if(found->second.path==path)return found->second.clip;
            samples-=found->second.clip?found->second.clip->pcm.size():0;clips.erase(found);
        }
        auto live=live_clips.find(index);
        if(live!=live_clips.end()) {
            if(live->second.path==path) {if(auto active=live->second.clip.lock())return active;}
            else live_clips.erase(live);
        }
        std::shared_ptr<naudio::Clip> result;
        if(!bytes.empty()) {
            ++decode_attempts;
            try {result=naudio::wav(bytes.data(),bytes.size());}
            catch(const std::exception& ex){warn(index,ex.what());}
        }
        const size_t count=result?result->pcm.size():0;
        if(count<=max_cached_samples) {
            if(clips.size()>=64||count>max_cached_samples-samples){clips.clear();samples=0;}
            samples+=count;clips.emplace(index,retained_clip{result,path});
        }
        if(result) {
            // Eviction must not change an active effect's identity. Weak entries
            // retain no PCM, including oversized clips outside the strong cache.
            for(auto i=live_clips.begin();i!=live_clips.end();)
                if(i->second.clip.expired())i=live_clips.erase(i);else ++i;
            if(live_clips.size()>=128)live_clips.erase(live_clips.begin());
            live_clips[index]=live_clip{result,path};
        }
        return result;
    }catch(const std::exception& ex){warn(index,ex.what());return {};}
}
inline int duration_ms(uint64_t milliseconds) {
    return int(std::min<uint64_t>(2147483647,milliseconds));
}
inline int duration(const std::shared_ptr<naudio::Clip>& clip) {
    return clip?duration_ms(uint64_t(clip->pcm.size()/clip->channels)*1000/clip->rate):0;
}
inline int voice(int index) {
    if(!g_ui || g_ui->playback100.active)return 0;
    if(!naudio::scenario_enabled223()){naudio::start_scenario223({},index,true);return 0;}
    auto sound=clip(index);
    const int length=duration(sound);
    return naudio::start_scenario223(std::move(sound),index,true) ? length : 0;
}
inline void effect(int index, const bwgame::a_string* path=nullptr) {
    if(!g_ui || g_ui->playback100.active || !naudio::scenario_enabled223())return;
    if(g_campaign&&!g_campaign->game_st.eud_wide_strings95)index=int(uint32_t(index)&0xffffu);
    if(auto sound=clip(index,path))naudio::play_effect(std::move(sound),index);
}
}
