// Execute the actual WebAudio import block with a controllable async decoder.
const fs = require('fs');
let checks=0;
function check(ok,why){checks++;if(!ok)throw new Error(why);}
for(const file of process.argv.slice(2)){
 const source=fs.readFileSync(file,'utf8');
 const start=source.includes('  const failedSounds =')?source.indexOf('  const failedSounds ='):source.indexOf('  const soundBuffers =');
 const end=source.indexOf('  const env =',start);check(start>=0&&end>start,'Missing production audio block');
 const pending=[],live=[];const mock={currentTime:0,decodeAudioData(){return{then(ok,bad){pending.push({ok,bad});}};},
   createBufferSource(){const s={buffer:null,connect(x){return x;},start(){live.push(this);},stop(){if(this.onended)this.onended();}};return s;},
   createGain(){return{gain:{value:0},connect(){return this;}};}};
 const wrapper=new Function('audioCtx','memory','pendingWavs','masterGain','musicUI',source.slice(start,end)+'\nreturn {audio,soundBuffers,soundChannels,pendingPlay,freeSoundIds102,soundGenerations102};');
 const b=wrapper(mock,{buffer:new ArrayBuffer(128)},{},{},null),a=b.audio;
 const first=a.js_sound_load(0,32);a.js_sound_play(first,0,128);a.js_sound_free(first);
 check(!b.pendingPlay[first]&&b.soundBuffers[first]===null,'Released pending audio survived');
 const second=a.js_sound_load(0,32);check(second===first,'Released handle not reused');
 a.js_sound_play(second,0,128);pending[0].ok({name:'stale'});
 check(!b.soundBuffers[second]&&live.length===0,'Stale async decode revived released audio');
 const current={name:'current'};pending[1].ok(current);check(b.soundBuffers[second]===current&&live.length===1,'Current decode did not play queued voice');
 a.js_sound_free(second);check(a.js_sound_is_playing(0)===1&&live[0].buffer===current,'Cache release cut off in-flight PCM');
 a.js_sound_free(second);check(b.freeSoundIds102.length===1,'Double release duplicated free handle');
 a.js_sound_stop(0);check(a.js_sound_is_playing(0)===0,'Playing voice did not stop');
 for(let i=0;i<1000;i++){const id=a.js_sound_load(0,8);a.js_sound_free(id);}
 check(b.soundBuffers.length===1,'Resource churn grew handle array');
 check(source.includes('js_sound_free: () => {}'),'Bootstrap imports lack release function');
 console.log('PASS production WebAudio release block '+file);
}
console.log('PASS '+checks+' WebAudio cache-lifetime checks');
