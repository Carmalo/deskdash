# Desk Dashboard (Mote)

A desk dashboard on a CYD (ESP32-3248S035) that shows the time, weather, Spotify now playing, and a pixel buddy called Mote whose mood follows your Claude Code use.

Folders:
- firmware/: PlatformIO project for the ESP32
- art/: pixel art and sprites for Mote
- case/: 3D-printable case, see case/PRINT.md
- mac/: Spotify token and Claude Code hooks, see mac/SETUP.md
- preview/: preview images

Build order:
1. Order the parts in PARTS.md.
2. Print the case, see case/PRINT.md.
3. Set up the Spotify token and hooks, see mac/SETUP.md.
4. Copy firmware/include/secrets.example.h to firmware/include/secrets.h and fill it in.
5. Flash with PlatformIO: `pio run -t upload` (run it from firmware/).
6. Wire the PIR sensor to the pin listed in firmware/include/config.h.

secrets.h is gitignored. Never commit it, and never put an API key in any file that goes into a repo.
