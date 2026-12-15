// Execute the shipped browser scripts with a controlled frame clock and DOM.
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const vm = require('node:vm');
const folder = process.argv[2];
const rows = fs.readFileSync(process.argv[3], 'utf8').trim().split('\n').map(s=>s.split('\t'));
const elements = new Map();
const element = id => {
  if (!elements.has(id)) elements.set(id, {style:{},hidden:false});
  return elements.get(id);
};
const world = {
  document:{getElementById:element,querySelectorAll:()=>[],addEventListener(){},hidden:false,
    documentElement:{style:{setProperty(){}}}},
  addEventListener(){},requestAnimationFrame(){},cancelAnimationFrame(){},
  localStorage:{getItem(){return null;}},OpenBWMusic:()=>({phase(){}}),
  innerWidth:1280,innerHeight:960,location:{search:''},URLSearchParams,
  fetch:()=>new Promise(()=>{}),Worker:class{postMessage(){}},
};
world.window=world;
vm.createContext(world);
vm.runInContext(fs.readFileSync(path.join(folder,'ui-original.js'),'utf8'),world);
const src=fs.readFileSync(path.join(folder,'title.js'),'utf8');
const boundary=src.lastIndexOf('})();');
assert.ok(boundary>0);
vm.runInContext(src.slice(0,boundary)+`
  globalThis.probe={arrive,depart,animate,tween,setup(testLayers,testGroups,testPage='campaign'){
    loaded=true;page=testPage;layers=testLayers;groups=testGroups;
  }};
`+src.slice(boundary),world);
(async()=>{
  for(const campaign of ['glucmpgn','gluexpcmpgn']){
    let hot=-1;
    const layers=rows.filter(r=>r[0]===campaign).map(r=>({
      hot:()=>hot===Number(r[1]),id:Number(r[1]),name:r[5],flags:Number(r[4]),
      canvas:{style:{}},time:0,wasHot:false,page:'campaign'
    }));
    assert.equal(layers.length,9);
    const button={style:{}};
    const probe=world.probe;
    probe.setup(layers,[{page:'campaign',el:button,w:{x:0,width:240}}]);
    const enter=probe.arrive();
    assert.equal(button.style.transform,'translateX(-240px)');
    probe.tween.step(280);
    assert.equal(button.style.transform,'translateX(-30px)');
    probe.tween.step(279);
    assert.equal(probe.tween.running,true);
    probe.tween.step(1);await enter;
    for(hot of [-1,6,7,8,-1]){
      probe.animate(1000);
      for(const l of layers){
        if(l.flags&2)assert.equal(l.canvas.style.filter,hot===l.id?'brightness(1)':'brightness(.25)');
        if(l.flags&8)assert.equal(l.canvas.hidden,hot!==l.id);
        if(l.flags===4)assert.equal(l.canvas.style.filter,undefined);
      }
    }
    const out=probe.depart();
    probe.tween.step(160);
    assert.equal(button.style.transform,'translateX(-210px)');
    probe.tween.step(159);assert.equal(probe.tween.running,true);
    probe.tween.step(1);await out;
    assert.equal(button.style.transform,'translateX(-240px)');
  }
  if (process.argv[4]==='bottom203') {
    const widget={x:472,y:356,width:168,id:2};
    const panel={style:{}},control={style:{}},side={style:{}};
    world.probe.setup([], [
      {page:'registry',el:panel,w:widget}, {page:'registry',el:control,w:widget},
      {page:'registry',el:side,w:{x:350,y:370,width:290,id:3}}
    ],'registry');
    const enter=world.probe.arrive();
    assert.equal(panel.style.transform,'translateY(124px)');
    assert.equal(panel.style.transform,control.style.transform);
    assert.equal(side.style.transform,'translateX(290px)');
    world.probe.tween.step(280);
    assert.equal(panel.style.transform,'translateY(16px)');
    world.probe.tween.step(280);await enter;
    assert.equal(panel.style.transform,'translateY(0px)');
    const leave=world.probe.depart();
    world.probe.tween.step(320);await leave;
    assert.equal(control.style.transform,'translateY(124px)');
  }
  console.log('Both campaign layouts, 560/320 ms entry/exit, all idle/hover/reset/pedestal states');
})().catch(e=>{console.error(e);process.exitCode=1;});
