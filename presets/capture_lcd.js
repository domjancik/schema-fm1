/* Capture exactly four seconds of LCD and PCM from the simulator's normal MIDI path. */
const fs = require('node:fs');
const assert = require('node:assert/strict');
const [slotText, screenPath, audioPath] = process.argv.slice(2);
const slot = Number(slotText);
const wasm = new WebAssembly.Module(fs.readFileSync('work/schema.wasm'));
const e = new WebAssembly.Instance(wasm, {
  wasi_snapshot_preview1: new Proxy({}, {get: () => () => 0})
}).exports;
e._initialize();
e.web_boot();
e.web_master(3600);
function midi(status, note, velocity = 0) {
  e.web_midi_in(0, (status >> 4) | (status << 8) | (note << 16) | (velocity << 24));
}
midi(192, slot - 1);
for (let i = 0; i < 50; i++) e.web_render(735);
assert.equal(new Uint8Array(e.memory.buffer, e.schema_snapshot(), 18)[8], slot - 1);
const bass = slot === 19 ? 69 : slot === 21 || slot === 4 ? 45 : 53;
const events = new Map([[0, [144,bass,78]], [19,[144,bass+7,61]], [30,[144,bass+12,112]],
  [48,[128,bass+12]], [53,[144,bass+12,94]], [68,[128,bass+12]], [71,[128,bass+7]], [74,[128,bass]]]);
const screen = fs.openSync(screenPath, 'w');
const pcm = Buffer.alloc(100 * 1764 * 2);
let offset = 0, peak = 0;
for (let frame = 0; frame < 100; frame++) {
  if (events.has(frame)) midi(...events.get(frame));
  // 44,100 Hz / 25 fps. Each render fits the emulator's 1,024-sample ring.
  for (let half = 0; half < 2; half++) {
    e.web_render(882);
    for (const value of new Float32Array(e.memory.buffer, e.web_out_l(), 882)) {
      assert(Number.isFinite(value));
      peak = Math.max(peak, Math.abs(value));
      pcm.writeInt16LE(Math.round(Math.max(-1, Math.min(1, value)) * 32767), offset);
      offset += 2;
    }
  }
  fs.writeSync(screen, Buffer.from(e.memory.buffer, e.web_fb(), 240 * 240 * 2));
}
fs.closeSync(screen);
assert(peak > 0.01, 'silent preset ' + slot);
fs.writeFileSync(audioPath, pcm);
