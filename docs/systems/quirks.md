# Oddities in the original code

These are in the ROM itself. The disassembly keeps them, and the C port must copy them.

## An 8-bit load read as 16-bit: `$07:E5C4`

`$07:E5C4` can reach `$08:D752` with a 16-bit A. The `LDA #$00` at `$08:D797` then takes three bytes and swallows the `RTL` after it. The CPU runs the bytes at `$08:D7A1` and `$08:D7A3` from the wrong position before it recovers. The logs show it happening. Those two addresses are the only logged instructions the disassembly does not show as code.

## A missing flag restore: `$03:A601`

`$03:A601` returns with an 8-bit A when no object slot is free, and with a 16-bit A otherwise. The code after the call is written for 16 bits.

## Leftover calls: `$01:FBD8`

The object at `$01:FBD8` has five calls (at `$01:FC2B`, `$01:FC2E`, `$01:FC31`, `$01:FC34`, `$01:FC4C`) to addresses that now hold unrelated code or data: `$01:DC64`, `$01:DDF6`, `$01:DEE9`, `$01:DF05`, `$01:DC9C`. They are listed as `stale_calls` in `config/hints.yaml`, and no log has reached them.

## Unused routines

About 1,000 instructions are never reached from the vectors. They are listed as `unused_code` in `config/hints.yaml`. `python -m tools.unused_code` finds them: a gap between routines counts only if every byte of it decodes as complete routines whose calls and branches land on real code. Where such a routine reads data through the data bank, the bank `$06` is an assumption.
