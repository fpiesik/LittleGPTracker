# Editable shortcuts (stage 28)

`shortcuts.xml` lives beside the LGPT executable, like `config.xml` and
`mapping.xml`. For the X64 development build this is `projects/shortcuts.xml`.
LGPT reads it once when creating the application window. On X64 this also works
when started from a different working directory. Restart LGPT after editing it.
Release ZIPs include this file alongside the executable or, on
macOS, alongside `LittleGPTracker.app`. Installations without the file use the
compiled default bindings.

## Coverage

This migration covers all fifteen Groove actions and the Mixer controls,
including state-dependent Mute/Solo release bindings (22 Mixer entries), plus
all FX controls (12 entries) and both Table contexts (37 entries, including
selection mode), and Chain (53 entries, including sequence states and release
bindings). The command selector shared by Phrase and Table has six bindings.
The startup project picker, project name entry, and confirmation dialogs also support editable bindings.
Project settings use `project.*` bindings for navigation, field edits, activation,
tap tempo (B), tempo nudges (B+Left/Right), playback/render and return to Song.
In Project, Up and Down follow the current column. Left and Right switch
fields on the same row. The left column groups Song, File and Cleanup. The
right column groups Master, Output and System. The bars show Volume relative
to 100 and Drive relative to 200.
Instrument slot changes (B+Left/Right for one slot, B+Down/Up for sixteen),
view changes (X+Left to Phrase, X+Down to Table) and playback (R or
X+R from the beginning) use `instrument.*` bindings. Press A twice on
Sample to import (`instrument.import_sample`) or on Table to allocate a
table (`instrument.new_table`). Both use `event="double"`. The Edit
Sample row opens the full-page editor with one press of `open_editor`. To clone an
assigned sampler or MIDI table, focus Table, hold Y and press B (`begin_clone`), then
release B and press A while still holding Y (`clone_table`). The instrument
now points to the copy. The four direction bindings move focus. The four
`edit_*` bindings adjust the focused parameter (A plus a direction by default).
Opening Instrument focuses Sample for Sampler, Model for Plaits, or Channel for MIDI.
In Sampler, Up and Down stay in the current column while another field is
available in that direction. Left and Right switch fields on the same row.
Playback, Filter and Feedback are on the left. Amplifier and Distortion are
on the right. Volume and Atten use hexadecimal values.
On the Engine row, hold `engine_modifier` (A) and use the navigation bindings
to change engines. `clear_sample` purges the focused sampler instrument on its
Sample row. `clear_table` clears the table assignment. Both default to B+A.
Song cursor movement uses `song.down/up/left/right`. B+Down/Up moves the song
offset by sixteen rows. Y+Down/Up jumps to the next/previous section of the
current track. In a selection the four `song.selection_*` direction bindings
move the selection endpoint. On X64, a movement binding must explicitly require
L to work while L is held. Change `song.reserve_modifier` to reserve a
different button. The recording shortcut takes priority.
In Song, A (`song.insert`) recalls the last Chain on an empty step or remembers
the selected Chain. Double-tap A (`song.next_unused`) to assign a free Chain.
To clone the selected Chain, hold Y, tap B (`song.begin_clone`), then
tap A (`song.clone`). Its Phrases are initially shared with the original.
Keep Y held and tap A again (`song.deep_clone`) for independent Phrase copies.
Repeated references to the same Phrase share one copy within the new Chain.
Song mute (X+B), solo (X+A) and unmute all (X+Y) have separate normal and
selection bindings. Mute and solo affect every channel in the selected range.
Release B or A first while holding X to undo the toggle. Release X first to
latch it. When changing modifiers, set `song.mute_release` or `song.solo_release`
to the button that stays held for momentary operation.
B+Left or B+Right toggles Song/Live mode. R loops the active selection
in either mode. Outside a selection, R sends the usual playback request,
B+R requests an immediate trigger when recording has a different binding
or is unavailable, and Y+R launches the current row
across all channels in Live mode. X+R requests a stop during playback,
and Y+Left/Right nudges the tempo down/up.
X+Right opens the Chain under the cursor if the cell contains one. X+Up opens
Project settings and X+Down opens Mixer. Edit `song.chain`, `song.project`
and `song.mixer` for normal navigation, or their `song.selection_*` entries
for navigation while a selection is active.
In Song, A+Left/Right changes the Chain number by one, and A+Down/Up by
sixteen. When remapping these, set `song.edit_hold` to their shared modifier
to reserve only the final Chain number. B+A cuts a cell and L+A inserts the
clipboard. While selecting, tap L to extend, B to cancel, B+L to copy or A+B to cut.
Cuts leave empty cells; later Chains stay at their existing Song positions.
Pasting inserts rows and clips the clipboard at the right and bottom edges of
the song.
In Phrase, the arrows move the cursor. In selection mode the four
`phrase.selection_*` directions move its endpoint within the current Phrase.
In normal mode B+Left/Right moves to a neighbouring channel with a Chain on
the current Song row. B+Up/Down moves to the adjacent Chain row if it holds
a Phrase, keeping the cursor on the same Phrase step.
X+Left opens Chain and X+Right opens Instrument. Each has a separate
`phrase.selection_*` binding while selecting. Instrument uses the instrument
on the cursor row, then the nearest row with an instrument, then the last
instrument remembered by the Phrase editor. In normal mode X+Down opens Table
and X+Up opens Groove. A TABL command on the current row selects the table.
If both command columns contain TABL, the first one takes precedence.
In the Song sequencer mode, R in Phrase toggles Phrase playback on the
current track. X+R toggles Song playback from the current Song and Chain
position. X+B toggles mute in normal editing. During a selection X+B still
interpolates. X+A solos the current track, and X+Y unmutes all tracks.
Selection has separate playback, solo and unmute-all bindings. For momentary
mute/solo, release B/A while X remains held. Release X first to latch.
In Phrase, `edit_left/right` and `edit_down/up` adjust the current cell. In
parameter columns Left/Right selects a hex digit and Up/Down changes it. In
command columns Left/Right cycles commands, and `command_picker_up/down`
opens the picker. The four `selection_edit_*` bindings adjust selected notes,
velocities and instruments. Assign them separate chords to use them alongside
the selection movement shortcuts.
`audition` (A) previews the note or instrument on press while stopped.
Pressing it again retriggers the preview, without interrupting normal playback.
`audition_hold` (A) keeps preview active through subsequent button presses.
In Phrase, B+A cuts at the cursor. Cutting a note also takes its velocity and
instrument. Cutting a command also takes its parameter. L+A pastes, wrapping
from step 0F to 00 within the same Phrase. To select, tap L and then move
the cursor. L extends the active selection across all columns, then across
all steps. B+L copies, A+B cuts, and B+X interpolates between the endpoints of
a single note, velocity or parameter column.
A (`phrase.insert`) recalls the last note, instrument or command on an empty
cell, or remembers the value on an occupied cell. In the instrument column,
double-tap A (`phrase.next_instrument`) to select a free sampler slot. On
a TABL parameter, double-tapping A (`phrase.next_table`) assigns a
free table. To clone, hold Y, tap B, release B and tap A while still holding Y.
In the note, velocity and instrument columns this copies the row's instrument
(`phrase.clone_instrument`). On a TABL parameter it copies the referenced
table (`phrase.clone_table`). The current row then references the copy.

## Button events

Version 3 accepts an `event` on both `GROUP` and `BIND`. A view-specific
`BIND` takes precedence over its group. A group can omit the event to keep
the action default. Both `selection` and `selection_cancel` default to `short`.

```xml
<SHORTCUTS version="3">
    <GROUP action="selection" keys="L" event="short" />
    <GROUP action="selection_cancel" keys="B" event="short" />
    <GROUP action="selection_copy" keys="B+L" event="press" />
    <GROUP action="selection_move_down" keys="B+DOWN" event="press" />
    <BIND action="groove.clear" keys="Y+A" event="long" />
</SHORTCUTS>
```

| Event | When it fires |
| --- | --- |
| `press` | Immediately on button down, including direction repeats |
| `release` | When the first button of the completed chord is released |
| `short` | On release within `SHORT_PRESS_MS` (250 ms by default) |
| `long` | Once after holding for `LONG_PRESS_MS` (500 ms by default) |
| `double` | After two short taps |
| `triple` | After three short taps |

Set the three time limits in `config.xml` in milliseconds (1–2000).
`MULTI_PRESS_MS` defaults to 250 and measures the gap from release to the
next press. A short tap waits only when the same keys have a double or triple
binding in the active context. A double waits for a possible third tap only
when triple is configured. A long press consumes the tap. Holding beyond
the short limit but releasing before the long limit produces neither event.

Timed events and ordinary version 3 release bindings require the exact chord.
Adding another button replaces the pending gesture. Releasing B+DOWN in either
order therefore cannot cancel the selection. Repeats do not count as taps.
Switching views or opening a dialog cancels pending gestures. An immediate
press on the same keys still runs first. Check the startup log for overlaps.

### Direct gestures and sequences

In version 3 an explicit `BIND` can trigger creation or cloning directly.
The focused field still determines whether the action applies. For example,
to open the browser by holding B on Sample, replace the existing entry with

```xml
<BIND action="instrument.import_sample" keys="B" event="long" />
```

Use `after` to require a preparatory action. The shipped clone sequence uses

```xml
<GROUP action="begin_clone" keys="Y+B" />
<GROUP action="clone" keys="Y+A" event="press" after="begin_clone" />
<BIND action="song.deep_clone" keys="Y+A" event="press" after="clone" />
```

| Action | Supported `after` value |
| --- | --- |
| `song.next_unused`, `chain.next_unused`, `phrase.next_instrument`, `phrase.next_table` | `insert` |
| `instrument.import_sample`, `instrument.new_table` | `begin_new` |
| `clone` group, `song.clone`, `chain.clone`, `phrase.clone_instrument`, `phrase.clone_table`, `instrument.clone_table` | `begin_clone` |
| `song.deep_clone` | `clone` |

For a direct clone, specify the event and omit `after`. A keys-only clone
group keeps the previous sequence. A direct deep clone first copies the
Chain if needed, then copies the referenced Phrases. A double tap has a
time limit. A sequence such as `after="insert"` waits for the next action
without a double-tap deadline. The shipped `insert` actions still respond
immediately on press.

### Release matching

All eleven Mute, Solo and message-box `*_release` actions accept the six
events. The shipped bindings use `event="release" match="remaining"` to
check which buttons are still held after another button is released.
Omit `match` to recognize the release of the configured chord itself.
For example, `mixer.mute_release` can instead use `keys="L" event="short"`
to undo a temporary mute when L is tapped. The Mute/Solo state still applies.

Versions 1 and 2 retain the previous sequences, editor timing and remaining-key
release behavior. When upgrading an existing version 3 file, copy the new
`after` and `match` attributes and the double-tap bindings from the shipped file.

## Editing a binding

For example, change Groove's clear action from B+A to Y+A:

```xml
<BIND action="groove.clear" keys="Y+A" exclude="B" event="press" />
```

Replace the existing entry; do not add a second entry for the same action.
This action changes only Groove's current step. Other views retain B+A.

- `action` is a stable action name, listed below.
- `keys` lists buttons that must **all** be held, joined with `+`.
- `exclude` lists buttons that must **all** be absent. It defaults to empty
  when omitted. Keep the exclusions when changing a default binding unless
  you intentionally want it to operate with additional modifiers.
- `event` selects one of the button events above.

Supported names are `A`, `B`, `Y`, `X`, `R`, `L`, `LEFT`, `RIGHT`, `UP`,
and `DOWN`, with exact capitalization and no whitespace inside `keys` or
`exclude`. These are logical pad buttons; physical keyboard/controller mappings
remain in `config.xml` and `mapping.xml`.
In versions 2 and 3, L maps to `/event/l` (formerly SELECT) and R
to `/event/r` (formerly START). Y and X remain separate buttons. The parser
also accepts SELECT and START. Version 1 keeps L and R as aliases for Y and X.
When migrating a version 1 file, first replace standalone L and R tokens with
Y and X in both `keys` and `exclude`, then replace SELECT and START with L
and R and change the version to 2. To enable gestures, use version 3 and review release bindings.

In Groove, all matching actions run in the established handler order, not XML order.
Mixer, FX and Table selection mode have consuming actions and priorities as
described below.
Overlapping bindings are allowed because existing controls can trigger several
actions together. For example, the original B+A+RIGHT advances the groove and
clears its current step. Changing one action does not automatically suppress
another action with an overlapping binding. To make Y+A exclusively clear,
add Y to the `exclude` list of any other binding that would also match it.

Holding a direction retains the existing `KEYDELAY`/`KEYREPEAT` behavior.
Mapping an action to a button without a direction does not give it autorepeat.
There is no hot reload or graphical shortcut editor in this stage.

### Shared shortcuts

Edit a `GROUP` entry in `shortcuts.xml` to change the gesture in every
listed view. These entries also work in a sparse `SHORTCUTS version="2"`
file.

| Group | Default `keys` | Views and actions |
| --- | --- | --- |
| `play` | `R` | Playback in Groove, Mixer, FX, Table, Chain, Instrument, Project, Song and Phrase. |
| `play_from_start` | `X+R` | Modified playback in Groove, Mixer, FX, Table, Chain and Instrument. |
| `stop` | `X+R` | Stop playback in Song with or without a selection. Recording uses `record.stop` separately. |
| `play_song` | `X+R` | Play the song from Phrase with or without a selection, or from the sample editor. |
| `begin_clone` | `Y+B` | Prepare a clone in Song, Chain, Phrase or Instrument. Hold Y, tap B and release B. |
| `clone` | `Y+A` | Complete a pending clone in Chain, Song (including deep clone), Phrase (instrument or table) and Instrument (table). |
| `selection` | `L` | Enter and extend the selection in Song, Chain, Phrase and Table. |
| `selection_cancel` | Short `B` | End the selection in Song, Chain, Phrase and Table and place the cursor at its top-left cell. |
| `selection_copy` | `B+L` | Copy the selection in Song, Chain, Phrase and Table. |
| `selection_cut` | `A+B` | Cut the selection in Song, Chain, Phrase and Table. |
| `selection_paste` | `L+A` | Paste the clipboard at the cursor in normal mode in Song, Chain, Phrase and Table. |
| `selection_interpolate` | `B+X` | Interpolate the selection in Phrase and Table. |
| `selection_play` | `R` | Loop the selection in Song, Chain and Phrase, or control playback in Mixer and Table selection mode. |
| `selection_move_up`, `selection_move_down` | `B+UP`, `B+DOWN` | Move the selection through rows in Song, Chain, Phrase and Table. |
| `selection_move_left`, `selection_move_right` | `B+LEFT`, `B+RIGHT` | Move the selection between Song tracks or corresponding effect columns in Phrase and Table. |

Movement keeps the selected cells together. The selection skips occupied cells
until its entire destination fits within the view. Left and Right move across
tracks in Song or effect slots in Phrase and Table. The Chain's Phrase and
Transpose columns support vertical movement. Use a binding such as
`song.selection_move_up` to override a movement shortcut in one view.

R begins at the top of the selection. Song loops only the selected
tracks and rows. Chain and Phrase loop the selected rows on the current
track, using complete steps. Empty Song and Chain slots have no playback
duration. Each track follows its own Chain lengths and groove.

```xml
<GROUP action="selection" keys="L+B" />
```

An explicit `BIND` takes precedence for its action regardless of XML order.
Set the `selection` group's `keys` to `L` to start or extend a selection
on release. This tap enters selection directly and skips the pending clone
state in Song, Chain and Phrase. L must be pressed and released by itself within
`SHORT_PRESS_MS` from `config.xml` (250 ms by default). Holding another button
at any point during the tap cancels the gesture so L chords still work.
Once the selection covers the full range, another tap clears it and returns
the cursor to where the selection began.
In versions 1 and 2, `selection_cancel` treats A or L alone as a short tap with
the same timing. Other keys and chords use their press event.
When using an older full configuration, remove the individual entries that
should follow the group. Keep any entries that need a view-specific gesture.

A group changes the required buttons and can also specify the event in version 3.
Buttons in the new chord are removed from the default exclusions. Exact
bindings, such as copying in Song and Chain, still reject any extra buttons.
Use a view-specific `BIND` to adjust exclusions further. Action priorities
still apply when gestures overlap.

## Groove actions

| Action | Default | Effect |
| --- | --- | --- |
| `groove.previous` | B+LEFT | Previous groove |
| `groove.next` | B+RIGHT | Next groove |
| `groove.previous_16` | B+DOWN | Go back 16 grooves |
| `groove.next_16` | B+UP | Go forward 16 grooves |
| `groove.clear` | B+A | Clear current step |
| `groove.decrease` | A+LEFT | Decrease current step by one tick |
| `groove.increase` | A+RIGHT | Increase current step by one tick |
| `groove.decrease_sync` | A+DOWN | Decrease the high hex digit |
| `groove.increase_sync` | A+UP | Increase the high hex digit |
| `groove.insert` | A alone | Initialize empty step |
| `groove.phrase` | X+DOWN | Switch to Phrase view |
| `groove.play_from_start` | X+R | Existing modified Phrase playback action |
| `groove.down` | DOWN | Next step |
| `groove.up` | UP | Previous step |
| `groove.play` | R | Existing Phrase playback action |

The XML exclusions preserve the old modifier precedence: B, then A, then X.
Groove steps range from `01` to `FF` ticks. Empty steps display as `--`.

## Mixer actions

| Action (`mixer.` prefix) | Default | Effect |
| --- | --- | --- |
| `mute` | X+B | Toggle current channel's mute |
| `solo` | X+A, without B | Toggle current channel's solo |
| `unmute_all` | X+Y | Unmute all channels |
| `previous_view` | X+UP | Return to previous view |
| `fx` | X+DOWN | Open effects |
| `table` | X+RIGHT | Open table |
| `play_from_start` | X+R | Existing modified Song playback action |
| `clear` | B+A | Restore volume to FF or turn HPF/LPF/send off |
| `edit` | A | Enter value-edit handling, including LPF notification |
| `increase_coarse` | A+UP | Increase send/volume by 16; increase LPF by 10% |
| `decrease_coarse` | A+DOWN | Decrease send/volume by 16; decrease LPF by 10% |
| `increase_fine` | A+RIGHT | Increase send/volume by 1, LPF by 10 Hz; next HPF mode |
| `decrease_fine` | A+LEFT | Decrease send/volume by 1, LPF by 10 Hz; previous HPF mode |
| `up`, `down`, `left`, `right` | Corresponding direction | Move row/channel |
| `play` | R | Existing Song playback action |
| `selection_play_from_start` | X+R | Modified playback in existing selection state |
| `selection_play` | R | Playback in existing selection state |
| `mute_release` | X still held, release event | Toggle mute again when Mute mode is active |
| `solo_release` | X still held, release event | Toggle solo again when Solo mode is active |

The XML exclusions reproduce the original priorities. On press, Mixer first
checks mute, solo, unmute-all, previous-view, FX, table, modified playback, and
clear in that order; the first match consumes the event. Then it handles value
adjustments or `edit`, consuming the event. Finally it checks cursor movement
and normal playback. Selection mode uses its two separate playback bindings.
The selection state is retained for compatibility; these bindings do not add
a way to start a Mixer selection.

Each directional value adjustment can be remapped independently of `edit`.
The selected row still determines the operation and clamping/off behavior.
Simultaneous adjustments retain the previous per-row handling: send combines
deltas, volume uses the last matching direction (up, down, right, left), LPF
uses the first matching direction in that order, and HPF prefers right to left.
Coarse adjustments do not change HPF. `edit` alone preserves the old A-only
behavior, including displaying the LPF value.

With the shipped bindings, release B/A while holding X to undo the temporary
mute or solo. Release X first to leave it latched. The release bindings are considered only
while the corresponding mode is active. As before, releasing any other button
while X is held can also trigger that mode's release action.

When changing the modifier for Mute/Solo, edit the press **and** release binding.
For example, use Y+B for Mute with Y as the release modifier:

```xml
<BIND action="mixer.mute" keys="Y+B" exclude="" event="press" />
<BIND action="mixer.mute_release" keys="Y" event="release" match="remaining" />
```

The same attributes apply in Song, Chain and Phrase.

## FX actions

| Action (`fx.` prefix) | Default | Effect |
| --- | --- | --- |
| `mixer` | X+UP | Return to Mixer |
| `play_from_start` | X+R, without UP | Existing modified Song playback action |
| `reset` | B+A, without X | Reset focused parameter to its default |
| `play` | R, without X/B | Existing Song playback action |
| `decrease_coarse` | A+DOWN | Decrease focused parameter by 16 |
| `increase_coarse` | A+UP | Increase focused parameter by 16 |
| `decrease_fine` | A+LEFT | Decrease focused parameter by 1 |
| `increase_fine` | A+RIGHT | Increase focused parameter by 1 |
| `down`, `up` | DOWN / UP | Select next/previous parameter, wrapping at the ends |
| `right`, `left` | RIGHT / LEFT | Horizontal field navigation (same field in the current single-column layout) |

FX bindings default to `event="press"`. The XML
exclusions retain the original modifier and playback priorities. The handler
checks `mixer`, `play_from_start`, `reset`, and `play` in that order; the first
match consumes the event. Value adjustments then consume the event before
field navigation. Each adjustment can be remapped independently.

The existing field code applies simultaneous adjustments in the order down,
up, left, right, clamping to 0–255 after each step. Navigation also retains the
existing field traversal order (down, up, right, left). A alone has no action
on these numeric fields and therefore has no separate binding. Reset restores
the parameter's default, not necessarily zero.

For example, replace `fx.increase_fine` with this entry to increase the focused
parameter using Y+RIGHT:

```xml
<BIND action="fx.increase_fine" keys="Y+RIGHT" exclude="X+B+R" event="press" />
```

## Table actions

Both Table screens share these bindings: the screen reached from Phrase and
the screen reached from Instrument. Most default to `event="press"`. Once the selector opens, its own bindings take over.

| Action (`table.` prefix) | Default | Effect in normal mode |
| --- | --- | --- |
| `previous`, `next` | B+LEFT / B+RIGHT | Previous/next table |
| `previous16`, `next16` | B+DOWN / B+UP | Move back/forward 16 tables |
| `cut` | B+A | Cut current cell; commands include their parameter |
| `select` | B+Y | Enter selection mode |
| `decrease_coarse`, `increase_coarse` | A+DOWN / A+UP | Open command selector on command columns; decrease/increase selected hexadecimal digit on parameter columns |
| `decrease_fine`, `increase_fine` | A+LEFT / A+RIGHT | Previous/next command on command columns; select higher/lower hexadecimal digit on parameter columns |
| `insert` | A alone | Existing last-value insertion action |
| `paste` | L+A | Paste clipboard and advance cursor by clipboard height |
| `parent` | X+UP | Return to Phrase or Instrument, depending on Table context |
| `view_left` | X+LEFT | From Instrument Table to Phrase Table; from Phrase Table to Mixer |
| `view_right` | X+RIGHT | From Phrase Table to Instrument Table |
| `play_from_start` | X+R | Existing modified Phrase playback action |
| `down`, `up`, `left`, `right` | Direction | Move cursor |
| `play` | R | Existing Phrase playback action |

The `coarse`/`fine` action names follow the other views, but Table's parameter
editor operates on hexadecimal digits rather than fixed +/-16 and +/-1 values.
The existing value/command editing routines and clipboard behavior are retained.

| Action (`table.selection_` prefix) | Default | Effect in selection mode |
| --- | --- | --- |
| `extend` | B+Y | Expand to full row, then full table on the next press |
| `interpolate` | B+X, without Y | Interpolate between endpoints of a single parameter-column selection |
| `copy` | B, without Y/X | Copy selection and return to its origin in normal mode |
| `cut` | A+Y, without B | Cut selection and return to its origin in normal mode |
| `parent` | X+UP, without A/B | Return to Phrase, preserving the existing behavior in both Table contexts |
| `play_from_start` | X+R, without A/B | Modified Phrase playback |
| `down`, `up`, `left`, `right` | Direction, without A/B/Y/X | Change selection endpoint |
| `play` | R, without A/B/Y/X | Phrase playback |

Normal-mode actions execute in the listed order, including multiple matching
actions. Default exclusions retain the previous B, A, X priority. Selection
mode is chosen at the start of a press event; entering selection does not also
extend it on that same event. The selection anchor is initialized on the next
press, as before. Releases between presses do not change the selection.

In selection mode, `extend`, `interpolate`, `copy`, and `cut` are checked in that
order and consume the event on the first match. The remaining selection actions
then follow the listed order. Unlike normal cursor movement, selection movement
is blocked by Y in the default configuration.

Use the `selection` group to change both the entry and extend gestures, or
set `table.select` and `table.selection_extend` to override them only in
Table. Use `selection_paste` to remap pasting in all four views, or
`table.paste` to override it in Table.

## Chain actions

Chain has normal, selection, pending-insert, and pending-clone states. Bindings
are considered in the state that already owns the gesture; changing a key does
not remove that state requirement. The bindings below default to `event="press"`
except the two explicit Mute/Solo release bindings.

| Action (`chain.` prefix) | Default | Effect in normal mode |
| --- | --- | --- |
| `previous_channel`, `next_channel` | B+LEFT / B+RIGHT | Find a populated neighboring channel in Song |
| `previous_chain`, `next_chain` | B+UP / B+DOWN | Find the previous/next populated Song row in the current channel |
| `cut` | B+A | Cut current cell |
| `begin_clone_selection` | L | Start selection |
| `begin_clone` | Y+B | Prepare a clone |
| `mute` | B+X | Toggle current channel mute |
| `decrease_coarse`, `increase_coarse` | A+DOWN / A+UP | Change phrase number by 16, or transpose by 12 semitones |
| `decrease_fine`, `increase_fine` | A+LEFT / A+RIGHT | Change focused value by 1 |
| `paste` | L+A | Paste clipboard and advance by its height |
| `insert` | A alone | Insert/remember last phrase; arm next-unused insertion on the phrase column |
| `solo` | A+X, without B | Toggle current channel solo |
| `song` | X+LEFT | Open Song |
| `phrase` | X+RIGHT | Open current phrase if the row is populated |
| `mixer` | X+DOWN | Open Mixer |
| `play_from_start` | X+R | Existing modified Chain playback action |
| `unmute_all` | X+Y | Unmute all channels |
| `down`, `up`, `left`, `right` | Direction, without A/B/X/Y | Move cursor |
| `play` | R, without A/B/X/Y | Existing Chain playback action |

| Action (`chain.selection_` prefix) | Default | Effect in selection mode |
| --- | --- | --- |
| `copy` | B alone | Copy and return to selection origin |
| `mute` | B+X | Existing channel mute action |
| `extend` | B+Y | Expand to both columns, then all rows |
| `decrease_coarse`, `increase_coarse` | A+DOWN / A+UP | Change selected values by 16 or 12 according to the current column when assigned a separate chord from selection movement |
| `decrease_fine`, `increase_fine` | A+LEFT / A+RIGHT | Change selected values by 1 when assigned a separate chord from selection movement |
| `cut` | A+Y | Cut selection and return to its origin |
| `solo` | A+X | Existing channel solo action |
| `song`, `phrase`, `mixer` | X+LEFT / X+RIGHT / X+DOWN | Same view navigation as normal mode |
| `play_from_start`, `unmute_all` | X+R / X+Y | Modified playback / unmute all |
| `down`, `up`, `left`, `right` | Direction, without A/B/X | Move selection endpoint; Y is allowed here, as before |
| `play` | R, without A/B/X | Loop the selected Chain rows |

Default exclusions retain B, A, X priority. Within the selected handler,
matching actions run in the table order (not XML order). Overlapping custom
bindings can therefore perform more than one action. Existing selection and
mute/solo state transitions are preserved, including their interaction.

### Chain sequences and release bindings

| Action (`chain.` prefix) | Default | State-specific role |
| --- | --- | --- |
| `next_unused` | Double A | Allocate the next unused phrase on the phrase column |
| `clone` | A+Y | After `begin_clone`, clone the current phrase |
| `edit_hold` | A held | Keep phrase-number editing pending until a later normal-mode press without this binding |
| `mute_release` | X still held, release event | Undo temporary mute when Mute mode is active |
| `solo_release` | X still held, release event | Undo temporary solo when Solo mode is active |

The shipped `chain.next_unused` uses `event="double"`. To restore the
untimed sequence, use `event="press" after="insert"`.

For cloning, hold Y, press B, release B, then press A while Y remains held.
Releases alone do not cancel the pending state. With separate gestures, a
different press returns to normal handling. Older files without `begin_clone`
retain the combined behavior in Song, Chain and Phrase. A chord configured
for `begin_clone_selection` arms cloning, and a subsequent non-clone press
starts selection. A short L tap always enters selection directly.
Chain does not have Song's deep-clone action.

After `next_unused` or `clone` matches, its configured required buttons are
removed before processing the remaining held buttons. This preserves the old
behavior with extra directions and prevents the completed gesture from also
inserting/pasting. The gesture is consumed even if no free phrase is available.

Change `next_unused` independently to allocate with a different gesture. The `selection` group updates `begin_clone_selection` and
`selection_extend`. Adjust `chain.clone` separately if the clone gesture
should use a different chord. Use `exclude` to avoid overlaps with other
actions.

`edit_hold` is an editing-state condition, not a data-changing action. The
existing allocator marks the final edited phrase as used on the next normal-mode
press without this condition, not on release. If moving value editing away from
A, update `edit_hold` to the new editing modifier too.

Mute/Solo release bindings work like their Mixer equivalents: release B/A first
while X remains held for a temporary action; release X first to latch it. When
moving the modifier, update the normal action, selection action, and corresponding
release binding. Other views retain their own bindings.

## Command selector

In Phrase, the command selector shows Seq FX above Inst FX.

The `command_selector.up`, `.down`, `.left` and `.right` bindings move the
highlight. The defaults are the corresponding directions. Table previews the
highlighted command. A confirms the selection (`command_selector.confirm`).
In Phrase, this is when the selected command is applied. B cancels
(`command_selector.cancel`) and restores the original command in Table.
All six bindings use `event="press"`. Overlapping chords resolve in the order
up, down, left, right, confirm, cancel. For example, holding A while pressing
an arrow moves the highlight and keeps the selector open.

## Startup project picker

The eight `project_picker.*` entries control the startup project list. UP/DOWN
select one entry and B+UP/DOWN moves by 20 entries with wraparound. LEFT/RIGHT
cycle through Load, New and Exit. A activates the highlighted button. B+A opens
the deletion confirmation for the selected entry. The prompt takes priority
over paging, which takes priority over activation and single-step navigation.
All bindings use `event="press"`.

## New project name

The `new_project.*` entries apply to both New and Save As. In the form, A activates
the focused name field or button (Random, Ok, Cancel). A+UP/DOWN increments or
decrements the current character. UP/DOWN switch between the name and buttons.
LEFT/RIGHT move the text cursor or the button selection.

Inside the on-screen keyboard, `keyboard_*` bindings take over. Arrows select a
key, A inputs it, B erases, and Y/X move the text cursor. R or the on-screen
OK key returns to the form. Choose Ok on the form to accept the name. Both
contexts use press events. Direction repeats retain the normal pad repeat rate.

## Confirmation dialogs

In dialogs with Ok, Yes, No or Cancel buttons, LEFT and RIGHT cycle through
the available answers. A accepts the highlighted answer. A Yes/No dialog opens
with No highlighted. If A and a direction arrive together, the dialog returns
the answer highlighted before that movement.

The three `message_box.*` press bindings each have a matching `_release`
entry. The original dialog also responds to keys still held when another key
is released. Releasing A alone leaves no keys held. To move confirmation to
L throughout the gesture, set both `message_box.confirm` and
`message_box.confirm_release` to `keys="L"`, keeping their event types.

## Sample import browser

The `sample_browser.*` entries control the file list and Listen, Import and Exit.
UP/DOWN move one entry and stop the preview. B+UP/DOWN move by one
page in the full-screen browser. The last row holds the three actions.
LEFT/RIGHT change the highlighted button. A activates it. A+UP/DOWN move first,
then perform the highlighted action on the new entry. This can import a file
when Import is highlighted.

R previews a file or opens a selected folder. R+UP/DOWN browse with
preview. R+RIGHT imports the selected file. X+LEFT (right shoulder,
`X+LEFT` in `sample_browser.parent_alt`) and R+LEFT both go up one
folder like `[..]` and stop at the sample library root.
The combined actions (for example
`preview_next`) have their own bindings and work independently of `preview`.
All entries use press events.

## Midi Options

Use `project.activate` (A) to open Midi Options from Project. The MIDI output
and CLOCK OUT rows use UP/DOWN for selection and the `project.edit_*` bindings
(A plus a direction). `record_options.back` (X+LEFT) and
`record_options.back_alt` (B) return to Project from MIDI Options,
Record Options and Settings.

CLOCK OUT is saved with the project. OFF disables synchronization messages,
CLOCK sends MIDI clock pulses, CLOCK + TRANSPORT also sends Start/Stop, and
TRANSPORT sends Start/Stop only. Clock pulses follow playback at 24 pulses per
quarter note. New projects inherit the MIDISENDSYNC startup setting.

## Recording on Linux X64

In Song, `song.record` (B+R) starts capture on an empty slot with playback
stopped and rendering disabled. Record Options opens from Project as a full-page
view and keeps P highlighted in the navigator. UP/DOWN select Channels,
Metronome, Metronome volume or Count in. A+LEFT/RIGHT change the selected value;
B or X+LEFT returns to Project (`record_options.*`). The former `record_options.toggle`
entry is still accepted in older shortcut files but no longer changes a value.

On Linux X64, open Settings from Project and use A+LEFT/RIGHT on Font to cycle
through Original, Digital, Monster and Pixel. A custom startup font is also
available in the cycle. The choice applies immediately and is restored from
`font_selection` beside the executable. B or X+LEFT returns
to Project. Settings shares these bindings with Record Options.

During count-in, R cancels. During capture, R stops and opens the take
decision. These are separate bindings (`record.cancel_count_in`, `record.stop`).
UP/DOWN select save, discard or record again, and A activates the selection.
A or B closes a recording error. All recording bindings use press events.
When changing a chord, remove its new required buttons from `exclude`.

## Sample editor

The `sample_editor.*` bindings apply inside the waveform editor.
B alone does nothing; X+LEFT (`sample_editor.back`) or the Exit field returns
to Instrument, asking before discarding unsaved edits.
B+A (`sample_editor.clear`) clears or resets the focused field, as described
in [SampleEditor.md](SampleEditor.md). The former `sample_editor.exit` binding
is ignored when loading older shortcut files.
R toggles sample preview, and Y cycles zoom.
In Song mode, X+R toggles playback across all song tracks through
`sample_editor.play_song`. UP/DOWN keeps the column between adjacent rows
and selects the leftmost field when crossing a blank row into another block.
LEFT/RIGHT steps between individual fields.
The four `edit_*` bindings (A plus a direction) adjust the focused value.
Slice to and +N use hexadecimal values: A+LEFT/RIGHT changes by 1 and
A+UP/DOWN changes by `10` hex (16 decimal). Mark numbers are also hexadecimal.
On the `@BPM` field beside Sel Beat, Left/Right changes the song tempo by
1 BPM and Up/Down by 10 BPM while holding A.

The shipped `sample_editor.tap` uses a short A tap on Slice to, Process,
Undo, Save As, Overwrite and Exit. On Sel Samp and Sel Beat, double A adds
a slice marker (`sample_editor.add_slice`). On Loop Start and End, double A
copies the corresponding selection boundary (`sample_editor.set_loop_boundary`).
These bindings are independent. Double taps on boundary fields do not delay
single taps on action fields.

## Validation and testing

Bindings absent from both the file and its configured groups use their compiled
defaults. Invalid XML, unknown actions, groups or attributes, duplicate action
or group entries, unknown/repeated button names,
empty key combinations, and required/excluded conflicts reject the complete
configuration. Startup then logs the problem and keeps the defaults.
Removing `shortcuts.xml` restores defaults on the next launch.

Run `bash tests/run_shortcuts_test.sh` from the repository root. This builds the
X64 application and tests the default and XML action masks against the original
Groove branch logic for all 1,024 pad states and both event types. It also checks
timing boundaries, multi-tap priority, selection chords, invalid configurations,
atomic rejection and release-mask
semantics. The shared selection tests compare shipped and compiled bindings,
check group overrides and exclusions, and exercise remapped Table and Phrase
handlers. The Mixer test compares all 1,024 pad states and both event types
against its old branch priorities, and invokes the real Mixer handler for
volume/filter/send editing, clearing, cursor movement, repeated input, both
Mute/Solo release orders, and changed bindings. It uses a stub window and audio
service; it does not exercise a displayed GUI, audio playback, or real controller
hardware. The FX regression compares the real handler with the frozen original
handler for every pad state and both event types on all five parameters, at
values 0, 100, and 255, using both XML and fallback defaults. It checks parameter
values, focus, view switching and captured playback requests, plus edited
bindings and repeat/release behavior. Playback requests are intercepted by the
test; no audio playback is performed. The Table tests compare binding resolution
for all 1,024 pad states, both event types and both editing modes, against the
old branch logic. Tests with the real handler cover hexadecimal digit editing,
selection expansion, interpolation, copy/cut/paste sequences, command-and-parameter
cutting, both Table navigation contexts, and edited bindings. Playback and modal
opening requests are intercepted; the command popup UI is not exercised.
Chain tests compare all pad states in normal/selection modes and the state-specific
binding predicates. Real-handler tests cover next-unused insertion, full phrase
cloning (including velocity and both command lanes), selection/clipboard sequences,
value editing and allocation, channel/Chain and view navigation, Mute/Solo release
orders, exhausted allocation, and remapped insert/clone gestures with remaining
buttons. Chain playback requests are intercepted rather than played.

Before proposing a PR, the human author must read the entire diff, test the
changed behavior on a real device (record hardware and OS), understand and be
able to explain the design, and take responsibility for investigating later
regressions. Other supported platform builds and device tests remain required.
