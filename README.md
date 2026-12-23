# FlorDeFuego

**Experimental dual-source harmonizer VST3 for FL Studio**  
Interface credit: **Creado por Alejandro Feijoó**

## Concept

FlorDeFuego treats a vocal and an instrument as two ingredients in one sound:
- **Live input:** audio arriving at the plugin from the FL Studio mixer channel.
- **Voice layer:** load a WAV/AIFF/FLAC file and blend it into the signal.
- **Instrument / texture layer:** load a second file and blend it at the same time.
- **Two pitch-shifted harmony layers:** adjustable in semitones, with a phase-drift control for unstable, organic movement.

The two loaded files loop while the plugin is running. This first version is an experimental creative effect, not a transparent studio-grade pitch corrector.

## Build on GitHub

1. Create a new GitHub repository and upload the contents of this folder.
2. Open **Actions** and run **Build FlorDeFuego VST3** (or push a commit).
3. Download the `FlorDeFuego-Windows-VST3` artifact from the completed workflow.
4. Copy `FlorDeFuego.vst3` into your VST3 folder, normally:
   `C:\Program Files\Common Files\VST3`
5. In FL Studio, open **Plugin Manager**, scan for plugins, then load **FlorDeFuego** as an effect.

## Build locally

Requires CMake 3.22+, a C++17 compiler and an internet connection on first configure.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --target FlorDeFuego_VST3
```

## Routing in FL Studio

- Put FlorDeFuego on a mixer insert.
- Route the vocal recording and guitar audio to that insert (or load them into the two internal sample slots).
- Use **LOAD VOICE** and **LOAD GUITAR / TEXTURE** to load two audio files.
- Raise Voice Layer and Texture Layer to blend both files with the live input.
- Adjust Voice I / II to create intervals; Harmony controls their level.

## Important notes

- Plugin identifier/name is **FlorDeFuego**; the accent in the creator credit is only displayed in the interface.
- JUCE is fetched from its official repository at version 8.0.6. Review JUCE's current licensing terms before distributing binaries or publishing a closed-source commercial product. This project is source code; no compiled VST3 binary is included.
- The first release is a prototype. The pitch engine is intentionally experimental and may produce grainy/phasey artifacts; it is not yet a polished polyphonic harmonizer.
