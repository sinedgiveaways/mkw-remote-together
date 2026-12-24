# runtime/ui/branding

MKW Together's pictures, built into the program (`#embed`) or read by `tools/build/icon.py`. They are the project's
own art, not files of the game.

| File | What it is |
|---|---|
| `background.jpg` | The start screen's picture (1024×572), in place of the waving chequered flag: `launcher/launcher_backdrop.cpp` decodes it with stb_image and scales it to cover the window. A `splash.png` next to the program still takes its place |
| `logo.jpg` | The logo (1024×1024), in place of the small chequered flag: `launcher/launcher_logo.cpp` draws its emblem with rounded corners, from halved copies (512 to 32 px) |
| `icon-16.png`, `icon-32.png`, `icon-48.png`, `icon-128.png`, `icon-256.png` | `logo.jpg`'s emblem (cropped 80 px on each side, rounded corners) at each icon size: `tools/build/icon.py` packs them into the exe's `.ico`, the window's icon (128) and the AppImage's (256). Written as 8-bit RGBA with filter 0 on every row, so `icon.py` reads them with zlib alone |

To change them, replace the JPEG and write the icons again from it (Pillow's LANCZOS resize, then the PNG written
by hand with filter 0, as `icon.py`'s `png()` does).
