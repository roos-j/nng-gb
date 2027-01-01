# Natural Number Game – GB edition

Lean's [Natural Number Game](https://github.com/leanprover-community/NNG4) for the Game Boy.

[![Title screen](docs/screenshots/title.png)](https://roos-j.github.io/nng-gb/) ![The island](docs/screenshots/island.png)

**[Play in the browser](https://roos-j.github.io/nng-gb/)** · [Download the ROM](https://github.com/roos-j/nng-gb/releases/latest)

The original worlds and more: Divisibility World and the Temple of Primes, which ends with Euclid's theorem.

![Herr K. before the clouds](docs/screenshots/gatekeeper.png) ![The Count says: From falsehood, anything follows. Except good manners.](docs/screenshots/dialogue.png)

Prove theorems, earn coins, and spend them on new tactics.

![Euclid's theorem, almost proved](docs/screenshots/proof.png) ![A perfect score](docs/screenshots/result.png)

In the sandbox you can write Lean 4, checked by a kernel on the Game Boy.

![The sandbox](docs/screenshots/sandbox.png)

## Controls

| Game Boy | Keyboard | |
|---|---|---|
| D-pad | Arrows | Move |
| A | X | Choose |
| B | Z | Back, undo |
| SELECT | Shift | Help and hints |
| START | Enter | Menu |

The browser version saves in your browser. The ROM needs an emulator or cartridge with MBC5 and 128 KB of RAM.

## Build

Put [GBDK-2020](https://github.com/gbdk-2020/gbdk-2020) on your PATH and run `gb/build.sh` (needs Python 3).

## Credits

Based on the Natural Number Game (NNG4) by Kevin Buzzard, Jon Eugster and contributors. Adapted for the Game Boy: texts shortened and edited, levels and worlds added.
GB edition directed by JR, made with Claude.

[Apache 2.0](LICENSE) · [Third-party notices](THIRD_PARTY.md) · Not affiliated with or endorsed by Nintendo.
