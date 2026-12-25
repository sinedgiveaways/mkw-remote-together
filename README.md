<p align="center"><img src="logo.jpg" width="320" alt="MKW Together"></p>

<h1 align="center">MKW Together v0.15</h1>

<p align="center">
  <b>Français</b> · <a href="README.en.md">English</a>
</p>

<p align="center">
  <b>Mario Kart World sur PC avec Steam Remote Play Together, pour jouer en écran partagé avec des amis à distance.</b>
</p>

<p align="center">
  <a href="https://github.com/sinedgiveaways/mkw-remote-together/releases/download/v0.15/mkw-together-v0.15-windows-x64.zip"><b>⬇ Télécharger : MKW Together v0.15 (Windows x64, zip)</b></a>
</p>

<p align="center">
  Processeur sans AVX2 (AMD FX, Intel avant Haswell) : <a href="https://github.com/sinedgiveaways/mkw-remote-together/releases/download/v0.15/mkw-together-v0.15-windows-x64-noavx2.zip">version -noavx2</a>
</p>

---

## Origine du projet

MKW Together est développé par sinedgiveaways avec l'aide de l'assistant IA Kiro. Le projet est parti du travail
d'adriadam10 et de ses contributeurs, [mkw-recomp](https://github.com/adriadam10/mkw-recomp) (recompilation statique
de Mario Kart World, licence MIT), repris jusqu'à sa version 0.1.27. Depuis la v0.11, MKW Together évolue seul ; tout
son code est dans ce dépôt (voir [Contenu du dépôt](#contenu-du-dépôt)).

> **Rien du jeu n'est inclus.** Il faut votre propre copie de Mario Kart World, extraite de votre propre console
> (`exefs/` et `romfs/`, ou un fichier `.nup` / `.nx`). Version 1.0.0, 1.8.0 ou 1.9.0.

## Nouveautés de la v0.15

- **Le LAN par internet** : jouez en LAN avec vos amis où qu'ils soient, directement de PC à PC, jusqu'à 12 PC (24
  joueurs). L'hôte envoie une invitation à chaque ami, l'ami renvoie une réponse, puis tout le monde entre dans Jeu en
  LAN (F1 > Multiplayer > LAN par internet). Aucun serveur entre vous. Windows seulement pour l'instant.
- **Le menu F1 réorganisé** : l'onglet Général devient **Multiplayer** (avec un titre LAN), les langues passent dans
  **Écran**, la recherche de mises à jour et les builds de test dans **Avancé > Dev**, et l'onglet Astuces devient
  **Cheat**.

La v0.15 s'installe toute seule depuis la v0.14 (l'écran d'accueil la propose).

## Nouveautés de la v0.14

- **Une qualité par navigateur** dans le jeu en ligne : un ami dont le navigateur ne suit pas (Firefox en 1080p à 60,
  un téléphone) descend seul, d'abord à 30 images par seconde puis à une résolution plus basse ; les autres gardent
  la qualité choisie. Deux amis sur le même navigateur partagent son image.
- **Les vibrations chez les amis** : la manette d'un ami vibre avec le jeu (manettes Xbox, dans Chrome ou Edge), ou
  son téléphone Android avec les commandes tactiles. Les manettes PlayStation et Firefox ne le permettent pas.

La v0.14 s'installe toute seule depuis la v0.13 (l'écran d'accueil la propose).

## Nouveautés de la v0.13

- **Le son de l'ami s'active tout seul** à son premier clic ou toucher sur la page. Tant qu'il est coupé, un message
  dans l'image le lui demande (un bouton de manette ne suffit pas pour le navigateur).
- **Changer de résolution relance le 60 images par seconde** pour un navigateur qui était passé à 30 (Firefox en
  1080p, puis 720p).
- **Les textes de MKW Together dans toutes les langues** des menus (traductions automatiques : les corrections des
  joueurs sont les bienvenues).
- **« MKW Together » à l'écran** : page À propos, version du menu F1 et de l'écran d'accueil, fenêtres d'erreur, et
  dans le log.

La v0.13 s'installe toute seule depuis la v0.12 (l'écran d'accueil la propose).

## Nouveautés de la v0.12

Le **jeu en ligne dans un navigateur** reçoit les corrections faites pour Orbitals Together :

- **L'image est encodée par la carte graphique** (H.264) quand le navigateur de chaque ami sait la décoder : le
  processeur travaille moins. Sinon, VP8 comme avant.
- **Le débit suit la connexion** de l'ami le plus lent : il baisse quand elle ralentit et remonte ensuite. Le réglage
  « Bit rate » devient le maximum.
- **ZL, ZR et le stick droit** sur l'écran tactile d'un smartphone, et les manettes que le navigateur reconnaît mal
  (Firefox, certaines manettes DirectInput) ont leurs gâchettes et leur stick droit.
- **Un navigateur qui ne suit pas** rattrape son retard, puis le flux passe à 30 images par seconde tant qu'il est là.
  Avec Firefox, choisissez le **720p** pour avoir 60 images par seconde.
- **Le lien arrive quand Cloudflare est prêt**, et une notice prévient si son adresse n'est toujours pas publiée une
  minute après.
- Un bouton **Stats** sur la page de l'ami (temps de réponse, images par seconde, débit, codec).
- Le log ne contient plus le lien du navigateur ni le lien invité Steam.

La v0.12 s'installe toute seule depuis la v0.11 (l'écran d'accueil la propose).

## Nouveautés de la v0.11

- **Basé sur mkw-recomp 0.1.27** (au lieu de 0.1.23), la dernière version reprise : MKW Together continue maintenant
  seul. Entre autres : des volumes séparés pour la musique, les effets et les voix, AMD FSR 4, le plein écran exclusif
  et le choix de l'écran, l'écran tactile, une fenêtre de préparation des shaders, moins d'à-coups au départ des
  coupes, le sol des courses corrigé sur les cartes NVIDIA, et les courses VS. classiques de nouveau en 1.9.0.
- **Quand GitHub limite les vérifications** de mise à jour, **Check now** indique l'heure où réessayer.
- **Test builds** (Paramètres > Avancé > Dev) : l'option qui reçoit les builds de test du mainteneur, avec une clé.
  Désactivée par défaut, elle ne change rien sans clé.

La v0.11 s'installe depuis la v0.10 (l'écran d'accueil la propose). La mise à jour prépare de nouveau ce qui a changé
dans le jeu : cela peut prendre un moment.

## Nouveautés de la v0.10

- **Basé sur mkw-recomp 0.1.23** (au lieu de 0.1.15) : **Mario Kart World 1.9.0**, la fin du plantage silencieux au
  démarrage sous Windows 11 et de la fuite mémoire de la 1.8.0, le setup qui ne s'arrête plus sur `spec.py failed`,
  les corrections AMD, un écran partagé plus rapide, DLSS et FSR 3.1, le HDR, les volants, et d'autres langues. Le
  détail : les versions 0.1.16 à 0.1.23 dans le [CHANGELOG](CHANGELOG.md).
- **Même avec une manette par joueur**, le multijoueur local demande comment les autres rejoignent : jouer avec les
  manettes branchées, Steam Remote Play Together ou un ami dans un navigateur. Choisis ensuite de nouveau le mode pour
  lancer la course.
- **Qualité du flux navigateur** (`F1` > Multiplayer) : résolution (480p à 1080p), débit (2 à 12 Mb/s) et 30 ou 60 images
  par seconde, modifiables pendant la partie.
- **Plus de bouton « Ajouter à Steam »** : un raccourci « jeu non-Steam » ne reçoit pas les manettes des invités.
- **Un zip pour les processeurs sans AVX2** (`-noavx2`), qui se met à jour avec le même paquet.

La v0.10 s'installe depuis la v0.9 (l'écran d'accueil la propose). La mise à jour prépare de nouveau ce qui a changé
dans le jeu : cela peut prendre un moment.

## Nouveautés de la v0.9

- **Jeu en ligne dans un navigateur** : tes amis rejoignent ta partie depuis Chrome, Edge ou Firefox avec un simple
  lien, sans Steam ni le jeu. Voir [Jouer en ligne dans un navigateur](#jouer-en-ligne-dans-un-navigateur).
- Jusqu'à **3 amis** sur le même lien (joueurs 2 à 4), et **chaque manette** branchée chez un ami compte comme un joueur.
- Steam Remote Play Together et le navigateur **dans la même partie** (par exemple joueur 2 par Steam, joueur 3 par le
  navigateur).
- Le choix **« Ami dans un navigateur (copier un lien) »** dans la question du multijoueur local.

La v0.9 s'installe toute seule depuis la v0.8 (l'écran d'accueil la propose), sans refaire **Set up**.

## Nouveautés de la v0.8

- Le programme s'appelle maintenant **`mkw-together.exe`**, dans un dossier `mkw-together/`.
- **Mises à jour automatiques** depuis ce dépôt : l'écran d'accueil propose les nouvelles versions de MKW Together et
  les installe.
- Plus de fenêtres noires (consoles) au démarrage.

> **Vous aviez la v0.7 ?** Installez la dernière version à la main une fois : la v0.7 ne cherche pas ses mises à
> jour dans ce dépôt et ne la proposera pas. Dézippez-la dans un **nouveau dossier** et refaites **Set up**,
> puis changez le chemin dans les options de lancement Steam (`mkw-together.exe`, voir plus bas). Ensuite, les
> versions suivantes s'installeront toutes seules.

## Contenu du zip

Le zip (`mkw-together-v0.15-windows-x64.zip`, 250 Mo, [Release v0.15](https://github.com/sinedgiveaways/mkw-remote-together/releases/tag/v0.15)) contient le dossier `mkw-together/` avec les éléments
ci-dessous. Les quatre DLL sont aussi dans le dossier [`dll/`](dll/) de ce dépôt : si l'une manque à côté de
`mkw-together.exe`, copiez-la depuis ce dossier.

| Fichier | Rôle |
|---|---|
| `mkw-together.exe` | le lanceur et le jeu |
| `steam_api64.dll` | la bibliothèque de Steam (Steamworks SDK 1.65), **indispensable à Remote Play Together** |
| `SDL3.dll`, `libopus-0.dll`, `libusb-1.0.dll` | bibliothèques d'entrée, d'audio et USB |
| `setup/` | les outils qui préparent le jeu sur votre machine |
| `internet/` | le LAN par internet : son aide (Node.js et node-datachannel) |

SHA-256 de `steam_api64.dll` : `e6d9bafb9a41e42fba7b21553db49f8719027af3f0deb23ff86cfc44d60e776d`
(c'est le fichier officiel de Valve, vérifiable avec `certutil -hashfile steam_api64.dll SHA256`).

## Comment ça marche

Remote Play Together est la fonction de Steam qui diffuse la fenêtre et le son du jeu à vos amis. Leurs manettes
(ou claviers) deviennent les joueurs 2, 3, 4… du jeu en écran partagé, jusqu'à 8 joueurs selon le mode. Ils n'ont
besoin que de Steam, de l'application Steam Link, ou d'un navigateur avec un lien invité : **pas du jeu**.

Le jeu se déclare à Steam sous l'identité d'un jeu de votre bibliothèque qui supporte Remote Play Together
(par défaut RetroArch, App ID `1118310`, gratuit). Vos amis voient donc le nom de ce jeu dans Steam.

### Ce qu'il faut

- Windows 10 ou 11 x64, processeur x86-64 avec AVX2 (sans AVX2 : le zip `-noavx2`), GPU Vulkan 1.3, environ 30 Go libres, 16 Go de RAM conseillés.
- Steam installé, lancé et connecté sur le PC qui fait tourner le jeu (l'hôte).
- Un jeu de votre bibliothèque avec Remote Play Together installé dans Steam (par exemple Streets of Rage 4, ou
  RetroArch qui est gratuit).
- Votre dump de Mario Kart World.

### Installation

1. Téléchargez le zip depuis ce [lien de téléchargement](https://github.com/sinedgiveaways/mkw-remote-together/releases/download/v0.15/mkw-together-v0.15-windows-x64.zip) et dézippez-le dans un dossier.
2. Lancez `mkw-together.exe`, ouvrez **Fichiers du jeu**, choisissez votre dump puis appuyez sur **Set up**.
   La première préparation est longue (le jeu est compilé sur votre machine). Ensuite, **Jouer**.

### Activer Remote Play Together

`steam_api64.dll` est déjà à côté de `mkw-together.exe` : il n'y a rien à télécharger.

1. **L'App ID : le jeu Steam de votre choix.** mkw-together se fait passer auprès de Steam pour un jeu de votre
   bibliothèque. Vous pouvez choisir **n'importe quel jeu que vous possédez**, du moment que sa page Steam indique
   « Remote Play Together ». L'App ID est le numéro dans l'adresse de sa page du magasin :
   `store.steampowered.com/app/<numéro>/`. Vos amis verront le nom de ce jeu dans Steam.

   Exemple avec **Streets of Rage 4** (App ID `985890`), qui fonctionne bien avec les manettes de l'hôte et des
   invités. Dans `mkw.ini` (à côté de `mkw-together.exe`) :

   ```ini
   [steam]
   steam_appid = 985890
   ```

   RetroArch (`1118310`, gratuit) fonctionne aussi. Le même réglage existe dans le menu : `F1` > Multiplayer > Steam
   Remote Play Together > Steam App ID (pris en compte au démarrage suivant). **Enter a Steam App ID** permet d'y
   taper un autre numéro.

2. **Lancer depuis Steam** (nécessaire pour que les manettes de vos amis arrivent dans le jeu) :
   - installez dans Steam le jeu choisi à l'étape 1 (ici Streets of Rage 4) ;
   - clic droit sur ce jeu > Propriétés > Général > Options de lancement, puis saisissez le chemin de `mkw-together.exe` entre
     guillemets suivi de `%command%`, par exemple :

     ```
     "C:\Users\vous\Downloads\mkw-together\mkw-together.exe" %command%
     ```

   - appuyez sur Jouer sur ce jeu dans Steam. Pour retrouver le vrai jeu, videz les options de lancement.

   Lancé directement depuis son dossier, le jeu accepte les invitations, mais Steam ne lui donne pas les manettes
   des invités. Un raccourci « jeu non-Steam » ne fonctionne pas non plus.

3. **Inviter.** Dans le jeu, menu `F1` > Multiplayer > **Steam Remote Play Together** :
   - **Invite friends** ouvre la liste d'invitation de Steam ;
   - **Copy guest link** copie un lien à envoyer à n'importe qui (navigateur ou Steam Link, sans compte ami).

   En choisissant le multijoueur local (2 à 4 joueurs), le jeu demande comment les autres joueurs rejoignent, même
   quand chaque joueur a déjà une manette, et peut ouvrir la liste d'invitation. Quand les invités ont rejoint et
   appuyé sur un bouton de leur manette, choisissez de nouveau le mode.

Dans `logs/mkw.log`, la ligne `steam: running as App ID ...; Remote Play Together ready` confirme que tout est prêt.

## Jouer en ligne dans un navigateur

Le jeu est diffusé dans le navigateur de tes amis par un lien Cloudflare. **Tes amis n'ont besoin que d'un navigateur**
(Chrome, Edge ou Firefox, aussi sur téléphone) : ni Steam, ni le jeu. De ton côté, rien à régler : pas de port à ouvrir.

1. Dans la partie, menu `F1` > Multiplayer > **Partie en ligne dans un navigateur (Cloudflare)** > **Démarrer et copier le
   lien**. Ou choisis le multijoueur local, puis **Ami dans un navigateur (copier un lien)**. La
   première fois, `cloudflared.exe` (55 Mo, le programme officiel de Cloudflare, vérifié) est téléchargé à côté de
   `mkw-together.exe`.
2. Quelques secondes plus tard, un message dit que le lien est copié : une adresse `https://<mots>.trycloudflare.com`.
   **Envoie-la à tes amis** (Discord, messagerie…), jusqu'à 3 amis sur le même lien.
3. Chaque ami ouvre le lien et appuie sur **Sound: on**. Sa manette, son clavier ou les commandes tactiles de son
   téléphone deviennent un joueur, et sa page affiche lequel (« Connected as player 2 »). Un message te prévient quand
   il est là.
4. Choisis le **multijoueur local** pour le nombre de joueurs : tes amis comptent comme des manettes branchées.

- **Clavier de l'ami** : WASD pour le stick, flèches pour le stick droit, J/K/U/I = A/B/Y/X, Q/E = L/R, 1/3 = ZL/ZR,
  Entrée = +, Retour arrière = -.
- **Un ami avec plusieurs manettes** : chaque manette branchée chez lui (3 au maximum) prend un joueur dès qu'on appuie
  sur un de ses boutons, et libère sa place 2 secondes après avoir été débranchée.
- **Avec Steam Remote Play Together** : les 2 marchent dans la même partie, chacun prend le joueur libre suivant.
  4 joueurs en tout.
- **Qualité** (`F1` > Multiplayer, sous le flux) : résolution 480p, 720p, 900p ou 1080p, débit de 2 à 12 Mb/s, 30 ou 60
  images par seconde. Par défaut 720p, 4,5 Mb/s, 30 images par seconde. Chaque ami prend ce débit sur ton envoi
  (4,5 Mb/s pour 3 amis : environ 13,5 Mb/s). Si l'image saccade chez eux, baisse d'abord le débit.
- **Le lien est la clé** : toute personne qui l'a peut rejoindre tant que le flux tourne. `F1` > Multiplayer > **Arrêter**
  l'arrête, quitter le jeu aussi.
- Windows seulement.

### Bon à savoir

- Les invités ne peuvent pas ouvrir le menu (`Esc`, `F1`, `F10`, `F11` restent à l'hôte).
- Un invité sans manette obtient un joueur à la première touche pressée (WASD, Espace, Maj…).
- Les réglages Steam Input du jeu choisi comme App ID changent le résultat. RetroArch (`1118310`) et
  Streets of Rage 4 (`985890`) ont fonctionné pour les manettes de l'hôte et des invités.
- Le jeu lit l'App ID au démarrage : un changement demande un redémarrage.
- Sous Linux Wayland, si les invités voient « Steam not launched with -pipewire », lancez Steam avec
  `steam -pipewire`. (Ce build ne fournit que le zip Windows.)
- **Mises à jour :** l'écran d'accueil propose les nouvelles versions publiées dans ce dépôt
  (`sinedgiveaways/mkw-remote-together`) et les installe. **Paramètres > Avancé > Dev > Rechercher les mises à jour**
  désactive la vérification.

### État des tests

Le support de Remote Play Together a été testé contre la bibliothèque Steam 1.65 et une simulation de Steam
(démarrage, invités qui arrivent et partent, manette d'invité en joueur 2, clavier d'invité en joueur 3, lien
invité, erreurs). La documentation du projet indique qu'une vraie session avec des amis via Steam n'avait pas
encore été faite au moment de son écriture.

### Vérifier le build

Les zips sont ceux que GitHub Actions a construits dans ce dépôt pour le tag `v0.15`. SHA-256 :
`3b21d53c7e2f4b0fbf223dc649ade2e9174c1f9fc3cf280e3bd959e7f1d7a3b5` (`mkw-together-v0.15-windows-x64.zip`) et
`511fad3f1755f935eb9ca187917c329ab4d0cbc13b5e614db0a4c7642b2e7e7f` (`-noavx2`). Vérifiable avec
`certutil -hashfile <zip> SHA256` et `gh attestation verify mkw-together.exe --repo sinedgiveaways/mkw-remote-together`
(la v0.10 : `--repo sinedgiveaways/mkw-recomp`). Documentation détaillée :
[`docs/guides/remote-play.md`](docs/guides/remote-play.md).

La v0.7 (`MKW-remote-together-v0.7-windows-x64.zip`, avec `mkw.exe`) reste disponible dans sa
[Release](https://github.com/sinedgiveaways/mkw-remote-together/releases/tag/v0.7).


## Contenu du dépôt

Ce dépôt contient à la fois la page des joueurs, les releases et tout le code de MKW Together (depuis le 24/12/2026 ;
avant, le code était dans le fork `sinedgiveaways/mkw-recomp`).

| Élément | Rôle |
|---|---|
| `README.md`, `README.en.md`, `logo.jpg`, `background.jpg` | Cette page, en français et en anglais, et ses images |
| `dll/` | Les DLL du zip, à copier à la main si l'une manque |
| `recomp/`, `runtime/`, `sm86/`, `third_party/` | Le code : la recompilation du jeu, le runtime qui remplace la console, la traduction des shaders, le code d'autres projets |
| `internet/` | Le LAN par internet : l'aide qui relie directement les PC des amis à celui de l'hôte (WebRTC) |
| `tools/`, `tests/`, `i18n/`, `docs/` | Les outils (build, setup, mises à jour), les tests, les textes des menus traduits et la documentation (pour les développeurs : [ARCHITECTURE.md](ARCHITECTURE.md) et [tools/build/](tools/build/README.md)) |
| `.github/` | Les workflows : builds, releases, builds de test |
| `AGENTS.md`, `CLAUDE.md`, `GEMINI.md`, `.kiro/` | Les consignes des assistants IA |
| `ARCHITECTURE.md`, `CONTRIBUTING.md`, `CHANGELOG.md`, `LICENSE` | L'architecture, les règles de contribution, les notes de version et la licence (MIT) |
| `Makefile`, `pyproject.toml`, `uv.lock`, `.gitattributes`, `.gitignore` | La configuration du build et de Python |

---

*English version: [README.en.md](README.en.md).*
