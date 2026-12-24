# Boot, tasks and interrupts

Read from the code at `$00:8000-$00:81D6` and the RAM block at `$08:8000-$08:85DD`. Code at `$7E:2000-$7E:25DD` runs from RAM. Its ROM copy is at `$08:8000` plus the same offset.

## Vectors

The ROM vectors point into low RAM, where boot writes `JML` instructions copied from `$06:8075`.

| Vector | RAM | Goes to |
| --- | --- | --- |
| Native NMI | `$1FEF` | `nmi_handler`, `$7E:2000` |
| Native IRQ | `$1FF3` | `irq_idle`, `$7E:23C0`, until the game changes it |
| Reset | none | `reset`, `$00:8000` |
| All others | `$1FF7` | `crash_loop`, `$00:80F2` |

The game changes the IRQ target by writing `$1FF4-$1FF5`:

- `irq_idle` is a `NOP` and a branch to itself. `$00:885F` selects it and sets `SEI`.
- `irq_split_screen` (`$7E:2468`) is selected by `$07:8000`, one byte at a time.

## Reset

`reset` runs with interrupts off:

1. `cx4_setup` (`$00:80BE`) points the Cx4 at its program at `$02:8000` and sets its vectors.
2. `cx4_copy_stubs` (`$00:CE41`) copies 0x14F bytes from `$00:CCF2` to `$7E:2680`.
3. The interrupt block goes from `$08:8000` to `$7E:2000`, and the vectors go to `$1FEF`.
4. The list at `$06:8000` sets the hardware registers. Each entry is a byte, a 16-bit address, then the values. The byte is the number of registers times two. If its low bit is set, each register gets two values in a row. A zero byte ends the list.
5. `$0000-$1FDD` is cleared, and each task slot gets its stack from the seven words at `$06:8067`.
6. `task_boot` (`$00:81D7`) is started in slot 0, NMI is turned on, and the scheduler runs.

## Tasks

The game is a set of cooperative tasks. Slot `n` is 0x10 bytes at `$30 + n * $10`:

| Offset | Meaning |
| --- | --- |
| `+0` | State: 0 free, 1 start, 2 waiting, 3 running |
| `+1` | Frames left to wait |
| `+2` | Start address, in bank `$00` |
| `+4` | Saved stack pointer |
| `+6` | Stack top |

| Slot | RAM | Stack top | Tasks |
| --- | --- | --- | --- |
| 0 | `$30` | `$013F` | `task_boot`, then the main game loop |
| 1 | `$40` | `$017F` | `$00:931A`, `$00:AD38` |
| 2 | `$50` | `$01BF` | `$00:93A8`, `$00:B101` |
| 3 | `$60` | `$01FF` | `$00:E6B3` |
| 4 | `$70` | `$023F` | `task_fade_in`, `task_fade_out` |
| 5 | `$80` | `$027F` | `$00:9371` |
| 6 | `$90` | `$02BF` | `$00:B25E`, decompression |

`scheduler` (`$00:80F8`) uses the stack at `$02FF` and waits until `$09CE` is not zero. An interrupt does that once per frame. It then walks slots 0 to 5:

- state 1: load the slot's stack and jump to the start address;
- state 2: take one off the wait. At zero, restore the stack and return into the task;
- anything else: next slot.

After slot 5 it clears `$09CE`, so the frame counts as done, and then looks at slot 6. State 1 starts it. State 2 resumes it at once without looking at the wait. So slot 6 is a background task that uses the time left over in a frame.

| Routine | Use |
| --- | --- |
| `task_start` `$00:81A0` | Start address in A, slot offset in X. The long form is `$00:81AC` |
| `task_stop` `$00:81B6` | Frees the slot at offset X |
| `task_stop_mask` `$00:81BD` | Frees every slot whose bit is set in A |
| `task_end` `$00:8157` | The running task frees its own slot |
| `task_yield` `$00:815F` | Waits one frame |
| `task_wait` `$00:816B` | Waits A frames. The long form is `$00:8180` |
| `task_yield_if_late` `$00:8184` | For slot 6: returns at once unless NMI has set bit 7 of `$09CE` |

`task_yield` and `task_wait` keep X, Y and the flags and lose A. `task_yield_if_late` also makes A 8-bit and changes N, V and Z.

The data bank and direct page are not saved. A task wakes up with whatever the last task left, so nearly all tasks wait only while the data bank is `$06`. The intro scenes in banks `$18` and `$19` do not. The logs show `$00:B293` and `$00:B30E` waking with bank `$18`; both set the bank again on the next instruction.

## NMI

`nmi_handler` saves the registers, sets the data bank to `$06`, turns the screen off, and then:

1. calls `nmi_dispatch`, which picks a mode from `$09D1`;
2. sends one sound command, unless this is a lag frame;
3. sets `$09CE` to `$FF` and clears `$09D0`;
4. reads the joypads.

A lag frame is one where the tasks have not finished: `$09CE` or `$09D0` is not zero on entry. No write other than the clear was found for `$09D0`.

| `$09D1` | Mode |
| --- | --- |
| 0, 2 | Normal: video updates, HDMA on from `$C4`, and, when `$C4` is not 0, a copy of 0x50 bytes from `$0952` to `$0902`. All of it is skipped on a lag frame |
| 4 | `nmi_mode_split`: video updates even on a lag frame, only BG3 shown, all scrolls zero, `$80` in `$09D2`, and an IRQ set for line `$47` |

`$09D5` would force mode 4. No write to it was found, and no place that sets `$09D1` to 4 was found. `$00:9008` and `$00:996F` copy `$D6` there.

Video updates, in order:

| Routine | Source | Destination |
| --- | --- | --- |
| `nmi_upload_oam_palette` | `$6000`, or `$7F:C040` when `$1F6A` is set | OAM, 0x220 bytes |
| | `$0300`, when `$A1` is set | All palettes |
| | `$0420`, when `$A2` is set | 0x60 bytes from colour `$90` |
| | `$B5-$C0`, `$C5-$CF`, `$1FAC` | Scroll, window, colour maths, mode and mosaic registers |
| | `$08D1`, seven records of 7 bytes | HDMA channels 7 to 1. The enable mask is built in `$C4` |
| `nmi_upload_vram` | `$7E:25DC`, one bit of `$A3` per area | Fills VRAM areas with one byte pair, because the DMA source stays still |
| | `$0500`, `$A4` bytes used | Queue of DMAs: VRAM mode, address, size, 24-bit source |
| | `$0600`, `$A5` bytes used | Queue with the data inline: VRAM mode, address, one size byte, data |
| | `$7E:F000`, `$A6` bytes used | The same format |
| `nmi_upload_big` | `$00:6300`, when `$1F67` is set | 0x900 bytes to the VRAM address in `$1F73` |

Each queue hangs the game on purpose if it overflows.

Bits of `$A3`: 0 fills VRAM `$5000`, 1 `$5800`, 2 `$0800`, 3 `$6000`, 4 `$5A60`, 5 `$5E60`. The first three are 0x1000 bytes, the fourth 0x400, the last two 0x300.

## IRQ

`irq_split_screen` runs with the NMI off, and does its work. `$1FDA` counts the interrupts:

- even, at line `$20` the first time and `$0E` after that: wait for horizontal blank, set the brightness from `$B4`, and add one to `$09CE`, which lets the scheduler run. The next one is at line `$BE`;
- odd, at line `$BE`: wait for horizontal blank, turn the screen off, copy the display registers, read the joypads, copy 0x2800 bytes from `$7E:B000` to VRAM `$6000` if `$1FDB` is set, then send palettes and scroll. The next one is at line `$0E`.

## Joypads

`read_joypads` waits for the automatic read to end. A value with any of its low four bits set counts as no buttons.

| | Pad 1 | Pad 2 |
| --- | --- | --- |
| Held | `$A8` | `$AE` |
| Held last frame | `$AA` | `$B0` |
| New this frame | `$AC` | `$B2` |

Pad 1 is left alone while the low byte of `$1F63` is not zero.

## Sound queue

`sound_queue` (`$00:8507`) and its variants add a command and a parameter at `$09A2`: 16 pairs, write position `$09D3`. `nmi_send_sound` sends one pair per frame from read position `$09D4`:

- it sends only when `APUIO2` equals the counter in `$7E:FFFE`, then adds one to the counter;
- the parameter goes to `APUIO1` and the command to `APUIO0`;
- commands `$F0` to `$FD` also clear `APUIO2` and put the parameter in `APUIO3`;
- commands `$FE` and `$FF` clear `APUIO2` and put 2 in `APUIO3`; `APUIO1` keeps the parameter.

`$00:851E` works out the parameter from how far the object is from the player: half of `$05 - $09DD`, held between -127 and 127.
