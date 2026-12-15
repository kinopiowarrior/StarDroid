// Production action reader: owner-isolated EUD input, camera, touch pulse and bounds.
#include "../native-engine/actions.h"
#include <iostream>
#include <stdexcept>
using namespace bwgame;
static int checks95;
static void need95(bool okay,const char* why){++checks95;if(!okay)throw std::runtime_error(why);}
template<class F>static void bad95(F f,const char* why){bool failed=false;try{f();}catch(...){failed=true;}need95(failed,why);}
int main(){try{
 global_state global{};game_state game{};state st{};action_state actions{};
 st.global=&global;st.game=&game;game.map_width=8192;game.map_height=4096;game.eud_enabled95=true;
 action_functions engine(st,actions);
 auto run=[&](int owner,std::initializer_list<uint8_t> bytes){return engine.read_action(owner,bytes.begin(),bytes.size());};
 for(int owner=0;owner<8;owner++)for(int key=0;key<256;key++) {
  need95(run(owner,{206,uint8_t(key),1}),"Key down rejected");
  need95(st.eud_keys95[owner][key]==1,"Key down reached wrong byte");
  need95(run(owner,{206,uint8_t(key),0}),"Key up rejected");
  need95(st.eud_keys95[owner][key]==0,"Key up stuck");
 }
 run(0,{206,18,1});run(1,{206,90,1});
 need95(st.eud_keys95[0][18]&&st.eud_keys95[1][90]&&!st.eud_keys95[1][18]&&!st.eud_keys95[0][90],"Players share input");
 st.current_frame=123;run(2,{208,87});need95(st.eud_key_pulses95[2][87]==155&&!st.eud_keys95[2][87],"Touch pulse became held or too short");
 st.current_frame=150;run(2,{208,87});need95(st.eud_key_pulses95[2][87]==182,"Repeated tap did not extend pulse");
 run(3,{207,0x80,0x05,0x00,0x01});need95(st.eud_cameras95[3]==xy(1408,256)&&st.eud_cameras95[0]==xy(0,0),"Camera input lost coordinates/owner");
 run(1,{208,18});run(1,{209});need95(!st.eud_keys95[1][90]&&!st.eud_key_pulses95[1][18]&&st.eud_keys95[0][18],"Focus clear changed another player");
 state_base_copyable copied=st;need95(copied.eud_keys95==st.eud_keys95&&copied.eud_key_pulses95==st.eud_key_pulses95&&copied.eud_cameras95==st.eud_cameras95,"State copy dropped EUD input");
 auto before=st.eud_keys95;game.eud_enabled95=false;run(0,{206,18,0});run(0,{208,90});run(0,{207,20,0,40,0});run(0,{209});
 need95(st.eud_keys95==before&&!st.eud_key_pulses95[0][90]&&st.eud_cameras95[0]==xy(0,0),"Normal map accepted EUD input mutations");
 game.eud_enabled95=true;
 bad95([&]{run(-1,{206,18,1});},"Negative owner admitted");bad95([&]{run(8,{206,18,1});},"Player9 input admitted");
 bad95([&]{run(0,{206,18,2});},"Nonboolean key state admitted");bad95([&]{run(0,{206,18});},"Truncated key admitted");
 bad95([&]{run(0,{207,255,255,0,0});},"Offmap camera admitted");bad95([&]{run(0,{207,0,0,0});},"Truncated camera admitted");bad95([&]{run(0,{208});},"Truncated pulse admitted");
 std::cout<<"PASS "<<checks95<<" EUD input action checks: all256keys/eightowners, independent physical/pulse states, exact camera, state copying, non-EUD isolation and malformed commands\n";
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
