# FX commands

Phrase, Table and the command selector show three-character labels. Parameters retain all four hexadecimal digits. Project files keep the original command IDs.

| Command ID | Display |
| --- | --- |
| `ARPG` | `ARP` |
| `DLAY` | `DLY` |
| `GROV` | `GRV` |
| `HOP` | `HOP` |
| `IRTG` | `IRT` |
| `KILL` | `KIL` |
| `LEGA` | `LEG` |
| `PFIN` | `PFN` |
| `PTCH` | `PIT` |
| `RTRG` | `RTG` |
| `STOP` | `STP` |
| `TABL` | `TBL` |
| `TMPO` | `BPM` |
| `CRSH` | `CRS` |
| `FBMX` | `FBM` |
| `FBTN` | `FBT` |
| `FCUT` | `CUT` |
| `FLTR` | `FLT` |
| `FRES` | `RES` |
| `LPOF` | `LOF` |
| `MCHD` | `MCH` |
| `MDCC` | `MCC` |
| `MDPG` | `MPG` |
| `MVEL` | `MVL` |
| `PAN` | `PAN` |
| `PLOF` | `POF` |
| `VOLM` | `VOL` |
| `----` | `---` |

## Phrase playback

Each step has three FX slots. The player processes FX1, FX2 and FX3 from left to right. The first HOP sets the jump target. The last DLY sets the note delay using its own parameter.

Projects saved without FX3 open with an empty third slot. Older versions can discard FX3 when saving a project.
