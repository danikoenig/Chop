Free slicer sampler plug-in for macOS (Apple Silicon), VST3, Audio Unit and CLAP. By Dani Koenig.

### New in v1.9.0
- **KEYBOARD RANGE** in the menu (three lines, top right): puts pad 1 on C0, C1, C2, C3 or C4, so small keyboards reach the pads without octave buttons. Snapshots move along, DRAG MIDI too
- **Learn**: press the lowest key of your keyboard and it lands there
- **Start new instances on** remembers your choice for KEEPER, CHOP, CHOPPER and Repetitor. C1 stays the standard, older projects play as before

### New in v1.8.2
- Fix: **GATE** now also works when you click a pad: the slice plays while you hold the mouse and stops when you let go. BOUNCE works with the mouse too

### New in v1.8.1
- **MONO** next to SHIFT: every new slice fades out all others, like a REX player in mono

### New in v1.8.0
- **REV** per channel: plays the slice of a pad backwards
- **FADE** per channel: SOFT, MED or LONG for softer slices
- **SPLIT 2 / SPLIT 4**: cuts the slice of the selected pad into equal parts

### New in v1.7.0
- **LOOPS**: folder browser on the left with preview. Click to listen, double-click to load, A / B between the last two loops. While the DAW plays, a click swaps the loop in place
- Length and tempo of a loop are detected when you load it, also from the file name
- **OFFSET** per channel: plays a pad 1 to 3 sixteenths later, live on MIDI and in DRAG MIDI and DRAG AUDIO
- **SHIFT**: DRAG MIDI and DRAG AUDIO start the loop up to 15 sixteenths earlier or later
- **ALL** in DELAY and ROOM: sends every slice to the effect at once, on top of the sends in the strips
- The room is louder and starts on STUDIO with RETURN -12 dB. Older projects: the room sounds about 9 dB louder, turn RETURN down if needed

### v1.6.0
- **PITCH** per channel, so every slice can be tuned on its own: +-12 semitones, very fine around the middle (hundredths of a semitone). Varispeed like an old hardware sampler: higher is shorter, lower is longer. Works live and on MIDI, is part of RESET, LINK and your own snapshots
- **BOUNCE** (under GATE): like the alternating loop of the Akai S950. When a slice is shorter than the held MIDI note, it keeps playing backwards from its end, then forwards again, until you let go
- The mixer got a PITCH row, the faders are a bit shorter

### v1.5.0
- **GATE** (next to VEL, on by default): a slice plays only as long as its MIDI note, like REX files. Take the DRAG MIDI clip, keep the groove and move notes to other pads for variations without slices overlapping. Off: every slice plays to its end as before

### v1.4.0
- Fix: clicking a marker's number tab grabs the marker (drag, drag out to delete, right-click menu with Delete) instead of adding a new marker next to it
- No new marker closer than 10 ms to an existing one
- Duplicate locks are merged, LOCKED in the display counts only visible markers

### v1.3.1
- **Marker 1 is free in TRANSIENT**: move or delete it, the next marker becomes 1. Everything before it does not play, DRAG MIDI keeps the timing. In GRID it stays at the start
- **Faster marker editing**: click the marker strip at the top to add a marker, drag a marker out of the display to delete it, Cmd-click to lock or unlock
- **Lock all markers** in the right-click menu: SENSITIVITY up, lock all, drag out the wrong ones, SENSITIVITY down
- Deleting or moving a marker no longer lets another one move up in its place
- Preview plays only while you hold the mouse; setting, moving or deleting markers plays nothing

### v1.3.0
- **ZOOM** in the display: mouse wheel or pinch zooms in at the mouse, down to single samples. Shift + wheel scrolls, the bar at the bottom shows the whole loop
- **LOCK** like in ReCycle: every marker you add or move in TRANSIENT gets a lock and stays when you turn SENSITIVITY. Right-click a marker to lock, unlock, delete or zoom to its slice
- Deleted markers stay deleted, also when you turn SENSITIVITY
- **16 active slices with priority**: locked markers always play, the strongest hits fill up the rest. Markers over 16 show grey and do not play
- SENSITIVITY all the way left: only your locked markers stay
- **Alt (Option)** places or moves a marker without snapping to a zero crossing
- Right-click a free spot: Show whole loop, Unlock all markers, Reset markers

### v1.2.1
- **SENSITIVITY** now also works on loops with evenly loud hits (shaker, hats): low values give few slices (from 4), from the middle up to 16. With equal hits the ones on the beat win
- **×** in the display removes the sample, the slot is empty again
- **Init** in the settings menu: empty slot, all settings back to start
- **BARS** is set on load to fit the host tempo

### v1.2.0
- **SNAPSHOTS**: pop-up in the mixer with 6 volume grooves (STRAIGHT, DOWNBEAT, OFFBEAT, SHUFFLE, LAID BACK, GHOST). Each fader is set by where its slice sits in the beat, so accents give a swing feel without moving the timing
- Save your own snapshots: faders, gain, color, sends, mute groups, delay and room. Stored on your Mac, available in every project. Undo and delete in the same menu
- Snapshots on **MIDI notes from C3**: switch grooves live, DRAG TAKE records it
- **DEPTH**: how strong the volume pattern is, relative, so your own fader moves stay
- **LINK**: couples channel 1 with 9, 2 with 10 and so on, every control on both banks
- Faders light up when their pad plays, like a running light, so you see which fader belongs to which hit

### v1.1.0
- **DRAG AUDIO**: renders the loop through mixer, sends, transient, delay, room and clipper and lets you drag it as WAV into an audio track. Delay and room tails are folded into the loop start so it loops seamlessly (switch it off in the settings menu)
- **DRAG TAKE**: CHOP always records its own output. Play the loop, ride the faders, throw delays, then drag the last bars (BARS setting) as WAV, cut exactly on the bar lines of your DAW
- **VEL**: velocity sensitivity for all pads, 0 % = every hit equally loud, 100 % = full velocity
- **MIX** in the clipper for parallel clipping

### v1.0.0 – first release
- Load a loop (WAV, AIFF, FLAC) by drag and drop or click; CHOP keeps its own copy for the project
- Slicing: TRANSIENT with SENSITIVITY (max. 16 slices) or GRID 4 / 8 / 16 with SNAP to the hits; every cut on a zero crossing with short fades
- Loop length in bars (1, 2, 4, 8) gives the original tempo; slices play like REX files, no time-stretch
- Markers: drag to move, double-click to add or delete; drag slices onto pads
- 16 pads from C1, MIDI and mouse, light up when they play
- DRAG SLICE (WAV) and DRAG MIDI into the DAW
- Mixer with 8 channel strips and A / B bank: COLOR (DJ filter), delay and room sends, gain, fader, mute groups, SEL; RESET with UNDO RESET
- Transient designer (attack, sustain), tempo-synced delay with presets and ping-pong, short drum room with presets, soft / hard clipper, output with meter
- Everything automatable, also the hidden channels
- Themes: Init, Light Gray, Dark, Colorblind
- Signed and notarized installer and uninstaller
