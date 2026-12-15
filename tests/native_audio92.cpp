// Native decoder and mixer regression; original map recordings stay caller-owned.
#include "../native/audio.h"
#include <fstream>
#include <iostream>
#include <functional>
#include <thread>
using Bytes=std::vector<uint8_t>;
static int checks=0;
static void check(bool value,const char* message){++checks;if(!value)throw std::runtime_error(message);}
static void put16(Bytes& b,size_t p,unsigned n){b[p]=n;b[p+1]=n>>8;}
static void put32(Bytes& b,size_t p,uint32_t n){for(int i=0;i<4;i++)b[p+i]=n>>(i*8);}
static Bytes read(const char* p){std::ifstream f(p,std::ios::binary);check(bool(f),"Cannot read caller audio");return Bytes(std::istreambuf_iterator<char>(f),{});}
static Bytes wave(unsigned format,unsigned channels,unsigned bits,unsigned align,Bytes pcm){
 Bytes b(44+pcm.size());memcpy(b.data(),"RIFF",4);put32(b,4,b.size()-8);memcpy(b.data()+8,"WAVEfmt ",8);put32(b,16,16);
 put16(b,20,format);put16(b,22,channels);put32(b,24,22050);put32(b,28,22050*align);put16(b,32,align);put16(b,34,bits);memcpy(b.data()+36,"data",4);put32(b,40,pcm.size());std::copy(pcm.begin(),pcm.end(),b.begin()+44);return b;
}
static void rejected(const Bytes& b,const char* why){bool rejected=false;try{naudio::wav(b.data(),b.size());}catch(const std::runtime_error&){rejected=true;}check(rejected,why);}
static void repair_crc(Bytes& b,size_t p=0){size_t n=27+b[p+26];for(size_t i=0;i<b[p+26];i++)n+=b[p+27+i];put32(b,p+22,naudio::ogg_crc(b.data()+p,n));}
static void pcm_cases(){
 for(unsigned channels:{1u,2u})for(unsigned bits:{8u,16u}){
  unsigned align=channels*(bits/8);Bytes b=wave(1,channels,bits,align,Bytes(align*4,0));
  auto c=naudio::wav(b.data(),b.size());check(c->channels==int(channels)&&c->rate==22050&&c->pcm.size()==4*channels,"PCM frame shape changed");
  check(c->pcm[0]==(bits==8?-1.f:0.f),"PCM sample value changed");
  auto bad=b;put16(bad,32,align+1);rejected(bad,"PCM accepted inconsistent block alignment");
  bad=b;bad.pop_back();rejected(bad,"PCM accepted truncated data");
 }
 for(unsigned channels:{1u,2u}){
  Bytes pcm(8*channels);for(unsigned k=0;k<channels;k++){put16(pcm,k*4,16384);pcm[k*4+2]=0;}
  auto b=wave(17,channels,4,8*channels,pcm);auto c=naudio::wav(b.data(),b.size());
  check(c->pcm.size()==9*channels&&c->pcm[0]==.5f,"IMA mono/stereo decoder changed");
 }
 auto incomplete=wave(1,2,8,2,Bytes(1,128));rejected(incomplete,"Accepted partial stereo frame");
 rejected(Bytes{'O','g','g','S'},"Accepted incomplete Ogg header");rejected(Bytes(32),"Accepted random audio");
 bool limit=false;try{naudio::wav(reinterpret_cast<const uint8_t*>("RIFF"),naudio::max_audio_bytes+1);}catch(const std::runtime_error&){limit=true;}check(limit,"Input limit was not checked before access");
 naudio::clear();auto b=wave(1,1,16,2,Bytes{0,64,0,64,0,64,0,64});int id=naudio::add(b.data(),b.size());naudio::play(id,0,128,0,true);std::array<int16_t,64> out{};naudio::mix(out.data(),32,48000);check(out[0]>1000&&out[0]==out[1],"Mixer no longer resamples mono PCM to stereo");naudio::clear();
 std::cout<<"PASS PCM8/16 mono/stereo, IMA mono/stereo, malformed frame sizes, bounded input and mixer resampling\n";
}
static void ogg_cases(const std::vector<Bytes>& files){
 unsigned mono=0,stereo=0;uint64_t all_frames=0;
 for(const auto& b:files){
  auto c=naudio::wav(b.data(),b.size());mono+=c->channels==1;stereo+=c->channels==2;all_frames+=c->pcm.size()/c->channels;
  float peak=0;for(float v:c->pcm)peak=std::max(peak,std::abs(v));check(peak>.001f,"Caller Vorbis recording decoded to silence");
  naudio::clear();naudio::play_effect(c,1);std::vector<int16_t> out(4096*2);bool audible=false;
  for(size_t i=0;i<c->pcm.size()/c->channels+4096;i+=4096){naudio::mix(out.data(),4096,c->rate);for(auto v:out)audible|=v!=0;}
  check(audible&&!naudio::playing(48),"Ogg effect failed to mix or finish");
  for(size_t n:{size_t(0),size_t(4),size_t(26),size_t(27),b.size()/2,b.size()-1})rejected(Bytes(b.begin(),b.begin()+n),"Truncated Ogg accepted");
  auto bad=b;bad.back()^=128;rejected(bad,"Damaged Ogg checksum accepted");
 }
 check(mono>0&&stereo>0,"Caller corpus lacks mono/stereo coverage");
 const auto& base=files.at(0);auto bad=base;bad[5]|=1;repair_crc(bad);rejected(bad,"Ogg continuation at start accepted");
 bad=base;bad[4]=1;repair_crc(bad);rejected(bad,"Unknown Ogg version accepted");
 bad=base;bad.insert(bad.end(),base.begin(),base.end());rejected(bad,"Chained stream silently truncated");
 bad=base;size_t first=27+bad[26];for(size_t i=0;i<bad[26];i++)first+=bad[27+i];bad[first+14]^=1;repair_crc(bad,first);rejected(bad,"Changing Ogg serial accepted");
 bad=base;put32(bad,first+18,123);repair_crc(bad,first);rejected(bad,"Missing Ogg pages accepted");
 // CRC-valid malformed identification packets must fail without allocating from their claims.
 bad=base;size_t payload=27+bad[26];bad[payload+11]=3;repair_crc(bad);rejected(bad,"Three-channel Ogg accepted");
 bad=base;put32(bad,payload+12,1);repair_crc(bad);rejected(bad,"Invalid Ogg sample rate accepted");
 // Deterministic packet mutations exercise the decoder under ASan/UBSan too.
 std::vector<std::pair<size_t,size_t>> payload_bytes;
 for(size_t page=0;page<base.size();){size_t header=27+base[page+26],body=0;for(size_t j=0;j<base[page+26];j++)body+=base[page+27+j];for(size_t j=0;j<body;j++)payload_bytes.emplace_back(page+header+j,page);page+=header+body;}
 for(unsigned i=0;i<200;i++){
  bad=base;auto target=payload_bytes[(i*137)%payload_bytes.size()];bad[target.first]^=uint8_t(1u<<(i%8));
  try{repair_crc(bad,target.second);auto c=naudio::wav(bad.data(),bad.size());check(c->pcm.size()<=naudio::max_pcm_samples,"Mutation exceeded sample budget");}catch(const std::runtime_error&){++checks;}
 }
 std::shared_ptr<naudio::Clip> a,b;std::thread x([&]{a=naudio::wav(base.data(),base.size());});std::thread y([&]{b=naudio::wav(files.back().data(),files.back().size());});x.join();y.join();check(a&&b,"Concurrent decoders failed");
 std::cout<<"PASS "<<files.size()<<" caller Ogg clips (mono="<<mono<<", stereo="<<stereo<<", frames="<<all_frames<<"): exact end lengths, nonzero mix, truncation, CRC, stream identity, channels/rate, mutations and concurrency\n";
}
int main(int argc,char**argv){try{check(argc>1,"Provide extracted caller Ogg clips");std::vector<Bytes>files;for(int i=1;i<argc;i++)files.push_back(read(argv[i]));pcm_cases();ogg_cases(files);std::cout<<"PASS "<<checks<<" audio92 checks\n";return 0;}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
