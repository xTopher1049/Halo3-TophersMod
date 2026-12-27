 // The bots' levels, in the place of three functions that nothing in the game calls (0xf95698 to 0xf959cc: the game has them built
 // into their callers). The first four stand at the start of what the lobby's menus ask about its bots: the helper's version when it
 // is loaded, else what stood there. 28 bytes each (BOTS_ORIG, tuning.c).
.macro go n, plain
 adrp x16, pad
 ldr x16, [x16, #0x478]
 cbz x16, \plain
 ldr x16, [x16, #(8*\n)]
 br x16
.endm
.macro hook n, back, first:vararg
 go \n, 1f
1: \first
 b \back
.endm
.globl start, bots_name, bots_next, bots_sway, bots_first, bots_team, bots_keep, bots_rate, bots_gpu, bots_due, bots_ready, bots_felt, bots_help
start:
 hook 22, a_f945e4, sub sp, sp, #0x160
 hook 23, a_f95434, str x30, [sp, #-0x40]!
 hook 24, a_f959d0, sub sp, sp, #0x150
 hook 25, a_f95fe0, sub sp, sp, #0xf0
 // In place of `add x3, x9, x8` (0xf9674c), a bot's difficulty in the box for one player: x22 the bot, x0 and x2 are arguments too.
bots_name: go 26, 1f
1: add x3, x9, x8
 ret
 // In place of `ldr w8, [x21, #8]` (0xf969f8), where that box goes on to the next: x21 the bot. The helper's goes on at 0xf96a24.
bots_next: go 27, 1f
1: ldr w8, [x21, #8]
 ret
 // In place of `str s0, [sp, #0x1c0]` (0xfb3650), how far a bot's aim sways: x22 its player, x0 an argument of the call that follows.
bots_sway: go 28, 1f
1: str s0, [sp, #0x1c0]
 ret
 // In place of `mov w8, #2` (0xf8f0e8), the difficulty of all bots as the lobby is first set up: Normal, or the level last chosen.
bots_first: go 29, 1f
1: mov w8, #1
 ret
 // In place of `str w8, [x21, #0xc]` (0xf96a88), the team that box puts a bot on next, one of two: x21 the bot.
bots_team: go 30, 1f
1: str w8, [x21, #0xc]
 ret
 // In place of `ldur w22, [x23, #0x1c]` (0xf913d0), the team of its own that a bot plays for: x23 the bot, less 0x10.
bots_keep: go 31, 1f
1: ldur w22, [x23, #0x1c]
 ret
 // In place of a call of 0x10cb82c (0x10cb9e0): the frame rate limit, or with VSync the rate that keeps to the screen.
bots_rate:
 stp x29, x30, [sp, #-16]!
 bl a_10cb82c
 ldp x29, x30, [sp], #16
 go 32, 1f
1: ret
 // In place of `str s0, [x27, #0xecc]` (0x1083010), the GPU's time for a frame.
bots_gpu:
 str s0, [x27, #0xecc]
 go 33, 1f
1: ret
 // In place of `str xzr, [x19, #0x1720]` (0x1102d98), as a frame goes to the screen.
bots_due:
 str xzr, [x19, #0x1720]
 go 34, 1f
1: ret
 // In place of `cmp w0, #0x3e7` (0xb0f0c4), a frame drawn and about to wait: w0 the frame rate limit, above 999 it does not.
bots_ready:
 stp x29, x30, [sp, #-16]!
 bl 2f
 ldp x29, x30, [sp], #16
 cmp w0, #0x3e7
 ret
2: go 35, 1f
1: ret
 // In place of `ldr d1, [x0, #0x80]` (0x940918), as a player's rumbles are added up: x0 the list of them, d1 what there is besides.
bots_felt:
 ldr d1, [x0, #0x80]
 go 36, 1f
1: ret
 // In place of two calls of 0x88d798 (0x88e06c, where a shot goes, and 0x88ebfc, the stick and the reticle's color): how far aim assist reaches.
bots_help: go 37, 1f
1: b a_88d798
