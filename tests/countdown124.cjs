// Run the production campaign UI and original text renderer with a small DOM adapter.
const fs = require('node:fs');
const path = require('node:path');
const vm = require('node:vm');
const assert = require('node:assert/strict');
const [source, samplePath] = process.argv.slice(2);
const samples = JSON.parse(fs.readFileSync(samplePath, 'utf8'));
const elements = new Map();
function element(id) {
  if (!elements.has(id)) {
    const classes = new Set();
    elements.set(id, {
      classes, textContent: '', setAttribute() {},
      classList: {toggle(name, on) { if (on) classes.add(name); else classes.delete(name); }}
    });
  }
  return elements.get(id);
}
const context = vm.createContext({document: {getElementById: element}, performance,
  location: {search: ''}, URLSearchParams, TextDecoder, TextEncoder,
  requestAnimationFrame() {}, addEventListener() {}});
context.window = context;
for (const name of ['ui-original.js','missions.js','campaign.js']) {
  vm.runInContext(fs.readFileSync(path.join(source,name),'utf8'), context, {filename:name});
}
// The production stylesheet hides the timer by default, then shows the active class.
const css = fs.readFileSync(path.join(source,'original.css'),'utf8');
assert.match(css, /#game-stage\s+#campaign-progress\s*,[^{}]+\{\s*display\s*:\s*none\b/);
assert.match(css, /#game-stage\s+#campaign-progress\.original-timer\s*\{\s*display\s*:\s*block\b/);
const memory = {buffer: new ArrayBuffer(256)};
const bytes = new Uint8Array(memory.buffer);
bytes.set([83,84,82,32,2,0,0,0,0,0], 64); // Synthetic CHK with an empty string table.
const api = {openbw_campaign_chk: () => 64, openbw_campaign_chk_len: () => 10,
  openbw_campaign_timer: () => 32, openbw_campaign_events: () => 0,
  openbw_campaign_status: () => 0, openbw_campaign_ai_error: () => 0,
  openbw_campaign_ai_trace: () => 0, openbw_frame: () => 0};
const result = {passed: false, missions: 0, frames: 0};
try {
  for (const {id} of context.OpenBWMissions) {
    elements.clear();
    context.location.search = '?campaign='+id;
    const ui = context.OpenBWCampaign.ui(api, memory, {}, null, {});
    const timer = element('campaign-progress');
    for (const sample of samples) {
      bytes.fill(0, 32, 64);
      bytes.set(new TextEncoder().encode(sample.label), 32);
      ui.poll();
      const visible = timer.classes.has('original-timer');
      if (visible !== (sample.milliseconds > 0) || (visible && timer.textContent !== sample.label))
        throw Error(`${id}/${sample.phase}: visible=${visible} text=${timer.textContent}`);
      result.frames++;
    }
    result.missions++;
  }
  result.passed = true;
} catch (error) { result.error = error.message; }
console.log(JSON.stringify(result));
