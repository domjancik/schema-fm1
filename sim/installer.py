"""Pack the pinned fm1-base installer, restricted to one USB FM-1, for offline use."""
import base64, hashlib, json, re
from pathlib import Path

def build_installer(web, out, version, raw):
    sha=hashlib.sha256(raw).hexdigest()
    page=(web/'installer.html').read_text(encoding='utf8')
    page=page.replace('</style>', """  :root{--bg:#edf8f5;--fg:#102a24;--dim:#405f56;--accent:#11614e;--focus:#167867}
  @media(prefers-color-scheme:dark){
    :root:not([data-theme="light"]){--bg:#101313;--fg:#e7f1ee;--dim:#b9cac4;--accent:#98dfcf;--on-accent:#112320;--focus:#bcf0e5}
  }
  :root[data-theme="dark"]{--bg:#101313;--fg:#e7f1ee;--dim:#b9cac4;--accent:#98dfcf;--on-accent:#112320;--focus:#bcf0e5}
</style>""",1)
    def script(name):
        src=(web/name).read_text(encoding='utf8')
        return re.sub(r'^import .*?;\n|^export ', '', src, flags=re.M)
    libs='\n'.join(map(script,['fm1ports.js','fm1pkg.js','fm1ota.js']))
    gate=r"""async function schemaMidi() {
      const a=await navigator.requestMIDIAccess({sysex:true});
      const bare=n=>n.toLowerCase().replace(/\s+\d+$/,'');
      const fm=n=>/fm[ -]?1|^felucca update(?: \d+)?$/i.test(n) && !/bluetooth/i.test(n);
      const initial=new Set([...a.inputs.values(),...a.outputs.values()].filter(p=>p.state==='connected').map(p=>p.id));
      const eligible=p=>p.state==='connected' && (fm(p.name) || (!initial.has(p.id) && /ota|composite|usb-midi|sinco/i.test(p.name) && !/bluetooth/i.test(p.name)));
      function pair(){
        const ins=[...a.inputs.values()].filter(eligible), outs=[...a.outputs.values()].filter(eligible);
        if(ins.length!==1 || outs.length!==1 || bare(ins[0].name)!==bare(outs[0].name)) return [];
        return [ins[0],outs[0]];
      }
      if(!pair().length) throw new Error('Connect exactly one USB FM-1 with a matching input and output.');
      const side=i=>new Map(pair().slice(i,i+1).map(p=>[p.id,p]));
      return {get inputs(){return side(0)},get outputs(){return side(1)}};
    }"""
    page=page.replace('await navigator.requestMIDIAccess({ sysex: true })','await schemaMidi()')
    page=page.replace('/*LIB*/',libs+'\n'+gate).replace('/*APP*/','null')
    page=page.replace('/*META*/',json.dumps(dict(version=f'v{version} / experimental · FM-1_8400',product='FM-1_8400',pkg='data:application/octet-stream;base64,'+base64.b64encode(raw).decode(),boot=None,backup=False,res=None)))
    page=page.replace('if (productOf(pkg)',f'if (Array.from(new Uint8Array(await crypto.subtle.digest("SHA-256",pkg)), b=>b.toString(16).padStart(2,"0")).join("") !== "{sha}") throw Error("Package checksum mismatch");\n    if (productOf(pkg)')
    for k,v in dict(NAME='Schéma Sound-1',REPO='https://github.com/charlesvestal/fm1-base',REPO_SHORT='fm1-base',LICENSE='MPL-2.0',CREDITS='',RES='resources',RES_JA='resources').items():
        page=page.replace('{{'+k+'}}',v)
    page=page.replace('href="../"','href="Schema-FM1.html"').replace('</h1>',f'</h1><p><strong>Firmware v{version}</strong> · Experimental build</p><p> Installing replaces the current firmware and may erase presets and settings. Back up anything you want to keep. Connect only one USB FM-1.</p>',1)
    (out/'Install-Schema-FM1.html').write_text(page,encoding='utf8')

