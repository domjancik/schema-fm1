const fs = require('node:fs');
const assert = require('node:assert/strict');
const imports = {wasi_snapshot_preview1: new Proxy({}, {get: () => () => 0})};
const wasm = new WebAssembly.Module(fs.readFileSync('work/schema.wasm'));
const e = new WebAssembly.Instance(wasm, imports).exports;
e._initialize();
e.web_boot();
for (let i = 0; i < 120; i++) e.web_render(735);
const orbit = JSON.parse(fs.readFileSync('outputs/FM1-Preset-Set/011-Orbit-PWM.json'));
new Uint8Array(e.memory.buffer, e.schema_usb_buf(), orbit.data.length).set(orbit.data);
assert.equal(e.schema_orbit_demo(), 1);
const start = e.web_blits();
while (e.web_blits() === start) e.web_render(32);
// A full LCD update has three bands. Sending a blank band and then
// overlaying its driver value exposes the intermediate blank on the FM-1.
assert.equal(e.web_blits() - start, 3, 'send each completed LCD band once');

for (let i=0;i<40;i++) e.web_render(735);
function pixel(x,y) {
  return new Uint16Array(e.memory.buffer,e.web_fb(),240*240)[y*240+x];
}
function inkCenter(x0,x1) {
  const rows=[];
  for (let y=0;y<27;y++)
    for (let x=x0;x<=x1;x++)
      if (pixel(x,y)!==pixel(0,0)) { rows.push(y); break; }
  assert(rows.length);
  return (rows[0]+rows.at(-1))/2;
}
assert(Math.abs(inkCenter(7,10)-inkCenter(15,125))<=0.5,'align accent and wordmark ink');
assert.equal(pixel(174,66),pixel(174,74),'live value uses the oscillator card surface');
