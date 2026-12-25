# Third Eye

A psytrance and acid bass for Ableton Live and other VST3 hosts on macOS. A 16-step pattern, a filter with bite, and an eye that watches the step you are hearing. No login, no internet connection.

![Third Eye playing an acid line](docs/panel.png)

**[Hear it (40 seconds, MP3)](docs/demo.mp3)**: Full-on roller, Goa offbeat, Forest floor, Acid tongue, Squelch lab, Kick and roll. The guide kick is on throughout.

**[Download for macOS](download/ThirdEye-VST3-macOS.zip)**

## What it does

- **Bass that stays tight.** Every hit restarts the same way and lands on the host's grid. Lows stay mono, even at full Width and Trip.
- **Two filters.** Psy is a tight 4-pole. Acid is a squelchier 3-pole that opens up on accents.
- **A 16-step sequencer** with pitch, accent and slide, six starting patterns, and Randomise for new lines in your scale.
- **31 ragas and scales,** shown as C D E or S r R g G M m P d D n N.
- **A guide kick** tuned to your root, for working without a drum track.
- **An eye** that sleeps when idle and watches the step you are hearing.

| Asleep | Choosing a raga |
|---|---|
| ![Idle panel, eye half closed](docs/idle.png) | ![Scale menu](docs/ragas.png) |

## Install

macOS 11 or later, Apple silicon or Intel. The plugin has no Apple developer signature, so the script clears the download flag on it and signs it on your Mac.

1. Download the zip above and unzip it.
2. Open Terminal, type `bash ` with a space after it, drag `install.sh` in and press Return.
3. In Live, open Settings > Plug-Ins, turn on the VST3 system folder and rescan.
4. Drag ThirdEye onto a MIDI track.

To uninstall, delete `ThirdEye.vst3` from `~/Library/Audio/Plug-Ins/VST3`.

## Use it

**In a track:** draw one long MIDI note, F1 (29) for example. The pattern plays for as long as the note lasts, locked to Live's grid. Change the note to move the whole line to a new root.

**To try sounds:** click the eye. Click it again to stop.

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
| Kick | A guide kick, tuned to the root, for working alone. Turn it off when your real kick is in |
| Randomise | New notes and accents in your scale. Keeps the kick gap if step 1 is empty |

Scales include 31 ragas and scales, with C D E or S R G names.

## Build

`./build-mac.sh` needs Xcode command line tools and python3. `tests/check_audio.py` checks timing, pitch, silence and mono lows. `tests/check_window.mm` opens the panel on a Mac.

## Credits

Font: Archivo by Omnibus-Type, SIL Open Font License 1.1. Built with the VST 3 SDK (MIT). See THIRD-PARTY.md. VST is a trademark of Steinberg Media Technologies GmbH.
