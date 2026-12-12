"""Build the ten Schéma Sound-1 presets for slots 4–13. No device access."""
import json
from pathlib import Path

OUT = Path("outputs/FM1-Preset-Set")
def block(kind, values, *inputs, maps=None, drivers=None):
    return kind, values, inputs, maps or {}, drivers or {}

def osc(wave, level, tune=50, width=50, **kw):
    return block(2,[tune,wave,width,level],**kw)

def env(source, a,d,s,r):
    return block(7,[a,d,s,r],source)

def mix(*sources):
    return block(9,[100]*len(sources),*sources)

def filt(source,cut,res=10,mode=0,**kw):
    return block(8,[cut,res,mode],source,**kw)

def fm(index,ratio,feedback,decay,**kw):
    return block(1,[index,ratio,feedback,decay],**kw)

def lfo(rate,depth=100):
    return block(3,[rate,depth,50,0])

def encode(root,algo=0,macro=50):
    nodes=[]
    def visit(spec):
        kind,values,children,maps,drivers=spec
        idx=len(nodes); n=[kind,len(children),0,0,0,0]+[0,0,0,100]*4;nodes.append(n)
        for f,v in enumerate(values):n[6+4*f]=v
        for j,child in enumerate(children):n[2+j]=visit(child)
        for f,(lo,hi) in maps.items():n[7+4*f:10+4*f]=[1,lo,hi]
        for f,(child,lo,hi) in drivers.items():n[7+4*f:10+4*f]=[9+visit(child),lo,hi]
        return idx
    visit(root);assert len(nodes)<=16
    return sum(nodes,[])+[0]*22*(16-len(nodes))+[0,macro,0,0,0,0,0,0,0,algo]

# Each entry supplies a musical role, a single performance macro and an FM algorithm.
sounds=[
 ("Pocket Sub","Bass","Cutoff",env(filt(mix(osc(67,45,width=37),osc(0,65,25)),33,22,maps={0:(20,62)}),2,28,68,11),0),
 ("Tine Keys","Electric piano","FM bite",env(mix(fm(24,30,12,73,maps={0:(8,48)}),osc(0,22)),1,64,19,35),9),
 ("Hollow Reed","Lead","Pulse width",env(filt(mix(osc(67,74,width=26,maps={2:(15,42)}),osc(100,18,75)),58,18),12,27,80,22),0),
 ("Slow Brass","Pad","Brightness",env(filt(mix(osc(33,42),osc(33,24,65),osc(33,27,75)),45,16,maps={0:(27,70)}),46,43,80,52),0),
 ("Glass Mallet","Percussion","Overtone",env(mix(fm(35,61,5,93,maps={0:(14,57)}),osc(0,15,75)),1,41,2,29),4),
 ("Drawbar Trio","Organ","Upper drawbar",env(mix(osc(0,63),osc(0,35,75),osc(0,20,90,maps={3:(4,42)})),3,15,94,12),0),
 ("Copper String","Pluck","Pick brightness",env(filt(mix(osc(33,57),osc(100,34,75)),55,31,maps={0:(32,78)}),1,38,7,23),0),
 ("Orbit PWM","Motion pad","Sweep speed",env(filt(osc(67,87,drivers={2:(block(3,[18,100,50,0],maps={0:(8,34)}),16,78)}),62,12),30,45,82,48),0),
 ("Sideband Bell","Bell","Metal blend",env(mix(block(10,[],osc(0,95),osc(0,72,79)),osc(0,40,maps={3:(58,15)})),1,66,2,47),0),
 ("Echo Fifth","Rhythmic lead","Echo mix",block(20,[86,44,30],env(mix(osc(33,48),osc(100,35,65)),2,30,29,16),maps={2:(8,52)}),0),
]
if __name__=="__main__":
    OUT.mkdir(parents=True,exist_ok=True)
    lines=["# FM-1 preset set","","Macro 1 controls the parameter listed for each sound. Preview order follows the slot numbers.","","| Slot | Sound | Role | Macro 1 |","|---|---|---|---|"]
    for slot,(name,role,control,graph,algo) in enumerate(sounds,4):
        data=encode(graph,algo)
        (OUT/f"{slot:03d}-{name.replace(' ','-')}.json").write_text(json.dumps(dict(format="schema-sound-1.patch",version=1,data=data)))
        lines.append(f"| {slot} | {name} | {role} | {control} |")
    (OUT/"Preset-guide.md").write_text("\n".join(lines)+"\n",encoding="utf8")
