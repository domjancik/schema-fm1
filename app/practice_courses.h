/* Goals for indexed choices use the choice index. Continuous values
   use panel units. The guided patch starts with a saw unless noted. */
static const Cue step_course[]={
 {B_SEQ,0,"SEQ opens the pattern grid"},
 {T_KNOB+EN_K2,1,"K2 right to pattern 2"},
 {T_KNOB+EN_K1,96,"K1 down to 96 BPM"},
 {B_REC,0,"REC starts a Step pattern"},
 {T_NOTE,0,"Play the first note"},
 {B_ENV,0,"ENV leaves a gap"},
 {T_NOTE,0,"Play a higher note"},
 {B_LFO,0,"LFO takes back the last note"},
 {T_NOTE,0,"Play a different note for step 3"},
 {T_NOTE,0,"Play the last note of the beat"},
 {B_PLAY,0,"PLAY loops all four steps"},
 {T_KNOB+EN_K1,126,"K1 up to 126 BPM as it loops"},
 {B_EDIT,0,"EDIT keeps the beat running"},
 {T_KNOB+EN_K2,7,"K2 up 7 st to transpose the loop"},
 {B_HOME,0,"HOME keeps the pattern playing"},
 {B_PLAY,0,"PLAY stops it. Try your own loop."},
 {T_DONE,0,"Free play"}
};
static const Cue real_course[]={
 {B_SEQ,0,"SEQ opens the pattern grid"},
 {T_KNOB+EN_K3,1,"K3 right to Real"},
 {T_KNOB+EN_K1,80,"K1 down to 80 BPM"},
 {T_KNOB+EN_K4,12,"K4 down to 12 steps: three beats"},
 {B_REC,0,"REC arms. First note starts time."},
 {T_NOTE,0,"Play a chord to start recording"},
 {T_CAPTURE,0,"Play and release. Leave a gap."},
 {T_KNOB+EN_K1,112,"Hear it loop. K1 up to 112 BPM"},
 {B_PLAY,0,"PLAY stops. REC for a new take."},
 {T_DONE,0,"Free play"}
};
static const Cue master_course[]={
 {B_PLAY,0,"PLAY starts a dry practice riff"},
 {B_FX,0,"FX opens the master chain"},
 {T_KNOB+EN_K2,6,"K2 right to Long Delay"},
 {T_KNOB+EN_K1,65,"K1 up to 65 mix. Hear the echoes."},
 {T_KNOB+EN_K3,40,"K3 down to 304 ms"},
 {B_ENV,0,"ENV adds Drive after the delay"},
 {T_KNOB+EN_K2,5,"K2 right to Reverb"},
 {T_KNOB+EN_K1,48,"K1 up to 48 for more space"},
 {T_KNOB+EN_K4,0,"K4 left: reverb before delay"},
 {T_KNOB+EN_SELECT,1,"SELECT right to Long Delay"},
 {B_PLAY,0,"PLAY stops notes. Hear the tail."},
 {T_DONE,0,"Free FX"}
};
static const Cue above_course[]={
 {B_EDIT,0,"EDIT starts on a saw in L1"},
 {T_LAYER,0,"Hold SEL and tap SEQ to add L2"},
 {T_SWITCH,0,"Hold SEL. SELECT right to MIX"},
 {T_KNOB+EN_K2,0,"K2 to zero. Mute L1 in the mix."},
 {T_SWITCH,1,"Hold SEL. SELECT right to L1"},
 {T_KEY+2,0,"Exchange the muted oscillator"},
 {T_KNOB,LFO,"SELECT right to LFO"},
 {T_KEY+2,0,"Exchange confirms the LFO"},
 {T_SWITCH,2,"Hold SEL. SELECT right to L2"},
 {T_KNOB+EN_K1,3,"K1 right to Osc Level"},
 {T_KEY+10,0,"Tap Map to choose a source"},
 {T_KNOB,MAP_LAYER_ABOVE,"SELECT left to Layer Above"},
 {T_KEY+10,0,"Map connects L2 and opens L1"},
 {T_NOTE,0,"Hold a right key. Hear L2 pulse."},
 {T_KNOB+EN_K2,35,"K2 up to 3.72 Hz for faster pulses"},
 {T_SWITCH,2,"Hold SEL. SELECT right to L2"},
 {T_KNOB+EN_K1,3,"K1 right to Level. Watch it move."},
 {T_KNOB+EN_K3,30,"K3 up to 30 for a gentler pulse"},
 {T_DONE,0,"Free edit"}
};
static const Cue space_course[]={
 {B_FX,0,"FX opens a dry Delay stage"},
 {T_KNOB+EN_K1,45,"K1 up to 45. First buffer in use."},
 {B_ENV,0,"ENV adds a second stage"},
 {T_KNOB+EN_K2,1,"K2 left to Chorus. Both in use."},
 {B_ENV,0,"ENV adds another stage"},
 {T_KNOB+EN_K2,5,"K2 to Reverb. Look for OFF."},
 {T_KNOB,1,"SELECT left to Chorus"},
 {T_KNOB+EN_K1,0,"K1 to zero frees a buffer"},
 {T_KNOB,2,"SELECT right. Reverb is active."},
 {T_NOTE,0,"Play a short note. Hear the tail."},
 {B_LFO,0,"LFO removes the Reverb stage"},
 {T_DONE,0,"Free FX"}
};
static const Cue arp_course[]={
 {B_ARP,0,"ARP turns held notes into a riff"},
 {T_CHORD,0,"Hold 3 right keys together"},
 {T_KNOB+EN_K3,2,"K3 to Bounce. Hold the chord."},
 {B_SEQ,0,"SEQ opens tempo controls"},
 {T_KNOB+EN_K1,90,"K1 down to 90 BPM"},
 {B_SEQ,0,"SEQ returns to the sound"},
 {T_CHORD,0,"Hold a new chord at this tempo"},
 {B_ARP,0,"ARP returns to playing chords"},
 {T_DONE,0,"Free play"}
};
static const Cue copy_course[]={
 {B_EDIT,0,"EDIT starts on a saw"},
 {T_KEY+6,0,"Store copies the saw branch"},
 {T_KEY,0,"Insert a mixer below the saw"},
 {T_KNOB+EN_ALGO,ADD,"ALGO right to Combine: Add"},
 {T_KEY,0,"Insert keeps the mixer"},
 {T_KEY+7,0,"Recall puts a copy on input B"},
 {T_FINE,7,"Hold SEL. K2 up to +7 cents"},
 {T_NOTE,0,"Hold a note. Hear the slow beat."},
 {T_KEY+8,0,"Left swaps the two inputs"},
 {T_KEY+5,0,"Delete the detuned copy"},
 {T_KEY+11,0,"Undo restores the second saw"},
 {T_DONE,0,"Free edit"}
};
static const Cue ring_course[]={
 {B_EDIT,0,"EDIT starts on a saw"},
 {T_KNOB+EN_K1,1,"K1 right to Wave"},
 {T_KNOB+EN_K2,0,"K2 left to Sine"},
 {T_KEY,0,"Insert a block below the sine"},
 {T_KNOB,MUL,"SELECT left to Multiply"},
 {T_KEY,0,"Insert confirms Multiply"},
 {T_KEY+1,0,"Input adds the second tone"},
 {T_KEY+1,0,"Input confirms Osc"},
 {T_KNOB+EN_K2,7,"K2 up 7 st for a fifth"},
 {T_NOTE,0,"Hear the sum and difference tones"},
 {T_DONE,0,"Free edit"}
};
static const Cue vibrato_course[]={
 {B_EDIT,0,"EDIT starts on Osc Tune"},
 {B_LFO,0,"LFO chooses a moving source"},
 {T_KEY+10,0,"Map opens Tune settings"},
 {T_KNOB+EN_K1,1,"K1 right to Relative: +/-12 ct"},
 {T_KEY+10,0,"Map adds an LFO to Tune"},
 {T_KNOB+EN_K2,40,"K2 up to 4.85 Hz for vibrato"},
 {T_NOTE,0,"Hold a right key. Hear the wobble."},
 {T_REMAP,0,"Hold SEL. Tap Map on LFO Rate"},
 {T_KNOB,2,"SELECT right to Macro 2"},
 {T_KEY+10,0,"Map connects the speed knob"},
 {T_KNOB+EN_K3,20,"K3 up to 20 for a slow start"},
 {T_KNOB+EN_K4,50,"K4 down to 50 for the fast end"},
 {B_HOME,0,"HOME returns to playing"},
 {T_KNOB+EN_K2,85,"Hold a note. Turn K2 up to 85"},
 {T_DONE,0,"Free play"}
};
static const Cue lag_course[]={
 {B_EDIT,0,"EDIT starts on Osc"},
 {T_KNOB+EN_K1,3,"K1 right to Level"},
 {B_LFO,0,"Tap LFO to choose the source"},
 {T_KEY+10,0,"Tap Map on Level"},
 {T_KEY+10,0,"Map attaches the LFO"},
 {T_KEY,0,"Insert below the LFO"},
 {T_KNOB,LAG,"SELECT left to Lag"},
 {T_KEY,0,"Insert confirms the control delay"},
 {T_KNOB+EN_K2,50,"K2 up to 250 ms"},
 {T_KNOB+EN_K1,3,"K1 to Mix. At 100 only Lag plays."},
 {T_NOTE,0,"Play. Hear the pause before sound."},
 {T_KEY+10,0,"Map returns to Osc Level"},
 {T_DONE,0,"Free edit"}
};
static const Cue wait_course[]={
 {B_EDIT,0,"EDIT starts on a saw"},
 {T_KEY,0,"Insert below Osc"},
 {T_KNOB,WAIT,"SELECT left to Wait"},
 {T_KEY,0,"Insert confirms Wait"},
 {T_KNOB+EN_K1,1,"K1 to Sync"},
 {T_KNOB+EN_K2,3,"K2 right to 1/8 at 120 BPM"},
 {T_KNOB+EN_K1,2,"K1 to Repeat"},
 {T_KNOB+EN_K2,2,"K2 up to two extra starts"},
 {T_NOTE,0,"Tap a short note. Hear 3 starts."},
 {T_DONE,0,"Free edit"}
};
static const Cue glide_course[]={
 {B_EDIT,0,"EDIT starts on a saw"},
 {T_KEY,0,"Insert a pitch slide"},
 {T_KNOB,GLIDE,"SELECT left to Glide"},
 {T_KEY,0,"Insert confirms Glide"},
 {T_KNOB+EN_K2,50,"K2 up to 250 ms"},
 {T_NOTE,0,"Play a low right-hand key"},
 {T_NOTE,0,"Now play higher. Hear the slide."},
 {T_DONE,0,"Free edit"}
};
static const Cue patchfx_course[]={
 {B_EDIT,0,"EDIT starts on a saw"},
 {T_KEY,0,"Insert an effect on this voice"},
 {T_KNOB,CHORUS_FX,"SELECT right to Chorus"},
 {T_KEY,0,"Insert confirms Chorus"},
 {T_KNOB+EN_K1,2,"K1 right to Mix"},
 {T_KNOB+EN_K2,70,"K2 up to 70 for a thicker sound"},
 {T_NOTE,0,"Play a chord. Each note has FX."},
 {T_KEY+2,0,"Exchange to try another effect"},
 {T_KNOB,PHASER_FX,"SELECT left to Phaser"},
 {T_KEY+2,0,"Exchange confirms Phaser"},
 {T_DONE,0,"Free edit"}
};
static const Cue fm_course[]={
 {B_EDIT,0,"EDIT starts on a saw"},
 {T_KEY+2,0,"Exchange opens the picker"},
 {T_KNOB,FM,"SELECT right to FM6"},
 {T_KEY+2,0,"Exchange confirms FM6"},
 {T_KNOB+EN_K2,75,"K2 up to Index 75. Hear the bite."},
 {T_KNOB+EN_K1,1,"K1 right to Ratio"},
 {T_KNOB+EN_K2,55,"K2 up to Ratio 55"},
 {B_HOME,0,"HOME for the FM algorithm"},
 {T_KNOB+EN_ALGO,7,"ALGO up to 8. Play as you turn."},
 {T_DONE,0,"Free play"}
};
static const Cue midi_course[]={
 {B_SEQ,0,"SEQ opens patterns"},
 {B_SEL,0,"SEL opens MIDI. Clock I/O muted."},
 {T_KNOB+EN_K1,1,"K1 right to USB input"},
 {T_KNOB+EN_K2,1,"K2 right to channel 1"},
 {T_KNOB+EN_K3,2,"K3 right to USB clock in"},
 {T_KNOB+EN_K4,1,"K4 to USB out sets Internal"},
 {T_KNOB+EN_K4,0,"K4 left to turn clock out off"},
 {B_SEL,0,"SEL returns to the pattern"},
 {T_DONE,0,"Free play"}
};
static const Cue transfer_course[]={
 {B_EDIT,0,"EDIT selects the bright octave"},
 {T_NOTE,0,"Play it above the filtered saw"},
 {T_KEY+3,0,"Mark the high oscillator"},
 {T_KNOB,ADD,"SELECT left to Add above Filter"},
 {T_KNOB+EN_ALGO,0,"ALGO left to the first gap"},
 {T_KEY+4,0,"Move the octave into the filter"},
 {T_NOTE,0,"Both sounds now pass the filter"},
 {T_KEY+11,0,"Undo to hear the difference"},
 {T_DONE,0,"Free edit"}
};
static const Cue velocity_course[]={
 {B_EDIT,0,"EDIT starts on Filter Cutoff"},
 {B_LFO,0,"LFO sets up a driver to exchange"},
 {T_KEY+10,0,"Tap Map on Cutoff"},
 {T_KEY+10,0,"Map opens the driver"},
 {T_KEY+2,0,"Exchange replaces the LFO"},
 {T_KNOB,MIDI,"SELECT right to MIDI"},
 {T_KEY+2,0,"Exchange confirms Velocity"},
 {T_KEY+10,0,"Tap Map to return to Cutoff"},
 {T_KNOB+EN_K3,20,"K3 to 20 for soft notes"},
 {T_KNOB+EN_K4,85,"K4 to 85 for hard notes"},
 {T_NOTE,0,"Play softly, then strike harder"},
 {T_DONE,0,"Free edit"}
};
static const Cue shared_course[]={
 {B_EDIT,0,"EDIT starts on L2 Filter Cutoff"},
 {T_KEY+10,0,"Map opens the sources"},
 {T_KNOB,MAP_LAYER_ABOVE,"SELECT left to Layer Above"},
 {T_KEY+10,0,"Map connects the muted L1 ADSR"},
 {T_KNOB+EN_K2,60,"K2 up to 360 ms Attack"},
 {T_KNOB+EN_K1,2,"K1 right to Sustain"},
 {T_KNOB+EN_K2,35,"K2 down to Sustain 35"},
 {T_SWITCH,2,"Hold SEL. SELECT right to L2"},
 {T_KNOB,OSC,"SELECT left to Osc"},
 {T_KNOB+EN_K1,3,"K1 right to Level"},
 {T_KEY+10,0,"Map a second property"},
 {T_KNOB,MAP_LAYER_ABOVE,"SELECT left to Layer Above"},
 {T_KEY+10,0,"Map shares L1 with Level"},
 {T_NOTE,0,"Hold a note. Both rise together."},
 {T_DONE,0,"Free edit"}
};
static const Cue dynamics_course[]={
 {B_EDIT,0,"EDIT selects a saw"},
 {T_KEY,0,"Insert a tone effect"},
 {T_KNOB,SATURATE,"SELECT right to Saturate"},
 {T_KEY,0,"Insert confirms Saturate"},
 {T_KNOB+EN_K2,75,"Play. K2 up to Drive 75"},
 {T_KEY,0,"Insert below Saturate"},
 {T_KNOB,COMPRESS_FX,"SELECT right to Comp"},
 {T_KEY,0,"Insert confirms Comp"},
 {T_KNOB+EN_K2,18,"K2 down to Threshold 18"},
 {T_KNOB+EN_K1,2,"K1 to Mix"},
 {T_KNOB+EN_K2,0,"K2 to zero. Hear it bypassed."},
 {T_KNOB+EN_K2,75,"Play. K2 up to Mix 75"},
 {T_DONE,0,"Free edit"}
};
static const Cue change_course[]={
 {B_PLAY,0,"PLAY the practice riff"},
 {B_FX,0,"FX shows a shared Long Delay"},
 {T_KNOB+EN_K1,65,"K1 up to Mix 65. Hear the echoes."},
 {B_HOME,0,"HOME leaves the loop running"},
 {T_KNOB+EN_PRESET,1,"Turn PRESET for another sound"},
 {B_FX,0,"FX shows the same delay settings"},
 {B_PLAY,0,"PLAY stops the notes. Echoes fade."},
 {T_DONE,0,"Free FX"}
};
