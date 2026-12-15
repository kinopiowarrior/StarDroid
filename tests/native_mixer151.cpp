#include "../native/audio.h"
#include <chrono>
#include <iostream>
#include <random>
// Scalar reference. Each randomized initial position is a multiple of 1/8.
// Use integer arithmetic to compute the playhead independently of the mixer.
static void reference(int16_t* out,int frames,int sampleRate){
 using namespace naudio;
 std::lock_guard<std::mutex> l(mutex);
 std::fill(out,out+frames*2,0);
 if(paused)return;
 const uint64_t scale=uint64_t(sampleRate)*8;
 std::array<uint64_t,64> at{};
 for(int j=0;j<64;++j)at[j]=uint64_t(std::llround(voices[j].position*scale));
 for(int i=0;i<frames;++i){
  float left=0,right=0;
  for(int j=0;j<64;++j){
   auto& v=voices[j];if(!v.clip)continue;
   const auto& c=*v.clip;
   const size_t n=c.pcm.size()/c.channels;
   auto& index=at[j];
   if(index>=n*scale){
    if(!v.loop){v.clip.reset();continue;}
    index%=n*scale;
   }
   const size_t p=index/scale;
   const size_t q=v.loop?(p+1)%n:std::min(n-1,p+1);
   const float f=float(double(index%scale)/scale),gain=j==63?music:effects;
   auto interp=[&](int ch){return c.pcm[p*c.channels+ch]*(1-f)+c.pcm[q*c.channels+ch]*f;};
   left+=interp(0)*v.left*gain;
   right+=interp(c.channels-1)*v.right*gain;
   index+=8*c.rate;
   if(index>=n*scale){
    if(v.loop)index%=n*scale;
    else v.clip.reset();
   }
   v.position=double(index)/scale;
  }
  out[2*i]=int16_t(std::clamp(left,-1.f,.9999f)*32767);
  out[2*i+1]=int16_t(std::clamp(right,-1.f,.9999f)*32767);
 }
}
static void need(bool b,const char* w){if(!b)throw std::runtime_error(w);}
int main(){try{using namespace naudio;std::mt19937 random(151);std::array<int16_t,2048> expected,actual;unsigned cases=0;
 for(int n=0;n<200;n++){
  clear();effects=(n%11)/10.f;music=(n%9)/8.f;paused=n%17==0;
  for(int ch=0;ch<64;ch++)if(random()%5==0||n==1){auto c=std::make_shared<Clip>();c->channels=1+random()%2;c->rate=8000+random()%48000;c->pcm.resize((1+random()%3000)*c->channels);for(auto& x:c->pcm)x=float(int(random()%20001)-10000)/10000.f;voices[ch].clip=c;voices[ch].position=(random()%5000)/8.;voices[ch].left=(random()%129)/128.f;voices[ch].right=(random()%129)/128.f;voices[ch].loop=random()%2;}
  auto initial=voices;int rate=n%2?48000:44100;reference(expected.data(),1024,rate);auto final=voices;voices=initial;mix(actual.data(),1024,rate);need(expected==actual,"PCM output changed");for(int ch=0;ch<64;ch++){need(voices[ch].clip==final[ch].clip,"Finished voice lifetime changed");need(std::abs(voices[ch].position-final[ch].position)<1.e-8,"Resampling position changed");}++cases;
 }
 std::cout<<"PASS "<<cases<<" randomized sample-exact mixer comparisons: mono/stereo, loops, rates, pans, endings, mute\n";
 for(int count:{0,4,16,32,64}){
  clear();paused=false;effects=music=.5f;auto c=std::make_shared<Clip>();c->rate=22050;c->pcm.resize(2205,.02f);for(int ch=0;ch<count;ch++){voices[ch].clip=c;voices[ch].loop=true;}
  auto initial=voices;auto bench=[&](auto fn){voices=initial;auto start=std::chrono::steady_clock::now();for(int i=0;i<1500;i++)fn(actual.data(),1024,48000);return std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();};
  double before=bench(reference),after=bench(mix);std::cout<<"BENCH channels="<<count<<" baseline_ms="<<before<<" optimized_ms="<<after<<" ratio="<<before/after<<"\n";
 }
}catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<"\n";return 1;}}
