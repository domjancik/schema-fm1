"""Build the Schéma Sound-1 presets for slots 4–26. No device access."""
import json
from pathlib import Path

OUT = Path("outputs/FM1-Preset-Set")
def block(kind, values, *inputs, maps=None, drivers=None):
    return kind, values, inputs, maps or {}, drivers or {}

def osc(wave, level, tune=50, width=50, **kw):
    return block(2,[tune,wave,width,level],**kw)

def env(source, a,d,s,r,**kw):
    return block(7,[a,d,s,r],source,**kw)

def mix(*sources):
    return block(9,[100]*len(sources),*sources)

def filt(source,cut,res=10,mode=0,**kw):
    return block(8,[cut,res,mode],source,**kw)

def fm(index,ratio,feedback,decay,**kw):
    return block(1,[index,ratio,feedback,decay],**kw)

def lfo(rate,depth=100):
    return block(3,[rate,depth,50,0])

def encode(root,algo=0,macro=50,extra=()):
    nodes=[]
    knobs=[macro,0,0,0,0,0,0,0]
    def visit(spec):
        kind,values,children,maps,drivers=spec
        idx=len(nodes); n=[kind,len(children),0,0,0,0]+[0,0,0,100]*4;nodes.append(n)
        for f,v in enumerate(values):n[6+4*f]=v
        for j,child in enumerate(children):n[2+j]=visit(child)
        for f,(lo,hi) in maps.items():n[7+4*f:10+4*f]=[1,lo,hi]
        for f,(child,lo,hi) in drivers.items():n[7+4*f:10+4*f]=[9+visit(child),lo,hi]
        return idx
    visit(root);assert len(nodes)<=16
    # Keep the audible default for every added mapping. Multiple destinations
    # on one lane must agree on the same initial knob position.
    for lane,(_,targets) in enumerate(extra,2):
        initial=None
        for kind,occurrence,field,lo,hi in targets:
            node=[n for n in nodes if n[0]==kind][occurrence]
            i=6+field*4
            assert not node[i+1] and 0<=lo<hi<=100
            value,remainder=divmod((node[i]-lo)*100,hi-lo)
            assert not remainder and 0<=value<=100 and initial in (None,value), (lane,kind,field)
            initial=value
            node[i+1:i+4]=[lane,lo,hi]
        knobs[lane-1]=initial
    return sum(nodes,[])+[0]*22*(16-len(nodes))+[0,*knobs,algo]

# Each entry supplies a musical role, its first performance macro and an FM algorithm.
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

def contour(a,d,s,r,**kw):
    # ADSR multiplies its input. A unity Macro source makes a control signal.
    return env(block(5,[0,0,100]),a,d,s,r,**kw)

def above(offset=0):
    return block(13,[offset])

def velocity():
    return block(4,[0,0,100,0])

def layers(levels,*branches):
    return block(12,levels,*branches)

brass_shape=contour(12,57,16,35,maps={0:(3,47)})
brass_osc=osc(67,82,drivers={2:(above(),48,19)})
brass_filter=filt(brass_osc,40,24,drivers={0:(above(),29,77)})
felt_body=env(osc(100,75),5,91,27,48)
hammer=env(fm(46,44,8,65),0,26,0,15,maps={1:(13,49)})
hammer_touch=block(6,[55],hammer,drivers={0:(velocity(),0,83)})
bow_motion=block(3,[36,100,50,0],drivers={1:(contour(62,22,100,32,maps={0:(23,93)}),0,100)})
drawbar=env(osc(0,76),3,18,90,18)
key_click=env(osc(0,30,tune=90,maps={3:(6,50)}),0,22,0,6)
pendulum=block(3,[18,100,50,100],maps={0:(9,32)})
choir_pulse=env(osc(67,64,width=27,drivers={3:(above(),12,65)}),18,30,89,44)
choir_saw=env(filt(osc(33,57),50,11),21,34,86,46)
choir_saw=block(6,[80],choir_saw,drivers={0:(above(1),100,11)})
porcelain_shape=contour(0,36,5,27,maps={1:(16,71)})
porcelain=fm(30,48,12,16,drivers={0:(porcelain_shape,5,64)})
step_clock=block(3,[40,100,50,67],drivers={0:(velocity(),25,57)})
stepped=osc(67,68,width=42,maps={2:(19,62)},drivers={0:(step_clock,50,65)})
rust=block(10,[],osc(0,86),osc(100,72,tune=79))
rust_mix=block(9,[85,35],osc(100,76),rust,maps={1:(0,76)})

sounds.extend([
 ("Folded Brass","Articulated brass","Brass attack",layers([0,100],brass_shape,env(brass_filter,7,42,77,39)),0),
 ("Felt and Hammer","Touch keys","Hammer length",layers([100,80],felt_body,hammer_touch),4),
 ("Bowed Wire","Motion lead","Shimmer onset",env(filt(osc(67,83,drivers={2:(bow_motion,17,70)}),59,13),22,41,82,42),0),
 ("Latchkey Organ","Percussive organ","Key click",mix(drawbar,key_click),0),
 ("Pendulum Choir","Crossfading pad","Crossfade rate",layers([0,100,100],pendulum,choir_pulse,choir_saw),0),
 ("Falling Porcelain","FM percussion","Metal decay",env(porcelain,1,80,10,52),4),
 ("Velvet Steps","Velocity-paced lead","Pulse width",env(filt(stepped,62,11),5,26,78,24),0),
 ("Reed and Rust","Ring-mod reed","Rust blend",env(rust_mix,10,34,81,27),0),
])

def lag(source,time,sync=0,feedback=0,maps=None):
    return block(22,[time,sync,feedback,100],source,maps=maps)
# One silent contour, three separately edited Level stacks, one shared history.
def arrival(tune,time,level):
    driver=lag(above(),time)
    return osc(100,level,tune,drivers={3:(driver,0,level)})
ripple=layers([0,100],contour(6,41,27,33,maps={1:(14,68)}),
    mix(arrival(50,0,44),arrival(65,38,36),arrival(75,54,30)))
sounds.append(("Ripple Triad","Staggered chord","Shared decay",ripple,0))

gestures=[
 "Hold a low note until it settles, then stab a higher one for a fresh filter and width flare.",
 "Roll a chord softly, then accent the top note to bring out its FM hammer.",
 "Sustain one note until its width starts moving, then add a fresh, steady harmony.",
 "Hold a dyad and trill a third note. Each new attack adds a brief upper drawbar.",
 "Compare a block chord with a rolled chord. Each voice starts its own crossfade.",
 "Play sparse high intervals. The metallic attack fades before the amplitude tail.",
 "Play soft and firm notes together. Each voice alternates root and fifth at its own rate.",
 "Hold a low fifth and turn Macro 1 from minimum to maximum to bring in the multiplied branch.",
]
gestures.append("Hold one note. Macro 1 lengthens the shared decay. M2–M4 delay the root, fifth and octave. Turn M2 above M4 to put the root last.")
def wait(source,time,sync=0,repeats=0,decay=40,maps=None):
    return block(23,[time,sync,repeats*25,decay],source,maps=maps)

# Notes are generated at each scheduled start. No sample buffer is needed.
def pluck(tune,level):
    return env(osc(100,level,tune),2,28,0,19)
strum=mix(pluck(50,56),wait(pluck(58,42),20,maps={0:(8,32)}),
          wait(pluck(65,39),28,maps={0:(11,45)}),wait(pluck(75,34),35,maps={0:(14,56)}))
answer=mix(env(fm(30,36,13,80),1,36,0,17),
           wait(pluck(65,68),0,sync=75,repeats=3,maps={3:(14,72)}))
# A delayed LFO starts from phase zero, instead of replaying a stored wave.
late_lfo=wait(lfo(42),55,maps={0:(21,89)})
bloom=env(filt(osc(67,75,width=33),40,16,drivers={0:(late_lfo,31,76)}),7,32,80,38)
# Lag on a changing input stores the contour, including its release and echoes.
pulse=lag(above(),0,sync=50,feedback=58,maps={2:(10,86)})
trail=layers([0,100],contour(2,19,0,14),mix(
    osc(100,54,drivers={3:(above(),0,55)}),osc(0,48,75,drivers={3:(pulse,0,52)})))
sounds.extend([
 ("Open Strings","Strummed chord","Strum spacing",strum,0),
 ("Clockwork Reply","FM and fifth","Repeat decay",answer,4),
 ("Late Bloom","Delayed motion","LFO start time",bloom,0),
 ("Glass Trail","Control echoes","Envelope feedback",trail,0),
])
gestures.extend([
 "Tap one key. Each string starts its own envelope. Macro 1 opens the spacing between strings.",
 "Play short notes. An FM strike is answered by four fading fifths at eighth-note intervals. Macro 1 adjusts decay.",
 "Hold one note until its filter starts moving. Play a second note and listen for its separate LFO start.",
 "Tap a note. L1 shapes the low tone directly and sends a delayed, repeating envelope to the octave. Turn Macro 1 for more repeats.",
])
# M2–M4. Occurrence counts matching blocks in signal-tree order, from zero.
FM,OSC,LFO,ADSR,FILTER,DELAY,LAG,WAIT=1,2,3,7,8,20,22,23
def target(kind,field,lo,hi,n=0):
    return kind,n,field,lo,hi
def knob(label,*targets):
    return label,targets
def attack(v,span,n=0):
    return target(ADSR,0,v-span,v+span,n)
def decay(v,span,n=0):
    return target(ADSR,1,v-span,v+span,n)
def release(v,span,n=0):
    return target(ADSR,3,v-span,v+span,n)
def level(v,span,n=0):
    return target(OSC,3,v-span,v+span,n)
def cutoff(v,span):
    return target(FILTER,0,v-span,v+span)

controls={
 "Pocket Sub": [knob("Pulse width",target(OSC,2,14,60)),knob("Sub level",level(65,30,1)),knob("Release",release(11,10))],
 "Tine Keys": [knob("Feedback",target(FM,2,0,24)),knob("Sine body",level(22,20)),knob("Release",release(35,28))],
 "Hollow Reed": [knob("Cutoff",cutoff(58,29)),knob("Octave",level(18,17,1)),knob("Attack",attack(12,11))],
 "Slow Brass": [knob("Attack",attack(46,40)),knob("Fifth",level(24,22,1)),knob("Release",release(52,42))],
 "Glass Mallet": [knob("Feedback",target(FM,2,0,10)),knob("Ring length",decay(41,34)),knob("Release",release(29,26))],
 "Drawbar Trio": [knob("Octave",level(35,31,1)),knob("Fundamental",level(63,25)),knob("Release",release(12,11))],
 "Copper String": [knob("Resonance",target(FILTER,1,9,53)),knob("Pluck length",decay(38,31)),knob("Release",release(23,20))],
 "Orbit PWM": [knob("Cutoff",cutoff(62,32)),knob("Attack",attack(30,27)),knob("Release",release(48,40))],
 "Sideband Bell": [knob("Metal level",level(72,25,1)),knob("Ring length",decay(66,30)),knob("Release",release(47,41))],
 "Echo Fifth": [knob("Echo time",target(DELAY,0,30,100)),knob("Feedback",target(DELAY,1,6,82)),knob("Fifth",level(35,31,1))],
 "Folded Brass": [knob("Flare decay",decay(57,38)),knob("Resonance",target(FILTER,1,6,42)),knob("Release",release(39,32,1))],
 "Felt and Hammer": [knob("Hammer bite",target(FM,0,18,74)),knob("Felt sustain",target(ADSR,2,4,50)),knob("Release",release(48,39))],
 "Bowed Wire": [knob("Shimmer rate",target(LFO,0,18,54)),knob("Cutoff",cutoff(59,28)),knob("Release",release(42,36))],
 "Latchkey Organ": [knob("Click length",decay(22,18,1)),knob("Drawbar",level(76,22)),knob("Release",release(18,16))],
 "Pendulum Choir": [knob("Pulse width",target(OSC,2,12,42)),knob("Saw cutoff",cutoff(50,28)),knob("Both tails",release(44,37),release(46,37,1))],
 "Falling Porcelain": [knob("Feedback",target(FM,2,0,24)),knob("Body decay",decay(80,19)),knob("Release",release(52,42))],
 "Velvet Steps": [knob("Cutoff",cutoff(62,32)),knob("Resonance",target(FILTER,1,2,20)),knob("Release",release(24,22))],
 "Reed and Rust": [knob("Clean level",level(76,22)),knob("Attack",attack(10,9)),knob("Release",release(27,24))],
 "Ripple Triad": [knob(name+" delay",target(LAG,0,0,100,i)) for i,name in enumerate(("Root","Fifth","Octave"))],
 "Open Strings": [knob("Pluck length",*(decay(28,23,i) for i in range(4))),knob("Octave",level(34,30,3)),knob("All tails",*(release(19,17,i) for i in range(4)))],
 "Clockwork Reply": [knob("Reply division",target(WAIT,1,50,100)),knob("Repeat count",target(WAIT,2,50,100)),knob("Reply level",level(68,29))],
 "Late Bloom": [knob("LFO rate",target(LFO,0,14,70)),knob("Resonance",target(FILTER,1,2,30)),knob("Release",release(38,32))],
 "Glass Trail": [knob("Echo division",target(LAG,1,25,75)),knob("Pulse length",decay(19,16)),knob("Dry mix",target(9,0,0,100))],
}
def macro_names(slot):
    name,_,first,_,_=sounds[slot-4]
    return [first]+[label for label,_ in controls[name]]

def write_factory_bank():
    """Embed the same patch bytes used for the USB downloads in read-only flash."""
    lines = ["/* Generated by presets/build_set.py from the USB preset definitions. */",
             "enum { FIRST_FACTORY_SLOT = 4 };",
             "_Static_assert(sizeof(Patch) == 362, \"Patch wire layout\");",
             "static const uint8_t factory_patches[][sizeof(Patch)] = {"]
    for slot, (name, _, _, graph, algo) in enumerate(sounds, 4):
        data = encode(graph, algo, extra=controls[name])
        lines.append(f"  {{ /* {slot}: {name} */")
        for start in range(0, 352, 22):
            node = data[start:start + 22]
            if any(node):
                lines.append(f"    [{start}] = " + ", ".join(map(str, node)) + ",")
        lines.append("    [352] = " + ", ".join(map(str, data[352:])) + ",")
        lines.append("  },")
    lines.append("};")
    lines.append("static const char *const factory_macros[][4] = {")
    for slot in range(4,4+len(sounds)):
        lines.append("  {"+",".join(map(json.dumps,macro_names(slot)))+"},")
    lines.append("};")
    Path("app/factory_bank.h").write_text("\n".join(lines) + "\n", encoding="utf8")

if __name__=="__main__":
    write_factory_bank()
    OUT.mkdir(parents=True,exist_ok=True)
    lines=["# FM-1 preset set","","Press HOME and select M1–4. Each column corresponds to one knob. The original audio preview covers slots 4–13. The expansion preview covers slots 14–21 in order.","","| Slot | Sound | Role | M1 | M2 | M3 | M4 |","|---|---|---|---|---|---|---|"]
    for slot,(name,role,control,graph,algo) in enumerate(sounds,4):
        data=encode(graph,algo,extra=controls[name])
        (OUT/f"{slot:03d}-{name.replace(' ','-')}.json").write_text(json.dumps(dict(format="schema-sound-1.patch",version=1,data=data)))
        lines.append(f"| {slot} | {name} | {role} | {' | '.join(macro_names(slot))} |")
    lines.extend(["","## Playing slots 14–26",""]+[f"- **{slot} · {sounds[slot-4][0]}** — {gesture}" for slot,gesture in enumerate(gestures,14)])
    (OUT/"Preset-guide.md").write_text("\n".join(lines)+"\n",encoding="utf8")
