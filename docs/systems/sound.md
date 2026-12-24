# Sound

The sound CPU (SPC700) has its own 64 KB of RAM. The game sends it the driver, songs, effects and samples through ports `$2140-$2143`. The driver is a later version of the one in Mega Man X: 2,559 of its 2,783 bytes are the same.

## Uploads

`sound_upload_table` (`$09:8000`) has 100 entries, `$00` to `$63`; `$03` to `$10` are empty. An entry is a distance from the start of bank `$09` (`docs/systems/data_formats.md`). An upload is a list of blocks: a size, a sound RAM address and the bytes. A size of 0 ends it, and the word after that is where to start running, used only by upload `$00`.

`sound_upload` (`$00:837B`) sends one. `A` is the number and `Y` the command that makes the driver listen. It waits for `$BBAA` on ports 0 and 1, then sends each byte with a counter and waits for the counter to come back.

| Upload | Holds | Sound RAM |
| --- | --- | --- |
| `$00` | driver and echo presets | `$02C0`, `$0DA0` |
| `$01` | sound effects every stage has | `$1870` |
| `$02` | samples every stage has: directory, instruments, samples | `$3900`, `$39C8`, `$3AF4` |
| `$11-$4C` | one song each | `$0DD0` |
| `$4D-$56` | one extra sample each | from `$39A8`, `$3AC4`, `$9804` |
| `$57-$63` | extra effects for a stage or boss | `$1952`, `$3400` |

`$2A` and `$32` to `$4C` are silent songs of 18 bytes.

`tools/sound.py` turns all of it into source. Each block is written with asar's `base`, so its labels are sound RAM addresses: `spc_12_track_0E3A` is a track of upload `$12`. The `sound` hint says which kind of block each sound RAM address holds.

## Playing a song

`sound_play_song` (`$00:8465`) takes a song number from `$10` to `$31`. `song_record_offsets` gives the place in `song_records`: the song's upload, then the uploads it needs, then `$FF`. The extra uploads go first with command `$F9`, then the song with `$FA`, which also starts it. The upload number of the loaded song is kept in `$7E:FFFD`. Song `$2B` plays upload `$19` with other samples.

Bosses with their own effects send them with `sound_upload_long` (`$00:849D`).

`sound_load_samples_fade_in` loads the samples only and fades in the song already there. Nothing calls it.

## Commands

`sound_queue` and its variants add a command and a parameter to the queue; see `boot_and_interrupts.md`. In the driver, `$048D` runs the command.

| Command | Does | Queued by |
| --- | --- | --- |
| below `$F0` | plays that effect; the parameter is the pan, 0 in the centre | `sound_queue`, `sound_queue_at_object_long` |
| `$F0` | stops everything | `sound_stop_all` |
| `$F1`, `$F2` | stop the effects, or the music | |
| `$F3`, `$F4` | pause the music and carry on; effects still play | |
| `$F5`, `$F6` | fade in, fade out | `sound_fade_out` |
| `$F7`, `$F8` | stereo, mono | |
| `$F9`, `$FA` | listen for an upload; `$FA` then starts the song | `sound_upload` |
| `$FB` | starts the loaded song again | `sound_play_song` |
| `$FC`, `$FD` | change the tempo, or the pitch, of the music | |
| `$FE`, `$FF` | raise, or lower, the music to a level | `sound_raise_music`, `sound_lower_music` |

`sound_queue_at_object_long` sets the pan from the object's X position less the player's (`$09DD`), halved and held to -127 to 127.

## Effects

The effect block starts with a count, a volume used to scale the music, and a pointer per effect, high byte first. The driver takes the count away from a number until it is below it.

Upload `$01` has room for 128 pointers, but its count is 128 and only 96 are set. The 16 from number `$70` on, at `$1952`, are filled in by uploads `$57` to `$63`. Each of those also has its own unused header and pointer list at `$3400`, with the same pointers.

An effect is a priority, then eight track pointers, one per voice. A voice takes the new effect only if its priority is at least that of the one it is playing. A track that starts with `$17` leaves the voice alone.

## Tracks

A song is eight track pointers, voice 7 first. A byte of `$20` or more is a note: the top 3 bits pick a length from `$08A4`, from `$089D` for triplets, or from `$08AB` for a dotted note; the low 5 bits are the pitch, 0 being a rest. A byte below `$20` is a command. Its handler is in the table at `$08F0`.

| Byte | Arguments | Does |
| --- | --- | --- |
| `$00-$03` | 0 | flips triplets, flips slur, dots the next note, flips two octaves up |
| `$04` | 1 | sets those flags together |
| `$05` | 2 | tempo |
| `$06` | 1 | how much of a note is held |
| `$07` | 1 | volume |
| `$08` | 1 | instrument |
| `$09` | 1 | octave |
| `$0A`, `$0B` | 1 | transposes the song, or the voice |
| `$0C` | 1 | fine tuning |
| `$0D` | 1 | slide speed |
| `$0E-$11` | 3 | loop: count, address |
| `$12-$15` | 3 | leave the loop on its last pass: flags, address |
| `$16` | 2 | jump |
| `$17` | 0 | end |
| `$18` | 1 | pan |
| `$19` | 1 | song volume |
| `$1A` | 2 | vibrato and tremolo |
| `$1B` | 2 | echo preset |
| `$1C` | 1 | echo for this voice |
| `$1D` | 1 | release |
| `$1E`, `$1F` | 1 | nothing |

The walk from the pointers reaches every track byte but the end bytes after a jump, the odd byte at the end of a block and 33 bytes in one upload.

## Samples and instruments

The directory at `$3900` has a start and a loop address per sample. An instrument is 6 bytes at `$39C8`: sample, envelope (3), pitch (2, high byte first). Samples are in the chip's own 9-byte blocks; bit 0 of the first byte marks the last block.
