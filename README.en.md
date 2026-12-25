<p align="center"><img src="logo.jpg" width="320" alt="MKW Together"></p>

<h1 align="center">MKW Together v0.15</h1>

<p align="center">
  <a href="README.md">Français</a> · <b>English</b>
</p>

<p align="center">
  <b>Mario Kart World on PC with Steam Remote Play Together, for split-screen with friends who are not in the room.</b>
</p>

<p align="center">
  <a href="https://github.com/sinedgiveaways/mkw-remote-together/releases/download/v0.15/mkw-together-v0.15-windows-x64.zip"><b>⬇ Download: MKW Together v0.15 (Windows x64, zip)</b></a>
</p>

<p align="center">
  CPU without AVX2 (AMD FX, Intel before Haswell): <a href="https://github.com/sinedgiveaways/mkw-remote-together/releases/download/v0.15/mkw-together-v0.15-windows-x64-noavx2.zip">-noavx2 package</a>
</p>

---

> **Nothing of the game is included.** You need your own copy of Mario Kart World, dumped from your own console
> (`exefs/` and `romfs/`, or one `.nup` / `.nx` file). Version 1.0.0, 1.8.0 or 1.9.0.

## What's new in 0.15

- **LAN over the internet**: play LAN with your friends wherever they are, straight from PC to PC, up to 12 PCs (24
  players). The host sends each friend an invitation, the friend sends back a response, then everyone enters LAN Play
  (F1 > Multiplayer > LAN over the internet). No server between you. Windows only for now.
- **The F1 menu reorganised**: the General tab is now **Multiplayer** (with a LAN heading), the languages are in
  **Screen**, the update check and test builds in **Advanced > Dev**, and the Hacks tab is now **Cheat**.

0.15 installs itself from 0.14 (the start screen offers it).

## What's new in 0.14

- **One quality per browser** in online play: a friend whose browser cannot keep up (Firefox at 1080p and 60, a
  phone) goes down alone, to 30 frames a second first, then to a lower resolution; the others keep the quality you
  chose. Two friends on the same browser share its picture.
- **Rumble for the friends**: a friend's controller rumbles with the game (Xbox controllers, in Chrome or Edge), or
  their Android phone with the touch controls. PlayStation controllers and Firefox do not allow it.

0.14 installs itself from 0.13 (the start screen offers it).

## What's new in 0.13

- **The friend's sound comes on by itself** at their first click or touch on the page. Until then a notice in the
  picture asks for one (a gamepad button is not enough for the browser).
- **A new resolution tries 60 frames a second again** for a browser that went to 30 (Firefox at 1080p, then 720p).
- **MKW Together's texts in every language** of the menus (machine translations: corrections from players are
  welcome).
- **"MKW Together" on the screens**: the About page, the version of the F1 menu and of the start screen, the error
  windows, and in the log.

0.13 installs itself from 0.12 (the start screen offers it).

## What's new in 0.12

**Online play in a browser** gets the fixes made for Orbitals Together:

- **The picture is encoded by the graphics card** (H.264) when every friend's browser decodes it: less work for the
  processor. VP8 otherwise, as before.
- **The rate follows the slowest friend's connection**: down when it slows, back up after. The Bit rate row is now
  the most it sends.
- **ZL, ZR and a right stick** in a smartphone's touch controls, and gamepads the browser does not recognise
  (Firefox, some DirectInput pads) get their triggers and right stick.
- **A browser that falls behind** catches up, then the stream goes to 30 frames a second while it is in. With
  Firefox, choose **720p** for 60 frames a second.
- **The link comes once Cloudflare is ready**, and a notice says when its address is still not published a minute
  later.
- A **Stats** button on the friend's page (round trip, frames a second, rate, codec).
- The log no longer holds the browser link nor Steam's guest link.

0.12 installs itself from 0.11 (the start screen offers it).

## What's new in 0.11

- **Based on mkw-recomp 0.1.27** (was 0.1.23), the last version taken from it: MKW Together now goes on by itself.
  Among others: separate Music, Sound effects and Voices volumes, AMD FSR 4, exclusive fullscreen and a choice of
  display, touch screen support, a shader prewarm progress window, shorter hitches at the start of cups, the race
  ground fixed on NVIDIA cards, and Classic VS. races on 1.9.0 again.
- **When GitHub limits update checks**, **Check now** says when to try again.
- **Test builds** (Settings > Advanced > Dev): the option that gets the maintainer's test builds, with a key. Off by
  default, it changes nothing without a key.

0.11 installs itself from 0.10 (the start screen offers it). The update prepares again what changed in the game: this
can take a while.

## What's new in 0.10

- **Based on mkw-recomp 0.1.23** (was 0.1.15): **Mario Kart World 1.9.0**, no more silent exit at start on Windows 11
  nor the 1.8.0 memory leak, the setup no longer stops at `spec.py failed`, AMD fixes, faster split screen, DLSS and
  FSR 3.1, HDR, racing wheels and more languages. Details: versions 0.1.16 to 0.1.23 in the
  [CHANGELOG](CHANGELOG.md).
- **Even with a controller for every player**, local multiplayer asks how the others join: play with the connected
  controllers, Steam Remote Play Together or a friend in a browser. Then pick the mode again to start the race.
- **Browser stream quality** (`F1` > Multiplayer): resolution (480p to 1080p), bit rate (2 to 12 Mb/s) and 30 or 60
  frames a second, changeable while you play.
- **No more "Add to Steam" button**: a "non-Steam game" shortcut does not get the guests' controllers.
- **A zip for CPUs without AVX2** (`-noavx2`), which updates to the same package.

0.10 installs itself from 0.9 (the start screen offers it). The update prepares again what changed in the game: this
can take a while.

## What's new in 0.9

- **Online play in a browser**: your friends join your game from Chrome, Edge or Firefox with a link, without Steam
  or the game. See [Online play in a browser](#online-play-in-a-browser).
- Up to **3 friends** on the same link (players 2 to 4), and **every gamepad** plugged in at a friend's is a player.
- Steam Remote Play Together and the browser **in the same race** (for example player 2 over Steam, player 3 in a
  browser).
- The **"Friend in a browser (copy a link)"** answer in the local multiplayer question.

0.9 installs itself from 0.8 (the start screen offers it), without a new **Set up**.

## What's new in 0.8

- The program is now called **`mkw-together.exe`**, in a `mkw-together/` folder.
- **Automatic updates** from this repository: the start screen offers new MKW Together releases and installs them.
- No more black (console) windows at start.

> **Had 0.7?** Install the latest version by hand once: 0.7 does not look for updates in this repository and
> will not offer it. Unpack it into a **new folder** and press **Set up** again, then change the path in the Steam launch options
> (`mkw-together.exe`, see below). After that, later versions install themselves.

## What is in the zip

The zip (`mkw-together-v0.15-windows-x64.zip`, 250 MB, [Release v0.15](https://github.com/sinedgiveaways/mkw-remote-together/releases/tag/v0.15))
holds a `mkw-together/` folder with the files below. The four DLLs are also in this repository's [`dll/`](dll/)
folder: if one is missing next to `mkw-together.exe`, copy it from there.

| File | What it does |
|---|---|
| `mkw-together.exe` | the launcher and the game |
| `steam_api64.dll` | Steam's library (Steamworks SDK 1.65), **required for Remote Play Together** |
| `SDL3.dll`, `libopus-0.dll`, `libusb-1.0.dll` | input, audio and USB libraries |
| `setup/` | the tools that prepare the game on your machine |
| `internet/` | LAN over the internet: its helper (Node.js and node-datachannel) |

SHA-256 of `steam_api64.dll`: `e6d9bafb9a41e42fba7b21553db49f8719027af3f0deb23ff86cfc44d60e776d`
(Valve's official file; check it with `certutil -hashfile steam_api64.dll SHA256`).

## How it works

Remote Play Together is the Steam feature that streams the game's window and sound to your friends. Their
controllers (or keyboards) become players 2, 3, 4… of the split-screen game, up to 8 players depending on the mode.
They only need Steam, the Steam Link app, or a browser with a guest link: **not the game**.

The game presents itself to Steam as a game of your library that supports Remote Play Together (by default
RetroArch, App ID `1118310`, free). Your friends therefore see that game's name in Steam.

### Requirements

- Windows 10 or 11 x64, an x86-64 CPU with AVX2 (without AVX2: the `-noavx2` zip), a Vulkan 1.3 GPU, about 30 GB free, 16 GB of RAM recommended.
- Steam installed, running and signed in on the PC that runs the game (the host).
- A game of your library with Remote Play Together installed in Steam (for example Streets of Rage 4, or RetroArch,
  which is free).
- Your dump of Mario Kart World.

### Installation

1. Download the zip from this [download link](https://github.com/sinedgiveaways/mkw-remote-together/releases/download/v0.15/mkw-together-v0.15-windows-x64.zip)
   and unpack it into a folder.
2. Run `mkw-together.exe`, open **Game files**, choose your dump and press **Set up**. The first setup takes a while
   (the game is compiled on your machine). Then press **Play**.

### Turning on Remote Play Together

`steam_api64.dll` is already next to `mkw-together.exe`: there is nothing to download.

1. **The App ID: the Steam game of your choice.** mkw-together presents itself to Steam as a game of your library.
   You can pick **any game you own**, as long as its Steam page lists "Remote Play Together". The App ID is the number
   in its store address: `store.steampowered.com/app/<number>/`. Your friends will see that game's name in Steam.

   Example with **Streets of Rage 4** (App ID `985890`), which works well with both the host's and the guests'
   controllers. In `mkw.ini` (next to `mkw-together.exe`):

   ```ini
   [steam]
   steam_appid = 985890
   ```

   RetroArch (`1118310`, free) works too. The menu has the same setting: `F1` > Multiplayer > Steam Remote Play Together >
   Steam App ID (it takes effect at the next start). **Enter a Steam App ID** lets you type another number there.

2. **Start from Steam** (needed for your friends' controllers to reach the game):
   - install the game picked in step 1 in Steam (here Streets of Rage 4);
   - right-click that game > Properties > General > Launch options, then enter the path of `mkw-together.exe` in quotes
     followed by `%command%`, for example:

     ```
     "C:\Users\you\Downloads\mkw-together\mkw-together.exe" %command%
     ```

   - press Play on that game in Steam. To get the real game back, empty the launch options.

   Started from its own folder, the game accepts invitations, but Steam does not hand it the guests' controllers. A
   "non-Steam game" shortcut does not work either.

3. **Invite.** In the game, menu `F1` > Multiplayer > **Steam Remote Play Together**:
   - **Invite friends** opens Steam's invite list;
   - **Copy guest link** copies a link to send to anyone (browser or Steam Link, no Steam friendship needed).

   Picking local multiplayer (2 to 4 players) asks how the other players join, even when every player already has a
   controller, and can open the invite list. Once your guests have joined and pressed a button on their controller,
   pick the mode again.

In `logs/mkw.log`, the line `steam: running as App ID ...; Remote Play Together ready` confirms everything is ready.

## Online play in a browser

The game is streamed to your friends' browsers through a Cloudflare link. **Your friends need only a browser**
(Chrome, Edge or Firefox, also on a phone): no Steam, no game. Nothing to set up on your side: no port to open.

1. In the game, menu `F1` > Multiplayer > **Online play in a browser (Cloudflare)** > **Start and copy the link**. Or pick
   local multiplayer, then **Friend in a browser (copy a link)**. The first time,
   `cloudflared.exe` (55 MB, Cloudflare's own program, checked) is downloaded next to `mkw-together.exe`.
2. A few seconds later a message says the link is copied: an address `https://<words>.trycloudflare.com`. **Send it to
   your friends** (Discord, chat…), up to 3 friends on the same link.
3. Each friend opens it and presses **Sound: on**. Their gamepad, keyboard or phone's touch controls become a player,
   and their page shows which one ("Connected as player 2"). A message tells you when they are in.
4. Pick **local multiplayer** for the number of players: your friends count as connected controllers.

- **A friend's keyboard**: WASD stick, arrows right stick, J/K/U/I = A/B/Y/X, Q/E = L/R, 1/3 = ZL/ZR, Enter = +,
  Backspace = -.
- **A friend with several gamepads**: each gamepad plugged in at theirs (3 at most) takes a player at its first button,
  and frees it 2 seconds after it is unplugged.
- **With Steam Remote Play Together**: both work in the same race; each takes the next free player. 4 players in all.
- **Quality** (`F1` > Multiplayer, under the stream): resolution 480p, 720p, 900p or 1080p, bit rate from 2 to 12 Mb/s,
  30 or 60 frames a second. By default 720p, 4.5 Mb/s, 30 a second. Each friend takes that bit rate from your upload
  (4.5 Mb/s for 3 friends: about 13.5 Mb/s). If the picture stutters for them, lower the bit rate first.
- **The link is the key**: anyone who has it can join while the stream runs. `F1` > Multiplayer > **Stop** ends it, and so
  does quitting the game.
- Windows only.

### Good to know

- Guests cannot open the menu (`Esc`, `F1`, `F10`, `F11` stay with the host).
- A guest without a controller gets a player at the first key they press (WASD, Space, Shift…).
- The Steam Input settings of the game used as the App ID change the result. RetroArch (`1118310`) and Streets of
  Rage 4 (`985890`) worked for both the host's and the guests' controllers.
- The game reads the App ID at start: changing it needs a restart.
- On Linux under Wayland, if guests see "Steam not launched with -pipewire", start Steam with `steam -pipewire`.
  (This build only ships the Windows zip.)
- **Updates:** the start screen offers new releases published in this repository
  (`sinedgiveaways/mkw-remote-together`) and installs them. **Settings > Advanced > Dev > Check for updates** turns the check
  off.

### Test status

Remote Play Together support was tested against Steam's 1.65 library and a mock of Steam (start-up, guests joining
and leaving, a guest's controller as player 2, a guest's keyboard as player 3, the guest link, failures). The
project's documentation says a real session with friends over Steam had not been run yet when it was written.

### Checking the build

The zips are the ones GitHub Actions built in this repository for the `v0.15` tag. SHA-256:
`3b21d53c7e2f4b0fbf223dc649ade2e9174c1f9fc3cf280e3bd959e7f1d7a3b5` (`mkw-together-v0.15-windows-x64.zip`) and
`511fad3f1755f935eb9ca187917c329ab4d0cbc13b5e614db0a4c7642b2e7e7f` (`-noavx2`). Check them with
`certutil -hashfile <zip> SHA256` and `gh attestation verify mkw-together.exe --repo sinedgiveaways/mkw-remote-together`
(v0.10: `--repo sinedgiveaways/mkw-recomp`). Detailed documentation:
[`docs/guides/remote-play.md`](docs/guides/remote-play.md).

0.7 (`MKW-remote-together-v0.7-windows-x64.zip`, with `mkw.exe`) is still available in its
[Release](https://github.com/sinedgiveaways/mkw-remote-together/releases/tag/v0.7).

## Repository contents

This repository holds the players' page, the releases and all of MKW Together's code (since 24/12/2026; before, the
code was in the fork `sinedgiveaways/mkw-recomp`). The folders are listed in the French [README](README.md#contenu-du-dépôt);
developers start with [ARCHITECTURE.md](ARCHITECTURE.md) and [tools/build/](tools/build/README.md).

## Where it comes from

MKW Together is developed by sinedgiveaways with the help of the Kiro AI assistant. It started from the work of
adriadam10 and its contributors, [mkw-recomp](https://github.com/adriadam10/mkw-recomp) (a static recompilation of
Mario Kart World, MIT license), taken up to its 0.1.27 release. Since 0.11, MKW Together goes on by itself; all its code
is in this repository (see [Repository contents](#repository-contents)).
