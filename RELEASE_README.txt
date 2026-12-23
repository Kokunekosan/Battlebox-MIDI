BATTLEBOX CHIP 0.2.0 - Windows x86-64 VST3

INSTALL
Copy the entire "Battlebox Chip.vst3" folder, including its Contents folder, to a location your host scans for VST3 plugins. Common Windows locations are:

%LOCALAPPDATA%\Programs\Common\VST3  (per-user, if your host scans it)
C:\Program Files\Common Files\VST3  (system-wide; may require administrator permission)

Do not assume C:\Program Files\VSTPlugins is a VST3 scan location: some hosts use it only for older VST2 plugins. If you use a custom folder, add it to the host's VST3 scan paths. Restart or rescan plugins in your host, then add Battlebox Chip as an instrument. In Element, open Plugin Manager and run a VST3 scan.

CONNECT
Connect your MIDI source to the instrument and its stereo audio outputs to your mixer. MIDI channels: 1 = pulse 1, 2 = pulse 2, 3 = triangle, 10 = noise. Each voice is monophonic.

CONTROLS
Each voice has its own controller: START mutes, SELECT resets that voice's sound adjustments, and B/A lower or raise its volume. Experiment with the unlabelled pads to shape the sound. The triangle has a vertical-only pad. The red square shows MIDI note activity; the ridged switch selects the US or Japanese-inspired appearance.

This is an unsigned early build. It does not require FamiStudio, Surge XT, NES XT, or Python. The sample/DPCM fifth voice is not yet implemented.

SOURCE, DOCUMENTATION AND LICENSE
https://github.com/Kokunekosan/Battlebox-MIDI
Source and this binary are offered under AGPL-3.0; see LICENSE and THIRD_PARTY_NOTICES.md. Third-party notices are in third_party. Full corresponding source for this build is in the repository; it pins JUCE to commit d6181bde38d858c283c3b7bf699ce6340c050b5d.
