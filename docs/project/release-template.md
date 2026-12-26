{summary}

## Changes

{changes}

## Tested before publishing

{tested}

## Install

- Windows 10/11 x64: unpack the zip into a folder and run `mkw-together.exe`. A Vulkan 1.3 GPU and about 30 GB free.
  Open **Game files**, point it at your own dump of Mario Kart World 1.0.0, 1.8.0 or 1.9.0 (its `exefs/` and `romfs/`, or one
  `.nup` or `.nx` file) and press **Set up**. Nothing of the game ships here: the setup builds it on your machine and
  downloads NVIDIA's `nvdisasm` and `ptxas` (pinned by sha256; 126 MB) to describe the shader encoding.
- A processor without AVX2 (AMD FX, Intel before Haswell): the zip whose name ends in `-noavx2`; the start screen then keeps updating from that package.
- Steam Remote Play Together: `steam_api64.dll` is in the zip, next to the exe. The set-up (App ID, Steam launch options
  `"...\mkw-together\mkw-together.exe" %command%`) is in this repository's README.
- The zip and the `mkw-together.exe` in it carry a build attestation: `gh attestation verify mkw-together.exe --repo
  sinedgiveaways/mkw-remote-together` shows it was built by GitHub Actions from this repository. An antivirus that
  flags it by its behaviour (it compiles and loads the game's code) is a false positive.
- Source of the build: https://github.com/sinedgiveaways/mkw-remote-together. MKW Together started from
  https://github.com/adriadam10/mkw-recomp (MIT), taken up to its 0.1.27 release.

## Updating

From 0.8 on, the start screen offers a newer MKW Together release (**Update to vX**) and installs it: it downloads it,
checks it, replaces the program and sets up again only what changed. From 0.7, once by hand: unpack the zip into a new
folder and press **Set up** (0.7 does not look for updates in this repository).

## Known issues

{known}

## Reporting a problem

Open an issue on https://github.com/sinedgiveaways/mkw-remote-together and attach the logs: `logs/mkw.log` (the game and the start screen) and
`logs/setup.log` (the setup's tools), next to `mkw-together.exe` (in `recompdata\logs` when RecompLauncher starts it).
