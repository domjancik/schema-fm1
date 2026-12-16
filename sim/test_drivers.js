const fs=require('node:fs'),a=require('node:assert/strict'),mod=new WebAssembly.Module(fs.readFileSync('work/schema.wasm'));
const e=new WebAssembly.Instance(mod,{wasi_snapshot_preview1:new Proxy({},{get:()=>()=>0})}).exports;
e._initialize?.();e.web_boot();const tick=()=>{for(let i=0;i<6;i++)e.web_render(735)};
function snap(){return new Uint8Array(e.memory.buffer,e.schema_snapshot(),371)}
for(let i=0;i<10;i++)tick();e.schema_grid_demo(3);tick();
let s=snap(),osc=s[1],off=18+22*osc;
a.equal(s[off],2,'demo selects the pulse oscillator');a.equal(s[3],3,'Level selected');
const level=s[off+7+3*4]-9,width=s[off+7+2*4]-9;
a.equal(s[18+22*level],13,'Level owns an Above stack');a.equal(s[18+22*width],3,'Width owns an LFO stack');
function map(){e.web_keys(1<<10);tick();e.web_keys(0);tick()}
function drive(){map();}
drive();a.equal(snap()[1],level);drive();a.equal(snap()[1],osc);a.equal(snap()[3],3);
e.web_enc(3,-1);tick();drive();a.equal(snap()[1],width);drive();a.equal(snap()[3],2);
drive();e.web_buttons(2);tick();e.web_keys(1<<5);tick();e.web_keys(0);e.web_buttons(0);tick();
a.equal(snap()[1],osc);a.equal(snap()[off+7+2*4],0);a.equal(snap()[off+7+3*4],level+9);
map();a.equal(e.schema_map_choice(),0);map();a.equal(snap()[18+22*snap()[1]],3);drive();a.equal(snap()[3],2);
console.log('PASS: one oscillator, two property stacks, panel entry and return');

e.web_buttons(2);tick();map();e.web_buttons(0);tick();a.equal(e.schema_map_choice(),0);e.web_enc(0,2);tick();map();a.equal(snap()[off+7+2*4],2);
map();a.equal(e.schema_map_choice(),2);e.web_enc(0,1);tick();e.web_buttons(16);tick();e.web_buttons(0);tick();a.equal(e.schema_map_choice(),-1);a.equal(snap()[off+7+2*4],2);
e.web_keys(1<<11);tick();e.web_keys(0);tick();a.equal(snap()[off+7+2*4],width+9);
const previousChoice=snap()[2];e.web_enc(1,1);tick();a.equal(snap()[2],previousChoice);
console.log('PASS: Map chooses Macro 2 or Stack, Undo restores stack, ALGO leaves the block choice intact');
e.schema_grid_demo(3);tick();e.web_enc(3,-1);tick();map();
a.equal(snap()[1],width);
function selMap(){e.web_buttons(2);tick();map();e.web_buttons(0);tick()}
selMap();a.equal(snap()[1],width,'nested Map keeps the LFO as owner');map();
let nested=snap()[1];a.notEqual(nested,width);a.equal(snap()[18+22*width+7],9+nested);
map();a.equal(snap()[1],width);map();a.equal(snap()[1],nested);
e.web_buttons(2|(1<<10));tick();e.web_buttons(0);tick();a.equal(snap()[1],width);
e.web_buttons(2|(1<<10));tick();e.web_buttons(0);tick();a.equal(snap()[1],osc);a.equal(snap()[3],2);
console.log('PASS: create, reopen and leave two nested property scopes');
e.schema_grid_demo(3);tick();
function holdMap(){e.web_keys(1<<10);for(let i=0;i<6;i++)tick();e.web_keys(0);tick()}
holdMap();a.equal(snap()[1],osc);a.equal(e.schema_map_choice(),0,'hold Map opens the current source without SEL');
map();a.equal(snap()[1],level);holdMap();a.equal(snap()[1],level);a.equal(e.schema_map_choice(),0);
console.log('PASS: hold Map changes the source at the owner or inside a stack without navigating');
e.web_buttons(16);tick();e.web_buttons(0);tick();a.equal(e.schema_map_choice(),-1);
e.schema_grid_demo(3);tick();e.web_enc(3,-1);tick();
holdMap();e.web_enc(0,-1);tick();a.equal(e.schema_map_choice(),10,'Layer Above is one step before Driver stack');
map();a.equal(snap()[1],1,'editing upper layer root');
let after=snap();a.equal(after[18+22*width],13);a.equal(after[off+7+2*4],9+width);a.equal(after[off+8+2*4],15);a.equal(after[off+9+2*4],85);
map();e.web_enc(0,-10);tick();a.equal(e.schema_map_choice(),0,'top layer has no Layer Above shortcut');
console.log('PASS: choosing Layer Above rewires Width, preserves range and opens L1');
