# John Pork Call (VST3)

Two modes, switched with the **Call** dropdown:

- **Answer**: phone-speaker filter (400 Hz to 3.4 kHz), tanh grit, compression.
- **Decline**: muffled (300 Hz to 900 Hz), bit/sample-rate crushed, quieter.

**Grit** controls the distortion amount.

## Build (Windows)

1. Install Visual Studio 2022 (Desktop development with C++) and CMake.
2. Open a terminal in this folder and download JUCE:
   `git clone https://github.com/juce-framework/JUCE.git`
3. Build:
   `cmake -B build`
   `cmake --build build --config Release`
4. The VST3 is copied to `C:\Program Files\Common Files\VST3` automatically
   (run the terminal as Administrator, or copy it from
   `build\JohnPorkCall_artefacts\Release\VST3\` yourself).
5. In FL Studio: Options > Manage plugins > Find plugins. Add "John Pork Call"
   from the mixer slot dropdown (or Add > More plugins).

## Build (Mac)

Same steps with Xcode command line tools. The VST3 is copied to
`~/Library/Audio/Plug-Ins/VST3`.

## Notes

- Insert it on a mixer track with a voice or sample on it.
- Automate the Call parameter in FL to flip between answer and decline.
- Not tested in a build here, so expect to fix small compile errors if your JUCE version differs.
