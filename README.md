# Aurora Sustain Choir

**Today’s Instrument: Aurora Sustain Choir**  
A live-sounding polyphonic pad synthesizer that responds dynamically to channel aftertouch for filter expression and the sustain pedal for indefinite note holds, with a dark cinematic aesthetic.

## Features
- Polyphonic (16 voices) with dual oscillators (sine + square) and detune for ensemble feel
- Lowpass filter modulated by aftertouch
- Full ADSR envelope
- Channel aftertouch support
- Sustain pedal (CC64) support via JUCE Synthesiser
- Parameter smoothing
- Safety limiter
- State save/load via APVTS
- Dark cinematic UI

## Build Notes
Requires CMake 3.22+ and a C++20 compiler.

```bash
mkdir build
cd build
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build . --config Release
```

Outputs:
- VST3: `AuroraSustainChoir_artefacts/Release/VST3/Aurora Sustain Choir.vst3`
- Standalone: `AuroraSustainChoir_artefacts/Release/Standalone/Aurora Sustain Choir.app` (macOS) or `.exe` (Windows)

JUCE is fetched automatically via FetchContent (pinned to 8.0.8).

## GitHub Actions
The included workflow builds Release VST3 + Standalone on macOS and Windows, packages them as zips, and creates a GitHub Release with the artefacts attached on push to `main` or manual dispatch.
