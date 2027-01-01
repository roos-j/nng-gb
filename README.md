# Natural Number Game – GB edition

[![Build](https://github.com/roos-j/nng-gb/actions/workflows/pages.yml/badge.svg)](https://github.com/roos-j/nng-gb/actions/workflows/pages.yml)

This is an interpretation of Lean's [Natural Number Game](https://github.com/leanprover-community/NNG4) for the Game Boy.

[Play in the browser](https://roos-j.github.io/nng-gb/) · [Watch the trailer](https://roos-j.github.io/nng-gb/trailer.html) · [Download the ROM](https://github.com/roos-j/nng-gb/releases/latest)

<p>
<img src="docs/screenshots/cover.png" alt="The cartridge" height="149">
<img src="docs/screenshots/title.png" alt="Title" width="165">
<img src="docs/screenshots/gatekeeper.png" alt="Herr K." width="165">
<img src="docs/screenshots/dialogue.png" alt="The Count" width="165">
<img src="docs/screenshots/proof.png" alt="Proof" width="165">
<img src="docs/screenshots/result.png" alt="Result" width="165">
<img src="docs/screenshots/sandbox.png" alt="Sandbox" width="165">
<a href="https://roos-j.github.io/nng-gb/trailer.html"><img src="docs/screenshots/trailer.png" alt="Watch the trailer" width="165"></a>
</p>

## Features

- original nine worlds from NNG4 with original texts, except for minor modifications and some added levels and tactics to prepare for added worlds
- two additional worlds
- 8-bit arrangements of classical music and sound effects
- coins, tactic shop, progress tracking
- an animated world with NPCs
- sandbox mode with a full Lean 4 kernel checker

This project started with the question whether the classic Game Boy (DMG) could reasonably run a Lean 4 kernel checker. It can, and much more.
Of course silly questions such as this can now be answered quite easily with AI.
Hardware parameters are tight: a 4 MHz Z80-like 8-bit processor, 8 KB internal RAM + additional cartridge RAM in 8 KB banks.

The ROM is playable on a physical device, just flash it to a 1MB MBC5 cartridge with 128 KB RAM.

While the game levels are running on a bespoke engine tailored to requirements of the game, the game also contains a "sandbox mode" which allows the player to write programs using some reasonable subset of Lean 4's language features, which can then be checked on-device by a full Lean 4 kernel. In particular, one can inspect all the underlying code for the game.

## Build

With Git and Python 3 on Windows, Linux or macOS:

```
git clone https://github.com/roos-j/nng-gb
cd nng-gb
python src/gb/build.py --get-gbdk
```

(`python3` on Linux and macOS.) This downloads the compiler, [GBDK-2020](https://github.com/gbdk-2020/gbdk-2020), into the folder `ext` and builds the ROM, `src/gb/nng4.gb`.

[BUILDING.md](BUILDING.md) has the options, help with problems, and what the tests, the web page and the trailer need.

## Use of AI

This project was made using Claude Code Opus 5.5, 5.6, and Codex GPT-6.3 Astra.

Detailed notes on most of the development process are recorded in [instructions.md](instructions.md). Some additional work was done without being recorded there.

## Credits

Based on the [Natural Number Game (NNG4)](https://github.com/leanprover-community/NNG4) by Kevin Buzzard, Jon Eugster and contributors. Adapted and modified for the Game Boy, with additional texts, levels and worlds added.

This project is not affiliated with or endorsed by Nintendo in any way.
