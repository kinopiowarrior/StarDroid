// Decode the local sound table. Exercise the entire clip, then start at
// its final frame to check the last-to-first interpolation separately.
#include "../../native/runtime.cpp"
#include <iostream>
#include <set>
using namespace bwgame;
static int quant(float v){return int(std::clamp(v,-1.f,.9999f)*32767);}
int main(int argc, char**argv){try{
    if(argc!=5)throw std::runtime_error("Expected StarDat, BrooDat, patch_rt and map");
    for(int i=1;i<=4;++i)open_archive(i-1,argv[i]);
    int races[8]={2,1,1,1,1,1,1,1},slots[8]={1,2};
    configured_init(640,480,0,races,slots,0,true,false,false,nullptr,false,false,true);
    naudio::clear();naudio::effects=1;naudio::master_muted223=naudio::paused=false;
    // Distinguish a table entry from an actual caller in the decoded
    // animation programs or one of the stock selection response ranges.
    std::set<int> scripts,dialogue;
    auto mark=[](auto& dest,int lo,int hi){for(int x=lo;x<=hi;++x)dest.insert(x);};
    for(const auto& unit:g_ui->game_st.unit_types.vec){
        dialogue.insert(unit.ready_sound);
        mark(dialogue,unit.first_what_sound,unit.last_what_sound);
        mark(dialogue,unit.first_yes_sound,unit.last_yes_sound);
        mark(dialogue,unit.first_pissed_sound,unit.last_pissed_sound);
    }
    const auto& script=g_ui->global_st.iscript;
    const auto& code=script.program_data;
    for(size_t i=0;i<script.raw_pc98.size();++i)if(script.raw_pc98[i]){
        using namespace iscript_opcodes;
        switch(code.at(i)-0x808091){
          case opc_playsnd:scripts.insert(code.at(i+1));break;
          case opc_playsndbtwn:mark(scripts,code.at(i+1),code.at(i+2));break;
          case opc_playsndrand:case opc_attackmelee:
            for(int j=0;j<code.at(i+1);++j)scripts.insert(code.at(i+2+j));
            break;
        }
    }
    std::cout<<"INDEX "<<scripts.size()<<" animation ids "<<dialogue.size()<<" unit response ids\n";
    std::set<std::string> names;
    int listed=0,missing=0,invalid=0,played=0,fail=0;
    int64_t samples=0;
    constexpr int hz=48000;
    std::vector<int16_t> buffer(2048);
    for(size_t id=0;id<g_ui->sound_filenames.size();++id){
        const auto& key=g_ui->sound_filenames[id]; if(key.empty())continue;
        ++listed;if(!names.emplace(key.begin(),key.end()).second)continue;
        a_vector<uint8_t> data;
        try {g_ui->load_data_file(data,"sound/"+key);} catch(const std::exception&){}
        if(data.empty()){++missing;std::cout<<"MISSING "<<id<<" script "<<scripts.count(id)<<" response "<<dialogue.count(id)<<" "<<key.c_str()<<"\n";continue;}
        std::shared_ptr<naudio::Clip> c;
        try {c=naudio::wav(data.data(),data.size());}catch(const std::exception&){}
        if(!c || c->pcm.empty() || c->channels<1 || c->channels>2 || c->rate<=0){
            ++invalid;std::cout<<"INVALID "<<id<<"\n";continue;
        }
        ++played;
        const int64_t frames=c->pcm.size()/c->channels;
        int64_t remaining=(frames*hz+c->rate-1)/c->rate;
        samples+=remaining;
        bool ok=naudio::play_clip(c,0);
        while(remaining>1){int k=int(std::min<int64_t>(remaining-1,1024));naudio::mix(buffer.data(),k,hz);remaining-=k;}
        ok=ok&&naudio::playing(0);
        naudio::mix(buffer.data(),1,hz);ok=ok&&!naudio::playing(0);
        naudio::mix(buffer.data(),1,hz);ok=ok&&!buffer[0]&&!buffer[1];
        naudio::play_clip(c,0,true);naudio::voices[0].seek252(frames-1);
        naudio::mix(buffer.data(),5,hz);
        for(int i=0;i<5;++i){
            int64_t t=(frames-1)*hz+int64_t(i)*c->rate;
            int64_t a=(t/hz)%frames,b=(a+1)%frames;
            float f=float(double(t%hz)/hz);
            for(int s=0;s<2;++s){
                int m=s%c->channels;
                float v=c->pcm[a*c->channels+m]*(1-f)+c->pcm[b*c->channels+m]*f;
                if(std::abs(quant(v)-int(buffer[2*i+s]))>1)ok=false;
            }
        }
        if(!ok){++fail;std::cout<<"FAIL "<<id<<"\n";}
    }
    std::cout<<"RESULT "<<listed<<" references "<<names.size()<<" unique "<<missing<<" missing "
             <<invalid<<" invalid "<<played<<" played "<<samples<<" frames "<<fail<<" failures"<<std::endl;
    close_game();return (fail||invalid||!played)?2:0;
}catch(const std::exception& e){std::cerr<<e.what()<<std::endl;return 1;}}
