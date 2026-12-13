// Check the actual LCD pixels, including both sides of the strip boundary.
const fs=require('node:fs'),assert=require('node:assert/strict');
const e=new WebAssembly.Instance(new WebAssembly.Module(fs.readFileSync('work/schema.wasm')),
 {wasi_snapshot_preview1:new Proxy({},{get:()=>()=>0})}).exports;
e._initialize?.();
e.web_boot();
for(let i=0;i<30;i++)e.web_render(1024);
const frame=new Uint16Array(e.memory.buffer,e.web_fb(),57600),grid=frame.slice();
function render(t){
 frame.set(grid);
 assert.equal(e.schema_intro(t),Number(t<1000));
 return frame.slice();
}
assert.deepEqual(render(0),new Uint16Array(e.memory.buffer,e.schema_splash_pixels(),57600));
const pattern=render(610),wipe=render(810);
assert.notDeepEqual(pattern,grid);
for(let y=0;y<240;y++)for(let x=0;x<240;x++){
 const i=y*240+x,d=Math.hypot(x-120,y-120);
 if(d<80)assert.equal(wipe[i],grid[i]);
 if(d>90)assert.equal(wipe[i],pattern[i]);
}
assert.deepEqual(render(1000),grid);
console.log('PASS: title, interlocking pattern, center wipe, patch restored');
