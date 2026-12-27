# Third Eye

Third Eye is a psytrance and acid bass plugin with 13 kicks for Ableton Live and other VST3 hosts on macOS. Write a bassline on its 16-step pattern, then drag the bassline and kick into your set. It works without a login or internet connection.

<a href="https://cdn.jsdelivr.net/gh/SirMobyi/thirdeye@main/docs/demo.mp4"><img src="docs/demo-preview.webp" width="300" alt="Watch Third Eye build a beat"></a>

**[Watch the demo with sound (30 seconds)](https://cdn.jsdelivr.net/gh/SirMobyi/thirdeye@main/docs/demo.mp4)**: pick a kick, paint a bassline, open the filter, then drag both into Live. The demo is an animation; the kick, bass and lead you hear come from the plugin.

**[Download for macOS](download/ThirdEye-VST3-macOS.zip)** (version 1.2.0)

![The Third Eye panel playing a pattern](docs/panel.png)

## New in 1.2.0

- **Drag bassline** puts the pattern on a MIDI track as a one-bar clip.
- **Drag kick** puts the kick on an audio track as a WAV, tuned to your root.
- **12 new kicks** join the original Guide kick.
- **Three new presets** use the new kicks: Night forest, Warehouse and Hard raver.

## What it does

- **Tight bass.** Every hit restarts the same way and lands on the host's grid. Lows stay mono, even at full Width and Trip.
- **Two filters.** Psy is a tight 4-pole filter. Acid is a squelchier 3-pole filter that opens on accents.
- **A 16-step sequencer** with pitch, accent and slide, six starting patterns, and Randomise to create new lines in your scale.
- **31 ragas and scales,** shown as C D E or S r R g G M m P d D n N.
- **13 kicks** tuned to your root.
- **An eye** that sleeps when idle and watches the step you are hearing.

| Choosing a kick | Choosing a raga |
|---|---|
| ![Kick menu](docs/kicks.png) | ![Scale menu](docs/ragas.png) |

## Install

Third Eye requires macOS 11 or later and works on Apple silicon or Intel. The plugin has no Apple developer signature, so the install script clears the download flag and signs it on your Mac.

1. Download the zip above and unzip it.
2. Open Terminal, type `bash ` with a space after it, drag `install.sh` in and press Return.
3. In Live, open Settings > Plug-Ins, turn on the VST3 system folder and rescan.
4. Drag ThirdEye onto a MIDI track.

To update from an older version, repeat the install steps and restart Live. To uninstall, delete `ThirdEye.vst3` from `~/Library/Audio/Plug-Ins/VST3`.

## Use it

**In a track:** draw one long MIDI note, F1 (29) for example. The pattern plays for as long as the note lasts, locked to Live's grid. Change the note to move the whole line to a new root.

**To try sounds:** click the eye to start playback. Click it again to stop.

**To move the line into Live:** drag **Drag bassline** onto a MIDI track. To play that clip through Third Eye, switch the plugin to Keys. In Pattern mode, each note starts the 16-step pattern instead.

**To move the kick into Live:** drag **Drag kick** onto an audio track, then turn the Kick knob down to avoid hearing the kick twice.

| In the sequencer | Result |
|---|---|
| Click a step | On or off |
| Drag a step up or down | Pitch, in the chosen scale |
| Accent and Slide rows | Click under a step to set them |

| Control | What it does |
|---|---|
| Psy / Acid | Tight 4-pole filter, or a squelchier 3-pole one that reacts to accents |
| Pattern / Keys | Play the pattern, or play it as a normal mono bass with glide |
| Punch | A fast pitch drop at the start of each hit |
| Trip | Slow four-bar filter movement and a phaser, above the lows only |
| Duck | Dips on every beat to leave room for the kick |
| Kick | Kick level. Choosing a kick from the menu turns it up if it was off |
| Randomise | New notes and accents in your scale. Keeps the kick gap if step 1 is empty |

## The kicks

| Kick | Sound |
|---|---|
| Guide | The plain kick from version 1.1.0 |
| Full-on, Forest, Hi-tech | Short psytrance kicks |
| Goa 909 | Drum machine style |
| Twilight | Deep and dark, a little longer |
| Zap | Bright, with a fast drop from high up |
| 808 boom | Long and round |
| Rumble | A techno kick with a low tail that pulses in time |
| Hardstyle, Gabber | Distorted, with a long tail |
| Psy crunch | A short punch, then distorted hits on the sixteenths |
| Triplet | The same idea in triplets |

## Build

`./build-mac.sh` needs Xcode command line tools and python3. `tests/check_audio.py` checks timing, pitch, silence, mono lows, the dragged MIDI and the kicks. `tests/check_window.mm` opens the panel on a Mac.

## Credits

Font: Archivo by Omnibus-Type, SIL Open Font License 1.1. Built with the VST 3 SDK (MIT). See THIRD-PARTY.md. VST is a trademark of Steinberg Media Technologies GmbH.
