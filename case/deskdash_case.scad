// deskdash_case.scad
// Case for the ESP32-3248S035 ("CYD" 3.5in, 480x320) with a PIR sensor in a chin under the screen.
// Two parts: front shell (bezel, prints face down) and back hood (stand built in, prints open side up).
// part = "front" | "back" | "assembled"   (front/back are in print orientation, assembled is the desk pose)
// Coordinates while designing: x right, y up, z backwards, z=0 is the front face, PCB centred on x=0,y=0.

part = "assembled";
$fn  = 40;

/* ---------- board: MEASURE YOURS, then edit ---------- */
pcb_w      = 101.5; // long edge. Source: espboards.dev CYD page (101.5 x 54.9 mm)
pcb_h      = 54.9;  // short edge. Same source
pcb_t      = 1.6;   // ASSUMED, standard FR4
hole_d     = 3.0;   // ASSUMED (no source found: espboards.dev, homeding, Printables/cults3d listings give no hole data; Sunton/Elecrow spec PDF may)
hole_inset = 4.0;   // ASSUMED, hole centre distance from the nearest two PCB edges
lcd_h      = 4.0;   // ASSUMED, PCB front face to front of the touch glass
act_w      = 73.44; // active area, 480 px x 0.153 mm pitch (typical 3.5in ST7796 panel), check on yours
act_h      = 48.96; // 320 px x 0.153 mm
act_x      = 0;     // ASSUMED centred on PCB; shift if your window looks off
act_y      = 0;
win_pad    = 1.0;   // window is bigger than active area by this much each side

/* ---------- USB (micro-USB + USB-C sit together on one short edge) ---------- */
usb_side = 1;    // +1 = right edge when looking at the screen, -1 = left. ASSUMED, check
usb_y    = 0;    // centre of the ports along the short edge, ASSUMED
usb_w    = 26;   // slot width, wide enough for both ports
usb_z0   = -1.5; // slot from this far in front of the PCB back face...
usb_z1   = 6.5;  // ...to this far behind it

/* ---------- PIR ---------- */
pir_type = "AM312";                       // "AM312" (10 mm) or "HC-SR501" (23 mm dome)
pir_d    = pir_type == "AM312" ? 10 : 23; // dome diameter. Sources: your brief / common HC-SR501 spec
pir_lift = 1;                             // nudge the hole up/down in the chin
chin_h   = pir_type == "AM312" ? 18 : pir_d + 8; // free space under the PCB for the sensor

/* ---------- case ---------- */
wall     = 2;
tol      = 0.3;
r        = 3;    // outside corner/edge rounding
bezel_t  = 2;    // front plate thickness
back_t   = 2;    // back plate thickness
tilt     = 15;   // degrees leaned back (15-20 ok; more tilt needs a deeper foot)
foot_z   = 30;   // total depth from the front face to the back plate. Sets stand depth (don't go below ~28)
pillar_d = 7;
screw_d  = 2.9;  // clearance for M2.5
pilot_d  = 2.1;  // self-tapping pilot for M2.5 in PLA
pilot_depth = 5;
head_d   = 5.4;  // counterbore for the screw head
head_dep = 1.6;

/* ---------- derived ---------- */
split = bezel_t + lcd_h + pcb_t;     // plane where the two parts meet = PCB back face
ow    = pcb_w + 2*(tol + wall);
top_y = pcb_h/2 + tol + wall;
bot_y = -(pcb_h/2 + tol + chin_h + wall);
oh    = top_y - bot_y;
cy    = (top_y + bot_y)/2;
iw    = ow - 2*wall;
ih    = oh - 2*wall;
ir    = max(r - wall, 0.5);
pir_y = ((bot_y + wall) - (pcb_h/2 + tol))/2 + pir_lift;
holes = [for (sx=[-1,1], sy=[-1,1]) [sx*(pcb_w/2 - hole_inset), sy*(pcb_h/2 - hole_inset)]];
screw_len = (foot_z - head_dep) - (bezel_t + lcd_h - pilot_depth);
// guard: every post (outer dia pillar_d) must stay outside the display window by >= post_clear
post_clear = 1.5;
win_hw = act_w/2 + win_pad;
win_hh = act_h/2 + win_pad;
for (h = holes)
  assert(abs(h[0] - act_x) - pillar_d/2 >= win_hw + post_clear || abs(h[1] - act_y) - pillar_d/2 >= win_hh + post_clear,
    str("screw post at ", h, " touches the display window: move holes (hole_inset) or shrink win_pad"));
echo(str("screws: 4x M2.5, about ", screw_len, " mm long (use 30 mm)"));
echo(str("outer size ", ow, " x ", oh, " x ", foot_z));

/* ---------- helpers ---------- */
module prism(w, h, rr, d) {
  translate([0, cy, 0]) linear_extrude(d) offset(r=rr) square([w - 2*rr, h - 2*rr], center=true);
}

// front-rounded block, flat at the back end
module rbox_front(z1) {
  hull() for (sx=[-1,1], sy=[-1,1]) {
    translate([sx*(ow/2 - r), cy + sy*(oh/2 - r), r]) sphere(r);
    translate([sx*(ow/2 - r), cy + sy*(oh/2 - r), r]) cylinder(r=r, h=z1 - r);
  }
}

// everything on the desk side of this plane is cut off; off moves the plane inwards (for the cavity)
module cut_plane(off) {
  intersection() {
    children();
    translate([0, bot_y, 0]) rotate([-tilt, 0, 0]) translate([-300, off, -300]) cube(600);
  }
}

module usb_cut() {
  translate([-usb_side*(ow/2 - wall/2), usb_y, split + (usb_z0 + usb_z1)/2])
    cube([wall + 2, usb_w, usb_z1 - usb_z0], center=true);
}

/* ---------- front shell ---------- */
module front() {
  difference() {
    union() {
      difference() {
        cut_plane(0) rbox_front(split);
        cut_plane(wall) translate([0, 0, bezel_t]) prism(iw, ih, ir, split);
      }
      cut_plane(0) union() {
        for (h = holes) translate([h[0], h[1], bezel_t - 0.01]) cylinder(d=pillar_d - 0.6, h=lcd_h + 0.01);
        translate([0, pir_y, bezel_t - 0.01]) cylinder(d=pir_d + 5, h=3);   // collar to grip the sensor
      }
    }
    // display window
    translate([act_x, act_y, -1]) linear_extrude(bezel_t + 2)
      offset(r=1) square([act_w + 2*win_pad - 2, act_h + 2*win_pad - 2], center=true);
    translate([0, pir_y, -1]) cylinder(d=pir_d + tol, h=bezel_t + 4.5);
    for (h = holes) translate([h[0], h[1], bezel_t + lcd_h - pilot_depth]) cylinder(d=pilot_d, h=pilot_depth + 1);
    usb_cut();
  }
}

/* ---------- back hood with the stand ---------- */
module back() {
  difference() {
    union() {
      difference() {
        cut_plane(0) translate([0, 0, split]) prism(ow, oh, r, foot_z - split);
        cut_plane(wall) translate([0, 0, split - 1]) prism(iw, ih, ir, foot_z - split - back_t + 1);
      }
      for (h = holes) translate([h[0], h[1], split]) cylinder(d=pillar_d, h=foot_z - split - 0.01);
    }
    for (h = holes) {
      translate([h[0], h[1], split - 1]) cylinder(d=screw_d, h=foot_z - split + 2);
      translate([h[0], h[1], foot_z - head_dep]) cylinder(d=head_d, h=head_dep + 1);
    }
    usb_cut();
  }
}

/* ---------- output ---------- */
module back_print() { translate([0, 0, foot_z]) rotate([180, 0, 0]) back(); }

module desk_pose() {
  translate([0, 0, -bot_y*cos(tilt)]) rotate([tilt, 0, 0]) rotate([90, 0, 0]) children();
}

// preview only (never exported): stand-in for the real board so the preview does not show the hollow case interior
module board_standin() {
  color("#1d5c3a") translate([0, 0, split - pcb_t]) linear_extrude(pcb_t)
    difference() { square([pcb_w, pcb_h], center=true); for (h = holes) translate(h) circle(d=hole_d); }
  color("#101418") translate([act_x, act_y, bezel_t]) linear_extrude(split - pcb_t - bezel_t)
    square([act_w + 2*win_pad + 2, act_h + 2*win_pad + 2], center=true);
}

if (part == "front") front();
else if (part == "back") back_print();
else desk_pose() {
  color("#d9d4c7") front();
  color("#8fa3ad") back();
  board_standin();
}
