# dll/

Les quatre DLL du zip Windows, pour un joueur à qui l'une manque à côté de `mkw-together.exe` (voir le
[README](../README.fr.md#2-télécharger-le-build)). Les releases les contiennent déjà ; `tools/build/windeps.py` et
`tools/build/steamlib.py` les construisent ou les téléchargent (sha256 épinglé) pour chaque build.

| Fichier | Rôle |
|---|---|
| `steam_api64.dll` | La bibliothèque de Steam (Steamworks SDK 1.65), pour Remote Play Together |
| `SDL3.dll` | Entrées, fenêtre et audio |
| `libopus-0.dll` | Le son du partage navigateur (Opus) |
| `libusb-1.0.dll` | Les manettes Switch 2 en USB |
