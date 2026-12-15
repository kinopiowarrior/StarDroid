#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <memory>
#include <limits>
#include <mutex>
#include <stdexcept>
#include <vector>
// Keep imported map audio in the native mixer, including Remastered Ogg clips.
#define STB_VORBIS_NO_STDIO
#define STB_VORBIS_NO_PUSHDATA_API
#define STB_VORBIS_NO_INTEGER_CONVERSION
#define STB_VORBIS_MAX_CHANNELS 2
#include "../vendor/stb/stb_vorbis.c"
#include "gsm_wav49.h"
namespace naudio {
struct Clip { int rate=22050, channels=1; std::vector<float> pcm; };
struct Voice { std::shared_ptr<Clip> clip; double position=0; float left=1,right=1; bool loop=false; int effect_id=-1; int pan=0; int game_level=-1;
 float start_effects224=1.f; float scenario_gain=-1; bool scenario_speech=false, music_fade=false;
 // Fractional playback and music envelopes have different clocks. A loop
 // wraps only the former. Keep sub-sample precision across AudioTrack blocks.
 double phase_error252=0, fade_seconds252=0;
 void seek252(double frame) {
     position=frame;
     phase_error252=0;
     fade_seconds252=clip && clip->rate>0 ? frame/clip->rate : 0;
 }
};
static std::mutex mutex;
static std::vector<std::shared_ptr<Clip>> clips;
static std::array<Voice,64> voices;
static constexpr int first_frontend_channel224=56;
static float effects=.5f,music=.25f;
static std::vector<Voice> scenario_streams223;
static std::array<Voice,15> prior_clicks225;
static int64_t click_start225=-80;
inline int64_t clock225() {
 return std::chrono::duration_cast<std::chrono::milliseconds>(
     std::chrono::steady_clock::now().time_since_epoch()).count();
}
static Voice suspended_music223, outgoing_music224;
static double fade_elapsed224;
static int fade_start_cb224, fade_tick224;
static float fade_gain224;
static float configured_music224=.25f;
static bool mute_speech224=false, duck_stream224=false;

// A mute command affects the current stream. Starting another track resets
// its attenuation even if the campaign trigger continues to suppress speech.
inline void speech_mute224(bool muted) {
 if(mute_speech224!=muted)duck_stream224=muted;
 mute_speech224=muted;
}
static bool paused=false,master_muted223=false;
inline bool scenario_enabled223(){std::lock_guard<std::mutex> lock(mutex);return effects>0 && !master_muted223;}
inline uint32_t u32(const uint8_t* p){return p[0]|uint32_t(p[1])<<8|uint32_t(p[2])<<16|uint32_t(p[3])<<24;}
inline unsigned u16(const uint8_t* p){return p[0]|unsigned(p[1])<<8;}
// Bound both compressed input and decoded float samples. The decoder arena also
// caps Vorbis setup/codebook allocations independently of the declared duration.
static constexpr size_t max_audio_bytes=128u*1024*1024;
static constexpr size_t max_pcm_samples=32u*1024*1024;
inline uint64_t u64(const uint8_t* p){return u32(p)|(uint64_t(u32(p+4))<<32);}
inline uint32_t ogg_crc(const uint8_t* b,size_t n){
 static const auto table=[](){std::array<uint32_t,256> t{};for(unsigned i=0;i<256;i++){uint32_t x=i<<24;for(int j=0;j<8;j++)x=(x<<1)^((x&0x80000000u)?0x04c11db7u:0);t[i]=x;}return t;}();
 uint32_t crc=0;for(size_t i=0;i<n;i++)crc=(crc<<8)^table[((crc>>24)^(i>=22&&i<26?0:b[i]))&255];return crc;
}
inline uint64_t ogg_frames(const uint8_t* b,size_t len){
 size_t p=0;uint32_t serial=0,sequence=0;bool continuation=false,ended=false;uint64_t frames=0;
 while(p<len){
  if(ended||len-p<27||memcmp(b+p,"OggS",4)||b[p+4]!=0)throw std::runtime_error("Invalid Ogg page");
  const uint8_t flags=b[p+5];const size_t segments=b[p+26];
  if((flags&~7u)||bool(flags&1)!=continuation||bool(flags&2)!=(p==0)||segments>len-p-27)throw std::runtime_error("Invalid Ogg page flags or segments");
  uint32_t next_serial=u32(b+p+14),next_sequence=u32(b+p+18);
  if(p==0){serial=next_serial;sequence=next_sequence;}
  if(next_serial!=serial||next_sequence!=sequence++)throw std::runtime_error("Unsupported chained or discontinuous Ogg stream");
  size_t body=0;for(size_t i=0;i<segments;i++)body+=b[p+27+i];
  size_t header=27+segments;if(body>len-p-header)throw std::runtime_error("Truncated Ogg page");
  const size_t size=header+body;
  if(ogg_crc(b+p,size)!=u32(b+p+22))throw std::runtime_error("Ogg checksum mismatch");
  continuation=segments&&b[p+26+segments]==255;ended=flags&4;
  if(ended){if(continuation)throw std::runtime_error("Incomplete Ogg packet");frames=u64(b+p+6);}
  p+=size;
 }
 if(!ended||!frames||frames>max_pcm_samples)throw std::runtime_error("Incomplete or oversized Ogg audio");
 return frames;
}
inline std::shared_ptr<Clip> ogg(const uint8_t* b,size_t len){
 if(!b||len>max_audio_bytes)throw std::runtime_error("Audio input exceeds limit");
 const uint64_t expected_frames=ogg_frames(b,len);
 // stb's process-global CRC initialization is guarded across decoding callers.
 static std::mutex decoder_mutex;std::lock_guard<std::mutex> lock(decoder_mutex);
 std::vector<char> arena(16*1024*1024);stb_vorbis_alloc alloc{arena.data(),int(arena.size())};int error=0;
 std::unique_ptr<stb_vorbis,decltype(&stb_vorbis_close)> decoder(stb_vorbis_open_memory(b,int(len),&error,&alloc),stb_vorbis_close);
 if(!decoder)throw std::runtime_error("Invalid Ogg Vorbis audio ("+std::to_string(error)+")");
 auto info=stb_vorbis_get_info(decoder.get());
 if(info.channels<1||info.channels>2||info.sample_rate<4000||info.sample_rate>192000||expected_frames>max_pcm_samples/unsigned(info.channels))throw std::runtime_error("Unsupported Ogg audio parameters");
 auto c=std::make_shared<Clip>();c->rate=int(info.sample_rate);c->channels=info.channels;
 c->pcm.reserve(size_t(expected_frames)*info.channels);std::array<float,8192> block{};
 while(int frames=stb_vorbis_get_samples_float_interleaved(decoder.get(),info.channels,block.data(),int(block.size()))){
  size_t count=size_t(frames)*info.channels;
  if(count>max_pcm_samples-c->pcm.size())throw std::runtime_error("Decoded Ogg audio exceeds limit");
  for(size_t i=0;i<count;i++)if(!std::isfinite(block[i]))throw std::runtime_error("Invalid Ogg audio samples");
  c->pcm.insert(c->pcm.end(),block.begin(),block.begin()+count);
 }
 error=stb_vorbis_get_error(decoder.get());
 if(error||c->pcm.size()/info.channels!=expected_frames)throw std::runtime_error("Truncated Ogg Vorbis audio");
 return c;
}
// RIFF sizes in older map tools are often stale. Chunk payloads are always
// bounded by actual bytes. A complete audio payload does not depend on optional
// trailing LIST/JUNK metadata; damaged audio itself is never synthesized.
inline std::shared_ptr<Clip> wav(const uint8_t* b,size_t len){
 if(!b||len>max_audio_bytes)throw std::runtime_error("Audio input exceeds limit");
 if(len>=4&&!memcmp(b,"OggS",4))return ogg(b,len);
 if(len<12||memcmp(b,"RIFF",4)||memcmp(b+8,"WAVE",4))throw std::runtime_error("Invalid WAV");
 const uint64_t declared_end=uint64_t(u32(b+4))+8;
 const size_t chunk_end=declared_end>=12&&declared_end<=len?size_t(declared_end):len;
 const uint8_t* fmt=nullptr;const uint8_t* data=nullptr;size_t fmt_size=0,size=0;uint32_t fact=0;
 for(size_t p=12;p+8<=chunk_end;){
  const size_t n=u32(b+p+4),available=chunk_end-p-8;
  if(n>available){
   // Protected/optimized maps append garbage after a complete data chunk.
   // Only optional metadata can be ignored; a broken fmt/data remains an error.
   if(fmt&&data&&memcmp(b+p,"fmt ",4)&&memcmp(b+p,"data",4))break;
   throw std::runtime_error("Truncated WAV chunk");
  }
  if(!memcmp(b+p,"fmt ",4)){
   if(fmt||n<16)throw std::runtime_error("Invalid WAV format chunk");
   fmt=b+p+8;fmt_size=n;
  }else if(!memcmp(b+p,"data",4)){
   if(data)throw std::runtime_error("Multiple WAV data chunks unsupported");
   data=b+p+8;size=n;
  }else if(!memcmp(b+p,"fact",4)&&n>=4)fact=u32(b+p+8);
  p+=8+n;
  if((n&1)&&p<chunk_end)++p; // A final odd-sized chunk need not have a stored pad byte.
 }
 if(!fmt||!data)throw std::runtime_error("Missing WAV format or audio data");
 unsigned format=u16(fmt),channels=u16(fmt+2),rate=u32(fmt+4),align=u16(fmt+12),bits=u16(fmt+14),valid_bits=bits;
 if(channels<1||channels>2||!rate||rate>192000||size>max_audio_bytes)throw std::runtime_error("Unsupported WAV parameters");
 if(fmt_size>=18&&u16(fmt+16)>fmt_size-18)throw std::runtime_error("Truncated WAV format extension");
 if(format==0xfffe){
  static const uint8_t guid_tail[12]={0,0,0x10,0,0x80,0,0,0xaa,0,0x38,0x9b,0x71};
  if(fmt_size<40||u16(fmt+16)<22||memcmp(fmt+28,guid_tail,12))throw std::runtime_error("Unsupported extensible WAV format");
  format=u32(fmt+24);unsigned valid=u16(fmt+18);valid_bits=valid;
  if((format!=1&&format!=3)||!valid||valid>bits||(format==3&&valid!=bits))throw std::runtime_error("Unsupported extensible WAV samples");
 }
 auto c=std::make_shared<Clip>();c->rate=rate;c->channels=channels;
 auto push=[&](int value){if(c->pcm.size()>=max_pcm_samples)throw std::runtime_error("Decoded WAV exceeds limit");c->pcm.push_back(value/32768.f);};
 if((format==1&&(bits==8||bits==16||bits==24||bits==32))||(format==3&&(bits==32||bits==64))){
  const unsigned bytes=bits/8;
  if(align!=channels*bytes||size%align||size/bytes>max_pcm_samples)throw std::runtime_error("Invalid PCM audio frame size");
  c->pcm.resize(size/bytes);
  for(size_t i=0;i<c->pcm.size();++i){
   const uint8_t* v=data+i*bytes;
   if(format==3){
    double value;
    if(bits==32){uint32_t word=u32(v);float f;memcpy(&f,&word,4);value=f;}
    else{uint64_t word=u64(v);memcpy(&value,&word,8);}
    if(!std::isfinite(value)||std::abs(value)>std::numeric_limits<float>::max())throw std::runtime_error("Invalid floating WAV sample");
    c->pcm[i]=float(value); // Preserve headroom; the mixer applies volume before clipping.
   }else{
    uint32_t word=0;for(unsigned j=0;j<bytes;++j)word|=uint32_t(v[j])<<(j*8);
    // Extensible PCM stores valid bits left-aligned in the container.
    if(valid_bits<bits)word&=~((uint32_t(1)<<(bits-valid_bits))-1);
    if(bits==8)c->pcm[i]=(int(word)-128)/128.f;
    else if(bits==16)c->pcm[i]=int16_t(word)/32768.f;
    else if(bits==24)c->pcm[i]=(int32_t(word^0x800000)-0x800000)/8388608.f;
    else c->pcm[i]=int32_t(word)/2147483648.f;
   }
  }
 }else if((format==6||format==7)&&bits==8){
  if(align!=channels||size%align||size>max_pcm_samples)throw std::runtime_error("Invalid G.711 audio frame size");
  c->pcm.reserve(size);
  for(size_t i=0;i<size;++i){
   unsigned v=data[i];int sample;
   if(format==6){v^=0x55;sample=(v&15)*16;unsigned segment=(v>>4)&7;if(!segment)sample+=8;else{sample+=0x108;sample*=1u<<(segment-1);}if(!(v&0x80))sample=-sample;}
   else{v=(~v)&255;sample=(((v&15)*8)+0x84)*(1u<<((v>>4)&7))-0x84;if(v&0x80)sample=-sample;}
   push(sample);
  }
 }else if(format==49){
  if(channels!=1||bits!=0||align!=65||fmt_size<20||u16(fmt+16)<2||u16(fmt+18)!=320||size%65)
   throw std::runtime_error("Invalid GSM610 WAV block layout");
  if(size/65>max_pcm_samples/320)throw std::runtime_error("Decoded GSM610 WAV exceeds limit");
  c->pcm.reserve(size/65*320);naudio_gsm::gsm_state state{};state.nrp=40;state.wav_fmt=1;
  std::array<unsigned char,65> packet{};std::array<short,320> samples{};
  for(size_t p=0;p<size;p+=65){
   memcpy(packet.data(),data+p,65);
   // WAV49 consumes33 bytes then32 bytes, carrying the shared nibble in state.
   if(naudio_gsm::gsm_decode(&state,packet.data(),samples.data())||naudio_gsm::gsm_decode(&state,packet.data()+33,samples.data()+160))throw std::runtime_error("Invalid GSM610 WAV frame");
   for(short sample:samples)push(sample);
  }
 }else if(format==17&&bits==4&&align>=4*channels){
  static const int full_steps[89]={7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767};
  static const int adjust[8]={-1,-1,-1,-1,2,4,6,8};
  if(fmt_size>=20&&u16(fmt+18)!=1+(align-4*channels)*2/channels)throw std::runtime_error("Invalid IMA WAV samples per block");
  for(size_t base=0;base<size;base+=align){
   size_t block=std::min(size-base,size_t(align)),end=base+block;
   if(block<4*channels||(channels==2&&(block-8)%8))throw std::runtime_error("Truncated IMA WAV block");
   int pred[2],idx[2];std::vector<float> lane[2];
   for(unsigned k=0;k<channels;k++){pred[k]=int16_t(u16(data+base+k*4));idx[k]=data[base+k*4+2];if(idx[k]>88)throw std::runtime_error("Invalid IMA WAV step index");lane[k].push_back(pred[k]/32768.f);}
   unsigned ch=0;for(size_t p=base+4*channels;p<end;){for(unsigned j=0;j<4&&p<end;j++,p++)for(int h=0;h<2;h++){
    int n=(data[p]>>(h*4))&15,step=full_steps[idx[ch]],diff=step/8;if(n&1)diff+=step/4;if(n&2)diff+=step/2;if(n&4)diff+=step;
    pred[ch]=std::max(-32768,std::min(32767,pred[ch]+((n&8)?-diff:diff)));idx[ch]=std::max(0,std::min(88,idx[ch]+adjust[n&7]));lane[ch].push_back(pred[ch]/32768.f);
   }ch=(ch+1)%channels;}
   size_t frames=lane[0].size();if(channels==2&&lane[1].size()!=frames)throw std::runtime_error("Truncated stereo IMA WAV block");
   if(frames>(max_pcm_samples-c->pcm.size())/channels)throw std::runtime_error("Decoded WAV exceeds limit");
   for(size_t i=0;i<frames;i++)for(unsigned k=0;k<channels;k++)c->pcm.push_back(lane[k][i]);
  }
 }else if(format==2&&bits==4){
  if(fmt_size<22||u16(fmt+16)<4||align<7*channels)throw std::runtime_error("Invalid Microsoft ADPCM WAV header");
  unsigned count=u16(fmt+20),samples_per_block=u16(fmt+18);
  if(!count||count>256||4*count>fmt_size-22||samples_per_block!=2+(align-7*channels)*2/channels)throw std::runtime_error("Invalid Microsoft ADPCM WAV coefficients");
  static const int adaptation[16]={230,230,230,230,307,409,512,614,768,614,512,409,307,230,230,230};
  struct Channel{int64_t delta;int sample1,sample2,coef1,coef2;};Channel lane[2]{};
  for(size_t base=0;base<size;base+=align){
   size_t block=std::min(size-base,size_t(align)),end=base+block;
   if(block<7*channels)throw std::runtime_error("Truncated Microsoft ADPCM WAV block");
   for(unsigned k=0;k<channels;k++){
    unsigned predictor=data[base+k];if(predictor>=count)throw std::runtime_error("Invalid Microsoft ADPCM WAV predictor");
    lane[k]={u16(data+base+channels+2*k),int16_t(u16(data+base+3*channels+2*k)),int16_t(u16(data+base+5*channels+2*k)),int16_t(u16(fmt+22+4*predictor)),int16_t(u16(fmt+24+4*predictor))};
   }
   for(unsigned k=0;k<channels;k++)push(lane[k].sample2);
   for(unsigned k=0;k<channels;k++)push(lane[k].sample1);
   unsigned ch=0;
   for(size_t p=base+7*channels;p<end;++p)for(int shift:{4,0}){
    int n=(data[p]>>shift)&15;auto& s=lane[ch];int64_t prediction=(int64_t(s.sample1)*s.coef1+int64_t(s.sample2)*s.coef2)/256+(n>=8?n-16:n)*s.delta;
    s.sample2=s.sample1;s.sample1=int(std::max<int64_t>(-32768,std::min<int64_t>(32767,prediction)));push(s.sample1);
    s.delta=std::max<int64_t>(16,std::min<int64_t>(2147483647/768,s.delta*adaptation[n]/256));ch=(ch+1)%channels;
   }
  }
 }else throw std::runtime_error("Unsupported WAV codec "+std::to_string(format));
 // fact is the unpadded sample count for compressed codecs. Stale impossible
 // metadata cannot enlarge the decoded stream or cause an allocation.
 if((format==49||format==17||format==2)&&fact&&fact<c->pcm.size()/channels)c->pcm.resize(size_t(fact)*channels);
 if(c->pcm.empty())throw std::runtime_error("Empty WAV");return c;
}
inline int add(const void* b,size_t n){auto c=wav((const uint8_t*)b,n);std::lock_guard<std::mutex> l(mutex);for(size_t i=0;i<clips.size();++i)if(!clips[i]){clips[i]=std::move(c);return int(i);}clips.push_back(std::move(c));return int(clips.size()-1);}
inline void release(int id){std::lock_guard<std::mutex> l(mutex);if(id>=0&&size_t(id)<clips.size())clips[id].reset();}
// The game applies the Effects slider before looking up DirectSound gain.
inline float game_effect_gain(int level, float master) {
 if (master <= 0.f) return 0.f;
 static const auto gains = [] {
     constexpr int16_t centibels[] = {
     -4000, -3396, -3044, -2794, -2602, -2442, -2308, -2192, -2090, -2000,
     -1917, -1840, -1772, -1706, -1646, -1590, -1539, -1489, -1442, -1396,
     -1354, -1315, -1275, -1238, -1204, -1170, -1137, -1104, -1075, -1044,
     -1017, -988, -961, -937, -910, -887, -862, -840, -816, -794,
     -774, -752, -733, -713, -692, -674, -654, -636, -618, -602,
     -583, -566, -551, -535, -519, -502, -488, -473, -458, -442,
     -429, -415, -401, -386, -374, -359, -346, -333, -322, -308,
     -297, -285, -273, -260, -248, -238, -227, -214, -203, -192,
     -183, -172, -160, -151, -141, -131, -119, -111, -101, -90,
     -80, -72, -63, -52, -43, -35, -26, -20, -20, -20,
     };
     std::array<float,100> values{};
     for (size_t i=0; i<values.size(); ++i) values[i]=std::pow(10.f, centibels[i]/2000.f);
     return values;
 }();
 const int percent = std::clamp(int(std::round(master * 100.f)), 0, 100);
 return gains[std::clamp(level, 0, 99) * percent / 100];
}
inline int game_level_from_backend(int volume) {
 return (std::clamp(volume,0,128) * 99 + 64) / 128;
}
// DirectSound expresses pan as attenuation of the opposite speaker, in
// hundredths of a decibel. The near speaker keeps the requested volume.
inline void apply_volume(Voice& voice, int volume) {
 const float gain = volume / 128.f;
 const int attenuation = std::abs(voice.pan);
 const float far_gain = attenuation == 0 ? gain : attenuation >= 10000 ? 0.f :
     gain * std::pow(10.f, -float(attenuation) / 2000.f);
 voice.left = voice.pan > 0 ? far_gain : gain;
 voice.right = voice.pan < 0 ? far_gain : gain;
}
inline void set_volume(int channel, int volume) {
 std::lock_guard<std::mutex> lock(mutex);
 if(channel < 0 || size_t(channel) >= voices.size()) return;
 auto& voice = voices[channel];
 if (voice.game_level >= 0) {
     voice.game_level = game_level_from_backend(volume);
     apply_volume(voice, volume > 0 ? 128 : 0);
 } else apply_volume(voice, volume);
}
inline void play(int id, int channel, int volume, int pan, bool loop=false, int game_level=-1) {
 std::lock_guard<std::mutex> lock(mutex);
 if(channel < 0 || size_t(channel) >= voices.size() || (game_level >= 0 && effects <= 0.f)) return;
 auto& voice = voices[channel];
 voice = {};
 if(id < 0 || size_t(id) >= clips.size()) return;
 voice.clip = clips[id];
 voice.pan = pan;
 voice.loop = loop;
 voice.game_level = game_level;
 voice.start_effects224 = effects;
 apply_volume(voice, volume);
}
inline void stop(int ch){
 std::lock_guard<std::mutex> lock(mutex);
 if(ch<0||ch>=64)return;
 voices[ch]={};
 if(ch==61){prior_clicks225={};click_start225=-80;}
 if(ch==63){suspended_music223={};outgoing_music224={};}
 if(ch==62)scenario_streams223.erase(std::remove_if(scenario_streams223.begin(),scenario_streams223.end(),
     [](const Voice& voice){return voice.scenario_speech;}),scenario_streams223.end());
}
inline bool playing(int ch){std::lock_guard<std::mutex> l(mutex);return ch>=0&&ch<64&&bool(voices[ch].clip);}
inline void clear(){std::lock_guard<std::mutex> l(mutex);for(auto& v:voices)v={};prior_clicks225={};click_start225=-80;scenario_streams223.clear();suspended_music223={};outgoing_music224={};clips.clear();}
inline void clear_game(){std::lock_guard<std::mutex> l(mutex);for(int i=0;i<first_frontend_channel224;i++)voices[i]={};scenario_streams223.clear();clips.clear();}
inline bool play_clip(std::shared_ptr<Clip> clip,int channel,bool loop=false,bool fade=false,bool fade_previous=false,int64_t now=clock225()){
 std::lock_guard<std::mutex> lock(mutex);
 if(channel>=first_frontend_channel224 && channel<=61 && (effects<=0 || master_muted223))return false;
 if(channel==61 && clip) {
     auto& last=voices[61];
     if(last.clip) {
         if(now-click_start225<80 && last.clip->rate==clip->rate &&
            last.clip->channels==clip->channels && last.clip->pcm==clip->pcm)return false;
         auto free=std::find_if(prior_clicks225.begin(),prior_clicks225.end(),[](const Voice& v){return !v.clip;});
         if(free==prior_clicks225.end())return false;
         *free=std::move(last);
     }
     click_start225=now;
 }
 if(channel==63){
     outgoing_music224={};
     if(fade_previous && voices[63].clip && music>0){
         outgoing_music224=std::move(voices[63]);
         fade_start_cb224=int(std::round(2000*std::log10(music)));
         fade_elapsed224=0;
         fade_tick224=0;
     }
     if(duck_stream224){music=configured_music224;duck_stream224=false;}
 }
 Voice& voice=channel==63 && music<=0 ? suspended_music223 : voices[channel];
 voice={};voice.clip=std::move(clip);voice.loop=loop;voice.music_fade=fade;
 if(channel>=first_frontend_channel224 && channel<=61)voice.scenario_gain=game_effect_gain(99,effects);
 return true;
}
// Called with the mixer mutex held. Keep only the source and restart options when muted.
inline void music_volume223(float gain) {
 if(gain<=0)outgoing_music224={};
 if(gain<=0 && voices[63].clip){
     suspended_music223=std::move(voices[63]);voices[63]={};suspended_music223.seek252(0);
 }else if(gain>0 && music<=0 && suspended_music223.clip){
     voices[63]=std::move(suspended_music223);suspended_music223={};
 }
 music=gain;
}
inline void configured_music_volume224(float gain){
 configured_music224=gain;
 music_volume223(gain*(duck_stream224?.4216965f:1.f));
}
inline bool effect_playing(int id){
 std::lock_guard<std::mutex> lock(mutex);
 return std::any_of(scenario_streams223.begin(),scenario_streams223.end(),[&](const Voice& v){return v.clip && v.effect_id==id;});
}
inline bool start_scenario223(std::shared_ptr<Clip> clip,int id,bool speech){
 std::lock_guard<std::mutex> lock(mutex);
 if(speech){
     // Channel 62 tracks the latest portrait for pause, save and seek. Older
     // voices continue independently, including when the next WAV is missing.
     if(voices[62].clip && voices[62].scenario_speech)scenario_streams223.push_back(std::move(voices[62]));
     voices[62]={};
 }
 if(!clip || effects<=0 || master_muted223)return false;
 Voice voice;voice.clip=std::move(clip);voice.effect_id=id;voice.scenario_speech=speech;
 voice.scenario_gain=game_effect_gain(99,effects);
 if(speech)voices[62]=std::move(voice);else scenario_streams223.push_back(std::move(voice));
 return true;
}
inline void play_effect(std::shared_ptr<Clip> clip,int id){start_scenario223(std::move(clip),id,false);}
inline double position_ms(int channel){std::lock_guard<std::mutex> l(mutex);auto& v=voices[channel];return v.clip?1000.*v.position/v.clip->rate:-1;}
inline void mix(int16_t* out,int frames,int sampleRate){
 std::lock_guard<std::mutex> l(mutex);std::fill(out,out+frames*2,0);if(paused)return;
 // AudioTrack requests a block at a time. Discover live voices and invariant
 // resampling parameters once per block instead of checking 64 slots and
 // dividing for every output sample. Keep channel order and float summation.
 struct Active {Voice* voice;size_t count;double step;float volume;};
 // Reuse storage across callbacks, including arbitrarily overlapping map WAVs.
 static std::vector<Active> active;active.clear();
 scenario_streams223.erase(std::remove_if(scenario_streams223.begin(),scenario_streams223.end(),
     [](const Voice& voice){return !voice.clip;}),scenario_streams223.end());
 auto add_voice=[&](Voice& v,bool music_channel){if(!v.clip)return;auto& c=*v.clip;
  if(c.channels<1||c.channels>2||c.pcm.size()<size_t(c.channels)||c.rate<=0||sampleRate<=0){v.clip.reset();return;}
  const float gain = master_muted223 ? 0.f : v.scenario_gain>=0 ? v.scenario_gain : v.game_level>=0 ? game_effect_gain(v.game_level,v.start_effects224) : music_channel ? music : effects;
  active.push_back({&v,c.pcm.size()/c.channels,double(c.rate)/sampleRate,gain});
 };
 add_voice(outgoing_music224,true);
 for(int ch=0;ch<64;++ch)add_voice(voices[ch],ch==63);
 for(auto& v:prior_clicks225)add_voice(v,false);
 for(auto& v:scenario_streams223)add_voice(v,false);
 if(active.empty())return;
 for(int i=0;i<frames;i++){float left=0,right=0;bool outgoing_sample=false;for(auto& entry:active){auto& v=*entry.voice;if(!v.clip)continue;auto& c=*v.clip;size_t count=entry.count;
   if(v.position>=count){if(v.loop)v.position=fmod(v.position,double(count));else{v.clip.reset();continue;}}
   size_t p=size_t(v.position);
   // Interpolate across a loop, but keep the final sample on a one-shot.
   size_t q=p+1<count ? p+1 : (v.loop?0:p);float f=float(v.position-p),vol=entry.volume;
   if(&v==&outgoing_music224){
       // Every 20 ms retail subtracts a further 5, 10, 15 ... centibels.
       int tick=1+int(fade_elapsed224*50+1e-8);
       if(tick!=fade_tick224){
           int level=fade_start_cb224-5*tick*(tick+1)/2;
           if(level < -4000){v={};continue;}
           fade_gain224=std::pow(10.f,level/2000.f);
           fade_tick224=tick;
       }
       vol=master_muted223?0.f:fade_gain224;
       fade_elapsed224+=1./sampleRate;
       outgoing_sample=true;
   } else if(&v==&voices[63] && outgoing_sample)continue;
   if(v.music_fade){
       // Retail starts at -10000 cB, then advances from -3400 in 400 cB
       // increments at each 20 ms timer tick until it reaches configured gain.
       int ticks=int(v.fade_seconds252*50+1e-8);
       v.fade_seconds252+=1./sampleRate;
       if(ticks<9)vol=std::min(vol,ticks?std::pow(10.f,(-3400+400*ticks)/2000.f):.00001f);
       else v.music_fade=false;
   }
   float a=c.pcm[p*c.channels]*(1-f)+c.pcm[q*c.channels]*f,b=c.pcm[p*c.channels+c.channels-1]*(1-f)+c.pcm[q*c.channels+c.channels-1]*f;
   left+=a*v.left*vol;right+=b*v.right*vol;
   // Compensated summation keeps exact-rate boundaries from slipping by an
   // output frame. Retire now so a same-tick replay can use the channel.
   const double step=entry.step-v.phase_error252;
   const double next=v.position+step;
   v.phase_error252=(next-v.position)-step;
   v.position=next;
   if (next+1e-8>=count) {
       if (!v.loop) v.clip.reset();
       else {
           v.position=next-count;
           if (v.position>=count) v.position=std::fmod(v.position,double(count));
           if (std::abs(v.position)<1e-8 || v.position+1e-8>=count) {
               v.position=0;
               v.phase_error252=0;
           }
       }
   }
  }out[2*i]=int16_t(std::max(-1.f,std::min(.9999f,left))*32767);out[2*i+1]=int16_t(std::max(-1.f,std::min(.9999f,right))*32767);
 }
}
}
