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
const pattern=render(610);
assert.notDeepEqual(pattern,grid);
const order=[4,1,5,7,3,0,2,8,6];
for(let step=0;step<order.length;step++){
 const frame=render(620+Math.ceil(step*380/8));
 for(let tile=0;tile<9;tile++){
  const source=order.indexOf(tile)<=step?grid:pattern;
  // The outer strokes are shared. Compare the interior of every S.
  for(let y=12;y<68;y++){
   const start=(80*Math.floor(tile/3)+y)*240+80*(tile%3)+6;
   assert.deepEqual(frame.subarray(start,start+68),source.subarray(start,start+68));
  }
 }
}
assert.deepEqual(render(1000),grid);
console.log('PASS: title, interlocking pattern, nine center-first reveals, patch restored');
