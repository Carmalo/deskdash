Mote, the desk buddy. Everything is generated from `sprites.py`.

- Edit `sprites.py`: grids are char maps (`.` is transparent), colours live in `PALETTE`, per-mood tweaks in `MOOD_PALETTE`.
- `MOODS` lists the frames per mood: body bob (`dy`), antenna, eyes, mouth, arms, extras like hearts and zzz.
- Add a new eye or mouth by adding a small grid to `EYES` / `MOUTH` and naming it in a frame. Right-hand eye and arm are mirrored for you.
- Run `python3 build.py` (needs Pillow). It rewrites `firmware/include/buddy_sprites.h` and `ui_theme.h`, and the PNGs in `preview/`.
- Keep `FRAMES` in `build.py` equal to the frame count the firmware expects (4 now). Moods with fewer frames just repeat.
- Sprite is cropped to the union of all frames, so the size in the header can change if you draw outside the current box.
- Mockup fonts are stand-ins for TFT_eSPI fonts 2, 4 and 7; check real spacing on the device.
