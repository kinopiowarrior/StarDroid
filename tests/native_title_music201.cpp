#include "../native/audio.h"
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>

static void check(bool ok, const char* message) { if (!ok) throw std::runtime_error(message); }

static std::shared_ptr<naudio::Clip> read_clip(const char* path) {
  std::ifstream input(path,std::ios::binary);
  std::vector<uint8_t> bytes{std::istreambuf_iterator<char>(input),std::istreambuf_iterator<char>()};
  return naudio::wav(bytes.data(),bytes.size());
}

static void test_menu_press(const std::shared_ptr<naudio::Clip>& title,const char* path) {
  auto press=read_clip(path);
  // Begin with title music already playing. Reuse the same cursor for each comparison.
  const auto frame=naudio::voices[63].position;
  const int count=int(std::ceil(48000.0*press->pcm.size()/(press->channels*press->rate)))+2;
  auto mix=[&](float effects,float music,bool click){
    naudio::stop(61);
    if(click) naudio::play_clip(press,61);
    naudio::voices[63].position=frame;
    naudio::effects=effects;naudio::music=music;
    std::vector<int16_t> pcm(count*2);
    naudio::mix(pcm.data(),count,48000);
    check(!naudio::playing(61),"menu press looped");
    check(naudio::voices[63].clip==title&&naudio::voices[63].position>frame,"title voice stopped or replaced");
    return pcm;
  };
  const auto title_only=mix(1,.35f,false);
  const auto click_only=mix(.5f,0,true);
  const auto together=mix(.5f,.35f,true);
  const auto quieter=mix(.25f,0,true);
  const auto muted=mix(0,0,true);
  check(mix(0,.35f,true)==title_only,"disabling effects changed music");
  int peak=0,quiet_peak=0;
  for(size_t i=0;i<click_only.size();i++){
    check(muted[i]==0,"mute emitted samples");
    // Summing two independently quantized outputs allows one rounding unit.
    check(std::abs(int(together[i])-int(title_only[i])-int(click_only[i]))<=1,"title and press did not mix");
    peak=std::max(peak,std::abs(int(click_only[i])));
    quiet_peak=std::max(quiet_peak,std::abs(int(quieter[i])));
  }
  check(peak>100&&std::abs(2*quiet_peak-peak)<=1,"effects gain did not scale the press");
  check(together!=click_only&&together!=title_only,"one of the voices was inaudible");
  std::cout<<"PASS original menu press over continuous title, mute, effects zero and half gain (peaks "<<peak<<" / "<<quiet_peak<<")\n";
}

int main(int argc,char** argv) {
  try {
    if (argc!=2 && argc!=3) return 2;
    auto clip=read_clip(argv[1]);
    naudio::play_clip(clip,63);naudio::voices[63].loop=true;
    std::vector<int16_t> pcm(48000*2);
    naudio::paused=true;naudio::mix(pcm.data(),48000,48000);
    check(naudio::position_ms(63)==0,"paused launch advanced");
    naudio::paused=false;bool audible=false;
    for(int i=0;i<4&&!audible;++i) {naudio::mix(pcm.data(),48000,48000);audible=std::any_of(pcm.begin(),pcm.end(),[](int16_t v){return v!=0;});}
    check(audible,"No audible PCM");double before=naudio::position_ms(63);
    naudio::clear_game();check(naudio::playing(63)&&naudio::position_ms(63)==before,"showMain/endGame rewound the title");
    naudio::mix(pcm.data(),48,48000);check(naudio::position_ms(63)!=before,"title stopped at menu");
    std::cout<<"PASS real PCM at 48 kHz, paused cursor, original voice and continuous position through menu reset\n";
    if(argc==3)test_menu_press(clip,argv[2]);
    return 0;
  } catch(const std::exception& error) { std::cerr<<error.what()<<"\n";return 1; }
}
