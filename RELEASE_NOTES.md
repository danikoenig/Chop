Free slicer sampler plug-in for macOS (Apple Silicon), VST3, Audio Unit and CLAP. By Dani Koenig.

### New in v1.2.1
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
