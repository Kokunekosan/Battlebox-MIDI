# Changelog

## Unreleased

- Add a macOS Audio Unit build target and remove duplicate test-build macro definitions, based on [mfisher31's Audio Unit branch](https://github.com/mfisher31/Battlebox-MIDI/tree/audiounit). The fork's author tested it on their Mac, as reported to us; our integrated changes have not been independently tested on macOS.

## 0.2.0 — controller panel

- Four controller-inspired panels with clickable one-piece pads; triangle has a vertical bar.
- Selectable pulse widths, short metallic noise, and per-channel pitch offsets.
- Start mutes, A/B adjust channel volume, and Select resets channel sound adjustments.
- Preserves older saved mixer settings and starts older sessions with their original sound.

## 0.1.0 — first public build

- Four monophonic voices in one VST3 instrument: two pulses, triangle and noise.
- Independent voice mutes and levels, master level, MIDI note activity indicators, and US/Japanese-inspired panels.
- MIDI volume, expression, pitch bend and note shutdown controls on the four assigned channels.
- Windows x86-64 package, source and AGPL-3.0 license.

The DPCM/sample voice is planned for a later version. This build is an NES-inspired renderer rather than a cycle-accurate emulator.
