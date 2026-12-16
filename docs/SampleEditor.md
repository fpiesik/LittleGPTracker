# Sample editor

These are the default controls. Edit the `sample_editor.*` entries in `shortcuts.xml` and restart LGPT to change them.
**Loop Start**, **End** and **Loop Mode** sit below the Sel Samp/Sel Beat block;
they have moved here from the Instrument view.
The slice row is ordered **Mark**, **Pos**, **Slice to:**.
**Pos** remains visible beside **Mark** and shows `--------` when no movable
marker is selected.
**Name** and the save actions occupy the last two rows, with no blank row
between them. Shortcut bindings are documented here; the editor has no legend.


In the instrument view, select **Edit** beside **sample:** and press A to open
the full-page Sample Editor.
The editor works on a private copy of the loaded mono/stereo WAV sample.
SoundFont instruments are not supported.

- Up/Down keeps the column when moving between adjacent rows (for example,
  Sel Samp End to Sel Beat End). Across a blank row, it selects the leftmost
  field of the next block. Left/Right steps between individual fields in order.
- The editable digit uses the theme's foreground color as its background,
  consistently for Sel Samp, Sel Beat, Loop Start/End, marker Pos and the
  selected character in Name.
- On Start/End under **Sel Samp**, hold A and use Left/Right to choose a
  hexadecimal digit. A+Up/Down changes that digit's value. The rightmost digit
  moves exactly one sample frame (both channels together for stereo).
- **Sel Beat** shows both boundaries in hexadecimal beats at the current
  tracker tempo. At 120 BPM, `0001.800` is 0.75 seconds from the sample start.
  Three hexadecimal fractional digits give a resolution of 1/4096 beat.
  A+Left/Right selects a digit, skipping the point. A+Up/Down changes
  its value by one hexadecimal step. The smallest possible movement is one source frame.
- Select **@BPM** at the right of **Sel Beat** to edit the song tempo.
  A+Left/Right changes the tempo by 1 BPM and A+Up/Down by 10 BPM, within
  60–400 BPM. The beat values update immediately and keep their sample frames.
  Save the project to keep the new tempo.
- **Loop Start** and **End** edit the instrument's loop boundaries in sample
  frames (hexadecimal). In forward loop mode, the last frame played before
  returning to Loop Start is End minus one. A+Left/Right selects a digit; A+Up/Down changes it.
  Double-tap A on Loop Start to copy the current selection's Start, or on End
  to copy its End. The same double-tap timing as on Sel Samp/Sel Beat applies.
  **Loop Mode** selects none, loop, ping pong, oscillator or looper sync with
  A+arrows. Changes apply immediately to the instrument and persist when saving
  the project, including when leaving the editor without saving the WAV.
  B+A rounds Loop Start/End at the selected hexadecimal digit; on Mode it
  resets to none. Loop edits update the running preview without restarting its playhead.
  If a loop has no overlap with the selection, the previous valid preview range
  keeps playing until a valid range is set. **S** and **E** below the waveform
  mark Loop Start and End; markers outside the visible zoom range are hidden.
  On pixel display backends these labels use a smaller version of the active
  font, leaving space before the selection controls.
- On Start or End under **Sel Samp** or **Sel Beat**, double-tap A to add a
  marker at that boundary's frame. The selection stays in place. Existing markers
  and the sample endpoints are not duplicated. Both taps must be short, with
  less than `MULTI_PRESS_MS` between release and the next press on the same field. Navigation
  or an A+arrow edit cancels a pending double-tap.
- **Slice to:** displays the number of parts in hexadecimal (`01`–`FF`).
  A+Left/Right changes it by 1; A+Up/Down changes it by `10` hex (16 decimal).
  Tap A to divide the current selection into that many evenly spaced parts:
  `02` adds one marker at the midpoint. This works for selected slices and
  manual selections. Existing markers stay in place and are not duplicated.
  Each part needs at least one sample frame. If the slice limit would be
  exceeded, no markers are added. The first newly added marker is selected
  afterward. A count of 1 adds no markers. The former **+N** field is removed.
- Each marker above the waveform marks the start of the next slice. On
  **Mark**, before **Pos**, use A+Left/Right to step by one entry or
  A+Up/Down to step by four. Marker numbers are hexadecimal.
  **Mark ---** selects the full sample. **Mark 00** selects from the sample
  start to the first marker. Other entries select from their marker to the
  next marker or the sample end. **Mark MAN** indicates a manually adjusted
  range. On **Pos**, use A+Left/Right
  to select a hexadecimal digit and A+Up/Down to move the marker. The rightmost
  digit moves one sample frame. Each marker stays between its neighbors.
- Slice edits apply to the current instrument and are stored when you save the
  project. If the WAV has unsaved edits, use **Save As** or **Overwrite** to
  apply its updated slice positions. Crop and Delete shift the markers with
  the remaining audio. Undo restores the marker positions from before the last
  process or marker edit.
- Start is inclusive; End is exclusive. The initial selection is the full sample.
- L cycles through the full waveform, the selected region and 1:1 zoom. The
  current zoom is shown at the top right. At 1:1, each sample frame occupies
  one pixel column, with lines connecting adjacent frames. The view starts at
  the focused Sel Samp/Sel Beat Start or End, Loop Start or End, or slice
  marker (Mark/Pos). Other fields use the selection start. The left edge stays
  at that frame even near the sample end, leaving the remaining area empty.
  At the exclusive sample endpoint, no waveform frames remain to the right.
  Older display backends use one character column per frame at 1:1. Stereo channels share the waveform envelope.
  Selection zoom connects adjacent waveform columns at every scale to prevent
  visible gaps, retaining each column's amplitude extrema. Once there are fewer
  frames than display columns, samples are interpolated linearly across the width.
- The horizontal center line marks zero amplitude. Below the zoom label, the
  focused boundary is shown as 16-bit hexadecimal PCM: Sel Samp/Sel Beat
  Start or End, Loop Start or End, or the selected slice marker (Mark/Pos).
  Other fields show the selection start. At the exclusive sample endpoint,
  the last available frame is shown. Stereo samples show both channel values.
- START plays the selection, including unsaved edits. A vertical play cursor
  follows the preview in both waveform views and disappears when it stops.
  START stops an active preview or starts it again after it ends.
  Preview ends at the instrument's End boundary, clipped to the selection.
  Loop modes repeat the intersection of the loop and selection; a loop outside
  the selection cannot be previewed. Ping pong alternates direction. Reversed
  loop boundaries play backward. Oscillator previews use C4 (261.63 Hz), and
  looper sync fits one loop into 16 six-tick steps at the song tempo.
  The play cursor follows the loop, including backward movement.
  Preview uses the existing prelisten volume setting.
- In Song mode, hold R and press START to start or stop song playback across
  all tracks. Playback starts from the current song and chain position.
- On Process, A+Left/Right chooses a command; a separate short A press and release executes it.
  Holding A or changing a value/function with A held never executes an action.
- Undo is selectable to the right of Process. A press and release restores the
  last successful process or marker edit, including selection, zoom and
  unsaved-change state. Marker edits include double-A insertion, moving Pos,
  deleting a marker, and creating or clearing slices with Slice to. Undo also restores the
  instrument's markers when the edit applied immediately to the instrument.
  It has one level; a successful save clears it.
  The label remains visible as **Undo --** when unavailable. An unsuccessful
  edit or one that leaves the markers unchanged keeps the existing undo step.
- On Name, A+Left/Right moves the character cursor, A+Up/Down changes the character.
  The current character is highlighted within the name.
  Names have up to 16 characters; `.wav` is added automatically.
- A on Save As writes a new file into the project's sample directory and assigns
  it to the current instrument. Existing filenames are refused.
- A on Overwrite asks for confirmation, replaces the source file, and refreshes
  every instrument using it. Saving stops song playback and resets the affected
  instruments' start/loop boundaries to the new full sample.
- B alone does nothing. R+Left (`sample_editor.back`) or a short A tap on Exit
  returns to the instrument view, asking before discarding unsaved edits.
- B+A (`sample_editor.clear`) rounds the focused **Sel Samp**, **Sel Beat**,
  **Loop Start/End** or marker **Pos** value at the highlighted hexadecimal
  digit. Digits to its right become zero; a discarded leading digit of `8`–`F`
  rounds upward (for example, `12A7` at the hundreds digit becomes `1300`).
  Sel Beat rounds in beats; sample, loop and marker positions round in frames.
  Results are clipped to valid boundaries: selections retain at least one
  frame, loop boundaries stay within the sample, and markers stay between
  their neighbors. Pos rounding is undoable.
  On **Mark**, B+A deletes the selected movable marker; full-sample, manual
  and first-slice entries have no marker to delete. **Undo** restores deletion.
  Other fields retain their resets: tempo to the project default (138 BPM),
  Loop Mode to none, Slice to to 1 (removing all markers), and Process to Crop.
  On Name it clears the entire name. Action fields (Undo, Save As, Overwrite,
  Exit) do nothing with B+A. Releasing the chord never runs an action.

- **Crop** trims the sample to the selected range. **Delete** removes the range
  and joins the remaining audio. Delete requires at least one frame to remain.
  Both commands select the resulting full sample.
- **Duplicate** inserts a copy immediately after the selected range and keeps
  the original range selected. Slice boundaries at or after the insertion move
  by the length of the copy.
- **Normalize** scales the selected range to the maximum peak level without
  clipping, using the same gain for both channels.
- **Silence** sets the selected range to zero.
- **Reverse** plays the selected range backward by reversing its frame order.
- **Invert** flips the polarity of the selected range. The 16-bit value −32768
  maps to +32767, the largest representable value.
- **Fade In** and **Fade Out** use linear ramps with exact endpoints. A
  one-frame fade produces silence.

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
hardware. In fullscreen at 1920×1080, move rapidly between fields and rows
with preview stopped, then start preview and check that the cursor moves
without leaving a trail. Resize or toggle fullscreen with the waveform visible.
Record hardware and OS. Compilation and PCM tests do not establish
that UI/audio behavior works on a device.

## Editor gestures

In [shortcuts.xml](../projects/shortcuts.xml), change `sample_editor.tap`
for action fields, `sample_editor.add_slice` for selection boundaries and
`sample_editor.set_loop_boundary` for Loop Start and End. See
[button events](Shortcuts.md#button-events) for the available gestures.

`<SHORT_PRESS_MS value="250" />` in `config.xml` is the general short-press setting.
The sample editor uses it as the maximum A tap duration in milliseconds for
Slice to, Process, Undo, Save As, Overwrite and Exit, and for each tap of
double-A marker insertion.
The default is 250 ms. Valid values are 1–2000; missing or invalid values use
the default. A release at the limit still counts as a tap. Holding longer does
nothing, and A+arrow combinations never execute an action. Restart LGPT after
changing the configuration.
