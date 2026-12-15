// Independent rational sample clock. Compare through the real interleaved
// PCM mixer, including cases where a voice ends on the callback boundary.
#include "audio.h"
#include <iostream>
#include <numeric>
using namespace naudio;
using Ptr=std::shared_ptr<Clip>;
static unsigned checks=0,errors=0,clips_tested=0,bad_seams=0,bad_ends=0,bad_positions=0,bad_partitions=0;
static uint64_t pcm=0;
static void expect(bool ok,const char* label) {
    ++checks;if(!ok){if(errors++<10)std::cerr<<"FAIL "<<label<<"\n";}
}
static Ptr wave(int rate,int channels,int length) {
    auto c=std::make_shared<Clip>(); c->rate=rate;c->channels=channels;
    for(int n=0;n<length;++n)for(int j=0;j<channels;++j)
        c->pcm.push_back(float((n*73+j*33)%115-57)/128.f);
    return c;
}
static int16_t quantize(float x) {return int16_t(std::clamp(x,-1.f,.9999f)*32767);}
static std::vector<int16_t> render(int frames,int rate,bool split) {
    std::vector<int16_t> out(frames*2);
    const int sizes[]={1,17,63,128,127,256,512,1024};
    int at=0,i=0;
    while(at<frames){int n=split?std::min(frames-at,sizes[i++%8]):frames;mix(out.data()+at*2,n,rate);at+=n;}
    return out;
}
static void test_rates() {
    for(int rate:{8000,11025,16000,22050,24000,32000,44100,48000,96000})for(int hz:{44100,48000})
    for(int channels:{1,2})for(int frames:{1,2,7,147,320,441,512,1024}){
        auto c=wave(rate,channels,frames);
        for(bool loop:{false,true}){
            ++clips_tested;
            const int n=(int64_t(frames)*(loop?3:1)*hz+rate-1)/rate;
            clear();play_clip(c,63,loop);
            auto a=render(n,hz,false);
            bool endOk=playing(63)==loop;
            if(!endOk)++bad_ends;
            expect(endOk,"end state");
            double pos=position_ms(63);
            double expected_pos=loop?1000.*((int64_t(n)*rate)%(int64_t(hz)*frames))/hz/rate:-1;
            if(std::abs(pos-expected_pos)>1e-6)++bad_positions;
            expect(std::abs(pos-expected_pos)<1e-6,"playback cursor");
            clear();play_clip(c,63,loop);
            auto b=render(n,hz,true);
            if(a!=b)++bad_partitions;
            expect(a==b,"callback partition");
            int worst=0;
            for(int i=0;i<n;i++){
                const int64_t scaled=int64_t(i)*rate;
                int j=(scaled/hz)%frames,k=loop?(j+1)%frames:std::min(frames-1,j+1);
                float f=float(double(scaled%hz)/hz);
                for(int t=0;t<2;t++){
                    int channel=t%channels;
                    float v=c->pcm[j*channels+channel]*(1-f)+c->pcm[k*channels+channel]*f;
                    worst=std::max(worst,std::abs(int(a[i*2+t])-quantize(v)));++pcm;
                }
            }
            if(worst>1)++bad_seams;
            expect(worst<=1,"linear interpolation");
        }
    }
}
int main(){
    effects=music=configured_music224=1;paused=master_muted223=false;
    test_rates();
    std::cout<<"RATES "<<clips_tested<<" samples "<<pcm<<" interpolation "<<bad_seams<<" state "<<bad_ends
             <<" cursor "<<bad_positions<<" partition "<<bad_partitions<<"\n";
    clear();
    auto loop=wave(24000,1,2);loop->pcm={-.5f,.5f};play_clip(loop,63,true);
    auto seam=render(8,48000,false);
    std::cout<<"LOOP";for(int i=0;i<8;i++)std::cout<<" "<<seam[2*i];std::cout<<"\n";
    expect(seam[6]==0&&seam[14]==0,"loop seam");
    clear(); auto short_tone=wave(48000,1,480);std::fill(short_tone->pcm.begin(),short_tone->pcm.end(),.25f);
    play_clip(short_tone,63,true,true);auto fade=render(10080,48000,true);
    std::cout<<"FADE";for(int i=0;i<10;++i)std::cout<<" "<<fade[i*1920];std::cout<<" "<<fade.back()<<"\n";
    expect(fade[0]==0&&fade.back()==quantize(.25f),"short loop fade");
    clear();auto beep=wave(48000,2,1024);int ended=0;
    for(int i=0;i<64;++i)play_clip(beep,i);
    render(1024,48000,false);for(int i=0;i<64;++i)ended+=!playing(i);
    expect(ended==64,"64 simultaneous stops");
    std::cout<<"RELEASED "<<ended<<"\n";
    clear();start_scenario223(beep,23,false);start_scenario223(beep,24,true);
    paused=true;auto silent=render(512,48000,false);
    expect(position_ms(62)==0&&std::all_of(silent.begin(),silent.end(),[](int i){return !i;}),"paused");
    paused=false;render(1023,48000,false);expect(playing(62)&&effect_playing(23),"last sample remains");
    auto last=render(1,48000,false);expect(last[0]!=0&&!playing(62)&&!effect_playing(23),"last sample and release");
    clear();play_clip(short_tone,63,false);play_clip(loop,63,true,false,true);
    auto out=render(481,48000,false);
    expect(out[2*479]>0&&out[2*480]<0,"music handoff lost one sample");
    clear();
    for(int pan:{-10000,-300,-100,0,100,300,10000}){
        clips={short_tone};play(0,4,128,pan,false,99);
        auto s=render(1,48000,false);
        int near=quantize(.25f*game_effect_gain(99,1.f));
        int far=std::abs(pan)==10000?0:quantize(.25f*game_effect_gain(99,1.f)*std::pow(10.f,-std::abs(pan)/2000.f));
        expect(std::abs(s[0]-(pan>0?far:near))<=1 && std::abs(s[1]-(pan<0?far:near))<=1,"stereo gain");
    }
    std::cout<<"RESULT "<<checks<<" checks "<<errors<<" failures\n";
    return errors?2:0;
}
