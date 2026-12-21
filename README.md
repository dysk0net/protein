# protein

Windows x64 VST3 experiment by **dyskonnekt**.

**Important:** This is an original eight-voice synthesis scaffold, **not** a firmware-running Waldorf Protein emulator. Embedded-device UF2 firmware cannot simply run as a Windows VST3. SysEx banks need format mapping before they can control the audio engine.

Includes a JUCE/CMake Windows VST3 build, an experimental dual-oscillator synth, light/dark GUI inspired by the supplied reference, and read-only asset inspection. The firmware and third-party preset banks are intentionally not distributed in this public repository.

See the source and `tools/inspect_assets.py`. Waldorf Music is not affiliated with this project.
