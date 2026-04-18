# LeapPad SoundFont Instrument

A JUCE-based AU instrument and standalone app for macOS that plays embedded LeapPad-era SoundFonts through Apple's `AUSampler`.

## Included SoundFonts

- `LeapPad_Mainstream___Imagination_Desk.sf2`
- `Leap-Font__complete_set_.sf2`
- `Learning_Screen.sf2`
- `My_First_LeapPad.sf2`

The plugin also supports loading external `.sf2` files from the UI.

## Features

- AU instrument and standalone targets built with JUCE
- Embedded SoundFont selector with parsed preset lists per library
- Preset loading through Apple `AUSampler`
- On-screen preview keyboard
- Minimum incoming velocity clamp for weak host MIDI input
- Optional maximum note length filter
- Debug logging for sampler and MIDI diagnostics

## Build

1. Set `JUCE_DIR` in `CMakeLists.txt` to your JUCE checkout.
2. Configure with CMake:

```bash
cmake -S . -B build
```

3. Build:

```bash
cmake --build build -j 4
```

The AU build artifact is generated under:

`build/LeapPadSoundFontInstrument_artefacts/AU/`

The standalone app is generated under:

`build/LeapPadSoundFontInstrument_artefacts/Standalone/`

## Runtime Notes

- Embedded SoundFonts are extracted to `~/Library/LeapPadSoundFontInstrument/`
- Debug logging is written to `~/Library/LeapPadSoundFontInstrument/debug.log`
- `Max Note Length` set to `0 ms` disables the note-length limiter
