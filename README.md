# Natural Number Game – GB edition

This is an interpretation of Lean's [Natural Number Game](https://github.com/leanprover-community/NNG4) for the Game Boy.

Some features:

- original nine worlds from NNG4 with original texts, except for minor modifications and some added levels and tactics to prepare for added worlds
- two additional worlds
- 8-bit arrangements of classical music and sound effects
- coins, tactic shop, progress tracking
- an animated world with NPCs
- sandbox mode with a full Lean 4 kernel checker

This project started with the question whether the game boy could reasonably run a Lean 4 kernel checker (it can, and much more).
Of course silly questions such as this can now be answered quite easily with AI.
Hardware parameters are tight: a 4 MHz Z80-like 8-bit processor, 8 KB internal RAM + slower cartridge RAM up to 128 KB.

While the game levels are running on a bespoke engine tailored to requirements of the game, the game also contains a "sandbox mode" which allows the player to write programs using some reasonable subset of Lean 4's language features, which can then be checked on-device by a full Lean 4 kernel. In particular, one can inspect all the underlying code for the game.

[Play in the browser](https://roos-j.github.io/nng-gb/)

[Watch the trailer](https://roos-j.github.io/nng-gb/trailer.mp4)

[Download the ROM](https://github.com/roos-j/nng-gb/releases/latest) (needs an emulator, or physical device)

Screenshots:
<img src="docs/screenshots/title.png" alt="Title" width="24%">
<img src="docs/screenshots/island.png" alt="Island" width="24%">
<img src="docs/screenshots/gatekeeper.png" alt="Herr K." width="24%">
<img src="docs/screenshots/dialogue.png" alt="The Count" width="24%">
<img src="docs/screenshots/proof.png" alt="Proof" width="24%">
<img src="docs/screenshots/result.png" alt="Result" width="24%">
<img src="docs/screenshots/sandbox.png" alt="Sandbox" width="24%">

## Controls

| Game Boy | Keyboard | |
|---|---|---|
| D-pad | Arrows | Move |
| A | X | Choose |
| B | Z | Back, undo |
| SELECT | Shift | Help and hints |
| START | Enter | Menu |

The browser version saves in your browser. 

The ROM needs an emulator, or can be flashed to an MBC5 cartridge with 128 KB RAM.

## Build

Put [GBDK-2020](https://github.com/gbdk-2020/gbdk-2020) on your PATH and run `src/gb/build.sh` (needs Python 3).

## Credits

Based on the [Natural Number Game (NNG4)](https://github.com/leanprover-community/NNG4) by Kevin Buzzard, Jon Eugster and contributors. Adapted and modified for the Game Boy, with additional texts, levels and worlds added.

This GB edition was made using Claude Code Opus 5.5, 5.6, and Codex GPT-6.3 Astra.

This project is not affiliated with or endorsed by Nintendo in any way.
