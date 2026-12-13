# Print notes

- Material: PLA, 0.2 mm layers, 3 walls (about 1.2 mm+), 15% infill, no supports, no brim needed.
- front.stl: print as it is, bezel face down on the bed. Hole for the PIR and the USB notch are open upwards, nothing to bridge.
- back.stl: print as it is, open side up (back plate on the bed). The 15 degree sloped bottom is a gentle overhang, fine without supports.
- Hardware: 4x M2.5 screws, 30 mm long (pan head), self-tapping into the printed posts. No heat-set inserts, because the screws are only taken out when you open it, and PLA posts with 2.1 mm pilot holes hold fine for that.
- The screws go in from the back, through the back pillars and the PCB holes, into the four front posts.
- PIR: AM312 pushes into the round hole (10.3 mm); a dot of hot glue on the collar keeps it in. For the HC-SR501 set pir_type = "HC-SR501" at the top of the .scad (chin gets taller, hole 23.3 mm).
- Tweak: open deskdash_case.scad, edit the named variables at the top (hole_inset, lcd_h, act_x/act_y, usb_side/usb_y are guesses, check them on your real board), set part = "front" or "back", Render (F6), Export STL.
- If the PCB screw holes miss the posts, change hole_inset; if the screen sits too deep or loose, change lcd_h.
