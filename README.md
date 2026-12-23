# Battlebox MIDI

**Battlebox Chip** is a four-voice, NES-inspired VST3 instrument. Send it one MIDI connection and it renders both pulse voices, triangle and noise together: no DAW full of separate synth instances required.

The Element patch bay before and after: four MIDI voices, one instrument.

![An Element patch bay with multiple synths, followed by the same setup simplified to one Battlebox Chip instrument](assets/patch-bay-before-after.gif)

![Battlebox Chip in its US color scheme](assets/battlebox-panel-us.png)

![Battlebox Chip in its Japanese color scheme](assets/battlebox-panel-jp.png)

## Why we built it

Battlebox started as a soundtrack problem for a retro-style, hands-free **BattleTech Pokémon** project: little mech pilots fight, the odds are grim, and the action needs a soundtrack with the character of an NES. We wanted Battlebox Audio to preview that music, the eventual game to have its own renderer, and an Element setup to play the same four parts without wiring up a separate synthesizer for every voice.

Our experiments were inspired by [FamiStudio](https://famistudio.org/), a NES/Famicom music editor, and [NES XT by lydoel](https://lydoel.gumroad.com/l/nes), a set of NES-inspired patches for [Surge XT](https://surge-synthesizer.github.io/). They helped us explore the sounds and workflow; Battlebox Chip is its own instrument and does not require FamiStudio, Surge XT, or NES XT to run.

## Download and install

The current package is **Windows x86-64 / VST3**. This revision has been tested successfully in [Element](https://kushview.net/element/); other VST3 hosts may also work, but have not yet been verified.

1. Download the [Windows plugin ZIP](https://github.com/Kokunekosan/Battlebox-MIDI/raw/refs/heads/main/dist/Battlebox-Chip-0.2.0-Windows-x64.zip) and extract it. Do not use GitHub's **Code → Download ZIP** for this step: that downloads the repository source. If you already downloaded the source ZIP, the plugin ZIP is inside its `dist` folder; extract that ZIP as well. The [previous 0.1.0 build](dist/Battlebox-Chip-0.1.0-Windows-x64.zip) is still available.
2. Copy the **entire `Battlebox Chip.vst3` folder**, including its `Contents` folder, into a folder your host scans for **VST3** plugins. Two common Windows choices are:
   - `%LOCALAPPDATA%\Programs\Common\VST3` (per-user; no administrator permission needed, if your host scans it).
   - `C:\Program Files\Common Files\VST3` (system-wide; Windows may ask for administrator permission).

   Do not assume `C:\Program Files\VSTPlugins` is a VST3 scan location: some hosts use it only for older VST2 plugins. If you use a custom location, add it to the host's **VST3** scan paths.
3. Restart or rescan plugins in your host and add **Battlebox Chip** as an instrument. Connect a MIDI input to it and its stereo audio output to your mixer or audio output. In Element, check the Plugin Manager and run a VST3 scan.

This early build is unsigned. If replacing an older build, close the host first and replace the whole `.vst3` folder; do not keep two copies of the same plugin in scanned folders.

## Wiring and controls

One MIDI connection carries all four parts. Set the MIDI source and any intervening router to pass these channels:

| MIDI channel | Voice |
| --- | --- |
| 1 | Pulse 1: selectable duty cycle, 25% by default |
| 2 | Pulse 2: selectable duty cycle, 50% by default |
| 3 | Triangle |
| 10 | Noise / percussion |

Each voice is monophonic: a new note on that channel replaces the current one. Both pulse channels offer the original four duty cycles; noise has long and short (metallic) modes. Noise notes select one of 16 repeating noise periods, using the Battlebox mapping. The renderer responds to note on/off, pitch bend (±2 semitones), CC7 volume, CC11 expression, and all-sound-off/all-notes-off on these channels. Noise pitch bend moves between discrete noise periods.

Each channel has a controller: **START** mutes, **B/A** lower and raise volume in 5% steps, and **SELECT** resets that channel's sound adjustments. Experiment with the unlabelled pads to shape the sound; the triangle's pad is vertical only. The red square lights when notes are active or received. The top-panel buttons adjust master volume, and the ridged switch chooses the US/NES or JP/Famicom-inspired color scheme. Settings are stored in the host's plugin state.

In Element, blue control sockets can be shown or hidden using **right-click the node → Ports…**. **Hide all** also hides the MIDI and audio sockets, so re-enable those if you still want to wire them visibly. Hiding sockets changes the graph display, not the sound controls.

Battlebox Chip is an NES-*inspired* synth, not a cycle-accurate hardware emulator. The fifth DPCM/sample channel is not included yet. It is an instrument, not a MIDI file player: your host or an external MIDI source supplies the notes.

## Build from source

Requirements: Git, CMake 3.22 or newer, Visual Studio 2022 with the Desktop C++ workload and a Windows SDK. CMake fetches the pinned JUCE 8.0.8 commit on the first configure. To use an existing copy of that exact JUCE checkout, add `-DFETCHCONTENT_SOURCE_DIR_JUCE="path/to/JUCE"` to the configure command.

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --target BattleboxChip_VST3 --parallel
cmake --build build --config Release --target BattleboxChipTest --parallel
.\build\Release\BattleboxChipTest.exe
```

The built bundle is in `build/BattleboxChip_artefacts/Release/VST3/`. The test exercises the four MIDI voices, sound modes, pad and button controls, mute behavior, state restoration and editor creation; it also renders panel screenshots in the current directory. A host listening test is still useful when changing audio or UI code.

On macOS, the source also configures an Audio Unit target alongside VST3, thanks to [mfisher31's fork](https://github.com/mfisher31/Battlebox-MIDI/tree/audiounit). The fork's author tested it on their Mac, as reported to us; we have not independently tested our integrated changes on macOS. With Xcode's command-line tools and CMake installed, configure with `cmake -S . -B build -DCMAKE_BUILD_TYPE=Release`, then build `BattleboxChip_AU` or `BattleboxChip_VST3`. We do not currently provide signed/notarized Mac binaries.

## License and acknowledgments

Battlebox MIDI is free software under the [GNU Affero General Public License v3.0](LICENSE). It is built using [JUCE 8](https://juce.com/), available under AGPLv3 or a separate commercial license; the distributed build uses the AGPL route. JUCE and its bundled components have their own notices, including the VST3 SDK; see [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

Battlebox is an independent project and is not affiliated with or endorsed by Nintendo, FamiStudio, the NES XT creator, or the Surge XT project.

