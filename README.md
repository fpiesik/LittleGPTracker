# Little Piggy Tracker — my personal fork

I’m building the tracker I want to use.

That’s why I forked [Little Piggy Tracker](https://github.com/djdiskmachine/LittleGPTracker).
The familiar Song → Chain → Phrase structure is still here. Most of my
changes are about what I can do without putting the controller down.

## From a recording to a loop

Here’s one way to try the [Linux X64 build](#build-and-run-on-linux) with the
default shortcuts. **R** means the right shoulder button (**X** on the uConsole).

1. In **Song**, stop playback, turn rendering off and move to an empty slot.
   Press **B + Start** to record. Press **Start** to stop and choose whether
   to save, discard or try again.
   Saving the take creates a chain, a phrase and a sampler instrument.
2. From the recorded slot, follow **R + Right** through Chain and Phrase
   to Instrument. Press **A** on **Edit** beside the sample.
   In the [Sample Editor](docs/SampleEditor.md), use **Sel Beat** to select
   a musical length at the song tempo. Switch to **Sel Samp** to fine-tune
   the boundaries one frame at a time.
3. Double-tap **A** on **Loop Start** and **Loop End** to copy the selection
   boundaries. Choose a loop mode and press **Start** to preview. You can
   keep adjusting the loop while it plays.
4. In Song mode, **R + Start** toggles song playback from the editor.
   To chop the loop into four equal parts, set **Slice to** to `04` and
   tap **A**. You can move the markers individually afterwards.

Use **Save As** to keep the original WAV. Save the project to keep the
instrument’s loop and slice settings.

## What’s changed in this fork

### Writing and arranging

- **12 tracks** on SDL2 builds, with per-note velocity for samples, synths
  and MIDI. The two-line track indicators show the note and instrument.
- **Three FX columns** per phrase step, processed from left to right.
  The command picker groups sequencer and instrument effects. See the
  [FX reference](docs/FX.md).
- **Selections you can play.** Tap Select to start or extend a selection.
  Move it with A + arrows, or loop it with Start in Song, Chain and Phrase.
  Select + A pastes in those views and in Table.

### Sound and recording

- **Sampler and Plaits** share the Instrument page on Linux X64. Choose
  from 24 synthesis models and shape the sound with Harmonics, Timbre,
  Morph and Decay. Switching engines resets that instrument’s parameters,
  so try it in a free slot first. [Plaits guide](docs/plaits.md)
- **Shared stereo reverb** uses the reverb from Mutable Instruments Clouds.
  Raise **Send** on a mixer channel, then press **R + Down** to adjust the
  effect on the **E** page. [Routing and controls](docs/clouds.md)
- **Recording** supports mono or stereo input, metering, a metronome,
  count-in and latency compensation. Open **Project → Record Options**
  to set up a take. [Recording controls](docs/Shortcuts.md#recording-on-linux-x64)
- **Waveform editing** includes 1:1 zoom, crop, delete, normalize, fades,
  silence, duplicate, reverse, invert and one level of undo.
- **MIDI Options** lets you select an output and send clock, transport
  messages or both.

### Screen and controls

The widescreen layout uses a 480 × 270 canvas. Instrument and Project group
related controls in two columns. Volume, drive and other continuous values
have bars beside the numbers. On Linux X64, **Project → Settings** lets you
switch fonts, including the thin Pixel font with a slashed zero.

You can change which physical buttons you use independently of what their
combinations do. The supplied controller profiles cover my uConsole and
Logitech F710 setups.

| File | What to change |
| --- | --- |
| [config.xml](projects/config.xml) | Project and sample folders, active controller profile, display, colours and recording latency |
| [mapping.xml](projects/mapping.xml) | Which keys and controller buttons send each tracker input |
| [shortcuts.xml](projects/shortcuts.xml) | What a button combination does, across views or in a single view |

The [shortcut guide](docs/Shortcuts.md) uses **L** and **R** for the shoulder
buttons. On the uConsole profile these are **Y** and **X**. For example,
**X + Left** in the sample browser goes up one folder, just like `[..]`.
Restart the tracker after editing the XML files.

## Build and run on Linux

The regular `PLATFORM=X64` target includes Plaits and Clouds. On Debian or
Ubuntu, run these commands from the repository root.

```sh
sudo apt install build-essential pkg-config libsdl2-dev libasound2-dev libjack-dev python3 python3-pillow
cd projects
make PLATFORM=X64
```

**Before the first launch**, edit [config.xml](projects/config.xml). The
checked-in paths point to directories on my machine. Set `ROOTFOLDER` to a
writable directory for your projects and `SAMPLELIB` to your sample library.
Choose a matching `MAPPING_PROFILE` in the same file. Set `AUTO_LOAD_LAST`
to `NO` to start at the project picker.

Run `./lgpt.x64` from the `projects` directory. **Alt + Enter** toggles
fullscreen. See the [build notes](projects/README.md) for other targets.
Feature availability varies by platform.

## Bringing existing projects over

**Work on a copy first.** The 12-track build reads older eight-track songs
and leaves the extra tracks empty. When saving, it also writes an eight-track
version of the song grid for older readers. Opening and saving the project
in an older build can lose tracks 9–12 and other data specific to this fork.

The [original quick-start guide](docs/wiki/quick_start_guide.md) explains the
tracker basics. For the controls in this fork, use the [shortcut guide](docs/Shortcuts.md).
The [changelog](CHANGELOG) has the detailed history.

## Credits and licence

LittleGPTracker was created by [Marc Nostromo (m-.-n)](https://github.com/Mdashdotdashn/LittleGPTracker).
Thanks to Marc for releasing the source, and to
[djdiskmachine and the Little Piggy Tracker contributors](https://github.com/djdiskmachine/LittleGPTracker)
for the version this fork builds on.

This project is distributed under [GPLv3](LICENSE). The licence file also
includes the original BSD terms. The [Mutable Instruments DSP sources](sources/Externals/Mutable/README.md)
retain their [MIT licence](sources/Externals/Mutable/LICENSE).
