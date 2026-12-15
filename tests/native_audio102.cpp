// Test102 native decoder: actual output extraction plus malformed/bounded cases.
#include "../native/audio.h"
#include <fstream>
#include <iostream>
#include <thread>
#include <random>
using Bytes=std::vector<uint8_t>;
static unsigned checks=0;
static void check(bool b,const char* message){++checks;if(!b)throw std::runtime_error(message);}
static void w16(Bytes& b,size_t p,uint16_t x){b.at(p)=x;b.at(p+1)=x>>8;}
static void w32(Bytes& b,size_t p,uint32_t x){for(int i=0;i<4;i++)b.at(p+i)=x>>(i*8);}
static Bytes file(const char* p){std::ifstream f(p,std::ios::binary);if(!f)throw std::runtime_error("Cannot read input");return {std::istreambuf_iterator<char>(f),{}};}
static Bytes wave(unsigned format,unsigned channels,unsigned bits,unsigned align,Bytes data,Bytes extension={}){
 const size_t fsize=16+extension.size(),pad=fsize&1;Bytes b(12+8+fsize+pad+8+data.size());
 memcpy(b.data(),"RIFF",4);w32(b,4,b.size()-8);memcpy(b.data()+8,"WAVEfmt ",8);w32(b,16,fsize);w16(b,20,format);w16(b,22,channels);w32(b,24,22050);w32(b,28,22050*align);w16(b,32,align);w16(b,34,bits);
 std::copy(extension.begin(),extension.end(),b.begin()+36);size_t p=20+fsize+pad;memcpy(b.data()+p,"data",4);w32(b,p+4,data.size());std::copy(data.begin(),data.end(),b.begin()+p+8);return b;
}
static auto decode(const Bytes& b){return naudio::wav(b.data(),b.size());}
static void reject(const Bytes& b,const char* what){bool bad=false;try{decode(b);}catch(const std::runtime_error&){bad=true;}check(bad,what);}
static void selftest(){
 Bytes pcm=wave(1,1,16,2,Bytes{0,64,0,192,255,127,0,128});auto original=decode(pcm);
 check(original->pcm==std::vector<float>({.5f,-.5f,32767/32768.f,-1.f}),"PCM samples changed");
 auto bad=pcm;bad.insert(bad.end(),{'L','I','S','T',255,255,255,127,'x'});w32(bad,4,bad.size()-8);check(decode(bad)->pcm==original->pcm,"Optional trailing metadata blocked complete audio");
 bad=pcm;bad.insert(bad.end(),{'d','a','t','a',255,255,255,127,'x'});check(decode(bad)->pcm==original->pcm,"Read protection bytes beyond valid RIFF end");
 bad=pcm;w32(bad,4,0xffffffff);check(decode(bad)->pcm==original->pcm,"Stale RIFF length blocked bounded chunks");
 bad=pcm;bad.pop_back();reject(bad,"Actual truncated PCM accepted");
 bad=pcm;bad.insert(bad.end(),{'d','a','t','a',255,255,255,127,'x'});w32(bad,4,bad.size()-8);reject(bad,"Truncated additional audio accepted");
 bad=pcm;w32(bad,16,0x7fffffff);reject(bad,"Truncated fmt accepted");
 bad=pcm;w16(bad,32,0);reject(bad,"Zero PCM block alignment accepted");
 bad=pcm;w16(bad,22,3);reject(bad,"Third channel accepted");
 bad=pcm;w32(bad,24,0);reject(bad,"Zero sample rate accepted");
 bad=pcm;w32(bad,24,192001);reject(bad,"Oversized sample rate accepted");
 bad=pcm;w32(bad,24,2500);auto low=decode(bad);check(low->rate==2500&&low->pcm==original->pcm,"Low-rate PCM rejected or changed");
 naudio::clear();naudio::play_clip(low,0);std::array<int16_t,960> mixed{};naudio::mix(mixed.data(),480,48000);check(mixed[0]>1000&&!naudio::playing(0),"Low-rate PCM failed to resample and end");naudio::clear();

 for(size_t n=0;n<pcm.size();++n)reject(Bytes(pcm.begin(),pcm.begin()+n),"Truncated PCM prefix accepted");
 auto odd=wave(1,1,8,1,{128,255,0});check(decode(odd)->pcm.size()==3,"Final odd chunk requires absent pad");
 Bytes gsm=wave(49,1,0,65,Bytes(130),Bytes{2,0,64,1});auto g=decode(gsm);check(g->pcm.size()==640,"GSM49 two packets did not decode640 samples");
 for(size_t n=1;n<65;n++)reject(wave(49,1,0,65,Bytes(65+n),Bytes{2,0,64,1}),"Partial GSM packet accepted");
 for(auto p:{22u,32u,34u,38u}){bad=gsm;w16(bad,p,0xffff);reject(bad,"Invalid GSM layout accepted");}
 bad=gsm;w16(bad,36,4);reject(bad,"Truncated GSM fmt extension accepted");
 bad=gsm;w32(bad,24,44100);check(decode(bad)->rate==44100,"GSM WAV non8k declared rate lost");
 // fact trims padding without allocating from an untrusted duration claim.
 bad=gsm;bad.insert(bad.end(),{'f','a','c','t',4,0,0,0,1,0,0,0});w32(bad,4,bad.size()-8);check(decode(bad)->pcm.size()==1,"GSM fact sample count ignored");
 w32(bad,bad.size()-4,0xffffffff);check(decode(bad)->pcm.size()==640,"GSM fact enlarged output");
 Bytes ima(8,0);ima[0]=0;ima[1]=64;auto i=wave(17,1,4,8,ima);check(decode(i)->pcm.size()==9,"IMA retained shape");
 ima[2]=89;reject(wave(17,1,4,8,ima),"Invalid IMA index accepted");
 reject(wave(17,2,4,16,Bytes(12)),"Partial stereo IMA group accepted");
 reject(wave(17,1,4,8,Bytes(3)),"Partial IMA header accepted");
 Bytes ext={22,0,24,0,0,0,0,0,1,0,0,0,0,0,0x10,0,0x80,0,0,0xaa,0,0x38,0x9b,0x71};
 auto ex=wave(0xfffe,1,24,3,{0,0,64,0,0,128},ext);check(decode(ex)->pcm==std::vector<float>({.5f,-1.f}),"Extensible PCM samples wrong");
 bad=ex;w16(bad,38,16);bad[68]=255;bad[71]=255;check(decode(bad)->pcm==std::vector<float>({.5f,-1.f}),"Extensible PCM padding bits not ignored");
 bad=ex;bad[55]^=1;reject(bad,"Unknown extensible GUID accepted");
 auto headroom=wave(3,1,32,4,{0,0,0,64,0,0,0,192});check(decode(headroom)->pcm==std::vector<float>({2.f,-2.f}),"Float PCM headroom clipped before mixing");
 naudio::clear();int hid=naudio::add(headroom.data(),headroom.size());naudio::play(hid,0,32,0);std::array<int16_t,2> hmix{};naudio::mix(hmix.data(),1,48000);check(hmix[0]==16383,"Float PCM volume applied after premature clipping");naudio::clear();
 reject(wave(3,1,32,4,{0,0,128,127}),"Infinite float accepted");reject(wave(3,1,32,4,{1,0,128,127}),"NaN float accepted");
 Bytes ms_ext={8,0,4,0,1,0,0,1,0,0};Bytes ms_data={0,16,0,232,3,24,252,0x12};
 auto ms=wave(2,1,4,8,ms_data,ms_ext);auto m=decode(ms);check(m->pcm==std::vector<float>({-1000/32768.f,1000/32768.f,1016/32768.f,1048/32768.f}),"Microsoft ADPCM custom coefficient output wrong");
 bad=ms;bad[54]=1;reject(bad,"Invalid Microsoft ADPCM predictor accepted");
 bad=ms;w16(bad,40,0);reject(bad,"Zero Microsoft ADPCM coefficients accepted");
 bad=ms;w16(bad,38,5);reject(bad,"Microsoft ADPCM block sample count mismatch accepted");
 for(size_t n=1;n<7;++n)reject(wave(2,1,4,8,Bytes(n),ms_ext),"Truncated Microsoft ADPCM header accepted");
 bad=ms;w16(bad,42,32767);w16(bad,44,32768);w16(bad,55,65535);check(decode(bad)->pcm.size()==4,"Extreme Microsoft ADPCM fields rejected");
 reject(wave(49,1,0,65,Bytes((naudio::max_pcm_samples/320+1)*65),{2,0,64,1}),"GSM decoded-size limit missing");
 reject(wave(55,1,0,1,Bytes(8)),"Unimplemented codec accepted");
 bool limit=false;try{naudio::wav(reinterpret_cast<const uint8_t*>("RIFF"),naudio::max_audio_bytes+1);}catch(const std::runtime_error&){limit=true;}check(limit,"Input cap applied after access");
 std::mt19937 rng(0x1161102);for(unsigned k=0;k<1500;++k){bad=gsm;for(size_t p=48;p<bad.size();++p)bad[p]=uint8_t(rng());auto c=decode(bad);check(c->pcm.size()==640,"Random packed GSM size changed");for(float f:c->pcm)check(std::isfinite(f)&&f>=-1&&f<=1,"Random GSM sample invalid");}
 for(unsigned k=0;k<2000;++k){bad=pcm;bad.resize(rng()%120);for(unsigned j=0;j<4&&bad.size();++j)bad[rng()%bad.size()]=uint8_t(rng());try{auto c=decode(bad);check(c->pcm.size()<=naudio::max_pcm_samples,"Mutation sample bound");}catch(const std::runtime_error&){++checks;}}
 naudio::clear();int id=naudio::add(pcm.data(),pcm.size());naudio::play(id,0,128,0);naudio::release(id);check(naudio::playing(0),"Releasing handle killed active shared voice");int reuse=naudio::add(pcm.data(),pcm.size());check(id==reuse&&naudio::clips.size()==1,"Released handle not reused");naudio::release(-1);naudio::release(10000);naudio::clear();
 std::shared_ptr<naudio::Clip>a,b;std::thread x([&]{a=decode(gsm);}),y([&]{b=decode(gsm);});x.join();y.join();check(a->pcm==b->pcm,"Independent concurrent GSM state changed");
 std::cout<<"PASS "<<checks<<" audio102 checks\n";
}
int main(int argc,char**argv){try{
 if(argc==2&&std::string(argv[1])=="--selftest"){selftest();return 0;}
 check(argc==3,"Provide input WAV and output float PCM");auto bytes=file(argv[1]);auto clip=decode(bytes);std::ofstream out(argv[2],std::ios::binary);out.write(reinterpret_cast<const char*>(clip->pcm.data()),clip->pcm.size()*sizeof(float));check(bool(out),"Cannot write PCM output");
 std::cout<<"{\"rate\":"<<clip->rate<<",\"channels\":"<<clip->channels<<",\"samples\":"<<clip->pcm.size()<<"}\n";return 0;
}catch(const std::exception&e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
