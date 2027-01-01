<p align="center"><img src="logo.jpg" width="320" alt="MKW Together"></p>

# MKW Together

<a href="https://recomplauncher.com/game/mkw-remote-together"><picture><source media="(prefers-color-scheme: dark)" srcset="https://recomplauncher.com/assets/press/launcher/badge-light.svg"><img alt="Get it on RecompLauncher" src="https://recomplauncher.com/assets/press/launcher/badge-dark.svg" height="48"></picture></a>
<a href="https://recompstore.com/dev/sinedgiveaways"><img alt="Verified developer on RecompStore" src="https://recompstore.com/assets/press/verified-dark.svg" height="48"></a>

**English** · [Français](README.fr.md)

**Mario Kart World on PC, with your friends: split screen, Steam Remote Play Together, in a friend's browser, or on a
LAN, also over the internet.**

MKW Together is a static recompilation of Mario Kart World (Nintendo Switch 2) for Windows: the game's code is
recompiled for PC from **your own copy of the game**, and it renders through Vulkan. There is no emulator and no game
file in this repository.

- Current version: **1.0**
- Supported game: **Mario Kart World 1.0.0, 1.8.0 or 1.9.0**
- System: Windows 10 or 11, 64-bit

This repository holds the published builds and the full source code of every version: anyone can fork it to improve
it ([see part 10](#10-fork-and-improve-the-project)). Development, test builds and bug reports happen here too.

---

## Contents

1. [What you need](#1-what-you-need)
2. [Download the build](#2-download-the-build)
3. [Install and set up the game](#3-install-and-set-up-the-game)
4. [Features](#4-features)
5. [LAN play, also over the internet](#5-lan-play-also-over-the-internet)
6. [Local play with remote friends: Steam Remote Play Together](#6-local-play-with-remote-friends-steam-remote-play-together)
7. [Online play in a browser](#7-online-play-in-a-browser)
8. [The F1 menu](#8-the-f1-menu)
9. [If something goes wrong](#9-if-something-goes-wrong)
10. [Fork and improve the project](#10-fork-and-improve-the-project)
11. [Patch notes](#11-patch-notes)
- [Together games](#together-games)

---

## 1. What you need

- A PC with **Windows 10 or 11 (64-bit)** and an x86-64 processor with **AVX2** (without AVX2: the `-noavx2` zip, see
  [part 2](#2-download-the-build)).
- A **Vulkan 1.3 graphics card** (NVIDIA, AMD or a recent Intel) with its latest drivers.
- About **30 GB of free space**, and 16 GB of memory recommended.
- **Your own copy of Mario Kart World, version 1.0.0, 1.8.0 or 1.9.0**, dumped from your console:
  - either a **`.nup`** or **`.nx`** file;
  - or the **`exefs`** and **`romfs`** folders.

  The game is not provided and never will be: you must own it and dump it yourself.
- To play with friends through Steam: **Steam** installed and signed in ([part 6](#6-local-play-with-remote-friends-steam-remote-play-together)). Online play in a browser and LAN
  over the internet need nothing more (parts [5](#5-lan-play-also-over-the-internet) and [7](#7-online-play-in-a-browser)).

## 2. Download the build

1. Download **[mkw-together-v1.0.3-windows-x64.zip](https://github.com/sinedgiveaways/mkw-remote-together/releases/download/v1.0.3/mkw-together-v1.0.3-windows-x64.zip)**
   (about 250 MB), or from the releases page:
   **[Releases](https://github.com/sinedgiveaways/mkw-remote-together/releases/latest)**.
   CPU without AVX2 (AMD FX, Intel before Haswell):
   **[mkw-together-v1.0.3-windows-x64-noavx2.zip](https://github.com/sinedgiveaways/mkw-remote-together/releases/download/v1.0.3/mkw-together-v1.0.3-windows-x64-noavx2.zip)**.
2. Unzip it, for example into `C:\Users\<you>\Downloads\`. The zip makes a **`mkw-together`** folder, which is the
   game's folder. Avoid `C:\Program Files`: the program writes its files into its own folder.

The folder holds:

| File | What it is |
|---|---|
| `mkw-together.exe` | the start screen and the game |
| `steam_api64.dll` | Steam's library (Steamworks SDK 1.65), **needed for Remote Play Together** |
| `SDL3.dll`, `libopus-0.dll`, `libusb-1.0.dll` | input, audio and USB libraries |
| `setup/` | the tools that prepare the game on your machine |
| `internet/` | LAN over the internet: its helper (Node.js and node-datachannel) |

Do not move anything inside it. The four DLLs are also in this repository's [`dll/`](dll/) folder: if one is missing
next to `mkw-together.exe`, copy it from there.

## 3. Install and set up the game

The setup runs **once**, on your PC, from the start screen.

1. Run **`mkw-together.exe`**. The start screen opens.
2. Open **Game files** and pick your copy of the game (the `.nup` / `.nx` file, or the folder that holds `exefs` and
   `romfs`).
3. Press **Set up**. The game's code is recompiled for your PC and its shaders translated for your graphics card: the
   first setup takes a while.
4. When it is done, go back to the start screen and press **Play**.

In the game, **F1** opens the settings menu ([part 8](#8-the-f1-menu)). Later versions install themselves: the start screen offers each
new release and installs it.

## 4. Features

![Ways to play: solo, up to 4 on one PC, LAN, LAN over the internet](docs/images/modes.svg)

### Playing together
- **Split screen** with one controller per player on the same PC, up to 4 players.
- **Steam Remote Play Together**: your friends join the local game from Steam, without owning the game ([part 6](#6-local-play-with-remote-friends-steam-remote-play-together)).
- **Online play in a browser**: up to 3 friends play from a plain link, with their controller, their keyboard or their
  phone's touch screen; one quality per browser, and the rumble on their side ([part 7](#7-online-play-in-a-browser)).
- **LAN play** between the PCs of one network, and **LAN over the internet** between PCs on different networks, up to
  12 PCs (24 players), with no VPN and no server ([part 5](#5-lan-play-also-over-the-internet)).
- It all mixes: one player through Steam and another in a browser in the same game, and a LAN race with remote players
  on each PC.

### Controllers
- **Xbox and PlayStation controllers**, Switch 2 controllers over Bluetooth, paired Joy-Con, keyboard and mouse, touch
  screens and racing wheels.
- Rumble, motion (also from a DSU server), the button layout and the menu's icons matched to each controller.

### Picture
- **AI upscaling** (NVIDIA DLSS, AMD FSR 3.1 and FSR 4), **frame generation**, AMD FSR 1, **HDR** when Windows is in
  HDR.
- **Wide screens**: 21:9, 32:9 and 48:9 (three screens), and the **first-person camera**.
- Internal resolution, texture and shadow quality for lighter graphics cards.

### Comfort
- **24 languages** for the menus, and the game's own languages.
- **Automatic updates**: the start screen offers the new version and installs it.
- **Mods**: the start screen's Mods page, and one-click install from GameBanana.
- The **Cheat** tab: turbo, skip videos, unlock everything, Classic Grand Prix and Classic VS races.

## 5. LAN play, also over the internet

### On the PCs of one network

Each player plays on their own PC, with their screen and controller. MKW Together must be installed on each PC ([part
3](#3-install-and-set-up-the-game)), and the PCs must be on the same local network (same router).

1. On each PC, turn on **F1 > Multiplayer > LAN play**, then restart the game.
2. In the title menu, **Wireless Play** becomes **LAN Play**: the network's PCs show up there as consoles.

If Windows asks whether MKW Together may use the network, allow it on private networks. The game uses UDP ports 49152
and 35000 and reaches local network addresses only. **LAN network** picks the network when the PC has several (a VPN
such as Tailscale, Hamachi or Radmin VPN for example).

### Over the internet

The same between PCs on different networks, **up to 12 PCs** (the host and 11 friends, 24 players), with no VPN and no
server. LAN play must be on on each PC (step 1 above).

1. The host picks **F1 > Multiplayer > LAN over the internet > Host**, then **Invite a friend**: the invitation is
   copied. They send it to their friend privately (a direct message). An invitation works once, for 15 minutes: one
   per friend.
2. The friend copies the invitation and picks **Join with an invitation**: their response is copied. They send it back
   to the host.
3. The host copies the response and picks **Paste a friend's response**. A notice says when the friend is connected.
4. Everyone enters **LAN Play** from the title menu.

**Public games**: the host can turn on **Public game** (F1 > Multiplayer > LAN over the internet). Their game then
shows in **Public games** for players with the same MKW Together, game version and mods: they pick **Join**, with no
code to copy. The list goes through Nostr's public relays, with no sign-up; it holds no address, and the codes travel
encrypted. Players who join each other see the other PC's IP address. The cheats work in solo only.

The host sees its players under **Players in your game**: it can **Kick** one (who may ask again) or **Block** them
(their next requests are refused, in later sessions too). **Blocked players** has **Unblock**. Each PC is known by
its own key, kept encrypted on that PC and seen by the host only; **New player key** erases it.

**Player name**: type it in the **Player name** row; the host sees it in its players' list, and the public list
shows the host's. **PCs in your game** (2, 4, 8 or 12) caps how many PCs a game takes. A public game's host can type
its own **Password** (for the session only); players type it in **Game password** before **Join**. The host's
players' list shows each one's ping, and each friend sees its own to the host.

Every PC needs the same MKW Together version, the same game version and the same mods on: otherwise the invitation or
the response is refused, and the notice says what differs. Windows may ask to let `node.exe` (the helper in the
`internet` folder) use the network: allow it. Each PC connects
directly to the host's; a public STUN server only tells each PC its own address, and no game data goes through it.
When neither network lets the other in (a restrictive router, or 4G on both sides), the game says so: let the other
player host, or try another network.

**Linux (untested)**: MKW Together releases are Windows only, but a build made on Linux has the Internet LAN too. It
needs Node.js and the packages of the `internet` folder ([internet/README.md](internet/README.md)). Nobody has tried it
in a real game yet.

## 6. Local play with remote friends: Steam Remote Play Together

Steam streams the game's picture and sound to your friends, and their controllers (or keyboards) become players 2, 3
and 4. **Your friends do not need the game**, only Steam, the Steam Link app, or a browser with a guest link.

The game presents itself to Steam as a game of your library that supports Remote Play Together: **RetroArch** by
default (App ID `1118310`, free). Your friends therefore see that game's name in Steam.

### Once: the setup

1. **The Steam game used as the identity.** Any game you own works, as long as its Steam page says "Remote Play
   Together". Its App ID is the number in its store page's address (`store.steampowered.com/app/<number>/`). Install
   it in Steam. RetroArch (`1118310`, free) and Streets of Rage 4 (`985890`) work well with the host's and the guests'
   controllers.
2. **Its App ID in the game**: **F1 > Multiplayer > Steam Remote Play Together > Steam App ID** (**Enter a Steam App
   ID** for another number), or in `mkw.ini`, next to `mkw-together.exe`:

   ```ini
   [steam]
   steam_appid = 985890
   ```

   The game reads the App ID at start: restart it after a change.
3. **Start it from Steam**, so that your friends' controllers reach the game: in your library, right-click that game >
   **Properties** > **General** > **Launch options**, then enter the path of `mkw-together.exe` in quotes, followed by
   `%command%`:

   ```
   "C:\Users\<you>\Downloads\mkw-together\mkw-together.exe" %command%
   ```

   Clear the launch options to get the real game back. Started from its folder, or from a "non-Steam game" shortcut,
   the game accepts invitations but gets no guest controller.

### Each time you play

1. Press **Play** on that game in Steam.
2. Pick **local multiplayer**: the game asks how the other players join. Pick **Steam Remote Play Together** and invite
   your friends (or **F1 > Multiplayer > Steam Remote Play Together > Invite friends**, or **Copy guest link** for a
   friend who is not on your friends list).
3. Once your friends have joined and pressed a button on their controller, pick the mode again.

- Guests cannot open the menu (`Esc`, `F1`, `F10`, `F11` stay with the host). A guest without a controller gets a
  player at the first key pressed.
- The Steam Input settings of the game you picked change the result.
- In `logs\mkw.log`, the line `steam: running as App ID ...; Remote Play Together ready` confirms everything is ready.
  The detailed guide: [docs/guides/remote-play.md](docs/guides/remote-play.md).

## 7. Online play in a browser

The game is streamed to your friends' browser through a Cloudflare link. **Your friends only need a browser** (Chrome,
Edge or Firefox, also on a phone): no Steam, no game. On your side there is nothing to set up: no port to open.

1. **F1 > Multiplayer > Online play in a browser (Cloudflare) > Start and copy the link**, or pick local multiplayer,
   then **Friend in a browser (copy a link)**. The first time, `cloudflared.exe` (55 MB, Cloudflare's official
   program, checked) is downloaded next to `mkw-together.exe`.
2. A few seconds later, a notice says the link is copied: an address `https://<words>.trycloudflare.com`. **Send it to
   your friends**, up to 3 on the same link.
3. Each friend opens the link. Their sound comes on at their first click or touch. Their controller, keyboard or
   phone's touch controls become a player, and their page shows which one. A notice tells you when they are in.
4. Pick **local multiplayer** for the number of players: your friends count as connected controllers.

- **A friend's keyboard**: WASD for the stick, arrows for the right stick, J/K/U/I = A/B/Y/X, Q/E = L/R, 1/3 = ZL/ZR,
  Enter = +, Backspace = -. Each controller connected on a friend's side (3 at most) takes a player.
- **Quality** (F1 > Multiplayer, under the stream): 480p to 1080p, 2 to 12 Mb/s, 30 or 60 frames a second; 720p,
  4.5 Mb/s and 30 frames a second by default. Each browser has its own quality: a friend whose browser cannot keep up
  goes down alone. With Firefox, pick 720p for 60 frames a second. The page's **Stats** button shows the delay, the
  frame rate and the bit rate.
- **Rumble**: a friend's controller rumbles with the game (Xbox controllers in Chrome or Edge), or their Android phone
  with the touch controls.
- **The link is the key**: anyone who has it can join while the stream runs. **F1 > Multiplayer > Stop** ends it, and
  so does quitting the game.

## 8. The F1 menu

Open the menu with **F1**. Each setting starts from what the console does; the lighter settings are for less powerful
PCs. The line under each setting says what it does and when it applies.

| Tab | What is in it |
|---|---|
| **Screen** | fullscreen, window size, graphics card, presentation; **Language** (the game's and the menu's); **Picture**: picture fit and aspect, HUD position, first-person camera, HDR |
| **Graphics** | texture filtering and quality, detail distance, shadows, internal resolution, upscaling (FSR 1, DLSS, FSR 3.1, FSR 4), frame rate, frame generation, NVIDIA Reflex, AMD Anti-Lag 2, performance overlay (F10) |
| **Sound** | volumes (music, effects, voices), speakers, mute in the background |
| **Controls** | controllers, button layout and icons, rumble, motion, DSU, keyboard and mouse, touch screen, remapping |
| **Multiplayer** | **LAN**: LAN play, LAN network; **LAN over the internet**; **Steam Remote Play Together**; **Online play in a browser** |
| **Advanced** | the engine's troubleshooting settings; **Diagnostics**: open the log folder, copy system info, reset; **Dev**: check for updates, test builds |
| **Cheat** | turbo, skip videos, unlock everything, straight to Time Trial or Free Roam, Classic Grand Prix and Classic VS races |
| **Together** | our three games, MKW Together, Orbitals Together and Mario Tennis Fever Together, each with the link to its GitHub page (in the game's F1 menu, not on the start screen) |

## 9. If something goes wrong

Open an [issue](https://github.com/sinedgiveaways/mkw-remote-together/issues) and attach the logs of the game's `logs`
folder (**F1 > Advanced > Open log folder**):

- `mkw.log` (the game) and `launcher.log` (the start screen);
- `setup.log` (the setup);
- `inet.log` for LAN over the internet.

**F1 > Advanced > Copy system info** copies a description of your PC and its graphics driver to paste into the issue.
When the last game ended badly, the start screen says so, with a button to the known problem or the bug form. Say what
you were doing, and add a screenshot or a video if you can.

## 10. Fork and improve the project

Anyone can **fork** this repository (the **Fork** button at the top of the page), change the code and publish their own
version, under the MIT license.

- **The source code** is in this repository:

  | Item | What it is |
  |---|---|
  | `recomp/`, `runtime/`, `sm86/`, `third_party/` | the game's recompilation, the runtime that replaces the console, the shader translation, other projects' code |
  | `internet/` | LAN over the internet: the helper that links the friends' PCs directly to the host's (WebRTC) |
  | `tools/`, `tests/`, `i18n/`, `docs/` | the tools (build, setup, updates), the tests, the menus' translated texts, the documentation |
  | `dll/` | the zip's DLLs, to copy by hand if one is missing |
  | `.github/` | the workflows: CI, test builds, releases |
  | `AGENTS.md`, `CLAUDE.md`, `GEMINI.md`, `.kiro/` | the AI assistants' instructions |
  | `ARCHITECTURE.md`, `CONTRIBUTING.md`, `CHANGELOG.md`, `LICENSE` | the architecture, the contribution rules, the release notes, the license |
  | `Makefile`, `pyproject.toml`, `uv.lock`, `.gitattributes`, `.gitignore` | the build's and Python's configuration |
  | `README.md`, `README.fr.md`, `logo.jpg`, `background.jpg` | this page, in English and French, and its pictures |

- **Build the Windows package in your fork**: **Actions** tab > **Release** > **Run workflow** (the zips stay as
  artifacts). Locally, on Linux: `uv run tools/build/windeps.py`, then
  `uv run tools/build/build.py --target windows --dist --runtime-only`, `uv run tools/build/dist.py --target windows`,
  `uv run tools/build/steamlib.py --target windows` and `uv run tools/build/release.py --target windows --version 1.0`.
  The details: [tools/build/](tools/build/README.md).
- **Before changing anything**, read [AGENTS.md](AGENTS.md) and [CONTRIBUTING.md](CONTRIBUTING.md): no emulation, **no
  game file in git**, MIT-compatible licenses only, the console's behaviour by default, and a test for each fix.
  [ARCHITECTURE.md](ARCHITECTURE.md) describes how the code is organised and
  [docs/project/roadmap.md](docs/project/roadmap.md) what is left to do.
- **Propose an improvement here**: open a pull request from your fork. The improvements taken are tried in a test
  build before they are published.
- The AI assistants share [AGENTS.md](AGENTS.md) and [docs/project/ai-memory.md](docs/project/ai-memory.md).
  Claude Code → [CLAUDE.md](CLAUDE.md) · Gemini CLI → [GEMINI.md](GEMINI.md) · Kiro → [.kiro/](.kiro/).

**Checking a build**: the zips are the ones GitHub Actions built in this repository for the `v1.0.3` tag. SHA-256:
`c7e6e324696bd4fdd44316a82e796c15492c5a0c04825b6c53c81d9274705c35` (`mkw-together-v1.0.3-windows-x64.zip`) and
`f879a4ac920ebd8fbfe5e45f5673a7b50a264811d5366a70a4e02ac95cf14d6f` (`-noavx2`), to check with
`certutil -hashfile <zip> SHA256` and `gh attestation verify mkw-together.exe --repo sinedgiveaways/mkw-remote-together`.
`steam_api64.dll` is Valve's official file, SHA-256 `e6d9bafb9a41e42fba7b21553db49f8719027af3f0deb23ff86cfc44d60e776d`.

---

## 11. Patch notes

What each version added or fixed, newest first. The full notes, with what was tested and the known issues, are in
[CHANGELOG.md](CHANGELOG.md).

- **1.0** (26/12/2026): **public games** over the internet, with no code to copy; **Kick**, **Block** and **Unblock**;
  the **player name**, the number of PCs, a **password** and each player's **ping**; the cheats in solo only; the
  Internet LAN's files kept with the saves under RecompLauncher.
- **0.15** (25/12/2026): **LAN over the internet**, up to 12 PCs (24 players), straight from PC to PC; the F1 menu
  reorganised (**Multiplayer** and **Cheat** tabs, the languages in Screen, updates and test builds in Advanced > Dev).
- **0.14** (25/12/2026): **one quality per browser** in online play (a friend who cannot keep up goes down alone), and
  **the rumble on the friends' side** (Xbox controllers in Chrome or Edge, Android phones).
- **0.13** (25/12/2026): the friend's sound comes on by itself, changing the resolution tries 60 frames a second again,
  MKW Together's texts in every language, and "MKW Together" on screen.
- **0.12** (24/12/2026): online play in a browser gets Orbitals Together's fixes: the picture encoded by the graphics
  card (H.264), a bit rate that follows the connection, touch ZL/ZR and right stick, a **Stats** button.
- **0.11** (24/12/2026): based on **mkw-recomp 0.1.27**, the last version taken: separate volumes, AMD FSR 4,
  exclusive fullscreen, touch screens, fewer stutters at the start of cups. Test builds, with a key.
- **0.10** (04/12/2026): based on mkw-recomp 0.1.23: **Mario Kart World 1.9.0**, DLSS and FSR 3.1, HDR, racing
  wheels; the browser stream's quality settings, and a zip for CPUs without AVX2.
- **0.9** (28/11/2026): **online play in a browser**: up to 3 friends from a plain link, also with Steam Remote Play
  Together in the same game.
- **0.8** (27/11/2026): the program becomes `mkw-together.exe`, and **automatic updates** from this repository. Had
  0.7? Install the latest version by hand once, in a new folder, run **Set up** again and change the path in the Steam
  launch options.
- **0.7** (27/11/2026): the first version: Steam Remote Play Together for Mario Kart World on PC
  ([Release](https://github.com/sinedgiveaways/mkw-remote-together/releases/tag/v0.7), with `mkw.exe`).

---

## Together games

Our three games, to play with your friends:

**MKW Together**\
https://github.com/sinedgiveaways/mkw-remote-together

**Orbitals Together**\
https://github.com/sinedgiveaways/Orbitals-Together

**Mario Tennis Fever Together**\
https://github.com/sinedgiveaways/Mario-Tennis-Fever-Together

---

## License and origin

MKW Together is free software under the **MIT license** (see [LICENSE](LICENSE)). The source code of each version is
in this repository, at the tag of the same name (for example `v1.0`).

MKW Together is developed by sinedgiveaways with the help of the Kiro AI assistant. It started from the work of
adriadam10 and its contributors, [mkw-recomp](https://github.com/adriadam10/mkw-recomp) (a static recompilation of
Mario Kart World, MIT license), taken up to its 0.1.27 release. Since 0.11, MKW Together goes on by itself; all its code
is in this repository (since 24/12/2026; before, it was in the `sinedgiveaways/mkw-recomp` fork).

Mario Kart World is the property of Nintendo. This project is neither affiliated with nor endorsed by Nintendo, Valve
or Cloudflare. No game data is distributed: you must own the game.
