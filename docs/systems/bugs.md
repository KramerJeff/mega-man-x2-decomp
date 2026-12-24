# Bugs of the original game

Kept in the C port, because the disassembly shows them.

| Routine | What it does wrong |
| --- | --- |
| `light_hologram_vanish` | Plays command `$F1` with whatever is in Y as its parameter. |
| `light_capsule_wait` | The same. |
