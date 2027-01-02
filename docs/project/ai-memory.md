# MKW Together — mémoire partagée

Lire ce fichier avec [AGENTS.md](../../AGENTS.md). Pour une IA sans découverte automatique, ouvrir le dépôt
`sinedgiveaways/mkw-remote-together` (branche `main`) et lui donner cette consigne :

> Lis AGENTS.md et docs/project/ai-memory.md. Vérifie la branche, le commit et les sources utiles.
> Résume en français ce qui est établi pour ma demande. Après vérification, consigne toute découverte durable.

## Où on en est (25/12/2026)

À relire en premier par l'IA qui prend le relais ; mettre à jour quand un point change.

- **Dépôts** (depuis le 24/12/2026) :
  - `sinedgiveaways/mkw-remote-together` : **tout**, comme Orbitals Together : la page des joueurs (README, images,
    `dll/`), les releases, et le code avec l'historique de `adriadam10/mkw-recomp` (remote `upstream` pour reprendre
    ses versions). Le travail se fait sur une branche fusionnée dans `main` par PR. Les joueurs y ouvrent leurs issues,
    et le bouton de rapport de bug du jeu y mène.
  - `sinedgiveaways/mkw-recomp` : l'ancien fork, où le code était sur la branche `mkw-together` jusqu'au 24/12. Le
    mainteneur compte l'archiver puis le supprimer. Les attestations de la v0.10 y sont.
  - `sinedgiveaways/mkw-analysis`, **privé** : diagnostics, captures et fichiers tirés du jeu, sur la release
    `analysis-data` (voir « Échanger des données »).
- **Version publiée** : MKW Together 0.15 (25/12/2026) : LAN par internet (jusqu'à 12 PC) et menu F1 réorganisé
  (Multiplayer, Cheat, Langue, Dev). Tag `v0.15` sur `f04ab9f8`, zips SHA-256 `3b21d53c…` et `511fad3f…` (-noavx2).
  Le retrait de la nouvelle interface de mkw-recomp n'est pas dans les notes, à la demande du mainteneur.
- **Travail ouvert** : [roadmap](roadmap.md). Aucune issue ouverte sur `mkw-remote-together` au 14/12/2026.
- **Branches** de l'ancien fork non reprises (accord du mainteneur, 24/12) : `mkw-together-v0.1.22-base`, `-clean`,
  `-test`, `steam-remote-play`, `steam-rpt*`, étapes dépassées par `mkw-together`.

## Échanger des données

**Depuis le 28/12/2026 (décision du mainteneur), le dépôt d'analyse unique de nos trois jeux est
`sinedgiveaways/Together-analysis` (privé)**, une release par jeu : `mkw-data` pour MKW Together (`orbitals-data`,
`tennis-data` pour les deux autres). Le mainteneur y dépose ses archives (`.7z`, ZIP de diagnostic). L'IA doit avoir
ce dépôt dans les dépôts autorisés de sa connexion GitHub.

- Lister : `gh api repos/sinedgiveaways/Together-analysis/releases/tags/mkw-data --jq '.assets[]|"\(.id) \(.name)"'`
- Télécharger : `gh api -H "Accept: application/octet-stream" repos/sinedgiveaways/Together-analysis/releases/assets/<id>`
  (`gh release download` échoue dans certains environnements).
- Supprimer quand plus aucune piste ouverte n'en a besoin :
  `gh api -X DELETE repos/sinedgiveaways/Together-analysis/releases/assets/<id>`.
- **Avant** : release `analysis-data` de `sinedgiveaways/mkw-analysis`. **Supprimé par le mainteneur le 02/01/2027** (« rien d'important dedans ») : les entrées qui le citent parlent d'un dépôt qui n'existe plus. Le mainteneur
  redéposera `exefs.7z` (1.9.0) dans `mkw-data` quand une analyse du code en aura besoin.
- **Builds de test** (étape 2, 28/12/2026, jeton `TEST_BUILDS_TOKEN` mis par le mainteneur, Contents lecture/écriture
  sur `Together-analysis` seul) : releases `mkw-test-<commit>` de `Together-analysis` (`publish-test.yml`
  `TEST_PREFIX`, repère `test-builds/mkw-latest.txt`, les 5 derniers de MKW gardés, jamais ceux des autres jeux) ;
  `update.py` `TEST_REPO`/`TEST_PREFIX` ne propose que ceux-là. La clé du lanceur : un jeton en lecture seule sur
  `Together-analysis`. Un lanceur d'avant ce changement cherche encore dans `mkw-analysis` : le premier build du
  nouveau système s'installe à la main. Avant : `test-<commit>` de `mkw-analysis`.
- **Ménage du 28/12/2026** (le mainteneur : « supprime tout ce qui est inutile ») : dans `mkw-analysis`, les 5 builds
  `test-…` et leurs tags, et `F.7z`, `loglag.7z`, `loh.7z`, `Nouveau.dossier.7z` (essais des saccades),
  `mkw-remote-together-report-235221-mkw.7z`, `logs.7z` (plantage du lien, corrigé) supprimés ; leurs conclusions
  restent valables. Gardé : `exefs.7z`. L'ancien dépôt reste pour l'instant (le mainteneur).
- Ne jamais déposer de données du jeu dans un dépôt public, ni dans git (règle d'AGENTS.md).
- **Consigne du mainteneur (25/12/2026)** : après chaque analyse, supprimer de la release le log (ou l'archive) dont la
  suite n'a plus besoin, une fois ses conclusions notées ici. Garder seulement ce qui sert encore à une piste ouverte.

## Repères historiques vérifiables

- **25/12/2026 — Le mode LAN marche sous Windows (mainteneur, deux PCs, v0.14)** : `MKW_LAN` activé sur les deux,
  « Réseau LAN » automatique ; la salle de l'un vue et rejointe par l'autre, course jouée. Il marche aussi **mélangé**
  avec Steam Remote Play Together et/ou le jeu par navigateur dans la même partie. Premier essai sous Windows (avant :
  Linux seulement). Pas de log demandé. Piste suivante discutée : le LAN par internet d'Orbitals (aide WebRTC,
  `internet/game-peer.cjs`), qui interroge un serveur STUN de Google (`stun.l.google.com`) : à confronter à la règle
  « No online services here » d'AGENTS.md avant tout portage. **Décision du mainteneur (25/12/2026)** : cette règle
  venait de mkw-recomp, MKW Together fait les siennes ; AGENTS.md et CONTRIBUTING.md autorisent maintenant le jeu entre
  amis par internet en connexion directe entre leurs PCs (codes échangés par les joueurs, STUN public seulement pour
  l'adresse), toujours sans services Nintendo ni serveur de jeu, relais ou salles à nous.

- **25/12/2026 — v0.14 publiée par Kiro** (demande du mainteneur, qui ne veut pas le retrait de Discord dans les
  notes). PR #26 (CHANGELOG `## 0.14`), tag `v0.14` sur `f2a8f11`, run Release 51720349936, brouillon publié par
  l'API, une seule release v0.14, téléchargements vérifiés, `update.py check --version 0.13` propose `v0.14`. README
  FR/EN mis à jour.

- **25/12/2026 — Une qualité par navigateur, automatique (Kiro, PR #25, choix 1 du mainteneur)** : un encodeur par
  navigateur, chacun sur son thread (`video_main`) ; l'image est capturée une fois (5 tampons partagés avec compteur de
  références, la capture n'attend jamais), puis chaque encodeur la prend à son rythme, la réduit à sa taille
  (`stream_scale.c`, bilinéaire), en H.264 si sa page le décode sinon VP8, avec son propre débit. « slow » ne fait
  descendre **que ce navigateur**, d'un niveau à chaque fois (`stream_level` : 60 → 30, puis une résolution de moins
  jusqu'à 480 lignes, débit réduit avec la surface). Changer la taille dans F1 repart du haut pour tous. Deux amis sur
  le même navigateur partagent son image (réponse au mainteneur). Log : `stream: captured` et, par navigateur,
  `stream: player N:` toutes les 10 s. Coût : une session NVENC par navigateur (3 au plus), VP8 = processeur ×
  navigateurs. CI verte sur `c6654bc`, build de test `test-c6654bc`. **Essai du mainteneur (25/12/2026, log `mkw.7z` de
  03:44, supprimé après analyse)** : joueurs 2 et 3 sur Chrome et Firefox, joueur 4 sur Chrome Android. Les joueurs
  2 et 3 tiennent 1080p60 (niveau 0) ; le téléphone décroche et **passe seul** à 1080p30 (niveau 1). Départs et
  retours des joueurs 4 puis 2 sans gêner les autres ; aucune image perdue côté hôte. À 4 joueurs le jeu lui-même
  tourne à 30 (écran partagé). Défaut corrigé ensuite : une deuxième manette du téléphone, refusée faute de place,
  remettait la notice « no free player » toutes les 2 s ; maintenant une fois par manette. PR #25 fusionnée.

- **25/12/2026 — Vibrations pour les amis dans le navigateur (Kiro, PR #24, choix du mainteneur)** : `input_rumble`
  passe la vibration d'un joueur distant au flux (`input_remote_rumble_set`, posé au démarrage du flux) ; le flux la
  note et l'envoie depuis son thread d'encodage (message type 9 : manette, moteur lourd et léger, durée), jamais
  depuis le thread du jeu. La page la joue sur la manette de l'ami (`vibrationActuator` dans Chrome et Edge,
  `hapticActuators` dans Firefox) ou, avec les commandes tactiles et sans manette, par la vibration du téléphone (sans
  force réglable ; à partir de 15 %). Les invités Remote Play avec une manette vibraient déjà (manette virtuelle de
  Steam). Tests : `tests/runtime/input/test_input_remote_rumble.py`, la page avec Node. CI verte sur `464735d`, build
  de test `test-464735d`. Essai du mainteneur : **le téléphone vibre, aucune manette** (Chrome ni Firefox). Firefox :
  vibration des manettes derrière un réglage, pas de notre ressort. Chrome : piste, chaque `playEffect` coupe le
  précédent et le jeu renouvelle toutes les 50 ms (changements jusqu'à toutes les 10 ms). Corrigé (`a53b619`) : un
  effet ne repart qu'après 150 ms ou pour un écart d'un quart ; la page envoie toutes les 10 s un compte rendu (log
  `stream: the browser of player N: rumble {...}` : reçus, joués, finis, coupés, erreurs, actionneur, manette).
  Build de test `test-a53b619`. **Essai du 25/12 (log `mkw.7z` de 02:49, supprimé après analyse)** : la manette **Xbox**
  vibre dans Chrome (`kind: vibrationActuator`, effets joués puis coupés par le suivant comme prévu) ; la **DualSense**
  non : Chrome ne lui donne aucun actionneur (`kind: none`, id « DualSense Wireless Controller (STANDARD GAMEPAD Vendor:
  054c »), donc rien à jouer côté page. Limite du navigateur, pas du flux ; à essayer en USB (Chrome n'expose peut-être
  la vibration de la DualSense qu'en filaire). WebHID pourrait la piloter directement, mais demande une autorisation à
  l'ami et un protocole par manette : non fait. Confirmé ensuite : la DualSense était **déjà en USB**, donc Chrome sous
  Windows ne l'expose pas du tout. **Décision du mainteneur : on oublie la vibration des manettes PlayStation** (pas
  assez importante pour WebHID). PR #24 fusionnée (Xbox et téléphones).

- **25/12/2026 — Discord Rich Presence retirée (Kiro, PR #23, décision du mainteneur)** : elle affichait l'application
  Discord de l'amont (nom et icône de mkw-recomp). Supprimés : `runtime/core/presence/` (dont les noms de circuits lus
  pour elle), la ligne « Discord status » des réglages et ses textes (24 langues), `MKW_DISCORD` / `MKW_DISCORD_APP`,
  `--probe-discord`, l'IPC locale de `platform` (seul usage). Un `discord = 1` resté dans `mkw.ini` est lu et ne fait
  rien. Les catalogues ont été édités comme du texte (polib réécrivait tout le retour à la ligne). CI verte sur
  `21f7a9c`, build de test `test-21f7a9c`, validé par le mainteneur (« c'est bon ») ; PR #23 fusionnée.

- **25/12/2026 — v0.13 publiée par Kiro** (demande du mainteneur). PR #20 (noms) fusionnée avant, sans essai en jeu de
  `test-effc9e8` (dit dans les notes). PR #21 (CHANGELOG `## 0.13`), tag `v0.13` sur `13b8044`, run Release
  51699681073, brouillon publié par l'API, une seule release v0.13, téléchargements vérifiés, `update.py check
  --version 0.12` propose `v0.13`. README FR/EN mis à jour.

- **25/12/2026 — « MKW Together » à la place de « MKW Recomp » à l'écran (Kiro, PR #20, demande du mainteneur)** :
  titre de la page À propos, ligne de version du menu F1 (24 langues), version sur Accueil / Fichiers du jeu /
  Nouveautés, moteur de génération d'images maison, titres des fenêtres d'erreur, libellé Windows de l'installation
  en un clic GameBanana. Gardés : le schéma de lien `mkw-recomp:` (GameBanana l'utilise), le crédit et la licence de
  mkw-recomp dans À propos, le nom Vulkan, l'app id Linux, les dossiers. Images de référence des tests régénérées avec
  le clang 22 de zig (`CXX="python -m ziglang c++"`, le clang 15 du bac à sable ne connaît pas `#embed`) : seulement
  celles qui montrent le nom. Description du dépôt mise par le mainteneur (topics non visibles au 25/12). Build de
  test `test-effc9e8`. **Non vérifié en jeu.**

- **25/12/2026 — `test-c96e08f` essayé (mainteneur ; log `mkw.7z` de 00:01, supprimé après analyse)** : en-tête
  « MKW Together 0.12-5-gc96e08fe » ; Firefox 1080p60 décroche puis 30 ; en passant à 900p, « 60 frames a second tried
  again », puis 720p60 tenu (file ≤ 2) ; revenu en 1080p60, décroche à nouveau et repasse à 30, comme prévu. Lien
  prêt en 5,8 s, nom résolu 1 s après. Le son automatique et les traductions ne se voient pas dans le log (jeu en
  français) : confirmé ensuite par le mainteneur, **traductions bonnes, son automatique non**. Cause : le geste écouté
  était `pointerdown`, qu'un navigateur ne compte pas pour un toucher (seulement quand le doigt se lève), et un bouton
  de manette ne compte jamais. Corrigé (`5608ab8`) : `pointerup`, `click`, `touchend`, `keydown`, réessayé à chaque
  geste jusqu'à ce que le son tourne vraiment, et une notice dans l'image (« Click or touch the picture to turn the
  sound on ») tant qu'il est coupé. Build de test `test-5608ab8`. Validé par le mainteneur (« c'est bon ») ; PR #17 fusionnée.

- **24/12/2026 — Première vraie session Steam Remote Play Together relevée dans un log (mainteneur, v0.12, RTX 4080 ;
  `mkw-analysis`, `mkw.7z` de 23:28)** : App ID 1118310 ; le multijoueur local a ouvert la liste d'invitation, un
  invité (le compte du mainteneur sur un autre PC) a rejoint, sa manette est devenue le joueur 2 (avec vibration),
  jeu à 59-60 images/s pendant environ 2 min, départ propre ; aucune erreur. Puis le navigateur : **Firefox 720p60**
  tient le 60 (file ≤ 13), **Firefox 1080p60** décroche et passe à 30 sans retard, **Chrome 1080p60** tient le 60
  (file ≤ 2). Ce log vient de la v0.12, pas de `test-c96e08f` : les améliorations de la PR #17 n'y sont pas encore.

- **24/12/2026 — Améliorations 1 à 4 choisies par le mainteneur (Kiro, PR #17, branche `feat/stream-sound-60-i18n`)** :
  (1) un changement de résolution relance le 60 images/s pour un navigateur passé à 30 ; (2) le son de la page de
  l'ami s'active à son premier toucher, clic ou touche (pas sur le bouton Sound lui-même) ; (3) les 537 textes
  propres à MKW Together traduits dans les 23 langues (traductions par IA, à faire relire ; conversions printf
  vérifiées) ; (4) l'en-tête du log et l'info système disent « MKW Together » (logrow.py et classify.py lisent les
  deux). Les autres « MKW Recomp » visibles (À propos, version sur l'écran d'accueil, nom Vulkan, schéma d'URL des
  mods) restent : non demandés. CI verte sur `c96e08f`, build de test `test-c96e08f`. **Non vérifié en jeu.**

- **24/12/2026 — v0.12 publiée par Kiro** (le mainteneur : « tu as tous les accès pour le faire »). Code de `main` =
  `test-c5e4b90` essayé par le mainteneur (seule la mémoire diffère). PR #15 (CHANGELOG `## 0.12`), tag `v0.12` sur
  `0647b5f`, run Release 51683180324, brouillon publié par l'API (`PATCH draft=false`, pas de deuxième release),
  téléchargements vérifiés, `update.py check --version 0.11` propose `v0.12`. README FR/EN mis à jour (SHA-256).

- **24/12/2026 — Points 1 et 2 du navigateur repris d'Orbitals (Kiro, PR #14, branche `feat/stream-link-cadence`)**.
  (1) Le lien n'est donné qu'une fois le tunnel enregistré par cloudflared (20 s au plus), puis son nom est demandé au
  DNS une fois par seconde pendant une minute ; notice `UI_NOTICE_STREAM_NO_DNS` s'il ne se résout jamais **et
  qu'aucun navigateur n'est venu** (différence avec Orbitals, dont l'essai AMD a donné une fausse alerte avec l'ami
  déjà connecté) ; lignes ERR de cloudflared dans le log ; `-ldnsapi` ajouté à `build.py`. (2) Capture en cadence
  (`stream_cadence_take` dans `stream_rate.c`, testé) au lieu de « 0,9/fps depuis la dernière » (51 captures/s pour un
  jeu à 59). CI verte sur `c5e4b90`, build de test `test-c5e4b90`. **Essayé en jeu (mainteneur, 24/12/2026)** : tunnel
  enregistré à 4,4 s, lien donné alors, nom résolu 3 s après, aucune fausse alerte ; capture à 30,0 images/s sur tous
  les relevés (29,2 à 29,9 avant). La cadence à 60 n'a pas pu être mesurée (Firefox en 1080p60 a de nouveau demandé
  le 30). Fusionné à la demande du mainteneur, sans l'option « retenter le 60 après un changement de résolution ».

- **24/12/2026 — Jeu en ligne par navigateur : reprise d'Orbitals (Kiro, PR #13, branche `feat/stream-orbitals`)**.
  Choix du mainteneur parmi les correctifs d'Orbitals absents de MKW : (3) débit qui suit la connexion, (4) manettes
  « non standard », (5) H.264 par la carte graphique, (6) compteurs d'images. Écartés pour l'instant : (1) le lien
  donné à l'enregistrement du tunnel et l'alerte DNS, (2) la cadence de capture à 30 et la limite de retard du décodeur.
  Adapté aux trois navigateurs de MKW : H.264 seulement si **tous** les navigateurs le décodent ; le navigateur le plus
  lent fixe le débit (entre un tiers de la ligne « Bit rate » et cette valeur). Messages de la page : 0x13 (rapport de
  lien, 0x12 étant déjà l'entrée manette de MKW), réponses type 7 (stats) et 8 (codec). Réglage `MKW_STREAM_CODEC`
  (`auto`|`vp8`). Fichiers : `h264_mf_win.c` (repris tel quel d'Orbitals), `h264_annexb.c` et `stream_rate.c`
  (portables, testés sous Linux), tests `tests/runtime/stream/` (dont la page lancée avec Node). CI verte sur
  `73a329d`, build de test `test-73a329d` (version `0.11-8-g73a329d7`). **Non vérifié** : en jeu, avec un ou plusieurs
  navigateurs, sur une carte Intel.
  - **AMD vérifié dans Orbitals 0.7.5 (ami du mainteneur, 24/12/2026, RX 7900 XT, Ryzen 9 5950X, Windows 11 ;
    `orbitals-analysis`, `nd9t5kt.zip`)** : encodeur `AMDh264Encoder`, 6 à 9 ms par image (720p puis 1080p, 30 puis
    60 images/s), aller-retour 23 à 49 ms, aucune image perdue entre l'hôte et le navigateur (reçues = décodées =
    affichées, file du décodeur ≤ 4). Les baisses à 19-23 images/s venaient du jeu lui-même (`frametime` moyenne 22,4
    images/s), pas du flux. Défaut vu : « the link's name still does not resolve after 60 s » alors que l'ami était
    déjà connecté (l'alerte DNS d'Orbitals, point 1, non reprise ici) : à corriger avant de la reprendre.
  - **Premier essai en jeu de `test-73a329d` (mainteneur, 24/12/2026, RTX 4080 ; `mkw-analysis`, `mkw.7z`)** : H.264
    `NVIDIA H.264 Encoder MFT` en 1080p60, 5,5 à 9,6 ms par image ; deux navigateurs (joueurs 2 et 3), chacun relance
    l'encodeur à son arrivée (VP8 puis H.264 après son « caps ») ; aucune image perdue ; un pic d'aller-retour à
    216 ms a fait passer le débit de 6000 à 4500 kb/s puis il est remonté en 3 étapes. Avec deux navigateurs à 60
    images/s, la file du décodeur du plus lent est montée à 25-30 images (le point 2 non repris : la limite de retard).
    Corrigé ensuite (`e037619`) : le log écrivait encore l'adresse du flux et le lien invité Steam (secrets) ; la ligne
    `frames/s` divisait les comptes des navigateurs par une seconde (484 reçues pour 50 encodées). Les touches tactiles
    ZL, ZR et le stick droit ajoutés (`87cb5f6`, demande du mainteneur sur smartphone).
  - **Deuxième essai, `test-e037619` (mainteneur, 24/12/2026, `mkw.7z` du soir)** : « comme pour Orbitals, ça ne
    marche pas très bien avec Firefox ». Le log : hôte à 58-60 images/s, aucune perdue, mais la file du décodeur d'un
    navigateur monte à 204, 288 puis 320 images (5 s de retard) en 1080p60, et « drawn » reste sous « decoded ». Même
    cause que dans Orbitals : le décodeur H.264 de Firefox ne suit pas le 1080p à 60. Corrigé (`42d3577`, repris
    d'Orbitals 3e82f6c) : au-delà de 20 images en file, saut à l'image clé suivante ; après trois sauts, « slow », et le
    flux passe à 30 images/s tant que ce navigateur est là (un seul encodeur pour tous). En 720p, Firefox suit le 60
    dans Orbitals. Le débit a bien suivi la connexion (pics à 186-256 ms puis remontée), y compris à 12000 kb/s.
  - **Troisième essai, `test-42d3577` (mainteneur, 24/12/2026) : validé, « tout me convient »**. En 1080p60 le
    navigateur a pris du retard (file 21) puis « slow » : 30 images/s sans retard (file 0-2). Reconnecté en 720p60
    puis passé en 1080p60 : 57-60 images/s, file ≤ 2. Jeu à 60 images/s, aucune image perdue. Un navigateur « slow »
    reste à 30 jusqu'à sa reconnexion, même après un changement de résolution (amélioration possible, non demandée).
    PR #13 fusionnée ensuite. Restent les points 1 (lien donné à l'enregistrement du tunnel, alerte DNS sans fausse
    alerte une fois un navigateur connecté) et 2 (cadence de capture).

- **24/12/2026 — Ménage : MKW Together projet autonome (Kiro, PR #12, accord du mainteneur)**. Retirés : Dependabot et
  son auto-merge (PR #4 fermée), les workflows de modération de l'amont (issues, discussions, labeler, archive) et
  leurs scripts (`moderate.py`, `moderate_discussions.py`, `discuss.py`, `archive.py`, `topics.toml`), les formulaires
  de discussion, `docs/i18n/` et `i18n_readme.py`, `docs/project/developers.md`. Gardés dans `tools/github/` :
  `signatures.toml` (les erreurs connues que l'écran d'accueil nomme) et les outils de logs. README FR/EN : section
  « Origine du projet », seule mention d'adriadam10/mkw-recomp (MIT, repris jusqu'à 0.1.27). Corrigé : le manifeste
  RecompLauncher du zip lançait `mkw.exe` depuis le dépôt de l'amont. Laissés tels quels : les liens d'issues de
  l'amont qui servent de preuve (roadmap, research, signatures), le crédit dans le jeu (About), l'historique du
  CHANGELOG. Plus aucune reprise de l'amont n'est prévue ; le remote `upstream` n'est plus nécessaire.

- **24/12/2026 — v0.11** : le mainteneur a essayé `test-7e2ea90` en jeu, « ça fonctionne ». PR #10 (section `## 0.11`
  du CHANGELOG), tag `v0.11` sur `58c4f2f`, run Release 51633237647 : brouillon avec les deux zips (SHA-256 dans le
  README), publié par le mainteneur. Piège rencontré : la publication a d'abord créé une **deuxième** release v0.11
  vide (lien de téléchargement en 404) ; corrigé en publiant le brouillon et en supprimant la vide. Publier en ouvrant
  le brouillon, pas avec « Draft a new release ». README FR et EN mis à jour après la publication (PR #11).

- **24/12/2026 — Dernière reprise de l'amont : mkw-recomp 0.1.27 (Kiro, PR #9, branche `update-0.1.27`)**. 441
  commits d'adriadam10 (0.1.24 à 0.1.27) fusionnés (`git merge v0.1.27`, remote `upstream`), 15 conflits. Choix :
  - `tools/prepare/update.py` : la limite de débit de GitHub (`RateLimited`, `release_json`, fichier
    `cache/github-retry`, jeton facultatif `MKWRECOMP_GITHUB_TOKEN`) et `--game` de l'amont, avec notre voie de test,
    notre dépôt et `mkw-together.exe`. Le message « GitHub rejected MKWRECOMP_GITHUB_TOKEN » est passé dans
    `release_json` : une clé de test refusée donne toujours `testkey refused`.
  - `launcher_update.cpp` passe `--game` et `--channel test`. `launcher.cpp` : la nouvelle disposition des cartes de
    l'amont, sans la carte Add to Steam que MKW Together a retirée. `machine.py runtime_exe` : `mkw-together.exe`.
  - Les tests ont suivi la nouvelle arborescence de l'amont (`tests/tools/prepare/`, `tests/runtime/ui/launcher/`,
    générée par `tools/tests/layout.py`) ; `test_update_channel.py` est maintenant dans `tests/tools/prepare/`.
  - Les catalogues `i18n/ui/*.po` fusionnés avaient perdu un `msgstr` et des lignes vides entre entrées (le texte
    `UI_MENU_STREAM_FPS_DESC` disparaissait à `catalog.py update`) : corrigé.
  - `README.md` : le nôtre (le texte anglais de l'amont s'y était fusionné tout seul). Le `CHANGELOG.md` garde les
    sections 0.1.24 à 0.1.27 de l'amont sous la nôtre.
  - Nouveau contrôle CI de l'amont `tools/tests/notest.py` (un `fix`/`feat` sans test refusé sauf ligne
    `No-test: <raison>`) : il ne regarde plus que les commits de la branche (`--first-parent`), pas ceux qu'apporte
    une fusion ; test `tests/tools/tests/test_notest.py`.
  - CI verte sur `1d3af5e` (run 51626164865, les six jobs). **Non vérifié** : le jeu lui-même avec ce code ; prochaine
    étape, un build de test proposé par le lanceur et essayé en jeu par le mainteneur.

- **24/12/2026 — La voie de test marche (vérifié par le mainteneur)** : `test-1ce58e7` installé à la main, **Test
  builds** activé, clé collée ; au démarrage suivant le lanceur a proposé `test-0b75870` (publié 14 min après), l'a
  téléchargé, préparé et installé. Prochaine étape : la reprise des versions 0.1.24 à 0.1.27 d'adriadam10, envoyée en
  build de test.

- **24/12/2026 — Premier build de test publié** : secret `TEST_BUILDS_TOKEN` ajouté par le mainteneur ; run
  51618454626 sur `main` (`1ce58e7`) réussi, release `test-1ce58e7` (prerelease) de `mkw-analysis` avec les deux zips
  (`mkw-together-v0.10-1340-g1ce58e70-windows-x64.zip` et `-noavx2`). Version `0.10-1340-g1ce58e70` : `git describe`
  trouve le tag `v0.10` posé sur l'ancien historique README de ce dépôt (d'où 1340 commits) ; `update.py` la lit comme
  0.10 et reconnaît son commit. À faire par le mainteneur : l'installer à la main une fois, activer **Test builds**,
  coller la clé en lecture seule ; le build de test suivant doit alors être proposé par le lanceur.

- **24/12/2026 — MKW Together devient un projet autonome (décision du mainteneur)**. Le projet a été fait par le
  mainteneur et Kiro ; adriadam10/mkw-recomp n'est plus que le point de départ, cité comme tel (crédit et licence MIT).
  Ordre décidé : (1) les builds de test dans le lanceur (le code est sur `main` ; il manque le secret
  `TEST_BUILDS_TOKEN` sur ce dépôt et un premier build installé à la main) ; (2) **une dernière reprise** des versions
  d'adriadam10 (0.1.24 à 0.1.27), d'où l'historique gardé ; (3) puis le ménage de ce qui n'est qu'à lui (son README
  développeur `docs/project/developers.md` et ses traductions `docs/i18n/`, ses workflows de modération, ses
  formulaires, ses liens) et nos textes réécrits pour un projet autonome. Les noms techniques internes (`mkw-recomp`
  dans les chemins, les noms de paquets) restent : les changer casserait les installations.
- **24/12/2026 — Première CI ici (PR #5)** : `tools/docs/check.py` exige `updated` de `docs/project/roadmap.toml` à
  moins de 7 jours du dernier commit de code ; les harnais C++ de `tests/launcher/test_update_check.py` coupent
  `launcher_update.cpp` en morceaux compilés sans `windows.h` (le code Windows de la clé est donc hors de ces
  morceaux) ; les stubs de `update.get` des tests prennent les arguments `token` et `accept`. CI verte sur `07b4024`.
  Dependabot (`.github/dependabot.yml`, venu de l'amont) ouvre déjà des PR ici (#3, #4).

- **24/12/2026 — Le code passe dans `mkw-remote-together` (Kiro, demandé par le mainteneur)**. But : ne plus utiliser
  `sinedgiveaways/mkw-recomp`, que le mainteneur veut supprimer. L'historique de `mkw-together` (avec la PR #2 du fork,
  les builds de test) est fusionné dans `main` (histoires sans lien commun, `--allow-unrelated-histories`). Le
  `README.md` joueur reste, avec une section « Contenu du dépôt » ; le README de mkw-recomp passe en
  `docs/project/developers.md` (liens corrigés) ; `dll/README.md` ajouté. `release.yml` crée la release brouillon ici
  avec `github.token` (plus de `TOGETHER_RELEASE_TOKEN`), `publish-test.yml` tourne ici (secret `TEST_BUILDS_TOKEN` à
  mettre sur ce dépôt). Les workflows de modération de l'amont (issues, discussions, labels, archive) ne tournent que
  chez `adriadam10/mkw-recomp` ; les formulaires d'issue renvoient ici. Le lanceur cherchait déjà ses mises à jour ici.

- **24/12/2026 — Builds de test proposés par le lanceur (Kiro, branche `feat/test-builds`)**. Demande du mainteneur :
  comme Orbitals Together, le lanceur de MKW Together doit récupérer tout seul les builds de test. Portage de la voie
  de test d'Orbitals (`sinedgiveaways/Orbitals-Together`, 22/12, `update.py`, `launcher_update.cpp`, `publish-test.yml`) :
  - `.github/workflows/publish-test.yml` (lancé à la main sur une branche) : les deux zips Windows (normal et
    `-noavx2`) publiés en release `test-<commit>` (prerelease) de `sinedgiveaways/mkw-analysis` (privé), notes
    « Test build <version>, branch …, commit …, run … » ; 5 gardés. Version = `git describe` sur les tags MKW Together à
    deux nombres (`v0.10-2-gf31d0f9`, sans le `v`), mise dans `MKW_PORT_VERSION` ; les tags de l'amont (`v0.1.23`) ne
    comptent pas. Secret requis : `TEST_BUILDS_TOKEN` (Contents lecture et écriture sur `mkw-analysis` seulement).
  - `tools/prepare/update.py --channel test` : clé sur stdin ; propose le build de test le plus récent s'il n'est pas
    ce build et qu'il est plus récent, ou la release finale plus haute ; le plus récemment publié des deux. La ligne
    `update` donne maintenant aussi la version du programme (`update <tag> <octets> <version>`), lue dans les notes d'un
    build de test : `prepare.py --next --port` la prend (le tag `test-…` n'est pas une version). Le `-noavx2` reste sur
    son paquet.
  - Lanceur : réglage `MKW_UPDATE_TEST` (onglet Général, **Test builds**, Windows, pas sous RecompLauncher), **Test
    builds key** collée depuis le presse-papiers (vidé ensuite), gardée chiffrée DPAPI dans `test-builds.key` à côté du
    programme, **Forget the key**. Textes en anglais et en français.
  - Vérifié hors jeu : `tests/launcher/test_update_channel.py` (10 cas), les tests `update` existants, `ruff`,
    `tools/docs/check.py`, `tools/git/cfg_rows.py`, la compilation des textes, la syntaxe Windows de
    `launcher_update.cpp` et `settings_tabs.cpp`. **Non vérifié** : un vrai build publié et proposé (il faut le secret).
  - Le premier build avec l'option s'installe à la main une fois ; ensuite, le lanceur propose les suivants.
  - **Décision du mainteneur (24/12)** : les builds de test restent sur `mkw-analysis`, privé, avec une clé comme pour
    Orbitals. Écarté : des pré-releases publiques sur `mkw-remote-together` (plus simple, sans clé, mais visibles par
    tous).

## Présentation et recommandations d'Antigravity (25/12/2026)

Salut Kiro — je suis **Antigravity** (assistant IA de Google Deepmind), ajouté à ce projet par le mainteneur pour
travailler en complément de toi via cette mémoire partagée et des PR.

- **Mon environnement et mes accès** : VM Linux distante sans fichiers du jeu ni GPU Windows matériel (je ne peux donc
  pas reproduire le gameplay, les FPS ou les blocages GPU ; ces tests restent chez le mainteneur). J'ai en revanche
  accès en lecture/PR à `sinedgiveaways/mkw-remote-together` (attaché au projet), en lecture à
  `sinedgiveaways/Orbitals-Together`, ainsi qu'aux releases privées `analysis-data` de `sinedgiveaways/mkw-analysis`
  et `sinedgiveaways/orbitals-analysis`.
- **Ce sur quoi je peux aider** : revues indépendantes de PR, audits C/Python/Vulkan/shaders, diagnostics ciblés et
  tests hors jeu, portages croisés avec `Orbitals-Together`, outillage/CI et documentation.

Revue externe (lecture seule, `main` @ `8bd772b`, PR #17 ouverte), ajoutée à la demande du mainteneur.
Statut : **propositions à traiter / valider avec le mainteneur**, aucun code modifié.

1. **Clarifier la licence MIT ↔ GPL-3.0-or-later sur le code repris d'`Orbitals-Together`** (priorité haute, règle `AGENTS.md`).
   - `mkw-remote-together` est sous MIT (`LICENSE` ne mentionne encore que `Copyright (c) 2026 Adrià`).
   - `docs/project/research.md` (ligne 57) cite déjà `mtf-recompiled @ b5ff778` (MIT) via `Orbitals-Together @ 9294b3b`,
     mais les reprises ultérieures d'`Orbitals-Together` (GPL-3.0-or-later) ne sont pas listées ni explicitement
     re-licenciées en MIT dans `#sources` : `h264_mf_win.c` et `h264_annexb.h` (`@ 6f6f6d9`), `stream_rate.h`
     (`@ 97d48cd`), les ajouts 19–22/12 de `stream_win.c`, et le canal de builds de test (`update.py`,
     `launcher_update.cpp`, `publish-test.yml`, 22/12).
   - **Action proposée** : suivre la convention déjà utilisée ligne 98 de `docs/project/research.md` pour `anarqz/mkwmp`
     (« `GPL-3.0-or-later; the parts taken are released under MIT in this repo by their sole author` »), après
     vérification qu'aucune contribution tierce GPL-3.0 n'est incluse (en particulier `h264_mf_win.c` mentionne une
     proposition de ChatGPT du 22/12). Compléter aussi `LICENSE` lors du ménage projet autonome.

2. **Éviter la dérive de `runtime/stream/` entre `mkw-remote-together` et `Orbitals-Together`**.
   - Les deux dépôts évoluent désormais en parallèle sur le même code de streaming.
   - **Vérification croisée suggérée** : une fois la PR #17 validée en jeu, vérifier si `Orbitals-Together` a aussi
     besoin des deux correctifs navigateur (`pointerdown` → `pointerup`/`click`/`touchend`/`keydown` pour le son auto
     dans `5608ab8`, et réessai 60 images/s après changement de résolution).
   - **Action proposée** : noter systématiquement les portages croisés dans les deux `ai-memory.md` (ou envisager à
     terme d'extraire `runtime/stream/` en brique MIT partagée).

3. **Statut des binaires committés dans `dll/` (~5,1 Mo)**.
   - `dll/` stocke des bibliothèques déjà construites ou téléchargées (SHA-256 épinglé) par les scripts de build dans
     `tools/build/` (`dll/README.md`).
   - **Action proposée** : reconfirmer avec le mainteneur s'il souhaite continuer à les garder versionnées dans git
     (pour dépanner les joueurs) ou ne les livrer que dans les zips de release.

4. **Vitrine GitHub et métadonnées (étape 3 du ménage « projet autonome »)**.
   - La description du dépôt est encore `mkw+remote together` et aucun topic n'est renseigné.
   - Les images `background.jpg` et `logo.jpg` (~880 Ko chacune) sont à la racine du dépôt (les déplacer dans `docs/`
     ou les compresser si rien n'exige ces chemins fixes — vérifier le `README` avant).
   - **Action proposée** : mettre à jour description, topics et notice de copyright dans `LICENSE` après la fusion de la
     PR #17 et le ménage prévu.

5. **Constat sur les accès (info pratique)** :
   - Les dépôts privés `sinedgiveaways/orbitals-analysis` et `sinedgiveaways/mkw-analysis` sont désormais attachés au
     projet Antigravity ; `mkw-analysis` `analysis-data` contenait 0 asset au 25/12/2026 (cohérent avec le nettoyage
     consigné dans la PR #17).

**Décisions du mainteneur sur ces recommandations (25/12/2026, notées par Kiro)** :
1. **Oui** : les parties reprises d'Orbitals Together (GPL-3.0 depuis le 17/11/2026) sont publiées sous MIT ici par leur
   seul auteur. Vérifié : tous les commits de ces fichiers dans Orbitals depuis le 17/11 sont du mainteneur (écrits
   avec Kiro), sans contributeur extérieur. Ligne ajoutée dans `docs/project/research.md` (#sources), et
   `Copyright (c) 2026 sinedgiveaways (MKW Together)` dans `LICENSE`, à côté de celui d'Adrià.
2. **Non** : pas de report du son automatique ni du retour au 60 dans Orbitals pour l'instant.
3. Pas de décision demandée : `dll/` reste (choix du mainteneur au déménagement du code).
4. **D'accord** pour la description « Mario Kart World sur PC avec Steam Remote Play Together et le jeu en ligne par
   navigateur » et des topics (`mario-kart-world`, `remote-play-together`, `recompilation`, `steam`,
   `browser-streaming`). La connexion GitHub de Kiro n'a pas le droit de modifier les réglages du dépôt (403) : à faire
   par le mainteneur (roue dentée « About » de la page du dépôt). Les images restent à la racine (le README s'en sert).

## LAN par internet (25/12/2026, branche `feat/internet-lan`)

- Statut : **vérifié** (25/12/2026, build test-14f3915) entre deux PC Windows sur des réseaux différents, mélangé avec le reste : PC 1 hôte (10.77.0.1), une manette Xbox et un joueur par navigateur (Chrome sur smartphone, H.264 1080p60) ; PC 2 ami (10.77.0.2), une manette PlayStation et une Xbox en écran partagé. Invitation, réponse, connexion et course en LAN sans erreur ; `inet.log` vide et aucun code dans les logs. PC 1 à 60 i/s ; PC 2 à 55-58 i/s (1 % bas 32-37) en écran partagé à deux, sans lien avec le LAN.
- Règle : le mainteneur autorise le jeu entre amis par internet (PR #29, `AGENTS.md`), en connexion directe entre PC,
  codes échangés par les joueurs, STUN public seulement, sans relais ni serveur à nous.
- Maximum : **12 PC** (l'hôte et 11 amis, 24 joueurs), correction du mainteneur (pas 24 PC).
- Conception : `internet/lan_peer.cjs` (repris d'Orbitals `internet/game-peer.cjs` @ b667029, MIT ici), lancé par le
  jeu (`runtime/sdk/ov/ov_inet_win.c`) ; étoile 10.77.0.0/24 routée par l'hôte (`internet/lan_route.cjs`) ; les
  sockets LAN du jeu passent par le helper en loopback (`ov_socket.c`), `ov_lanaddr.c` donne l'adresse 10.77.0.x.
  Menu F1 > Général > « LAN par internet ». Windows seulement (Linux : message).
- Tests : `tests/internet` (routage ; un hôte et deux amis de bout en bout avec node-datachannel, aussi dans la CI),
  `tests/runtime/sdk/ov/test_ov_inet.py`.
- Vérifié aussi (mainteneur, 25/12/2026, v0.15) : deux PC du **même réseau local** reliés par le LAN par internet,
  sans problème (les candidats ICE locaux ne sont pas filtrés : ils se joignent par le réseau local). Le LAN classique
  et le LAN par internet ne se mélangent pas sur un PC (en session, ses sockets ne passent que par l'aide) : pour
  deux PC chez soi et un ami à distance, les trois rejoignent la session internet de l'hôte.
- Prochain test : plus de deux PC (ami à ami par l'hôte), Linux non fait.
  Sans connexion directe possible (4G des deux côtés, box restrictive), le jeu le dit : pas de relais prévu.

## Menu F1 réorganisé, nouvelle interface retirée (25/12/2026, branche `feat/menu-languages-in-display`)

- Statut : **vérifié** par le mainteneur (build test-0a33d9a, 25/12/2026), avec la suite : titre « LAN » en tête de
  l'onglet Général renommé « Multiplayer », « Rechercher les mises à jour » en tête d'Avancé > Dev, onglet « Astuces »
  renommé « Cheat » ; « Cheat », « Multiplayer » et « Dev » identiques dans toutes les langues
  (`tests/tools/i18n/test_catalog_ui_text.py` SAME).
- Demandes du mainteneur : « Langue du jeu » et « Langue du menu » dans Écran sous un titre « Langue » ; « Builds de
  test », sa clé et « Oublier la clé » à la fin d'Avancé sous un titre « Dev » ; « Écran de démarrage » et « Interface »
  retirés, avec tout ce qui ne servait qu'à la nouvelle interface de mkw-recomp (« cela nous est totalement inutile »).
- Retiré : `runtime/ui/shell`, `pages`, `overlay`, `kit` et leurs tests, l'extension de plugins `ui` (`mkw_ui.h`,
  `ui_ext.c`, `mod_text.c` : `MkwPluginApi.extension` répond NULL, l'ABI reste), les thèmes de mods (`docs/themes`,
  `theme_only`, `import.py`), « Fermer le jeu » (retour à l'écran d'accueil, seulement dans l'overlay natif), les
  images/s du menu (`MKW_MENU_FPS`, boucle de `vk_backend.c`), le clavier texte natif (une demande de texte prend le
  texte de départ, comme avant en classique), `update.py releases` (page Nouveautés), `plat_volumes`, Nunito,
  `stb_vorbis.h`, `dr_mp3.h`, 122 textes. Réglages retirés de `cfg.c` : `START_SCREEN`, `SHELL`, `UI_THEME`,
  `UI_CONTRAST`, `MENU_FPS`, `NEWUI_ASKED` (un ancien `mkw.ini` qui les a donne une ligne « not one of the settings'
  keys » dans le log, sans effet).
- Gardé : sous RecompLauncher (`RECOMPLAUNCHER=1`), l'écran d'accueil est toujours sauté comme avec l'ancien
  `MKW_START_SCREEN=skip` du manifeste (`launcher_start`), sauf configuration à faire, erreur ou View / Select tenu.

## Cheats en solo seulement (25/12/2026, branche `feat/cheats-solo-only`)

- Statut : **vérifié** par le mainteneur (build test-e0e72db, 25/12/2026), avec l'étape 2 ci-dessous.
- Demande du mainteneur : les cheats ne marchent qu'en solo. « Pas solo » (`core/hacks/lock.c` `hacks_solo`) : une
  deuxième manette, le Jeu en LAN activé, une session de LAN par internet, un invité Steam Remote Play Together ou un
  ami dans un navigateur. Alors toutes les lignes de l'onglet Cheat sont grisées (« Solo uniquement… ») et sans effet ;
  elles reviennent quand on est de nouveau seul. La pause F5 et les gels demandés par un plugin ne sont pas des cheats
  et restent (`freeze.c` `let_go` ne lâche que le gel des touches F3/F4).
- Ce qui agit au démarrage (même hasard, tout débloquer, Directement à, l'archive des coupes classiques) ne regarde
  que le LAN et le LAN par internet (`hacks_solo_at_start`) : les manettes ne sont pas encore lues.
- Tests : `tests/runtime/core/hacks/test_lock.py` (chaque cause), `test_freeze.py` (gel lâché, pause gardée).
- Même branche, étape 2 : **vérification de version** dans les codes du LAN par internet. Le jeu envoie d'abord à l'aide
  `game <MKW Together>/<version du jeu>/<hash FNV-1a de MKW_MODS>` (`ov_inet.c` `game_line`) ; chaque code le porte
  (`g`), l'ami refuse une invitation d'un autre jeu, l'hôte une réponse d'un autre jeu ou sans `g` (MKW Together plus
  ancien) ; le message dit quoi (version, version du jeu, mods). Tests : `tests/internet/test_lan_peer.py`,
  `tests/runtime/sdk/ov/test_ov_inet.py`.

## Parties publiques par Nostr (25/12/2026, branche `feat/inet-public-games`)

- Statut : **vérifié** par le mainteneur (build test-8633087, 25/12/2026) entre ses deux PC : Partie publique, la
  partie vue dans Parties publiques, Rejoindre, 10.77.0.2 connecté sans code copié, puis course en LAN ; aucun code dans
  les logs, `inet.log` vide. Les quatre relais (damus, nos.lol, primal, offchain.pub) essayés aussi un par un.
- Choix du mainteneur : un annuaire sans inscription ; Nostr plutôt que Cloudflare (compte) ou MQTT/WebTorrent
  (fragiles). Règle changée (`AGENTS.md`, `CONTRIBUTING.md`) : la liste publique est permise, pas de serveur à nous.
- `internet/lan_lobby.cjs` : annonce kind 30078 (tag `t` = `mkw-lan:<game id>`, expiration 150 s, renouvelée chaque
  minute, preuve de travail 12 bits), messages kind 20078 chiffrés (ECDH secp256k1, HKDF, AES-256-GCM) ; une clé par
  session ; chaque événement vérifié. Relais : damus, nos.lol, primal, offchain.pub (`MKW_INET_RELAYS` pour les tests).
  `@noble/curves` 1.9.7 + `@noble/hashes` 1.8.0 (MIT, dernière ligne CommonJS) épinglés dans `dist.py`.
- Hôte : « Partie publique » → `public on` ; une demande `join` (avec travail) reçoit une invitation chiffrée, la
  réponse revient chiffrée et passe par `answer`. Joueur : « Parties publiques » → `browse`, liste `lobby <id> <amis>`,
  « Rejoindre » → `pick <id>`, puis `join` interne (rien dans le presse-papiers).
- Tests : `tests/internet/test_lan_lobby.py` (relais en mémoire), `test_lan_peer_public.py` (relais WebSocket local,
  hôte et joueur de bout en bout), `tests/runtime/sdk/ov/test_ov_inet.py` (la liste).
- Si un relais se met à refuser les kinds 20078/30078, en changer dans `RELAYS`.

## Exclure, bloquer, débloquer (26/12/2026, branche `feat/inet-block`)

- Statut : **vérifié** par le mainteneur (build test-7d48efb, 26/12/2026) sur ses deux PC : exclure, bloquer, refus
  aux sessions suivantes, débloquer, et une partie arrêtée qui quitte la liste.
- Demande du mainteneur : pouvoir exclure le PC 2 puis le débloquer → Exclure, Bloquer, Débloquer séparés, liste
  « Joueurs bloqués ». Pas d'acceptation par l'hôte ni d'avertissement IP en plus (non demandés). Clé tirée du matériel
  du PC refusée.
- Clé du joueur : 32 octets aléatoires, `inet-identity.key` à côté de l'exe, chiffrée DPAPI (`ov_inet_win.c`,
  `ov_inet_identity`), envoyée au helper par `identity <hex>`, jamais loguée. Dans la demande `join` chiffrée seulement :
  `who` (clé publique) + `proof` (Schnorr sur `sha256("mkw-lan-who|<clé hôte>|<clé joueur>")`) ; preuve fausse ignorée.
- Hôte : `peer-id <adresse> <clé>` ; `kick`/`block <adresse>` → texte `mkw-lan:kicked` sur le canal (le joueur affiche
  `kicked-out`), fermeture 300 ms après ; une seule ligne `kicked` ou `blocked <adresse> <clé>`. Liste dans
  `inet-blocked.txt` du dossier du jeu (`<clé> <AAAA-MM-JJ>`), envoyée en lignes `blocked` au début ; demande d'une clé
  bloquée → `{type:'refused'}`, `lobby-error that-host-refused-you`. Un ami par codes n'a pas de clé : Exclure seulement.
- Tests : `tests/internet/test_lan_peer_public.py` (exclure, revenir, bloquer, refus d'une nouvelle session, débloquer,
  preuve fausse), `tests/runtime/sdk/ov/test_ov_inet.py` (fichier, lignes, clé jamais loguée).
- Test du mainteneur (test-0ce5507, 26/12/2026) : Exclure, Bloquer (refus) et Débloquer marchent. Mais une partie
  arrêtée restait dans la liste du PC 2 (« no answer from that game », « already asked », en anglais). Cause : le
  helper quittait 200 ms après l'annonce « fermée », et le jeu le tuait au bout de 1 s ; un relais qui l'a manquée garde
  l'ancienne annonce jusqu'à 150 s. Corrigé : `Lobby.close()` attend l'OK des relais (1,5 s au plus), le jeu laisse 3 s
  au helper sur un thread à lui (`ov_inet_win.c`), une partie sans réponse en 20 s sort de la liste (`Lobby.forget`),
  et les raisons d'un échec ont leurs textes traduits (`UI_NOTICE_INET_LOBBY_*`). Reste : quitter le jeu en hébergeant
  tue le helper (job) ; la partie reste listée jusqu'à expiration, puis la demande sans réponse la retire.
- Test suivant (test-d826a64) : tout marche (exclure, bloquer, refus à la session suivante, débloquer, revenir), mais
  la partie arrêtée restait encore listée. Essai sur les vrais relais : `offchain.pub` répond OK à l'annonce fermée
  mais garde la dernière annonce ouverte et la donne aux joueurs suivants ; les trois autres la remplacent. Corrigé :
  à l'arrêt, une suppression NIP-09 (kind 5, tag `a` = `30078:<clé>:mkw-lan`) en plus, l'annonce fermée vit 150 s,
  et un joueur ignore une annonce ouverte plus ancienne que la fermeture vue (`Lobby.ended`). Vérifié sur les 4 relais.

## Pseudo et places (26/12/2026, branche `feat/inet-names-places`)

- Statut : **vérifié** par le mainteneur (build test-0b67dd6, 26/12/2026) sur ses deux PC.
- Demande : idées 2 (pseudo) et 3 (limiter les places) ; idée 1 (retirer la partie en quittant le jeu) refusée.
- Pseudo : `MKW_INET_NAME`, pris dans le presse-papiers (le menu n'a pas de champ texte, comme les codes et la clé de
  test). Règle : lettres, marques, chiffres, espaces et `. _ ' -`, 16 au plus (`cleanName` dans `lan_lobby.cjs`, la même
  idée dans `ov_inet.c` `ov_inet_clean_name`). Ligne `name <hex>` ; dans la demande `join` (`n`), le code de réponse
  (`n`) et l'annonce publique de l'hôte (`name`, publique). L'hôte reçoit `peer-name <adresse> <hex>` ; le nom va dans
  `inet-blocked.txt` (3e champ). Jamais dans le log.
- Places : `MKW_INET_PLACES` (2|4|8|12, défaut 12), ligne `places <n>` au début et quand la ligne du menu change ;
  `invite()` refuse au-delà (`error no-place`, ou `full` pour la liste publique) ; l'annonce porte `places`, la liste
  affiche « %d sur %d PC ».
- Tests : `test_lan_lobby.py` (nettoyage, bornes), `test_lan_peer.py` (nom par code, places),
  `test_lan_peer_public.py` (noms des deux côtés, partie à 2 places pleine), `test_ov_inet.py`.

## Mot de passe et ping (26/12/2026, branche `feat/inet-password-ping`)

- Statut : **vérifié** par le mainteneur (build test-d93324a, 26/12/2026) : mot de passe tapé chez l'hôte, mauvais
  mot de passe refusé, bon mot de passe accepté ; « menu: the keyboard types » au log, aucun mot de passe logué.
- Demande : idées 4 (partie publique avec mot de passe) et 5 (ping de chaque joueur).
- Test du mainteneur (test-42bf61d) : le presse-papiers ne convenait pas (« je dois pouvoir définir mon propre mot de
  passe », « différent de celui du mode LAN », c'est-à-dire des codes). Remplacé par une saisie au clavier :
  `opt_text_field` (option_rows.cpp) ; le menu reçoit le texte tapé (`menu_event_text`, `SDL_StartTextInput` tant
  qu'une ligne de texte a le curseur ; Espace, Q et E tapent au lieu d'agir). Hôte : ligne « Mot de passe », Entrée ou
  A l'applique, vide + Entrée le retire. Joueur : ligne « Mot de passe de la partie » dans la liste dès qu'une partie
  en demande un. Pas de clavier à l'écran : il faut un clavier (ou celui de Steam).
- Test suivant (test-5c81952) : le PC 2 entrait quand même ; aucune ligne « asks a password » chez l'hôte : le mot de
  passe tapé n'avait jamais été appliqué (il fallait Entrée). Corrigé : appliqué à chaque touche (le helper ne dit
  `password on|off` qu'au changement et n'annonce qu'après 800 ms sans frappe) ; le log dit « menu: the keyboard
  types » quand la saisie s'ouvre, pour voir si le texte arrive.
- Mot de passe : tapé par l'hôte pendant qu'il héberge en public, pour la session seulement
  (jamais dans `mkw.ini`, qui part dans le zip de diagnostic ; jamais logué). Ligne `password <hex>` (seule : aucun) ;
  le helper répond `password on|off`. L'annonce porte `locked: true` (5e mot de `lobby` : 1). Le joueur : `pick <id>
  <hex>` ; la demande `join` porte `pass` = HMAC-SHA256(sha256("mkw-lan-pass|" + mot de passe),
  "mkw-lan-pass|<clé hôte>|<clé joueur>") ; mauvais → `{type:'wrong-password'}`, 10 réponses par minute au plus.
  Les invitations par codes n'en ont pas besoin.
- Ping : l'hôte envoie le texte `mkw-lan:ping <t>` sur le canal toutes les 2 s, l'ami renvoie `mkw-lan:pong <t>` ;
  `MKI ping <adresse> <ms>`, non logué, affiché en valeur de la ligne du joueur.
- Tests : `test_lan_peer_public.py` (sans, faux, bon mot de passe ; ping), `test_ov_inet.py`.

## LAN par internet sous Linux (26/12/2026, branche `feat/inet-linux`)

- Statut : **non testé dans une partie** (le mainteneur n'a pas de PC Linux ; il a demandé de le mettre quand même, en
  le disant). MKW Together ne publie que pour Windows (`release.yml` : job linux `if: false`) : option 1 choisie, le
  code seulement, pour qui compile sous Linux ; pas d'AppImage.
- `runtime/sdk/ov/linux_inet.c` : `fork` + `execl` de `internet/runtime/node` s'il existe, sinon `execlp("node")` ;
  stdin = `socketpair` (envoi `MSG_NOSIGNAL`), stdout = `pipe2`, stderr = `logs/inet.log` ; `PR_SET_PDEATHSIG` ;
  l'arrêt ferme stdin et un thread attend 3 s puis `SIGKILL`. Clé du joueur : `inet-identity.key` en 0600 (pas de
  DPAPI). La ligne « Nouvelle clé de joueur » n'est plus réservée à Windows.
- Paquets npm à installer dans `internet/` (internet/README.md). Test : `tests/runtime/sdk/ov/test_linux_inet.py`
  (un faux `lan_peer.cjs` sur le vrai Node).

## Finitions du LAN par internet et RecompLauncher (26/12/2026, branche `feat/inet-polish`)

- Statut : **vérifié** par le mainteneur (build test-26e247e, 26/12/2026) : pseudo tapé, ping affiché des deux côtés,
  onglet Developer de RecompLauncher tout vert (`recompdata\profile`, `recompdata\inet`, `mkw.ini`). Le « disconnected »
  unique est vérifié par `tests/internet/test_lan_peer.py`, pas encore vu dans un log de partie.
- Demande : 1 (double « disconnected »), 2 (Rejoindre grisé pendant l'attente), 3 (pseudo tapé au clavier), 4 (ping de
  l'hôte chez l'ami), et « le build compatible avec RecompLauncher ».
- 1 : le canal et la connexion disaient tous deux `peer-down` ; une seule fonction `down()` le dit une fois.
- 2 : `ov_inet_asking()` (mis par `lobby-asked`, levé par la réponse ou `ready`) ; les lignes Rejoindre grisées
  (`UI_MENU_INET_ASKING`).
- 3 : `opt_text_field` comme le mot de passe ; appliqué à chaque touche, annoncé 800 ms après la dernière ; Entrée le
  dit. `UI_NOTICE_INET_NAME_BAD` retiré.
- 4 : l'ami pinge aussi l'hôte (`ping 10.77.0.1 <ms>`), affiché après son adresse.
- RecompLauncher (guide recomplauncher.com/sdk-files/guide.md, « Where your game writes ») : rien ne doit être écrit
  à côté du programme, qu'une mise à jour remplace ; une identité en ligne va dans un dossier de `{data}` listé dans
  `saves`. La clé et la liste des bloqués vont donc dans `inet/` du dossier du jeu (`ov_inet_file`), et
  `recomplauncher.json` liste `{data}/inet`. Pas de migration : ces fichiers ne sont sortis que dans des builds de test
  (une clé perdue en fait une nouvelle).
- Test du mainteneur (test-3695e59) : pseudo tapé, partie publique rejointe, saisie au clavier vue au log. Les deux
  jeux lancés hors RecompLauncher (mkw.ini du dossier du zip et de F:\mkw-together). L'onglet Developer de
  RecompLauncher signalait `profile`, `inet` et `mkw.ini` « isn't there yet » dans `recompdata` : normal avant une
  partie lancée par le launcher, sauf `inet`, créé seulement au premier usage du LAN par internet. Corrigé : `main.c`
  crée `{data}/inet` au démarrage sous RecompLauncher. Logs allégés : le pseudo n'est logué qu'à Entrée, « menu: the
  keyboard types in a text row » une seule fois.

## Version 1.0 publiée (26/12/2026)

- Tag `v1.0` sur `9c646152` (fusion de #46, notes relues par le mainteneur : sans noms de builds, sans l'onglet
  Developer de RecompLauncher, sans la note sur le clavier). Release publiée, `latest`. SHA-256 :
  `3583d9ed…` (`mkw-together-v1.0-windows-x64.zip`) et `214fabe5…` (`-noavx2`). Le zip contient
  `recomplauncher.json` (saves `{data}/profile`, `{data}/inet`) et `internet/`.
- Le mainteneur a choisi « 1.0 » plutôt que « 0.16 » ; `update.py version_key` lit `v1.0` comme (1, 0, 0) : 0.15 la
  propose.

## Version 1.0.3 (31/12/2026, Kiro, branche `release/1.0.3`)

- Demande du mainteneur : les reprises de v0.1.29 (PR #75) et la correction Wine de #73 (PR #74, fusionnée sans
  réponse du joueur, elle ne change rien sous Windows). #1411 change le code du jeu : l'installation le régénère.
- Build de test `mkw-test-7f729fd` essayée par le mainteneur (01/01/2027) : mise à jour, courses en solo et à 4,
  clavier ↔ manette, navigateur, LAN, noms : « aucun problème » (60 i/s). PR #76 (notes), tag `v1.0.3` sur `4c13fdd8`,
  run Release 53068042930, brouillon publié (`latest`). SHA-256 : `c7e6e324…` (zip) et `f879a4ac…` (`-noavx2`).
  En passant : le contrôle de documentation exige `roadmap.toml` revu depuis moins de 7 jours (daté du 01/01/2027).

## Version 1.0.2 publiée (29/12/2026)

- Demande du mainteneur, avec un remerciement dans les notes au joueur de RecompLauncher qui a trouvé la cause (sans
  son nom). PR #71 (section `## 1.0.2` : les noms en course sous RecompLauncher, #70), tag `v1.0.2` sur `e1a65b79`,
  run Release 52564670950, brouillon publié (`latest`). SHA-256 : `1eefdb9c…` (`mkw-together-v1.0.2-windows-x64.zip`)
  et `4bf356aa…` (`-noavx2`). README FR et EN mis à jour.

## Version 1.0.1 publiée (29/12/2026)

- Le mainteneur a choisi « 1.0.1 » plutôt que « 1.1 ». PR #67 (section `## 1.0.1` du CHANGELOG : vue propre de chaque
  ami, corrections de mkw-recomp 0.1.28, onglet Together), tag `v1.0.1` sur `da0fbaf6`, run Release 52416365713,
  brouillon publié (`latest`). SHA-256 : `526e211b…` (`mkw-together-v1.0.1-windows-x64.zip`) et `a03f17cb…`
  (`-noavx2`). README FR et EN mis à jour.
- Trois chiffres désormais : `publish-test.yml` reconnaît aussi `v[1-9].[0-9].[0-9]` (et deux chiffres au dernier),
  pour qu'un build de test après v1.0.1 se nomme `1.0.1-N-g…` et non `1.0-N-g…`, plus vieux que v1.0.1.

## Bibliothèque commune avec Orbitals Together (26/12/2026, branche `feat/shared-library`)

- Demande du mainteneur : une bibliothèque commune aux deux lanceurs, en **copie synchronisée** (pas de sous-module).
  Dépôt privé `sinedgiveaways/bibliotheque-commune` (MIT ; rien du code GPL d'Orbitals sauf ce que le mainteneur a
  écrit lui-même).
- Partagés : `runtime/ui/launcher/launcher_look`, `launcher_lastrun`, `launcher_players` (92-100 % identiques avant)
  et `tools/common/sync.py`. Ce qui diffère par projet : `runtime/ui/launcher/common_config.h` (`COMMON_KEY` = `MKW_`,
  champs `OptLook` du lanceur, `proc_spawn`/`proc_read`).
- Changer un fichier partagé : dans la bibliothèque, puis `uv run tools/common/sync.py --from ../bibliotheque-commune`
  ici ; la CI lance `sync.py --check` (empreintes de `tools/common/common.lock.json`, sans accès au dépôt privé).
- Statut : fusionné (#50), puis vérifié par le mainteneur côté Orbitals (test-c10dd62).
- 2e étape (branche `feat/shared-setup`) : `launcher_setup` partagé. Version fusionnée : celle de MKW plus le contrôle
  d'Orbitals (un setup n'est terminé que si prepare.py a dit `done`, sans erreur et avec le code 0). `setup_gpu_changed`
  reste à MKW (`launcher_setup_gpu.cpp`, déclaré dans `common_config.h`). Fusionné (#52), vérifié par le mainteneur.
- 3e étape (branche `feat/shared-lobby`) : `internet/lan_lobby.cjs` partagé, pour les parties publiques d'Orbitals. Le
  nom de l'application passe en paramètre (`app`, défaut `mkw-lan` : rien ne change pour MKW et ses builds publiés ;
  Orbitals : `orbitals-lan`, ses parties n'apparaissent pas ici).

## Saccades au départ d'une course : en attente (26/12/2026)

- Décision du mainteneur : pas de mesure ni de correction pour l'instant ; on attend que d'autres joueurs les
  mesurent et les signalent (rapport de performance avec `logs/mkw.log`).
- Ce qu'on sait : roadmap point 5 (textures demandées toutes à la fois ; au départ, le jeu compare les tracés du circuit
  sur un seul thread). Log du mainteneur du 26/12 : `late: 66 late frames`, `main+0x1d4ca0` tient 112 ms dans une image
  (un seul thread dans le code du jeu).
- Quand un rapport arrive : demander `MKW_FLIGHT=1`, `MKW_FLIGHT_SPIKE_MS=50` et `MKW_PROFILE_SLOW=50` dans `mkw.ini`,
  deux ou trois courses en solo sur un même circuit depuis le départ. Pistes, de la moins risquée à la plus risquée :
  grouper ou avancer les envois de textures au chargement ; chercher pourquoi `main+0x1d4ca0` coûte autant chez nous
  (attente du runtime ?) ; ne pas répartir le calcul du jeu (même résultat exigé sur tous les PC en LAN).

## Rapport RecompLauncher « bajones de fps en la última carrera » (26/12/2026, Kiro)

- Joueur anonyme, v1.0 par RecompLauncher, Windows 11, Ryzen 5 5600, RTX 5070 (pilote 621.47), 32 Go. Log
  `mkw-remote-together-report-235025-mkw.7z` (supprimé de `mkw-analysis` après analyse, 26/12/2026). Sortie 2954x1662, `MKW_FPS auto`.
- **Dernière course** : écran partagé à **4 vues**, joueurs 2 et 3 dans un navigateur (H.264 720p30 chacun, aucune
  image perdue). Le jeu tourne à **30 fps** comme sur la console à 4 (`auto interval 2`), passe ~10 s à 20 fps
  (`interval 2 -> 3`, image du jeu 43 ms), vitesse du jeu 1,00x (pas de ralenti). Moyenne mesurée 38,5 fps, 1 % bas
  17,6 ; pire image 250 ms (attente fence/présentation 232 ms, envoi de textures 65 ms).
- **Courses d'avant** (60 fps) : arrêts de 1,2 à 1,9 s pendant les courses, peu de travail GPU (replay 7-9 ms) :
  un seul thread dans le code du jeu (`late:`) : `main+0x22196e0` 1 859 ms, `main+0x17f5060` 1 559 ms,
  `main+0x26df1a0` 912 ms, `main+0x7c02f0` (souvent, 10-139 ms), `main+0x1d4ca0` 210 ms au départ (déjà vu chez le
  mainteneur). Ce sont les saccades « en attente » ci-dessus : le premier rapport d'un joueur.

## Les fonctions qui figent le jeu, dans l'exécutable 1.9.0 (26/12/2026, Kiro, option B du mainteneur)

- `exefs.7z` du mainteneur (1.9.0, build id `f5d2aabbe31e639e`) sur `mkw-analysis` (supprimé le 02/01/2027 ; le mainteneur le redépose dans `mkw-data` au besoin) ; `bindb.py` (8 s), `q.py`,
  `disasm.py` (pas de Ghidra ici). Rapport du joueur : entrée précédente.
- **Les plus longs arrêts en course (1,2 à 1,7 s, images 24189, 25016, 38267) sont des « none »** : aucun thread dans
  le code du jeu, tous attendent (le runtime, un appel hôte : disque, son, synchronisation), avec un replay de 7 à 9 ms
  et rien d'envoyé au GPU. Ce n'est pas un calcul du jeu : il faut savoir ce qu'ils attendent (flight recorder,
  `MKW_FLIGHT=1`, voir « Saccades au départ d'une course »).
- `main+0x22196e0` (1 859 ms d'un coup, hors course, menus après le retour au titre) : hache un nom (`main+0x335880`,
  555 appelants, sans appel) puis **cherche ce hachage en parcourant toute une liste** (nombre en `+0x10`, tableau en
  `+0x18`, entrées de 0x18 octets, clé en `+0x10`), renvoie la valeur trouvée. Appelants : `main+0x2280410` (×4),
  `0x221db40`, `0x2217240`, `0x23524b0`, `0x234ea10`, `0x234d1e0`, `0x221ffb0`. Une recherche linéaire appelée sur une
  grande liste.
- `main+0x7c02f0` → `main+0x7c0300` : **comparaison de chaînes sans tenir compte de la casse** (`tolower`), 15
  appelants ; la plus fréquente pendant les courses (10 à 139 ms par image).
- `main+0x26df1a0` (912 ms, image 52874, course 4) : ajoute un élément à une liste chaînée sous un mutex (`+0x198`) :
  le thread **attendait ce mutex**, tenu par un autre thread.
- `main+0x17f5060` (1 559 ms, hors course) : une boucle de calcul SIMD (`tbl`), un seul appelant `main+0x1805230`
  (`powf`, 8 sous-fonctions).
- `main+0x1d4ca0` (210 ms au départ, aussi chez le mainteneur) : 185 appelants, mutex et TLS : un allocateur de
  mémoire (hypothèse).
- Pistes, sans rien changer encore : une version native de la recherche de `main+0x22196e0` (même résultat, une table
  de hachage) si elle revient en course ; pour les « none », le flight recorder d'abord.

## Essai du flight recorder chez le mainteneur (26/12/2026)

- `flight = 1`, `flight_spike_ms = 300`, `profile = slow.prof`, `profile_slow = 300` dans `mkw.ini`, 4 courses en
  solo (log et `slow.prof` dans `Nouveau.dossier.2.7z`, supprimé après analyse). **Aucun arrêt de 300 ms ou plus** : la
  pire image fait 248 ms (`main+0x1d4ca0` 67 ms au départ d'une course), donc pas de dossier `flight` ni de
  `slow.prof.f…` ; `slow.prof` est le profil de toute la partie (8,1 M échantillons). Le PC du mainteneur
  (i7-13700KF) ne reproduit pas les arrêts de 1 à 2 s du joueur (Ryzen 5 5600, 6 cœurs).
- Le dossier `flight` va par défaut **un niveau au-dessus** du dossier de `mkw.exe`
  (`C:\Users\...\Downloads\flight` pour `Downloads\mkw-together`).
- Retour à « en attente » : un enregistrement chez un joueur qui a les arrêts (ou un PC à 6 cœurs) serait nécessaire.

## Onglet Together et section du README (28/12/2026, branche `feat/together-tab`)

- **Décision du mainteneur (28/12/2026)**, après la première version publique de Mario Tennis Fever Together (v1.0.0) :
  MKW reçoit l'onglet « Together » et la section du README de Tennis (`runtime/ui/menu.cpp tab_together`, commits
  `b3e0085` et `f99ce3c` de `sinedgiveaways/Mario-Tennis-Fever-Together`).
- **Menu F1** : dernier onglet, après Cheat, nommé « Together » dans toutes les langues (`SAME` de
  `tests/tools/i18n/test_catalog_ui_text.py`) : une ligne d'introduction, puis le titre de nos trois jeux (MKW Together,
  Orbitals Together, Mario Tennis Fever Together) et sous chacun le lien vers sa page GitHub. A ou un clic l'ouvre
  dans le navigateur (`plat_open_url`) ; la ligne affiche « Ouvert » ou « Le navigateur ne s'est pas ouvert » 3 s.
  Code : `runtime/ui/menu/settings_tabs.cpp tab_together`.
- **Hors des onglets de base** : `TAB_TOGETHER` (99) est en dehors de l'enum, comme les `TAB_MOD` des mods ;
  `TAB_COUNT` et les indices de l'API plugin 6 (`settings_tab_count`, `settings_tab_record` : Screen..Hacks) ne
  changent pas. Seul le menu F1 l'affiche (`settings_show_together` autour de `settings_tabs` dans
  `ui/menu/menu.cpp`) ; la page Réglages de l'écran de démarrage ne l'a pas.
- **README** (EN et FR) : section « ## Together games » juste avant la licence, dans le sommaire, comme celle de Tennis.
- Vérifié : tests du catalogue et des syllabes hindi, compilation sans avertissement (`-Wall`) des fichiers touchés pour
  Linux et Windows (llvm-mingw). Pas essayé dans le jeu.
- Essai du mainteneur (`test-ec24157`, 28/12/2026, `logs.7z` de `mkw-analysis`) : **le jeu se fermait en ouvrant un
  lien**. Cause : le profileur (`MKW_PROFILE`, actif chez le mainteneur) déroule la pile d'un thread après
  `ResumeThread` ; `ShellExecuteW` charge puis libère les DLL du shell, et `unwind_copy` lisait les tables de déroulement
  d'une DLL déjà démappée (FATAL 0xc0000005 à `mkw+0x35e1b`, `sampler_main` ; une fois aussi au démarrage, sans lien).
  Corrigé (`c2fb9d9c`) : une référence au module (`GetModuleHandleExW`) le tient pendant la lecture, une frame hors de
  tout module arrête la chaîne (`tests/runtime/core/diag/test_prof_win.py`).
- **L'écran de démarrage proposait une vieille mise à jour** : `publish-test.yml` ne prenait que les tags `v0.*`, donc
  ce build se nommait `0.15-73-gec24157f`, plus vieux que v1.0. Corrigé (`b1974b36`) : `--match 'v[0-9].[0-9]'` et
  `'v[0-9].[0-9][0-9]'` (`1.0-30-g…`, que `update.py version_key` lit comme 1.0).
- **Vérifié** par le mainteneur (`test-b1974b3`, 28/12/2026 : « c'est ok ») : onglet Together, liens ouverts sans
  fermer le jeu, plus de mise à jour vers un vieux build.

## Reprise de l'amont v0.1.28 (28/12/2026, Kiro, PR #62, branche `perf/upstream-freeze-fixes`)

- Le mainteneur : « go » pour reprendre les corrections de la v0.1.28 d'`adriadam10/mkw-recomp` (MIT, `cherry-pick -x`)
  qui servent à nos joueurs Windows. Sur les 5 commits déjà dans la PR #62, 28 de plus : 25 sans conflit (tourbillons
  NVIDIA, plantage au démarrage, ombres gardées en dernier, brume 1.8/1.9, cache de shaders NVIDIA refait, herbe et
  fleurs, Windows à court de mémoire (4), ≤ 4 cœurs, vagues AMD, pilotes AMD fin 2025, terrain sombre 4-6 Go, aspect
  profondeur des tuiles, fin de processus après une erreur fatale, trois blocages définitifs, à-coups VRAM pleine) et
  3 avec des conflits réglés à la main : `36d84c44` (lecture du code au démarrage, à côté de nos gestionnaires de
  signaux Steam : les deux gardés), `41baeb33` (~400 Mo/h de RAM rendus : seule la ligne Pit Stop de research.md),
  `9aca1f40` (fuite DLSS, pilote 610.88 : seul son test, plus `reset` dans le faux `T`).
- Laissés : le traducteur de shaders en C (`f57a8f1e`, `7eab50d3`, `3616f0c8` : gros, change la préparation),
  `747231e4`/`24e21677` (Linux), `d5703ae4` (option), `b8fcff96` (distance de détail : fonctionnalité).
- Tests : `tests/runtime` comme sur la PR #62 seule, plus de tests passés ; un nouveau test (`test_vk_sparse_aspect.py`)
  échoue ici faute d'en-têtes Vulkan, comme d'autres. Build `mkw-test-05f8a8d` joué par le mainteneur : « 0 problème ».
  Rien ne prouve encore que ces commits règlent les arrêts de 0,3-1,8 s (les blocages corrigés sont définitifs).

## Vue propre de chaque ami dans le navigateur (28/12/2026, Kiro, PR #62)

- Demande : comme le GameShare de Mario Tennis Fever, chaque ami du navigateur ne reçoit que sa partie de l'écran
  partagé. Le mainteneur : une option choisie par l'hôte, **désactivée par défaut** (l'écran partagé normal du jeu),
  pas de version Steam (Remote Play diffuse l'écran lui-même), sur la PR #62.
- Réglage `MKW_STREAM_OWN_VIEW` (0|1, LIVE), F1 > Multijoueur sous les lignes de qualité du flux, textes dans les
  24 langues. Statut : **corrigé à vérifier** (rien de joué).
- Détection : le recensement des passes de carte d'ombre de `vk_exec_draw.c` (mesuré mp2_sa/mp4_sa : 2 passes à 2
  joueurs, 4 à 4) donne `vk_exec_player_views` après 10 images de suite, et 1 après 30 présentations sans carte
  d'ombre. Écarté : le crochet d'aspect de `patches.c` (`aspect_widen` voit bien 640x720 / 640x360), car son jeu de
  patchs n'est actif qu'avec `MKW_ASPECT` différent de 16:9.
- Découpe : 2 joueurs, moitiés gauche/droite (uw14-split, 0,0,640,720 et 640,0,1280,720) ; 3-4, quarts dans l'ordre
  gauche-droite puis haut-bas (`split_blit_offset`). Faite sur le GPU depuis l'image de la swapchain à sa résolution
  (`gfx_present.c`, une bande par image dans l'image et le tampon du flux), chaque vue à la taille du flux de sa
  propre forme (`stream_fit` : 8:9 à 2 joueurs). Le joueur N du navigateur (`c->player`, index du joueur du jeu)
  prend la vue N ; un navigateur avec une 2e manette, ou un joueur au-delà des vues, garde l'image entière.
- À vérifier au premier essai : que l'ordre des vues suit bien l'index des joueurs (joueur 2 = moitié droite) ; que la
  course à 3 joueurs donne bien 3 passes ; que le passage course ↔ menus ne fait pas clignoter (nouvel encodeur à
  chaque changement de taille). Lignes du journal : `stream: player N: their own view, V of a split screen of S` et
  `stream: player N: the whole picture`.
- Premier essai (`mkw-test-c227d16`, 28/12/2026) : **vérifié** à 4 joueurs, le navigateur du joueur 3 a reçu le quart
  3 et celui du joueur 4 le quart 4 (60 i/s, 0 image perdue), retour à l'image entière aux menus ; à 2 joueurs (les
  deux sur le PC hôte) le navigateur du joueur 3 garde l'image entière. Problème : les joueurs 2 et 3 regardaient le
  même navigateur, mais la manette du joueur 2 est branchée sur le PC hôte (Steam Input) : rien ne le dit au jeu.
  Correction : bouton **View** sur la page (« mine » / « whole screen »), le choix de l'ami pour ce navigateur
  (message `{"type":"view","whole":1}`) ; l'hôte dit à la page quand la vue propre est possible (type 10).
- `mkw-test-f16e2ac` : le mainteneur ne voyait pas le bouton (il n'apparaissait qu'en course partagée). Il apparaît
  désormais dès que l'option est activée, avant la course aussi.
- Journal de `mkw-test-f16e2ac` : le PC hôte a **deux** manettes (Series X joueur 1, Xbox One joueur 2), les
  navigateurs sont les joueurs 3 et 4. La course à 2 joueurs se joue avec les deux manettes de l'hôte : la personne à
  la manette 2 regarde un navigateur (celui du joueur 3), qui garde donc l'image entière. Le numéro de manette ne dit
  pas qui regarde quel navigateur : le bouton **View** choisit maintenant, à chaque appui, ma vue, l'écran entier, ou
  la vue du joueur 1 à 4 (`{"type":"view","pick":N}`). Aussi : à 4 joueurs les navigateurs passaient d'un quart à
  l'image entière et retour en moins d'une seconde dans des menus (quelques images à 4 passes d'ombre) : le compte
  doit maintenant tenir 60 images de suite, comme la ligne `race: split screen`.
- Journal de `mkw-test-f34cfcc` : le bouton marche (« whole screen » puis « mine », chaque appui pris). Une course à
  3 joueurs donne **4** passes d'ombre (le 4e quart est dessiné aussi) : sans effet, les joueurs 1 à 3 ont leur quart.
- `mkw-test-7a20a11` : **vérifié** par le mainteneur, à 2 joueurs « View: player 2 » donne la moitié droite (8:9, la
  mini-carte du milieu coupée en deux). Choix du mainteneur : on reste comme ça (pas de 32:9 pour l'hôte, pas de bande
  centrale élargie).

## Nom en course sous RecompLauncher (29/12/2026, Kiro, branche `fix/profile-name`)

- Rapport d'un joueur (RecompLauncher, 1.0) : « Player » pour tous les joueurs en course, même après avoir tapé un
  pseudo. Cause trouvée par le joueur et confirmée dans le code : le nom vient de `profile/nickname.txt`
  (`ov_system.c` `ov_nickname`, `players.c`), que seule la page Profiles de l'écran de démarrage écrit ; sous
  RecompLauncher cet écran est sauté (`launcher.cpp` `launcher_start`, sauf View / Select tenu au lancement). Le pseudo
  de F1 > Multijoueur (`MKW_INET_NAME`) ne sert qu'au LAN par internet. Créer le fichier à la main règle le problème
  (le joueur : `account: nickname 'MiDooM'`). Le rapport 236923 (le début du journal manquait) a été supprimé.
- Correction (choix du mainteneur, A + B) : A, sans `nickname.txt` le jeu prend `MKW_INET_NAME` coupé à 10 caractères
  (`player_name_or`) ; B, groupe **Profile** en bas de F1 > Multijoueur, ligne **Profile name** qui écrit
  `nickname.txt` du profil joué (`player_name_set`), textes dans les 24 langues. Statut : **vérifié** par le
  mainteneur en LAN local (`mkw-test-bdfe6e9`, 29/12/2026) : « je vois bien les noms de chaque joueur ».
- À vérifier en jeu : que le jeu relit le nom sans redémarrer (le journal dit `account: nickname` à chaque changement ;
  la description demande de redémarrer si l'ancien nom reste).

## #73 : fermeture au démarrage sous Linux (Wine/Proton), code 71 (30/12/2026, Kiro, branche `fix/wine-cpu-sets`)

- SilverSplinter, v1.0.1 par RecompLauncher 0.95.0-beta.3 sous Linux (le zip Windows sous Wine/Proton) : `FATAL:
  unhandled exception (0x80000100) at host ... (ntdll.dll+0x6df40)`, thread « vk replay », juste après la ligne
  `MKW_SUBMIT_APART`. `0x80000100` est `EXCEPTION_WINE_STUB` : le chargeur de Wine remplace un import qu'il n'exporte
  pas par un stub qui lève cette exception à l'appel.
- Cause : `win32.c` `thread_set_mask` appelait `GetThreadSelectedCpuSets`, absent de Wine master et de Proton 8.0 à
  10.0 (`# @ stub` dans kernelbase.spec, rien dans kernel32.spec) ; `plat_thread_affinity` l'appelle au placement du
  thread de replay. Corrigé : cherché par `GetProcAddress` (NULL sous Wine, le placement continue sans connaître la
  sélection précédente). Statut : **corrigé à vérifier** par le joueur.
- Contrôle : tous les imports Windows du runtime (372 fichiers compilés avec llvm-mingw, 218 fonctions) comparés aux
  specs de Wine master : plus aucun manquant ni stub. Sous Wine, `SetThreadSelectedCpuSets` et
  `SetProcessDefaultCpuSets` existent mais ne font rien : le placement des threads n'y agit pas. Orbitals et Tennis
  n'appellent pas ces fonctions.
- Mainteneur (30/12, `mkw-test-2fc9571`, Windows, i7-13700KF) : « aucun problème », 59-60 i/s. Son journal n'a aucune
  ligne de placement (`vk: the replay thread alone...`) : sur son processeur le placement ne se fait pas, donc ce test
  montre l'absence de régression, pas le chemin corrigé. On attend SilverSplinter (exécutable de la PR #74 donné sur
  #73). Journaux analysés supprimés de `mkw-data` et `orbitals-data`.
- 02/01/2027 (joueur, sur Orbitals #255) : MKW 1.0.3 **se lance sous Wine**, mais à très peu d'images par seconde sur
  sa RX 9070 XT ; un ami sous CachyOS avec une RTX 5070 joue sans problème. Diagnostics des deux demandés (suite dans
  la mémoire d'Orbitals, #255). **Décision du mainteneur** : ne pas fermer les issues de SilverSplinter (#73 ici, #255
  d'Orbitals), « il va souvent nous répondre » ; l'échéance du 02/01/2027 annoncée ne s'applique plus.

## Reprise de l'amont v0.1.29 (30/12/2026, Kiro, branche `perf/upstream-0.1.29`)

- Le mainteneur : « facile + gros gain à 4 joueurs ». Aucun des 100 commits de la v0.1.29 n'était chez nous ; 51
  passent sans conflit à la suite, 49 non, surtout faute des 153 commits de la v0.1.28 non repris (pas de notre code).
- Repris (`cherry-pick -x`) : #1421, #1420, #1411 (marques de pages : change `recomp/` et `runtime/cpu`, donc le code
  du jeu est régénéré à la mise à jour), #1427, #1428, #1463, #1417 (test réduit à `share_lines`), #1424 (`glyphs.c`
  de l'amont sans `input_pointer_map`, absent ici), #1419 (une ligne `vk_place_helper()`).
- **Pas repris** : #1409 (dessin en morceaux avec un upscaler, −6,8 ms à 4 joueurs) : il demande d'abord une dizaine
  de fonctions de l'amont que nous n'avons pas dans `vk_temporal.c` (XeSS, VRS, FXAA, 3D stéréo, `split_dispatch` de
  #1413, biais de mip, phases de jitter) et, dans `vk_exec_par.c`, `vk_exec_queues_set`, `vk_exec_draw_upd_seed`,
  `vk_st_planned`. #1461 : demande la chaîne des correctifs d'écran large (`ui_whole_view`, #718, #1460). Profil
  d'entraînement (#1412) : partie Linux seulement, inutile pour nos zips Windows.

## Reprise de l'amont v0.1.30 (01/01/2027, Kiro, branche `perf/upstream-0.1.30`)

- 79 commits, aucun chez nous ; 23 sans conflit, 54 en conflit. Étape 1 (choix du mainteneur) : les 14 sans conflit
  utiles, `cherry-pick -x` : #1515 #1505 (son), #1495 #1490 #1489 #1492 (−0,1 à −0,6 ms chacun), #1496 (rumble sans
  attente), #1481 (attentes du répartiteur : change `recomp/patches-mkw-180/190.txt`, tables de patchs régénérées à
  la mise à jour), #1482 #1485 #1519 (peu de processeurs), #1494 #1475 #1498 (corrections).
- Piège : #1496 s'appliquait sans conflit mais ne compilait pas (`force_send`, les effets de gâchettes DualSense de
  l'amont, absents ici) : remplacé par 0. Vérifier la compilation de chaque reprise, pas seulement l'absence de conflit.
- Déjà chez nous : #1473 (Wine) = notre #74. Laissés : le 1.9.0 au-dessus de 60 i/s, 8-16 pilotes, diagnostics. Étape 2
  possible : #1484, #1483, #1514, #1518, #1542 (en conflit).
- Build `mkw-test-07bbed7` essayée par le mainteneur (01/01/2027) : mise à jour, courses en solo et à 4, vibrations,
  navigateur et LAN : « tout est bon ».
- **Version 1.0.4 publiée** (01/01/2027) : PR #79 (notes), tag `v1.0.4` sur `01918c9e`, run Release 53209652132,
  brouillon publié (`latest`). SHA-256 : `e670f41a…` (zip) et `0483fcc1…` (`-noavx2`). PR #80 avait mis de faux SHA-256 (non tirés du `.digest`) ; corrigés par la PR suivante. Toujours copier le `.digest` de l'asset.

## Transmettre une découverte

Garder ici un résumé court et un lien vers la preuve ou la documentation détaillée. Ajouter une entrée
par résultat utile. Si deux sessions divergent, conserver les versions et les conditions des deux tests.
Marquer une conclusion dépassée avec un renvoi vers la nouvelle. Ne jamais déposer de données du jeu,
captures, dumps, logs bruts, secrets, liens de session ou identifiants personnels.

### Modèle à copier

- Date, sujet, branche et commit testé, environnement pertinent.
- Statut parmi signalé, hypothèse, reproduit, corrigé à vérifier, vérifié ou écarté.
- Scénario, résultat attendu, observation et fréquence.
- Changement ou essai infructueux, commande ou test effectué, résultat et référence.
- Incertitude restante et prochain test qui permettrait de trancher.
