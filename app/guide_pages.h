/* Flash-resident lessons. Each pair of lines is one numbered step. */
typedef struct {
 uint8_t chapter;
 int8_t key;
 const char *title,*lines[6];
} Lesson;
static const char *const chapters[]={"PLAY","EDIT","BRANCHES","MAPPING","LAYERS","SOUND","TIMING","EFFECTS","SEQUENCE","MIDI","TOOLS"};
enum {
 G_Start,
 G_Play,
 G_Perform,
 G_Arp,
 G_Save,
 G_Edit,
 G_Navigate,
 G_Property,
 G_Insert,
 G_Picker,
 G_Add,
 G_Seam,
 G_Swap,
 G_Mark,
 G_Move,
 G_Delete,
 G_Store,
 G_Recall,
 G_Left,
 G_Right,
 G_Undo,
 G_Map,
 G_Range,
 G_Relative,
 G_Envelope,
 G_Driver,
 G_Nested,
 G_Unmap,
 G_Layers,
 G_Above,
 G_Order,
 G_Osc,
 G_Tune,
 G_Fm,
 G_Adsr,
 G_Filter,
 G_Lfo,
 G_Control,
 G_Multiply,
 G_Wait,
 G_Lag,
 G_Glide,
 G_Sync,
 G_Fx,
 G_PatchFx,
 G_Tone,
 G_Motion,
 G_Space,
 G_FxLimit,
 G_Seq,
 G_Step,
 G_Real,
 G_Loop,
 G_Midi,
 G_Clock,
 G_Send,
 G_Usb,
 G_Stats,
 G_Memory,
 G_Scope,
 G_COUNT
};
static const Lesson lessons[G_COUNT]={
 [G_Start]={0,-1,"Find your way",{
  "Turn SELECT to read the next tip.","ALGO jumps between chapters.",
  "Tap SEL for a list of lessons.","Turn SELECT, then tap SEL to read.",
  "Try an edit key or a panel button.","GLO closes help. Hold it to return."}},
 [G_Play]={0,-1,"Play a sound",{
  "Turn PRESET to choose a patch.","Save edits before you switch.",
  "Play a chord. Try OCT- and OCT+.","SEL + GLO switches mono and poly.",
  "Hold a note and turn K1 to K4.","Hear what the patch maps to them."}},
 [G_Perform]={0,-1,"Play the macros",{
  "On HOME tap SEL for all 8 macros.","SELECT switches banks.",
  "Turn K1 to K4. ALGO visits targets.","EDIT jumps to the shown property.",
  "An amber arrow means reversed.","Tap SEL to return to the grid."}},
 [G_Arp]={0,-1,"Repeat a chord",{
  "On HOME press ARP. Hold a chord.","Release the keys to stop the notes.",
  "Turn K3 to try patterns like Up,","Bounce, Outside In or Random.",
  "SEQ then K1 sets the tempo.","Press ARP again to turn it off."}},
 [G_Save]={0,-1,"Keep your edits",{
  "On HOME or in EDIT press SAVE.","This writes the current patch slot.",
  "On SEQ, MIDI or FX, SAVE keeps","patterns and settings only.",
  "Back up sounds over USB before","replacing a favorite patch."}},
 [G_Edit]={1,-1,"Read the grid",{
  "Press EDIT. Follow sound downward.","Touching cards pass signal along.",
  "Inputs sit above their parent.","A wide card joins several inputs.",
  "Left 12 keys edit. Play the rest.","HOME restores the full keyboard."}},
 [G_Navigate]={1,-1,"Follow a branch",{
  "Turn SELECT to walk the branches.","The outline follows your selection.",
  "REC goes up to an input.","PLAY goes down to its parent.",
  "ARP and SEQ visit nearby inputs.","Hold EDIT to see the key layout."}},
 [G_Property]={1,-1,"Change a setting",{
  "Choose a card with SELECT.","Turn K1 to move along its tabs.",
  "Hold a right key and turn K2.","Listen as its value changes.",
  "A mint dot means a stack drives it.","K3 and K4 set the mapped range."}},
 [G_Insert]={1,0,"Insert a filter",{
  "Select an Osc or FM6 in EDIT.","Tap Insert, the far left key.",
  "Turn SELECT to Filter. Play a note.","Tap Insert again to keep it.",
  "K1 selects Cutoff. Set K2 to 24.","Hear the high notes soften."}},
 [G_Picker]={1,-1,"Browse blocks",{
  "Press Insert, Input or Exchange.","The grid previews each choice.",
  "ALGO jumps to Create, Modify or","Combine. K1 changes groups.",
  "SELECT picks a block. Repeat the","first key to keep it. EDIT cancels."}},
 [G_Add]={1,1,"Mix two sounds",{
  "Select a source. Tap Insert.","Choose Add. Tap Insert again.",
  "On Add, tap Input. Pick Osc.","Tap Input again. Play both sounds.",
  "SELECT to Add. K1 picks B.","Hold a note. Lower B to 40 on K2."}},
 [G_Seam]={1,1,"Choose a join",{
  "Select Add. Turn ALGO slowly.","The small outline marks the join.",
  "At a gap, Input adds a sibling.","Under a card it wraps that branch.",
  "Try Filter under one Osc.","The other inputs stay bright."}},
 [G_Swap]={1,2,"Replace a block",{
  "Select a source. Tap Exchange.","Try Osc in place of FM6.",
  "Play the right keys to compare.","Only compatible blocks appear.",
  "Exchange confirms. EDIT cancels.","Check the new block's settings."}},
 [G_Mark]={2,3,"Move a branch",{
  "Select a card. Tap Mark.","Its inputs travel with it.",
  "Find a new parent with SELECT.","Turn ALGO to an empty gap.",
  "Tap Move to reconnect the branch.","It cannot feed itself."}},
 [G_Move]={2,4,"Choose a destination",{
  "Mark a branch first. Find Add","or another parent with free space.",
  "Turn ALGO to the gap you want.","An occupied join is for Insert.",
  "Press Move, then play a note.","Undo restores the old connection."}},
 [G_Delete]={2,5,"Remove a block",{
  "Select a filter and tap Delete.","Its input reconnects below.",
  "Delete a source to remove it.","Move extra inputs away first.",
  "Keep one block at the output.","Undo reverses the last edit."}},
 [G_Store]={2,6,"Copy a branch",{
  "Select the lowest card to copy.","Store takes it and all its inputs.",
  "Select a new parent with room.","Use ALGO to choose a gap.",
  "Recall adds an independent copy.","SAVE keeps the stored branch."}},
 [G_Recall]={2,7,"Reuse a sound",{
  "Tap Store at a branch root.","Choose Add on another branch.",
  "Find a gap with ALGO. Tap Recall.","The copy uses free patch blocks.",
  "Change the copy's pitch with K2.","Listen for beating between them."}},
 [G_Left]={2,8,"Change input order",{
  "Select an input above Add.","Tap Left to shift it one place.",
  "Right moves it back. Its level","and mappings follow it.",
  "At a layer root these keys move","whole layers. Check Above taps."}},
 [G_Right]={2,9,"Shift to the right",{
  "Select a branch with a neighbor.","Tap Right to swap positions.",
  "The parent keeps both branches.","Left moves it back.",
  "To change parents use Mark,","then select a gap and press Move."}},
 [G_Undo]={2,11,"Undo and redo",{
  "After changing a connection,","tap Undo to bring it back.",
  "Tap Undo again to redo the edit.","There is one routing undo slot.",
  "Undo covers Map assignments too.","It cannot recover a saved patch."}},
 [G_Map]={3,10,"Map a knob",{
  "In EDIT find Filter. Pick Cutoff","with K1 and press Map.",
  "Turn SELECT to Macro 1.","Press Map again to confirm.",
  "HOME, then SEL. Choose M1 to M4.","Hold a note. Try K1 from 30 to 85."}},
 [G_Range]={3,10,"Set the range",{
  "On the mapped property turn K3","for From and K4 for To.",
  "Try 15 to 80. Swap the ends to","make a knob close the filter.",
  "Hold Map. K1 picks Absolute or","Relative. Tap Map to apply."}},
 [G_Relative]={3,10,"Keep the base value",{
  "Absolute uses From and To as","the actual limits of the sweep.",
  "Relative adds offsets to K2.","Try -10 to +10 on Cutoff.",
  "Amber marks your base value.","Mint follows the playing voice."}},
 [G_Envelope]={3,10,"Sweep the filter",{
  "Select unmapped Cutoff. Tap ENV.","Map, Driver stack, Map again.",
  "Leave ADSR empty. Set Attack to","203 ms and Sustain to 20.",
  "Map returns to Cutoff. Try K3 at","10 and K4 at 90. Play again."}},
 [G_Driver]={3,10,"Edit a driver",{
  "Tap Map on a driven property.","Its stack opens in the grid.",
  "Edit the blocks as usual. Tap Map","on a free field to return.",
  "SEL + PLAY goes up one level.","Hold Map to change the source."}},
 [G_Nested]={3,10,"Modulate a driver",{
  "Inside an LFO choose Rate.","Hold Map to add another source.",
  "Choose Macro 2 and confirm.","K3 and K4 limit the speed.",
  "SEL + PLAY returns to the owner.","Go HOME and try Macro 2."}},
 [G_Unmap]={3,10,"Remove a mapping",{
  "Hold Map on the owner property.","Turn SELECT to Unmapped.",
  "Tap Map to apply. EDIT cancels.","Removing it frees driver blocks.",
  "Inside a driver SEL + Delete","detaches it. Undo brings it back."}},
 [G_Layers]={4,-1,"Add a layer",{
  "In EDIT hold SEL and press SEQ.","The new layer starts with Osc.",
  "Hold SEL and turn SELECT to","switch between L1, L2 and MIX.",
  "In MIX use K1 to pick L2.","Try K2 at 40 to soften L2."}},
 [G_Above]={4,10,"Share a signal",{
  "In L1 use LFO. In MIX mute L1.","Its signal still reaches L2.",
  "In L2 choose Osc Level. Hold Map.","Go left from Driver stack.",
  "Pick Layer Above. Map opens L1.","Change Rate and hear L2 pulse."}},
 [G_Order]={4,5,"Manage layers",{
  "Four layers share 16 blocks.","Above reads an earlier layer.",
  "Use Offset to reach farther up.","Reordering can change the source.",
  "SEL + Delete removes a layer.","Undo restores it. Keep one layer."}},
 [G_Osc]={5,-1,"Shape an oscillator",{
  "Select Osc. K1 chooses Wave.","K2 selects saw, pulse or triangle.",
  "Try pulse and turn Width slowly.","Map an LFO for a moving tone.",
  "Reduce Level when stacking voices.","Use Tune to spread the pitches."}},
 [G_Tune]={5,10,"Detune two saws",{
  "Mix two saws with Add. Pick Tune","on one. K2 moves in semitones.",
  "Hold SEL and turn K2 for cents.","Try +7 cents on the second saw.",
  "In Map, K2 chooses continuous,","semitone or octave movement."}},
 [G_Fm]={5,-1,"Explore FM6",{
  "On HOME turn ALGO to change how","the six operators connect.",
  "In EDIT choose Index. Raise it","to bring out more harmonics.",
  "Try Ratio, Feedback and Decay.","Lower Index for a softer attack."}},
 [G_Adsr]={5,-1,"Shape a note",{
  "Insert ADSR below a sound.","Attack fades in. Decay falls",
  "to Sustain while you hold a key.","Release fades out after key up.",
  "An empty ADSR in a driver creates","an envelope for that property."}},
 [G_Filter]={5,-1,"Find a filter tone",{
  "Insert Filter below a bright saw.","Try low pass at Cutoff 24.",
  "Set Resonance to 45. Sweep","Cutoff to hear the peak move.",
  "Try band or high pass. For motion","map an empty ADSR to Cutoff."}},
 [G_Lfo]={5,10,"Make a pulse",{
  "On a free Osc Level tap LFO.","Map, Driver stack, Map again.",
  "Rate sets speed. Depth controls","how far it moves around Offset.",
  "Try a square Wave for a hard gate.","Use sine for a smooth pulse."}},
 [G_Control]={5,-1,"Velocity and CC",{
  "Choose MIDI in a driver stack.","Source selects velocity, pressure",
  "or a controller. For CC choose","its number with the CC property.",
  "Depth scales it. Offset adds a base.","Macro uses a knob lane instead."}},
 [G_Multiply]={5,1,"Multiply two tones",{
  "Insert Multiply below an Osc.","Use Input to add another Osc.",
  "Try two sines, one up 7 st.","Listen for sum and difference tones.",
  "For tremolo, replace one source","with LFO. Gain scales a branch."}},
 [G_Wait]={6,0,"Stagger the notes",{
  "Mix two sources with Add.","Insert Wait under only one.",
  "Set Sync to Free. Try 250 ms.","Hear the second sound arrive later.",
  "Repeat retriggers up to four times.","Decay softens each repeat."}},
 [G_Lag]={6,0,"Delay a control",{
  "In a driver insert Lag below LFO","or Above. Raise Mix to hear it.",
  "Adjust Time. Feed sends some of","the delayed control back in.",
  "Above taps can share a history.","Use Delay for audio echoes."}},
 [G_Glide]={6,0,"Slide between notes",{
  "Insert Glide under an Osc.","Play two different notes in turn.",
  "Set Amount to 100 and Time to","250 ms. Try an octave jump.",
  "Place it below Add to slide all","the oscillators above it."}},
 [G_Sync]={6,-1,"Lock to the beat",{
  "Wait, Lag and Glide have Sync.","Free uses Time in milliseconds.",
  "Pick a beat division instead.","Try a dotted eighth on Wait.",
  "On SEQ turn K1 to change tempo.","MIDI clock can set it too."}},
 [G_Fx]={7,-1,"Build master FX",{
  "From HOME tap FX. SELECT picks a","stage. ENV adds one. LFO removes.",
  "K2 changes type. K1 blends it in.","Try Delay. K3 changes its time.",
  "K4 moves the stage. SAVE on FX","keeps it across patch changes."}},
 [G_PatchFx]={7,0,"Treat one branch",{
  "In EDIT select just one source.","Insert, ALGO Modify, K1 group.",
  "Choose Chorus with SELECT.","Press Insert again. Turn up Mix.",
  "Here each note has its own effect.","FX on HOME treats the full mix."}},
 [G_Tone]={7,-1,"Set dynamics",{
  "Gain raises or lowers a branch.","Try it before Saturate.",
  "Drive adds grit. Match the output","to compare at similar volume.",
  "Comp tames peaks. Lower Thresh","and raise Ratio for more control."}},
 [G_Motion]={7,-1,"Add movement",{
  "Tremolo pulses the volume.","Phaser sweeps through the tone.",
  "Chorus thickens a single voice.","Flanger makes a sharper sweep.",
  "Start with slow Rate, then raise","Depth. Mix blends the effect in."}},
 [G_Space]={7,-1,"Add space",{
  "Delay repeats audio. Raise Time","to spread the repeats apart.",
  "Feedback adds more echoes.","Reverb builds a wash with Decay.",
  "Damping softens the high end.","Mix at zero gives the dry signal."}},
 [G_FxLimit]={7,-1,"Why FX says OFF",{
  "Master has four stages and two","buffers for time effects.",
  "Amber OFF means audio passes dry.","The stage keeps its settings.",
  "Free a buffer by muting Mix on","an active stage or deleting it."}},
 [G_Seq]={8,-1,"Make a loop",{
  "From HOME press SEQ. K1 is tempo.","K2 selects one of 16 patterns.",
  "Pick an empty one. K3 selects","Step or Real for the next take.",
  "PLAY starts or stops. SAVE here","stores all patterns and tempo."}},
 [G_Step]={8,-1,"Enter notes and rests",{
  "Choose Step. REC replaces the","pattern. Play one key per step.",
  "ENV adds a rest. LFO undoes","the last step. Try two rests.",
  "PLAY loops it. REC ends entry.","Each row is a beat, up to 16 steps."}},
 [G_Real]={8,-1,"Record your timing",{
  "Choose Real. K4 sets length.","16 sixteenths make one bar.",
  "Press REC. Play to start or tap","ENV for silence at the start.",
  "Play chords, leave gaps. Up to 32","notes loop with your timing."}},
 [G_Loop]={8,-1,"Edit while it plays",{
  "Start a pattern with PLAY.","Press EDIT to shape the sound.",
  "HOME restores the keys. PRESET","changes sounds over the loop.",
  "Master FX continue between sounds.","On HOME press PLAY to stop."}},
 [G_Midi]={9,-1,"Connect a keyboard",{
  "Press SEQ then SEL. K1 chooses","USB, BLE, TRS, All or Off.",
  "K2 chooses channel. Try Omni","if you cannot hear anything.",
  "SEL returns to SEQ. REC accepts","incoming notes on enabled inputs."}},
 [G_Clock]={9,-1,"Follow MIDI clock",{
  "On SEQ tap SEL. Turn K3 to pick","Auto or the incoming clock port.",
  "Start playback on the other unit.","Each beat takes 24 pulses.",
  "K3 Internal ignores incoming clock.","To record, arm REC before Start."}},
 [G_Send]={9,-1,"Send MIDI clock",{
  "On SEQ tap SEL. K4 selects USB,","BLE or both and sets Internal.",
  "Return to SEQ. Turn K1 for tempo.","PLAY sends Start and clock.",
  "An empty pattern sends clock too.","PLAY again sends Stop."}},
 [G_Usb]={9,-1,"Back up patches",{
  "Connect USB. Open Patch Manager","on the Sound-1 site. Connect MIDI.",
  "Read the bank. Export a backup","before replacing any slots.",
  "Live edits and saved slots differ.","Keep a copy of both."}},
 [G_Stats]={10,-1,"Check voice load",{
  "Tap GLO. VOICES counts sounding","notes. CAP adapts to DSP load.",
  "AVG/VOICE estimates the cost.","Watch SHEDS and LATE as you play.",
  "Try fewer stacked effects if they","rise. Tap GLO again to close."}},
 [G_Memory]={10,-1,"Check patch space",{
  "Tap GLO. Each patch has 16 blocks","including drivers and layers.",
  "Patch time FX use two slots.","Lag has four. Master has two lines.",
  "Delete unused branches to make","room. Undo restores the last edit."}},
 [G_Scope]={10,-1,"Watch the signal",{
  "In EDIT tap FX to cycle through","meters, scope and off.",
  "Select a card and play a note.","Its meter shows signal strength.",
  "Watch the scope on a slow LFO.","Mint follows mapped properties."}},
};
