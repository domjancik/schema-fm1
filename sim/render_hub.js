/* Render four native LCD frames from one simulator build for the Hub card. */
const fs = require('node:fs');
const assert = require('node:assert/strict');
const {execFileSync} = require('node:child_process');
const mod = new WebAssembly.Module(fs.readFileSync('work/schema.wasm'));
const size = 240, gap = 4, width = 2 * size + gap;
const pixels = Buffer.alloc(width * width * 2, Buffer.from([0x29, 0xe7]));
function writePng(target, data, side) {
  execFileSync('ffmpeg', ['-loglevel','error','-y','-f','rawvideo','-pixel_format','rgb565be',
    '-video_size',side+'x'+side,'-i','pipe:0','-frames:v','1','-pix_fmt','rgb24',target], {input:data});
}
function capture(tile, demo, file) {
  const e = new WebAssembly.Instance(mod, {
    wasi_snapshot_preview1: new Proxy({}, {get: () => () => 0})
  }).exports;
  e._initialize();
  e.web_master(3000);
  e.web_boot();
  function run(frames) {
    for (let i = 0; i < frames; i++) e.web_render(735);
  }
  run(50);
  if (demo === 'orbit') {
    const patch = JSON.parse(fs.readFileSync('outputs/FM1-Preset-Set/011-Orbit-PWM.json'));
    new Uint8Array(e.memory.buffer, e.schema_usb_buf(), patch.data.length).set(patch.data);
    assert.equal(e.schema_orbit_demo(), 1);
  } else if (demo !== 'splash') {
    e.schema_grid_demo(demo);
  }
  run(30);
  if (demo === 0 || demo === 'orbit') {
    e.web_keys(1 << 14);
    run(36);
    if (demo === 'orbit') assert(e.schema_live_number() >= 16);
  }
  const address = demo === 'splash' ? e.schema_splash_pixels() : e.web_fb();
  const screen = Buffer.from(e.memory.buffer, address, size * size * 2);
  if (demo === 0 || demo === 'orbit') {
    const center = (start, end) => {
      const rows = [];
      for (let row = 0; row < 27; row++) {
        for (let col = start; col < end; col++) {
          if (screen.readUInt16BE((row * size + col) * 2) !== screen.readUInt16BE(0)) {
            rows.push(row);
            break;
          }
        }
      }
      return (rows[0] + rows.at(-1)) / 2;
    };
    assert(Math.abs(center(7, 10) - center(15, 128)) <= 0.5, 'Outdated header in ' + file);
  }
  writePng('outputs/' + file, screen, size);
  const x = (tile % 2) * (size + gap), y = Math.floor(tile / 2) * (size + gap);
  for (let row = 0; row < size; row++) {
    screen.copy(pixels, ((y + row) * width + x) * 2, row * size * 2, (row + 1) * size * 2);
  }
}
capture(0, 'splash', 'Schema-startup.png');
capture(1, 0, 'Grid-240.png');
capture(2, 'orbit', 'Orbit-PWM-live.png');
capture(3, 5, 'Master-FX-grid.png');
const target = 'outputs/Schema-Hub.png';
writePng(target, pixels, width);
assert(fs.statSync(target).size < 300000);
