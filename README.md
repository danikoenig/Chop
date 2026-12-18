# CHOP

Free slicer sampler plug-in by Dani Koenig. macOS (Apple Silicon), VST3, Audio Unit, CLAP and Standalone.

CHOP cuts a drum loop into slices (by transients or on a grid, always on zero crossings) and puts them on 16 pads. Zoom in and set, move and lock markers by hand like in ReCycle.
Each pad has its own mixer channel with a DJ filter, pitch, delay and room sends and MPC-style mute groups. Volume grooves and your own mixer snapshots, also on MIDI notes, and LINK for both banks.
A transient designer, a clipper and the output finish the sound. DRAG SLICE and DRAG MIDI bring the result into your DAW.

**Download:** [Releases](https://github.com/danikoenig/chop/releases) – `Chop-Installer.pkg` (signed and notarized).
Manuals: `Chop-Manual-EN.pdf`, `Chop-Manual-DE.pdf`. See `INSTALL.txt` for details.

## Build

```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --target Chop_VST3 Chop_AU Chop_CLAP Chop_Standalone
```

JUCE 8.0.4 and clap-juce-extensions are fetched automatically.
