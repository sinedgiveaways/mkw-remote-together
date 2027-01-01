<p align="center"><img src="logo.jpg" width="320" alt="MKW Together"></p>

# MKW Together

<a href="https://recomplauncher.com/game/mkw-remote-together"><picture><source media="(prefers-color-scheme: dark)" srcset="https://recomplauncher.com/assets/press/launcher/badge-light.svg"><img alt="Get it on RecompLauncher" src="https://recomplauncher.com/assets/press/launcher/badge-dark.svg" height="48"></picture></a>
<a href="https://recompstore.com/dev/sinedgiveaways"><img alt="Verified developer on RecompStore" src="https://recompstore.com/assets/press/verified-dark.svg" height="48"></a>

[English](README.md) · **Français**

**Mario Kart World sur PC, avec vos amis : en écran partagé, avec Steam Remote Play Together, dans le navigateur d'un
ami, ou en LAN, aussi par internet.**

MKW Together est une recompilation statique de Mario Kart World (Nintendo Switch 2) pour Windows : le code du jeu est
recompilé pour PC à partir de **votre propre copie du jeu**, et le rendu passe par Vulkan. Il n'y a ni émulateur, ni
fichier du jeu dans ce dépôt.

- Version actuelle : **1.0**
- Jeu pris en charge : **Mario Kart World 1.0.0, 1.8.0 ou 1.9.0**
- Système : Windows 10 ou 11, 64 bits

Ce dépôt contient les builds publiés et tout le code source de chaque version : tout le monde peut le forker pour
l'améliorer ([voir la partie 10](#10-forker-et-améliorer-le-projet)). Le développement, les builds de test et les signalements de bugs se font aussi ici.

---

## Sommaire

1. [Ce qu'il vous faut](#1-ce-quil-vous-faut)
2. [Télécharger le build](#2-télécharger-le-build)
3. [Installer et préparer le jeu](#3-installer-et-préparer-le-jeu)
4. [Fonctionnalités](#4-fonctionnalités)
5. [Jouer en LAN, aussi par internet](#5-jouer-en-lan-aussi-par-internet)
6. [Partie locale avec des amis à distance : Steam Remote Play Together](#6-partie-locale-avec-des-amis-à-distance--steam-remote-play-together)
7. [Partie en ligne dans un navigateur](#7-partie-en-ligne-dans-un-navigateur)
8. [Le menu F1](#8-le-menu-f1)
9. [En cas de problème](#9-en-cas-de-problème)
10. [Forker et améliorer le projet](#10-forker-et-améliorer-le-projet)
11. [Notes de version](#11-notes-de-version)
- [Together games](#together-games)

---

## 1. Ce qu'il vous faut

- Un PC sous **Windows 10 ou 11 (64 bits)**, avec un processeur x86-64 qui a l'**AVX2** (sans AVX2 : le zip
  `-noavx2`, [voir la partie 2](#2-télécharger-le-build)).
- Une **carte graphique compatible Vulkan 1.3** (NVIDIA, AMD ou Intel récente) avec ses derniers pilotes.
- Environ **30 Go d'espace libre**, et 16 Go de mémoire conseillés.
- **Votre propre copie de Mario Kart World, en version 1.0.0, 1.8.0 ou 1.9.0**, extraite de votre console :
  - soit un fichier **`.nup`** ou **`.nx`** ;
  - soit les dossiers **`exefs`** et **`romfs`**.

  Le jeu n'est pas fourni et ne le sera jamais : vous devez posséder le jeu et l'extraire vous-même.
- Pour jouer avec des amis par Steam : **Steam** installé et connecté ([partie 6](#6-partie-locale-avec-des-amis-à-distance--steam-remote-play-together)). La partie dans un navigateur et le
  LAN par internet ne demandent rien de plus (parties [5](#5-jouer-en-lan-aussi-par-internet) et [7](#7-partie-en-ligne-dans-un-navigateur)).

## 2. Télécharger le build

1. Téléchargez **[mkw-together-v1.0.4-windows-x64.zip](https://github.com/sinedgiveaways/mkw-remote-together/releases/download/v1.0.4/mkw-together-v1.0.4-windows-x64.zip)**
   (environ 250 Mo), ou depuis la page des versions :
   **[Releases](https://github.com/sinedgiveaways/mkw-remote-together/releases/latest)**.
   Processeur sans AVX2 (AMD FX, Intel avant Haswell) :
   **[mkw-together-v1.0.4-windows-x64-noavx2.zip](https://github.com/sinedgiveaways/mkw-remote-together/releases/download/v1.0.4/mkw-together-v1.0.4-windows-x64-noavx2.zip)**.
2. Décompressez-le, par exemple dans `C:\Users\<vous>\Downloads\`. Le zip crée un dossier **`mkw-together`**, qui
   sera le dossier du jeu. Évitez `C:\Program Files` : le programme écrit ses fichiers dans son propre dossier.

Le dossier contient :

| Fichier | Rôle |
|---|---|
| `mkw-together.exe` | le lanceur et le jeu |
| `steam_api64.dll` | la bibliothèque de Steam (Steamworks SDK 1.65), **indispensable à Remote Play Together** |
| `SDL3.dll`, `libopus-0.dll`, `libusb-1.0.dll` | bibliothèques d'entrée, d'audio et USB |
| `setup/` | les outils qui préparent le jeu sur votre machine |
| `internet/` | le LAN par internet : son aide (Node.js et node-datachannel) |

Ne déplacez rien à l'intérieur. Les quatre DLL sont aussi dans le dossier [`dll/`](dll/) de ce dépôt : si l'une manque
à côté de `mkw-together.exe`, copiez-la depuis ce dossier.

## 3. Installer et préparer le jeu

La préparation se fait **une seule fois**, sur votre PC, depuis l'écran d'accueil.

1. Lancez **`mkw-together.exe`**. L'écran d'accueil s'ouvre.
2. Ouvrez **Fichiers du jeu** et choisissez votre copie du jeu (le fichier `.nup` / `.nx`, ou le dossier qui contient
   `exefs` et `romfs`).
3. Appuyez sur **Set up**. Le code du jeu est recompilé pour votre PC et ses shaders traduits pour votre carte
   graphique : la première préparation est longue.
4. Quand c'est fini, revenez à l'écran d'accueil et appuyez sur **Jouer**.

Pendant le jeu, **F1** ouvre le menu des paramètres ([partie 8](#8-le-menu-f1)). Les versions suivantes s'installent toutes seules :
l'écran d'accueil propose chaque nouvelle version et l'installe.

## 4. Fonctionnalités

![Les façons de jouer : solo, jusqu'à 4 sur un PC, LAN, LAN par internet](docs/images/modes.fr.svg)

### Jouer ensemble
- **Écran partagé** avec une manette par joueur sur le même PC, jusqu'à 4 joueurs.
- **Steam Remote Play Together** : vos amis rejoignent la partie locale depuis Steam, sans avoir le jeu ([partie 6](#6-partie-locale-avec-des-amis-à-distance--steam-remote-play-together)).
- **Partie en ligne dans un navigateur** : jusqu'à 3 amis jouent depuis un simple lien, avec leur manette, leur
  clavier ou l'écran tactile de leur téléphone ; une qualité par navigateur, et les vibrations chez eux ([partie 7](#7-partie-en-ligne-dans-un-navigateur)).
- **Jeu en LAN** entre les PC d'un même réseau, et **LAN par internet** entre des PC sur des réseaux différents,
  jusqu'à 12 PC (24 joueurs), sans VPN ni serveur ([partie 5](#5-jouer-en-lan-aussi-par-internet)).
- Tout se mélange : un joueur par Steam et un autre dans un navigateur dans la même partie, et une partie en LAN avec
  des joueurs à distance sur chaque PC.

### Manettes
- **Manettes Xbox et PlayStation**, les manettes Switch 2 en Bluetooth, les Joy-Con associés, le clavier et la
  souris, l'écran tactile, et les volants.
- Vibrations, détection de mouvements (aussi depuis un serveur DSU), disposition des boutons et icônes du menu
  adaptées à chaque manette.

### Image
- **Mise à l'échelle IA** (NVIDIA DLSS, AMD FSR 3.1 et FSR 4), **génération d'images**, AMD FSR 1, **HDR** quand
  Windows est en HDR.
- **Écrans larges** : 21:9, 32:9 et 48:9 (trois écrans), et la **caméra à la première personne**.
- Résolution interne, qualité des textures et des ombres pour les cartes graphiques moins puissantes.

### Confort
- **24 langues** pour les menus, et les langues du jeu.
- **Mises à jour automatiques** : l'écran d'accueil propose la nouvelle version et l'installe.
- **Mods** : la page Mods de l'écran d'accueil, et l'installation en un clic depuis GameBanana.
- L'onglet **Cheat** : turbo, passer les vidéos, tout débloquer, Grand Prix et courses VS classiques.

## 5. Jouer en LAN, aussi par internet

### Sur les PC du même réseau

Chaque joueur joue sur son propre PC, avec son écran et sa manette. MKW Together doit être installé sur chaque PC
([partie 3](#3-installer-et-préparer-le-jeu)), et les PC doivent être sur le même réseau local (même box).

1. Sur chaque PC, activez **F1 > Multiplayer > Jeu en LAN**, puis redémarrez le jeu.
2. Dans le menu titre, **Jeu sans fil** devient **Jeu en LAN** : les PC du réseau s'y trouvent comme des consoles.

Si Windows demande si MKW Together peut utiliser le réseau, autorisez-le sur les réseaux privés. Le jeu utilise les
ports UDP 49152 et 35000, et n'atteint que des adresses du réseau local. **Réseau LAN** choisit le réseau quand le PC
en a plusieurs (un VPN comme Tailscale, Hamachi ou Radmin VPN par exemple).

### Par internet

La même chose entre des PC sur des réseaux différents, **jusqu'à 12 PC** (l'hôte et 11 amis, 24 joueurs), sans VPN
ni serveur. Le Jeu en LAN doit être activé sur chaque PC (étape 1 ci-dessus).

1. L'hôte choisit **F1 > Multiplayer > LAN par internet > Héberger**, puis **Inviter un ami** : l'invitation est
   copiée. Il l'envoie à son ami en privé (un message direct). Une invitation sert une fois, pendant 15 minutes : une
   par ami.
2. L'ami copie l'invitation et choisit **Rejoindre avec une invitation** : sa réponse est copiée. Il la renvoie à
   l'hôte.
3. L'hôte copie la réponse et choisit **Coller la réponse d'un ami**. Un message dit quand l'ami est connecté.
4. Tout le monde entre dans **Jeu en LAN** depuis le menu titre.

**Parties publiques** : l'hôte peut activer **Partie publique** (F1 > Multiplayer > LAN par internet). Sa partie
apparaît alors dans **Parties publiques** chez les joueurs qui ont la même version de MKW Together, du jeu et les mêmes
mods : ils choisissent **Rejoindre**, sans code à copier. La liste passe par les relais publics de Nostr, sans
inscription ; elle ne contient aucune adresse, et les codes s'échangent chiffrés. Les joueurs qui se rejoignent voient
l'adresse IP de l'autre PC. Les cheats ne marchent qu'en solo.

L'hôte voit ses joueurs sous **Joueurs de votre partie** : il peut en **Exclure** un (il pourra redemander) ou le
**Bloquer** (ses demandes suivantes sont refusées, même aux sessions suivantes). **Joueurs bloqués** permet de
**Débloquer**. Chaque PC est reconnu par sa propre clé, gardée chiffrée sur ce PC et vue par l'hôte seulement ;
**Nouvelle clé de joueur** l'efface.

**Pseudo** : tapez-le dans la ligne **Pseudo** ; l'hôte le voit dans sa liste de joueurs, et la liste
publique montre celui de l'hôte. **PC dans votre partie** (2, 4, 8 ou 12) limite le nombre de PC d'une partie.
L'hôte d'une partie publique peut taper son propre **Mot de passe** (pour la session seulement) ; les joueurs le
tapent dans **Mot de passe de la partie** avant **Rejoindre**. La liste des joueurs de l'hôte affiche le ping de
chacun, et chaque ami voit le sien vers l'hôte.

Tous les PC doivent avoir la même version de MKW Together, la même version du jeu et les mêmes mods activés : sinon
l'invitation ou la réponse est refusée, et le message dit ce qui diffère. Windows peut demander d'autoriser `node.exe`
(l'aide du dossier `internet`) à utiliser le réseau : acceptez. Chaque
PC se relie directement à celui de l'hôte ; un serveur STUN public sert seulement à connaître l'adresse de chaque PC,
et aucune donnée de jeu n'y passe. Quand aucun des deux réseaux ne laisse entrer l'autre (box restrictive, ou 4G des
deux côtés), le jeu le dit : laissez l'autre joueur héberger, ou essayez un autre réseau.

**Linux (non testé)** : MKW Together ne publie que pour Windows, mais une version compilée sous Linux a aussi le LAN
par internet. Il faut Node.js et les paquets du dossier `internet` ([internet/README.md](internet/README.md)). Personne
ne l'a encore essayé dans une vraie partie.

## 6. Partie locale avec des amis à distance : Steam Remote Play Together

Steam diffuse l'image et le son du jeu à vos amis, et leurs manettes (ou claviers) deviennent les joueurs 2, 3, 4.
**Vos amis n'ont pas besoin du jeu**, seulement de Steam, de l'application Steam Link, ou d'un navigateur avec un lien
invité.

Le jeu se présente à Steam comme un jeu de votre bibliothèque qui prend en charge Remote Play Together : par défaut
**RetroArch** (App ID `1118310`, gratuit). Vos amis voient donc le nom de ce jeu dans Steam.

### Une seule fois : la configuration

1. **Le jeu Steam qui sert d'identité.** N'importe quel jeu que vous possédez convient, du moment que sa page Steam
   indique « Remote Play Together ». Son App ID est le numéro dans l'adresse de sa page du magasin
   (`store.steampowered.com/app/<numéro>/`). Installez-le dans Steam. RetroArch (`1118310`, gratuit) et Streets of
   Rage 4 (`985890`) fonctionnent bien avec les manettes de l'hôte et des invités.
2. **Son App ID dans le jeu** : **F1 > Multiplayer > Steam Remote Play Together > ID d'application Steam**
   (**Saisir un ID d'application Steam** pour un autre numéro), ou dans `mkw.ini`, à côté de `mkw-together.exe` :

   ```ini
   [steam]
   steam_appid = 985890
   ```

   Le jeu lit l'App ID au démarrage : redémarrez-le après un changement.
3. **Lancer depuis Steam**, pour que les manettes de vos amis arrivent dans le jeu : dans votre bibliothèque, clic
   droit sur ce jeu > **Propriétés** > **Général** > **Options de lancement**, puis écrivez le chemin de
   `mkw-together.exe` entre guillemets, suivi de `%command%` :

   ```
   "C:\Users\<vous>\Downloads\mkw-together\mkw-together.exe" %command%
   ```

   Pour retrouver le vrai jeu, videz les options de lancement. Lancé depuis son dossier, ou par un raccourci « jeu
   non-Steam », le jeu accepte les invitations mais ne reçoit pas les manettes des invités.

### À chaque partie

1. Appuyez sur **Jouer** sur ce jeu dans Steam.
2. Choisissez le **multijoueur local** : le jeu demande comment les autres joueurs rejoignent. Choisissez **Steam Remote
   Play Together** et invitez vos amis (ou **F1 > Multiplayer > Steam Remote Play Together > Inviter des amis**, ou
   **Copier le lien invité** pour un ami sans compte ami).
3. Quand vos amis ont rejoint et appuyé sur un bouton de leur manette, choisissez de nouveau le mode.

- Les invités ne peuvent pas ouvrir le menu (`Esc`, `F1`, `F10`, `F11` restent à l'hôte). Un invité sans manette
  obtient un joueur à la première touche pressée.
- Les réglages Steam Input du jeu choisi changent le résultat.
- Dans `logs\mkw.log`, la ligne `steam: running as App ID ...; Remote Play Together ready` confirme que tout est prêt.
  Le guide détaillé : [docs/guides/remote-play.md](docs/guides/remote-play.md).

## 7. Partie en ligne dans un navigateur

Le jeu est diffusé dans le navigateur de vos amis par un lien Cloudflare. **Vos amis n'ont besoin que d'un
navigateur** (Chrome, Edge ou Firefox, aussi sur téléphone) : ni Steam, ni le jeu. De votre côté, rien à régler : pas
de port à ouvrir.

1. **F1 > Multiplayer > Partie en ligne dans un navigateur (Cloudflare) > Démarrer et copier le lien**, ou choisissez
   le multijoueur local, puis **Ami dans un navigateur (copier un lien)**. La première fois, `cloudflared.exe` (55 Mo,
   le programme officiel de Cloudflare, vérifié) est téléchargé à côté de `mkw-together.exe`.
2. Quelques secondes plus tard, un message dit que le lien est copié : une adresse `https://<mots>.trycloudflare.com`.
   **Envoyez-la à vos amis**, jusqu'à 3 sur le même lien.
3. Chaque ami ouvre le lien. Son son s'active à son premier clic ou toucher. Sa manette, son clavier ou les commandes
   tactiles de son téléphone deviennent un joueur, et sa page affiche lequel. Un message vous prévient quand il est là.
4. Choisissez le **multijoueur local** pour le nombre de joueurs : vos amis comptent comme des manettes branchées.

- **Clavier de l'ami** : WASD pour le stick, flèches pour le stick droit, J/K/U/I = A/B/Y/X, Q/E = L/R, 1/3 = ZL/ZR,
  Entrée = +, Retour arrière = -. Chaque manette branchée chez un ami (3 au maximum) prend un joueur.
- **Qualité** (F1 > Multiplayer, sous le flux) : 480p à 1080p, 2 à 12 Mb/s, 30 ou 60 images par seconde ; par défaut
  720p, 4,5 Mb/s, 30 images par seconde. Chaque navigateur a sa propre qualité : un ami dont le navigateur ne suit pas
  descend seul. Avec Firefox, choisissez le 720p pour 60 images par seconde. Le bouton **Stats** de la page affiche le
  délai, les images par seconde et le débit.
- **Vibrations** : la manette d'un ami vibre avec le jeu (manettes Xbox dans Chrome ou Edge), ou son téléphone
  Android avec les commandes tactiles.
- **Le lien est la clé** : toute personne qui l'a peut rejoindre tant que le flux tourne. **F1 > Multiplayer >
  Arrêter** y met fin, quitter le jeu aussi.

## 8. Le menu F1

Ouvrez le menu avec **F1**. Chaque réglage part de ce que fait la console ; les réglages plus légers sont pour les PC
moins puissants. La ligne sous chaque réglage dit ce qu'il fait et quand il s'applique.

| Onglet | Ce qu'on y trouve |
|---|---|
| **Écran** | plein écran, taille de la fenêtre, carte graphique, présentation ; **Langue** (du jeu et du menu) ; **Image** : forme et format de l'image, position de l'ATH, caméra à la première personne, HDR |
| **Graphismes** | filtrage et qualité des textures, distance des détails, ombres, résolution interne, mise à l'échelle (FSR 1, DLSS, FSR 3.1, FSR 4), images par seconde, génération d'images, NVIDIA Reflex, AMD Anti-Lag 2, indicateur de performances (F10) |
| **Son** | volumes (musique, effets, voix), haut-parleurs, muet en arrière-plan |
| **Commandes** | manettes, disposition et icônes des boutons, vibrations, mouvements, DSU, clavier et souris, écran tactile, réaffectation des touches |
| **Multiplayer** | **LAN** : Jeu en LAN, Réseau LAN ; **LAN par internet** ; **Steam Remote Play Together** ; **Partie en ligne dans un navigateur** |
| **Avancé** | réglages de dépannage du moteur ; **Diagnostic** : ouvrir le dossier des journaux, copier les infos système, réinitialiser ; **Dev** : rechercher les mises à jour, builds de test |
| **Cheat** | turbo, passer les vidéos, tout débloquer, aller directement au contre-la-montre ou à la balade libre, Grand Prix et courses VS classiques |
| **Together** | nos trois jeux, MKW Together, Orbitals Together et Mario Tennis Fever Together, chacun avec le lien vers sa page GitHub (dans le menu F1 du jeu, pas sur l'écran de démarrage) |

## 9. En cas de problème

Ouvrez une [issue](https://github.com/sinedgiveaways/mkw-remote-together/issues) et joignez les journaux du dossier
`logs` du jeu (**F1 > Avancé > Ouvrir le dossier des journaux**) :

- `mkw.log` (le jeu) et `launcher.log` (l'écran d'accueil) ;
- `setup.log` (la préparation) ;
- `inet.log` pour le LAN par internet.

**F1 > Avancé > Copier les infos système** copie une description de votre PC et de son pilote graphique à coller dans
l'issue. Quand la dernière partie s'est mal terminée, l'écran d'accueil le dit, avec un bouton vers le problème connu
ou le formulaire de bug. Dites ce que vous faisiez, et ajoutez une capture ou une vidéo si possible.

## 10. Forker et améliorer le projet

Tout le monde peut **forker** ce dépôt (bouton **Fork** en haut de la page), modifier le code et publier sa propre
version, dans le respect de la licence MIT.

- **Le code source** est dans ce dépôt :

  | Élément | Rôle |
  |---|---|
  | `recomp/`, `runtime/`, `sm86/`, `third_party/` | la recompilation du jeu, le runtime qui remplace la console, la traduction des shaders, le code d'autres projets |
  | `internet/` | le LAN par internet : l'aide qui relie directement les PC des amis à celui de l'hôte (WebRTC) |
  | `tools/`, `tests/`, `i18n/`, `docs/` | les outils (build, préparation, mises à jour), les tests, les textes traduits des menus, la documentation |
  | `dll/` | les DLL du zip, à copier à la main si l'une manque |
  | `.github/` | les workflows : CI, builds de test, releases |
  | `AGENTS.md`, `CLAUDE.md`, `GEMINI.md`, `.kiro/` | les consignes des assistants IA |
  | `ARCHITECTURE.md`, `CONTRIBUTING.md`, `CHANGELOG.md`, `LICENSE` | l'architecture, les règles de contribution, les notes de version, la licence |
  | `Makefile`, `pyproject.toml`, `uv.lock`, `.gitattributes`, `.gitignore` | la configuration du build et de Python |
  | `README.md`, `README.fr.md`, `logo.jpg`, `background.jpg` | cette page, en anglais et en français, et ses images |

- **Construire le build Windows dans votre fork** : onglet **Actions** > **Release** > **Run workflow** (les zips
  restent en artefacts). En local, sous Linux : `uv run tools/build/windeps.py`, puis
  `uv run tools/build/build.py --target windows --dist --runtime-only`, `uv run tools/build/dist.py --target windows`,
  `uv run tools/build/steamlib.py --target windows` et `uv run tools/build/release.py --target windows --version 1.0`.
  Le détail : [tools/build/](tools/build/README.md).
- **Avant de modifier**, lisez [AGENTS.md](AGENTS.md) et [CONTRIBUTING.md](CONTRIBUTING.md) : pas d'émulation, **aucun
  fichier du jeu dans git**, licences compatibles MIT uniquement, comportement de la console par défaut, et un test
  pour chaque correction. [ARCHITECTURE.md](ARCHITECTURE.md) décrit l'organisation du code et
  [docs/project/roadmap.md](docs/project/roadmap.md) ce qui reste à faire.
- **Proposer une amélioration ici** : ouvrez une pull request depuis votre fork. Les améliorations retenues sont
  testées dans un build de test avant d'être publiées.
- Les assistants IA partagent [AGENTS.md](AGENTS.md) et [docs/project/ai-memory.md](docs/project/ai-memory.md).
  Claude Code → [CLAUDE.md](CLAUDE.md) · Gemini CLI → [GEMINI.md](GEMINI.md) · Kiro → [.kiro/](.kiro/).

**Vérifier un build** : les zips sont ceux que GitHub Actions a construits dans ce dépôt pour le tag `v1.0.4`. SHA-256 :
`f38dc8e4d9f8ab2f93dac8f12ff33da49d86ed776f6b7b8f4fea75a44cbe4ed6` (`mkw-together-v1.0.4-windows-x64.zip`) et
`7a62bce39cc3a89b4a9b3c3ab1ff82a3b86c5a5fdbfd7a2d8cd49f72a4ca25ca` (`-noavx2`), vérifiables avec
`certutil -hashfile <zip> SHA256` et `gh attestation verify mkw-together.exe --repo sinedgiveaways/mkw-remote-together`.
`steam_api64.dll` est le fichier officiel de Valve, SHA-256
`e6d9bafb9a41e42fba7b21553db49f8719027af3f0deb23ff86cfc44d60e776d`.

---

## 11. Notes de version

Ce que chaque version a ajouté ou corrigé, de la plus récente à la plus ancienne. Les notes complètes, avec ce qui a
été testé et les problèmes connus, sont dans [CHANGELOG.md](CHANGELOG.md) (en anglais).

- **1.0** (26/12/2026) : les **parties publiques** par internet, sans code à copier ; **Exclure**, **Bloquer** et
  **Débloquer** ; le **pseudo**, le nombre de PC, un **mot de passe** et le **ping** de chaque joueur ; les cheats en
  solo seulement ; les fichiers du LAN par internet gardés avec les sauvegardes sous RecompLauncher.
- **0.15** (25/12/2026) : le **LAN par internet**, jusqu'à 12 PC (24 joueurs), directement de PC à PC ; le menu F1
  réorganisé (onglets **Multiplayer** et **Cheat**, langues dans Écran, mises à jour et builds de test dans Avancé >
  Dev).
- **0.14** (25/12/2026) : **une qualité par navigateur** dans la partie en ligne (un ami qui ne suit pas descend
  seul), et **les vibrations chez les amis** (manettes Xbox dans Chrome ou Edge, téléphones Android).
- **0.13** (25/12/2026) : le son de l'ami s'active tout seul, changer de résolution relance le 60 images par seconde,
  les textes de MKW Together dans toutes les langues, et « MKW Together » à l'écran.
- **0.12** (24/12/2026) : la partie dans un navigateur reçoit les corrections d'Orbitals Together : image encodée par
  la carte graphique (H.264), débit qui suit la connexion, ZL/ZR et stick droit tactiles, bouton **Stats**.
- **0.11** (24/12/2026) : basé sur **mkw-recomp 0.1.27**, la dernière version reprise : volumes séparés, AMD FSR 4,
  plein écran exclusif, écran tactile, moins d'à-coups au départ des coupes. Les builds de test, avec une clé.
- **0.10** (04/12/2026) : basé sur mkw-recomp 0.1.23 : **Mario Kart World 1.9.0**, DLSS et FSR 3.1, HDR, volants ;
  la qualité du flux navigateur réglable, et un zip pour les processeurs sans AVX2.
- **0.9** (28/11/2026) : **partie en ligne dans un navigateur** : jusqu'à 3 amis depuis un simple lien, aussi avec
  Steam Remote Play Together dans la même partie.
- **0.8** (27/11/2026) : le programme devient `mkw-together.exe`, et les **mises à jour automatiques** depuis ce
  dépôt. Vous aviez la v0.7 ? Installez la dernière version à la main une fois, dans un nouveau dossier, refaites
  **Set up** et changez le chemin dans les options de lancement Steam.
- **0.7** (27/11/2026) : première version : Steam Remote Play Together pour Mario Kart World sur PC
  ([Release](https://github.com/sinedgiveaways/mkw-remote-together/releases/tag/v0.7), avec `mkw.exe`).

---

## Together games

Nos trois jeux, pour jouer avec vos amis :

**MKW Together**\
https://github.com/sinedgiveaways/mkw-remote-together

**Orbitals Together**\
https://github.com/sinedgiveaways/Orbitals-Together

**Mario Tennis Fever Together**\
https://github.com/sinedgiveaways/Mario-Tennis-Fever-Together

---

## Licence et origine

MKW Together est un logiciel libre sous **licence MIT** (voir [LICENSE](LICENSE)). Le code source de chaque version est
dans ce dépôt, au tag du même nom (par exemple `v1.0`).

MKW Together est développé par sinedgiveaways avec l'aide de l'assistant IA Kiro. Le projet est parti du travail
d'adriadam10 et de ses contributeurs, [mkw-recomp](https://github.com/adriadam10/mkw-recomp) (recompilation statique
de Mario Kart World, licence MIT), repris jusqu'à sa version 0.1.27. Depuis la v0.11, MKW Together évolue seul ; tout
son code est dans ce dépôt (depuis le 24/12/2026 ; avant, il était dans le fork `sinedgiveaways/mkw-recomp`).

Mario Kart World est la propriété de Nintendo. Ce projet n'est ni affilié ni approuvé par Nintendo, Valve ou
Cloudflare. Aucune donnée du jeu n'est distribuée : vous devez posséder le jeu.
