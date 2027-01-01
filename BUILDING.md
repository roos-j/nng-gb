# Building

## The ROM

You need [Git](https://git-scm.com) and [Python](https://www.python.org/downloads/) 3.8 or newer. On Windows use PowerShell or any other terminal:

```
git clone https://github.com/roos-j/nng-gb
cd nng-gb
python src/gb/build.py --get-gbdk
```

On Linux and macOS the command is `python3` instead of `python`.

The ROM is `src/gb/nng4.gb`. Open it in a Game Boy emulator, or put it on a flash cartridge (MBC5, 1 MB ROM, 128 KB RAM).

`--get-gbdk` downloads the compiler, [GBDK-2020](https://github.com/gbdk-2020/gbdk-2020) 4.3.0, into `ext/gbdk` if it is not there yet. Nothing is installed outside this folder.
To use a GBDK you already have, set `GBDK_HOME` to its folder (the one with `bin` in it), or put its `bin` on the PATH, and leave `--get-gbdk` out. `GBDK_HOME` comes first, then `ext/gbdk`, then the PATH.

The first build compiles everything and takes a few minutes. After that, only what changed is compiled.

| Option | |
|---|---|
| `-j N` | compile N files at a time (normally all processor cores but two) |
| `-v` | show the compiler's warnings; there are some, and they are harmless |
| `--release` | raise the number in `src/gb/BUILD`, build, and write `nng-gb-build-N.gb` at the top of the repository |

`src/gb/build.sh` and `src/gb/release.sh` do the same from a Unix shell.

## If something goes wrong

- **"Python was not found", or the Microsoft Store opens:** Windows has a placeholder by that name. Install Python from python.org with "Add python.exe to PATH" ticked, and open a new terminal. `py src/gb/build.py` may work, too.
- **"GBDK-2020 is missing":** add `--get-gbdk`, or check `GBDK_HOME`.
- **The download fails:** get the archive for your system from the [GBDK releases](https://github.com/gbdk-2020/gbdk-2020/releases/tag/4.3.0) and unpack it in `ext`, so that there is a folder `ext/gbdk/bin`.
- **"BANK OVERFLOW":** the ROM consists of banks of 16 KB, and one is too full. This happens after changes of the code, as many are almost full, or with another version of GBDK.

## Everything else

The ROM needs none of this: the C files that are generated from levels, texts, pictures and music are in the repository (`src/gb/generated/`).
These parts are developed on Linux. On Windows, use [WSL](https://learn.microsoft.com/windows/wsl/install), as many of the scripts expect a folder `/tmp`.
All Python commands run from the top of the repository.

| To do this | you also need |
|---|---|
| run the tests | the Python packages, NNG4 |
| change levels, texts, pictures or music | the Python packages, NNG4; for the title and the credits TeX |
| make the web page | binjgb |
| make the trailer | the Python packages, NNG4, TeX, ffmpeg |
| run the random checks in `tests/fuzz` | gcc; for some of them Lean 4 |

**Python packages**

```
python3 -m pip install pyboy==2.9.0 numpy pillow
```

**NNG4**, the original game, at the version the levels come from. The last line writes our levels into it:

```
git init ext/nng4
git -C ext/nng4 fetch --depth 1 https://github.com/leanprover-community/NNG4.git e32d568da864ea82931023609f6f9fff833e7db5
git -C ext/nng4 checkout FETCH_HEAD
python3 -m src.levels.mk
```

**binjgb**, the emulator in the web page: `git clone https://github.com/binji/binjgb ext/binjgb`

**TeX and ffmpeg** on Debian or Ubuntu: `sudo apt-get install texlive-base ffmpeg`. Of TeX only the Computer Modern and AMS fonts are used.

The commands, once the ROM is built:

| | |
|---|---|
| `sh tests/run_all.sh` | all the tests (20 minutes); `python3 -m tests.gb_house` runs a single one |
| `python3 -m src.gb.generate.gen` | writes levels and texts to `src/gb/generated/`; the other generators are beside it, build again afterwards |
| `python3 -m web.build_web` | puts the ROM into the web page, `docs/index.html` |
| `python3 -m trailer.record`, then `python3 -m trailer.make` | films and makes the trailer (about ten minutes) |

[CLAUDE.md](CLAUDE.md) explains in detail how the parts fit together and which generators to run after which change.
