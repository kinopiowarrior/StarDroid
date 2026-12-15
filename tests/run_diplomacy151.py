#!/usr/bin/env python3
"""Exercise production diplomacy command emission, validation, state playback and victory.
No original game data or device is required; fixture unit lists replace simulation data.
"""
from pathlib import Path
import os,subprocess,json,re
R=Path(__file__).resolve().parents[1];W=R/'build-native/diplomacy151';W.mkdir(parents=True,exist_ok=True)
def method(text,start):
    a=text.index(start);b=text.index('{',a);depth=1;i=b+1
    while depth:
        depth+=(text[i]=='{')-(text[i]=='}');i+=1
    return text[a:i]
sandbox=(R/'native-engine/web/sandbox.h').read_text();multi=(R/'native/multiplayer.h').read_text();actions=(R/'native-engine/actions.h').read_text()
source=r'''
#include <array>
#include <vector>
#include <string>
#include <cassert>
#include <cstdint>
#include <stdexcept>
#include <cstdio>
#include <iostream>
namespace bwgame {
using a_string=std::string;
template<class... T> std::string format(const char* f,T... a){char b[1024];snprintf(b,sizeof b,f,a...);return b;}
struct player_t {enum{controller_inactive,controller_computer_game,controller_occupied};int controller=controller_occupied,victory_state=0,color=0;bool initially_active=true;};
namespace eud_mouse105 {bool valid_event(unsigned,unsigned,unsigned){return true;}}
bool valid_eud_chat96(const uint8_t*,size_t){return true;}
}
struct Unit {bool dying=false;};
struct State {std::array<bwgame::player_t,12> players{};std::array<std::array<int,12>,12> alliances{};std::array<unsigned,12> shared_vision{};std::array<std::vector<Unit*>,12> player_units;};
template<class T> const T& ptr(const T& p){return p;}
int count_units(State& s,int p){return int(s.player_units[p].size());}
struct Cmd {std::vector<uint8_t> out,pend;void begin(int op){pend={uint8_t(op)};}void u16(unsigned v){pend.push_back(v);pend.push_back(v>>8);}void u32(unsigned v){u16(v);u16(v>>16);}void end(){out.push_back(pend.size());out.push_back(0);out.insert(out.end(),pend.begin(),pend.end());}};
struct FakeUI {State st;struct{bool team_game=false;}game_st;struct{int game_type=2;std::array<std::string,12> player_names;}rep;Cmd cmds;
int my_player=0,outcome=0;bool spectator=false,competitive=true,events_seeded=true;
bool player_defeated(int p){return st.players[p].victory_state>0&&st.players[p].victory_state<3;}
bool unit_dying(Unit* u){return u->dying;}
'''
source+=method(sandbox,'void on_victory_state(int owner, int state)').replace(' override','')+'\n'
source+=method(sandbox,'virtual void check_last_standing()')+'\n};\n'
source+='FakeUI* g_ui=nullptr;bool net_active=true;struct Campaign {bool eud101_valid_chat_mode101(unsigned){return true;}};Campaign* g_campaign=nullptr;\n'
source+='#include "'+str(R/'native/diplomacy151.h')+'"\n'
source+=method(multi,'static void net_validate(')+'\n'
source+=r'''
struct Reader {const uint8_t* p;template<class T> T get(){T result=0;for(unsigned i=0;i<sizeof(T);++i)result|=T(*p++)<<(8*i);return result;}};
struct Actions {State& st;bool action_set_alliances(int p,std::array<int,12> a){st.alliances[p]=a;return true;}bool action_set_shared_vision(int p,unsigned a){st.shared_vision[p]=(st.shared_vision[p]&0xff00)|(a&255);return true;}
'''
source+='template<class reader_T>\n'+method(actions,'bool read_action_set_alliances(')+'\n'
source+='template<class reader_T>\n'+method(actions,'bool read_action_set_shared_vision(')+'\n};\n'
source+=r'''
void apply_fixture(State& st,const std::vector<uint8_t>& data){Actions a{st};for(size_t i=0;i<data.size();){size_t n=data[i];int op=data[i+2];Reader r{data.data()+i+3};if(op==14)a.read_action_set_alliances(0,r);else if(op==13)a.read_action_set_shared_vision(0,r);else assert(false);i+=2+n;}}
void reset(FakeUI& ui){ui=FakeUI{};for(int p=0;p<12;++p){ui.st.players[p].controller=p<3?bwgame::player_t::controller_occupied:0;ui.st.players[p].initially_active=p<3;ui.st.alliances[p][p]=1;ui.st.shared_vision[p]=1u<<p;}ui.rep.player_names[1]="Guest";g_ui=&ui;net_active=true;}
bool rejects(const std::vector<uint8_t>& data){try{net_validate(data.data(),data.size());return false;}catch(const std::runtime_error&){return true;}}
int main(){FakeUI ui;reset(ui);
 assert(std::string(diplomacy_text151()).find("Guest")!=std::string::npos);
 diplomacy_command151(3,3,1,2|512|65536);
 assert(ui.st.alliances[0][1]==0&&ui.st.shared_vision[0]==1); // command stream only
 assert(ui.cmds.out.size()==12);net_validate(ui.cmds.out.data(),ui.cmds.out.size());
 State peer=ui.st;apply_fixture(peer,ui.cmds.out);apply_fixture(ui.st,ui.cmds.out);
 assert(ui.st.alliances==peer.alliances&&ui.st.shared_vision==peer.shared_vision);
 assert(peer.alliances[0][1]==2&&peer.alliances[0][0]==2&&peer.alliances[1][0]==0);
 assert(peer.shared_vision[0]==3&&peer.shared_vision[1]==2); // direction unchanged
 auto packet=ui.cmds.out;ui.game_st.team_game=true;assert(rejects(packet));
 ui.cmds.out.clear();diplomacy_command151(7,7,1,0x1ffff);assert(ui.cmds.out.empty());
 ui.game_st.team_game=false;ui.rep.game_type=3;assert(rejects(packet));
 ui.rep.game_type=2;auto bad=packet;bad[3]|=3;assert(rejects(bad));bad=packet;bad[6]=1;assert(rejects(bad));
 assert(rejects({3,0,13,255,1})&&rejects({4,0,14,0,0,0}));
 reset(ui);ui.st.players[1].controller=10;diplomacy_command151(3,3,0,2|512);assert(ui.cmds.out.empty()); // stale roster
 reset(ui);ui.st.alliances[0][2]=2;ui.st.shared_vision[0]|=4;diplomacy_command151(3,1,0,2);
 apply_fixture(ui.st,ui.cmds.out);assert(ui.st.alliances[0][2]==2&&ui.st.shared_vision[0]==5); // trigger fields preserved
 reset(ui);ui.st.alliances[0][3]=1;ui.st.players[3].controller=7;ui.st.alliances[0][4]=1;
 diplomacy_command151(0,0,1,65536);apply_fixture(ui.st,ui.cmds.out);
 assert(ui.st.alliances[0][3]==1&&ui.st.alliances[0][4]==1&&ui.st.alliances[0][0]==2); // neutral/inactive owners preserved
 ui.cmds.out.clear();ui.st.alliances[0][3]=2;ui.st.alliances[0][4]=2;
 diplomacy_command151(0,0,0,65536);apply_fixture(ui.st,ui.cmds.out);
 assert(!diplomacy_victory151(0)&&ui.st.alliances[0][3]==2&&ui.st.alliances[0][4]==2); // inert statuses cannot keep checkbox on
 reset(ui);Unit a,b;ui.st.player_units[0]={&a};ui.st.player_units[1]={&b};ui.st.players[2].initially_active=false;
 ui.st.alliances[0][1]=ui.st.alliances[1][0]=1;ui.check_last_standing();assert(ui.outcome==0); // ceasefire is not victory
 ui.st.alliances[0][1]=2;ui.check_last_standing();assert(ui.outcome==0); // both must opt in
 ui.st.alliances[1][0]=2;ui.check_last_standing();assert(ui.outcome==1);
 ui.outcome=0;ui.on_victory_state(1,3);assert(ui.outcome==1); // callback order cannot report allied defeat
 ui.outcome=0;ui.st.alliances[1][0]=0;ui.on_victory_state(1,3);assert(ui.outcome==2);
 ui.outcome=0;ui.st.player_units[1].clear();ui.check_last_standing();assert(ui.outcome==1); // last survivor
 ui.outcome=0;ui.st.player_units[0].clear();ui.check_last_standing();assert(ui.outcome==2);
 std::cout<<"Diplomacy native: command validation, two-peer playback, trigger preservation, victory checks passed\n";
}
'''
(W/'native.cpp').write_text(source)
subprocess.run(['c++','-std=c++17','-O1','-g','-fsanitize=address,undefined',str(W/'native.cpp'),'-o',str(W/'native-test')],check=True)
subprocess.run([str(W/'native-test')],check=True,env={**os.environ,'ASAN_OPTIONS':'detect_leaks=0'})
java=R/'.tools/jdk-17.0.21+9/bin';jdir=W/'java';jdir.mkdir(exist_ok=True)
subprocess.run([str(java/'javac'),'-d',str(jdir),str(R/'app/src/main/java/org/openbw/androidtest/Diplomacy151.java'),str(R/'tests/Diplomacy151Harness.java')],check=True)
subprocess.run([str(java/'java'),'-cp',str(jdir),'org.openbw.androidtest.Diplomacy151Harness'],check=True)
report={'passed':True,'scope':['production command emission and packet validation','two-peer state application with original action readers','unchanged UMS trigger state retained','team and FFA locks','departed player ignored','mutual allied victory and callback ordering','Java draft parse and updates'],'limits':['synthetic state/unit fixture','no live wireless or physical device/UI test']}
(R/'validation/diplomacy151.json').write_text(json.dumps(report,indent=2)+'\n')
