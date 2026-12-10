# Building PSO2-Nova from this repository

This repository holds PSO2-Nova's source: setup, the engine and the localization tools. It does not hold the game,
Sony's firmware, saves or builds, and never should: every player builds from their own copy of the game.

It also leaves out large tools that come unchanged from the upstream release: `engine\python`, `engine\toolchain`,
`engine\release\ffmpeg.exe` and `engine\release\ffmpeg-6.1.1.tar.xz`. To build:

1. Extract Phantasy Star Nova Recomp **0.1.0 Beta 4** (https://github.com/aggc01/phantasy-star-nova-recomp/releases).
2. Copy this repository's files over it, replacing what is there.
3. Run `Setup Phantasy Star Nova.exe` as usual.

`sync-from-build.ps1` copies the source from the build folder this repository sits in (`..\..`) into the repository,
before a commit.