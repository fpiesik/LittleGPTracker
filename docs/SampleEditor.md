# Sample editor

These are the default controls. Edit the `sample_editor.*` entries in `shortcuts.xml` and restart LGPT to change them.
The bottom row shows the current bindings for running an action, previewing,
and zooming. Long chords use arrows or `S` for START and `s` for SELECT.


In the instrument view, select **Edit** beside **sample:** and press A to open
the full-page Sample Editor.
The editor works on a private copy of the loaded mono/stereo WAV sample.
SoundFont instruments are not supported.

- Arrows select Start and End in each selection row, then the slice, process and
  save fields.
- On Start/End under **Sel Samp**, hold A and use Left/Right to choose a
  hexadecimal digit. A+Up/Down changes that digit's value. The rightmost digit
  moves exactly one sample frame (both channels together for stereo).
- **Sel Beat** shows both boundaries in decimal beats at the current
  tracker tempo. At 120 BPM, `0001.5000` is 0.75 seconds from the sample start.
  A+Left/Right selects a digit, skipping the decimal point. A+Up/Down changes
  its value by one step. The smallest possible movement is one source frame.
- **Slice to:** sits below the selection rows. Use A+Left/Right to set the
  slice count, then tap A to divide the full sample into evenly spaced slices.
  Tap A again to regenerate the markers. A count of 1 disables slicing.
- Tap A on **+1** to add a marker halfway between the last marker and the
  end of the sample. The first marker goes halfway through the sample.
  Existing markers stay in place. Each side of the new marker needs at least
  one sample frame.
- Each marker above the waveform marks the start of the next slice. On
  **Mark**, use A+Left/Right to step by one entry or A+Up/Down to step by four.
  **Mark ---** selects the full sample. **Mark 000** selects from the sample
  start to the first marker. Other entries select from their marker to the
  next marker or the sample end. **Mark MAN** indicates a manually adjusted
  range. On **Pos**, use A+Left/Right
  to select a hexadecimal digit and A+Up/Down to move the marker. The rightmost
  digit moves one sample frame. Each marker stays between its neighbors.
- Slice edits apply to the current instrument and are stored when you save the
  project. If the WAV has unsaved edits, use **Save As** or **Overwrite** to
  apply its updated slice positions. Crop and Delete shift the markers with
  the remaining audio. Undo restores the marker positions from before the last
  process.
- Start is inclusive; End is exclusive. The initial selection is the full sample.
- L cycles through the full waveform, the selected region and 1:1 zoom. The
  current zoom is shown at the top right. At 1:1, each sample frame occupies
  one pixel column, with lines connecting adjacent frames. The view starts at
  the selection start and shifts left
  near the sample end. Older display backends use one character column per
  frame at 1:1. Stereo channels share the waveform envelope.
- The horizontal center line marks zero amplitude. Below the zoom label, the
  first visible frame is shown as 16-bit hexadecimal PCM. Stereo samples
  show the left and right values.
- START plays the selection, including unsaved edits. A vertical play cursor
  follows the preview in both waveform views and disappears when it stops.
  START stops an active preview or starts it again after it ends.
  Preview uses the existing prelisten volume setting.
- On Process, A+Left/Right chooses a command; a separate short A press and release executes it.
  Holding A or changing a value/function with A held never executes an action.
- Undo is selectable to the right of Process. A press and release restores the
  last successful process, including selection, zoom and unsaved-change state.
  It has one level; a successful save clears it.
- On Name, A+Left/Right moves the character cursor, A+Up/Down changes the character.
  Names have up to 16 characters; `.wav` is added automatically.
- A on Save As writes a new file into the project's sample directory and assigns
  it to the current instrument. Existing filenames are refused.
- A on Overwrite asks for confirmation, replaces the source file, and refreshes
  every instrument using it. Saving stops song playback and resets the affected
  instruments' start/loop boundaries to the new full sample.
- B or Exit returns to the instrument view, asking before discarding unsaved edits.

Crop keeps the selection. Delete removes it and joins the remaining audio;
removing the entire sample is refused (use Silence instead). Normalize scales
both channels by the same peak gain. Silence sets the selection to zero.
Fade In and Fade Out use linear ramps with exact endpoints; a one-frame fade
produces silence. Processing never changes frames outside the selection except
for Crop/Delete. After those two commands the new full sample is selected.

Files are saved as 16-bit PCM WAV at the original sample rate and channel count.
Additional WAV metadata is not retained. A temporary file is completed before
replacing the destination; a failed save leaves the edits available for retry.
Exit without saving to discard all unsaved edits.

## Developer validation

Run the independent PCM/WAV tests from the repository root:

```sh
g++ -std=gnu++03 -Wall -Isources tests/sample_editor_test.cpp -o /tmp/sample_editor_test
/tmp/sample_editor_test
g++ -std=gnu++03 -Wall -Isources tests/sample_editor_action_test.cpp -o /tmp/sample_editor_action_test
/tmp/sample_editor_action_test
```

Before a PR, manually exercise navigation, preview, every command, Save As,
Overwrite (including two instruments sharing one sample), and discard on actual
hardware. Record hardware and OS. Compilation and PCM tests do not establish
that UI/audio behavior works on a device.

## Short A press duration

`<SHORT_PRESS_MS value="250" />` in `config.xml` is the general short-press setting.
The sample editor uses it as the maximum A tap duration in milliseconds for
Slice to, +1, Process, Undo, Save As, Overwrite and Exit.
The default is 250 ms. Valid values are 1–2000; missing or invalid values use
the default. A release at the limit still counts as a tap. Holding longer does
nothing, and A+arrow combinations never execute an action. Restart LGPT after
changing the configuration.
