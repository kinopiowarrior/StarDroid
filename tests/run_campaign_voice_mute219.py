#!/usr/bin/env python3
"""Exercise the actual campaign/UI mute ownership methods without game data."""
import os
from pathlib import Path
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
engine = root / 'native-engine/web'
if not (engine / 'campaign.h').exists():
    subprocess.run(['python3', str(root / 'scripts/prepare_native.py')], check=True)
campaign = (engine / 'campaign.h').read_text()
start = campaign.index('    const trigger::action* scoped_voice_mute219')
end = campaign.index('    int score_cpu_difficulty117', start)
methods = campaign[start:end]
sandbox = (engine / 'sandbox.h').read_text()
assert sandbox.count('campaign_speech_muted') == 2, 'Audio path bypasses the effective mute gate'
assert 'if(a.type==30||a.type==31)observe_speech_mute219(owner,a);' in campaign
preamble = r'''
#include <array>
#include <vector>
#include <cassert>
#include <iostream>
#include <limits>
using std::size_t;
struct trigger {
    struct action {int type=0,flags=0,string_index=0,sound_index=0;};
    std::array<action,64> actions{};
};
struct running_trigger {
    struct action {int flags=0;};
    std::array<action,64> actions{};
    const trigger* t=nullptr;
    size_t current_action_index=0;
    int flags=0;
};
struct sandbox {bool campaign_speech_muted=false; virtual bool unit_speech_muted()const{return campaign_speech_muted;}};
struct campaign_fixture : sandbox {
    int my_player=0, presentation_mission=308;
    bool use_map_settings=false,network_scenario=false;
    struct {bool active=false;} playback100;
    std::array<bool,8> scenario_speech_muted{};
    struct {
        std::array<std::vector<running_trigger>,8> running_triggers;
        std::array<bool,8> trigger_waiting{};
        std::array<int,8> trigger_wait_timers{};
    } st;
'''
test = r'''
    void gate(const trigger::action& action,int owner=0) {
        observe_speech_mute219(owner,action);
        scenario_speech_muted[owner] = action.type == 30;
        if(owner==my_player)campaign_speech_muted=scenario_speech_muted[owner];
    }
};
int main() {
    trigger t{};
    t.actions[0].type=30;
    t.actions[1].type=7;t.actions[1].string_index=20;t.actions[1].sound_index=72;
    t.actions[2].type=31;
    const auto base=[&] {
        campaign_fixture c;
        c.st.running_triggers[0].emplace_back();
        auto& rt=c.st.running_triggers[0][0];rt.t=&t;rt.current_action_index=1;rt.flags=1;rt.actions[1].flags=1;
        c.st.trigger_waiting[0]=true;c.st.trigger_wait_timers[0]=9924;
        return c;
    };
    const auto setup=[&] {auto c=base();c.gate(t.actions[0]);return c;};
    auto c=setup();
    assert(c.unit_speech_muted() && c.voice_mute_scope219()==1);
    c.finish_paused_voice219(21,72);c.finish_paused_voice219(20,71);
    assert(c.voice_mute_scope219()==1 && c.unit_speech_muted());
    c.finish_paused_voice219(20,72);
    assert(c.voice_mute_scope219()==2 && !c.unit_speech_muted());
    assert(c.campaign_speech_muted && c.scenario_speech_muted[0] && c.st.trigger_wait_timers[0]==9924);
    c.gate(t.actions[0],1);assert(c.voice_mute_scope219()==2);
    trigger::action separate_mute{};separate_mute.type=30;
    c.gate(separate_mute);assert(c.voice_mute_scope219()==0 && c.unit_speech_muted());
    c.finish_paused_voice219(20,72);assert(c.unit_speech_muted());
    c=base();c.gate(separate_mute);c.gate(t.actions[0]);c.finish_paused_voice219(20,72);
    assert(c.unit_speech_muted() && c.voice_mute_scope219()==0);
    c=setup();c.finish_paused_voice219(20,72);c.st.trigger_waiting[0]=false;
    assert(c.unit_speech_muted() && c.voice_mute_scope219()==0);
    c.gate(t.actions[2]);assert(!c.campaign_speech_muted && !c.unit_speech_muted());
    for(int snapshot : {1,2}) {
        c=base();c.scenario_speech_muted[0]=c.campaign_speech_muted=true;
        c.restore_voice_mute219(snapshot,20,73);assert(c.voice_mute_scope219()==0 && c.unit_speech_muted());
        c.restore_voice_mute219(snapshot,20,72);
        assert(c.voice_mute_scope219()==snapshot && c.unit_speech_muted()==(snapshot==1));
        c.gate(separate_mute);assert(c.unit_speech_muted() && c.voice_mute_scope219()==0);
    }
    for(int slot=0;slot<3;++slot) {
        t.actions[slot].flags=2;c=setup();c.finish_paused_voice219(20,72);assert(c.voice_mute_scope219()==0 && c.unit_speech_muted());
        t.actions[slot].flags=0;
    }
    t.actions[1].sound_index=0;c=setup();c.finish_paused_voice219(20,0);assert(c.voice_mute_scope219()==0 && c.unit_speech_muted());t.actions[1].sound_index=72;
    t.actions[2].type=4;c=setup();c.finish_paused_voice219(20,72);assert(c.voice_mute_scope219()==0 && c.unit_speech_muted());t.actions[2].type=31;
    c=setup();c.st.running_triggers[0][0].current_action_index=64;c.finish_paused_voice219(20,72);assert(c.unit_speech_muted());
    c=setup();c.st.running_triggers[0][0].current_action_index=std::numeric_limits<size_t>::max();c.finish_paused_voice219(20,72);assert(c.unit_speech_muted());
    c=setup();c.st.trigger_wait_timers[0]=0;c.finish_paused_voice219(20,72);assert(c.unit_speech_muted());
    for(int mode=0;mode<4;++mode){
        c=base();c.use_map_settings=mode==0;c.network_scenario=mode==1;c.playback100.active=mode==2;c.presentation_mission=mode==3?0:308;
        c.gate(t.actions[0]);c.finish_paused_voice219(20,72);assert(c.unit_speech_muted() && c.voice_mute_scope219()==0);
    }
    std::cout<<"PASS campaign voice-mute ownership, script timing, playback identity, overlapping and disabled actions, restore, and noncampaign modes\n";
}
'''
with tempfile.TemporaryDirectory() as directory:
    path = Path(directory)
    source = path / 'test.cpp'
    source.write_text(preamble + methods + test)
    executable = path / 'test'
    subprocess.run([os.environ.get('CXX', 'c++'), '-std=c++17', str(source), '-o', str(executable)], check=True)
    subprocess.run([str(executable)], check=True)
