// ESP32 radio alarm clock enclosure -- parametric draft for a fit check.
// Units: mm. Assembled case axes: X = width, Y = depth (front face at Y = 0),
// Z = height. Feature positions below are in "interior" coordinates, measured
// from the inside left / front / floor surfaces.
//
// Layout: speaker grille (speaker standing on end) and 7-segment display side
// by side on the front; TFT, snooze bar and volume keys on top; USB-C and the
// battery switch on the left; a plain screwed-on back.
//
// Values marked MEASURE are guesses for parts with no published drawing or no
// chosen part number. Check them with calipers before printing the full body.

part = "assembly"; // assembly | body | lid | small_parts | test_front | test_top | ghosts | interference | interference_printed | view_inside | view_exploded
$fn = 48;

// ---- Shell ---------------------------------------------------------------
wall = 2.4;
lid_t = 2.4;
in_w = 168;
in_d = 70;
in_h = 72;
corner_r = 7;
edge_c = 1.5; // chamfer around the front face
fit = 0.25;   // clearance between lid and body

out_w = in_w + 2 * wall;
out_h = in_h + 2 * wall;
out_d = wall + in_d + lid_t;

// ---- Tinted window panes ---------------------------------------------------
// Cut from smoked acrylic or polycarbonate sheet. Both sit behind their
// opening, against the inside of the wall, and are held there by the display
// they cover.
lens_t = 2.0; // MEASURE: sheet thickness

// ---- 7-segment display, Adafruit 1270 (front wall, right) -------------------
// PCB 119.63 x 50.8, four 2.0 mm holes on 112.776 x 45.72 (from the board file).
seg_pcb = [119.634, 50.8, 1.6];
seg_holes = [112.776, 45.72];
seg_block = [121.0, 40.8]; // MEASURE: LED block width x height
seg_block_t = 9.5;         // MEASURE: LED block height above the PCB
seg_open = [118, 38];      // MEASURE: opening; must clear the lit digits
seg_boss_d = 5;
seg_pilot = 1.7;           // M2 self-tapping
seg_c = [104.5, in_h / 2];
seg_lens = [seg_block.x + 2, seg_open.y + 3.6];
seg_standoff = lens_t + seg_block_t; // LED face rests on the pane

// ---- Speaker, Adafruit 3351 (front wall, left, standing on end) --------------
// Its screws are driven from the back, so it sits far enough from the left
// wall for a screwdriver to pass the lid posts.
sp = [30, 70, 17]; // width, height, depth
sp_c = [24, in_h / 2];
sp_holes = [24, 63];
sp_pilot = 2.6;  // M3 self-tapping
sp_pad_t = 3;    // extra wall behind the grille, for the screws to bite into
grille = [7, 17]; // columns, rows
grille_pitch = 3.5;
grille_d = 2.2;

// ---- Feather, Adafruit 5691 (top wall, display facing up) -------------------
// All positions from the board file; origin at the USB-end corner.
f_pcb = [50.8, 22.86, 1.6];
f_usb_gap = 2.5; // USB edge of the PCB to the inside of the left wall
f_y0 = 26;       // front edge of the PCB; its bosses must clear the speaker below
f_disp_t = 1.9;  // display module height above the PCB
f_gap = f_disp_t + lens_t + 0.3; // PCB display face to the inside of the top wall
f_holes = [[2.54, 2.54], [2.54, 20.32], [48.26, 1.8415], [48.26, 20.955]];
f_btn = [[7.62, 4.445], [7.62, 11.43], [7.62, 18.415]]; // D0, D1, D2
f_reset = [44.45, 11.43];
f_disp_c = [25.34, 11.303];
f_disp = [24.9, 14.8]; // active area
f_disp_clear = 0.3;
f_boss_d = 5;
f_pilot = 1.7;         // M2 self-tapping
f_btn_hole = 3.4;
f_usb_cut = [13.5, 8]; // along Y, along Z
f_usb_drop = 1.7;      // receptacle centre below the PCB component face
btn_h = 1.9;           // height of the Feather's onboard buttons

function fxy(p) = [f_usb_gap + p.x, f_y0 + f_pcb.y - p.y];

tft_open = [f_disp.x + 2 * f_disp_clear, f_disp.y + 2 * f_disp_clear];
// The pane overlaps the opening by less on the menu-button side, where the
// button caps leave no room.
tft_lens_x = [fxy(f_disp_c).x - tft_open.x / 2 - 1.2, fxy(f_disp_c).x + tft_open.x / 2 + 1.5];
tft_lens_y = [fxy(f_disp_c).y - tft_open.y / 2 - 1.5, fxy(f_disp_c).y + tft_open.y / 2 + 1.5];

// ---- Snooze bar and volume keys (top wall) -----------------------------------
// Printed caps that drop into the top wall from inside and press 6 x 6 mm
// tactile switches on a printed carrier screwed underneath. The snooze bar
// has a switch at each end, wired in parallel, so a press anywhere works.
tact_h = 5.0;            // MEASURE: switch height, seat to plunger tip
tact_legs = [6.5, 4.5];  // leg pitch of a 6 x 6 mm tactile switch
tact_leg_d = 1.3;
cap_fl = 1.5;     // flange around a cap, which stops it falling out
cap_fl_t = 1.2;
cap_proud = 1.0;  // how far a cap stands above the top surface
cap_clear = 0.3;
cap_r = 2;
snooze_c = [95, 38];
snooze_open = [64, 30];
snooze_sw_dx = 22;       // the two switches, either side of centre
vol_c = [149, 37];
vol_open = [22, 11];
vol_dy = 7.5;            // key centres, either side of vol_c (rear = down)
carrier_t = 1.6;
carrier_gap = cap_fl_t + 0.2 + tact_h; // inside of the top wall to the carrier
carrier_boss_d = 5;
carrier_pilot = 1.7;     // M2 self-tapping
snooze_boss_dx = snooze_open.x / 2 + cap_fl + 3;
// The rear boss sits well behind the keys: its printing gusset runs forward
// along the top wall and must stop short of the rear key's flange.
vol_boss_y = [19.5, 61];

// ---- Light sensor, Adafruit 4162 (top wall, in front of the snooze bar) ------
veml_pcb = [25.4, 17.78, 1.6];
veml_sensor = [95, 6];     // light hole position
veml_gap = 3.2;
veml_c = [veml_sensor.x, veml_sensor.y + 4.826];
veml_hole_pitch = [20.32, 12.7];
veml_light_d = 4;

// ---- Floor: battery, amp (5647), RTC (5188), feet ---------------------------
bat = [62, 37, 8]; // MEASURE: battery length x width x thickness
bat_y0 = 20;
bat_x0 = 62;
rail_t = 1.6;
rail_h = 6;
amp_pcb = [17.78, 25.4, 1.6]; // as mounted: long axis front to back
amp0 = [136, 28];
amp_h = 3;
rtc_pcb = [17.78, 25.4, 1.6];
rtc0 = [22, 28];
rtc_h = 5; // clears the coin-cell holder underneath
floor_boss_d = 5.5;
floor_pilot_d = 2.1; // M2.5 self-tapping
foot_d = 10.4;       // recess for a 10 mm stick-on rubber foot
foot_p = [[14, 12], [in_w - 14, 12], [14, in_d - 10], [in_w - 14, in_d - 10]];

// ---- Left wall: USB-C (with the Feather) and the battery switch --------------
sw_slot = [8, 4]; // MEASURE: slide-switch lever opening, along Y x along Z
sw_c = [48, 16];  // Y, Z

// ---- Lid: radio module, antenna, buzzer --------------------------------------
post = 8;
post_y0 = 54; // behind the Feather
post_taper = 10;
lid_pilot = 2.6;  // M3 self-tapping
lid_screw_d = 3.4;
radio = [22, 30]; // MEASURE: radio module width x height
radio_c = [140, 27];
ant_c = [100, 46];
ant_d = 3;
buzz_c = [60, 27];

// ---------------------------------------------------------------------------
module rrect(size, r) offset(r) square([size.x - 2 * r, size.y - 2 * r], center = true);

module profile(w, h, r) translate([w / 2, h / 2]) rrect([w, h], r);

// Extrude a 2D shape drawn in X/Z along +Y, from y0 to y0 + len.
module ext_y(y0, len) translate([0, y0 + len, 0]) rotate([90, 0, 0]) linear_extrude(len) children();

module inside() translate([wall, wall, wall]) children();

module shell() {
  difference() {
    hull() {
      ext_y(0, 0.01) translate([edge_c, edge_c]) profile(out_w - 2 * edge_c, out_h - 2 * edge_c, corner_r - edge_c);
      ext_y(edge_c, out_d - edge_c) profile(out_w, out_h, corner_r);
    }
    translate([wall, 0, wall]) ext_y(wall, out_d) profile(in_w, in_h, corner_r - wall);
  }
}

// The body prints front face down, so anything hanging off the top wall or the
// floor gets a 45-degree gusset on its front side instead of needing supports.
module top_boss(p, h, d) hull() {
  translate([p.x, p.y, in_h - h]) cylinder(d = d, h = h + 0.2);
  translate([p.x - d / 2, p.y - d / 2 - h, in_h]) cube([d, 0.01, 0.2]);
}

module top_pilot(p, h, d) translate([p.x, p.y, in_h - h - 0.1]) cylinder(d = d, h = h + 0.1 + wall - 0.8);

module top_hole(p, d) translate([p.x, p.y, in_h - 0.1]) cylinder(d = d, h = wall + 0.2);

module top_slot(c, size) translate([c.x, c.y, in_h - 0.1]) linear_extrude(wall + 0.2) rrect(size, cap_r);

// A rib on the top wall; its front end ramps up from nothing.
module top_nub(x0, y0, sx, sy, h) hull() {
  translate([x0, y0, in_h - h]) cube([sx, sy, h + 0.2]);
  translate([x0, y0 - h, in_h]) cube([sx, 0.01, 0.2]);
}

module floor_boss(p, h, d) hull() {
  translate([p.x, p.y, -0.2]) cylinder(d = d, h = h + 0.2);
  translate([p.x - d / 2, p.y - d / 2 - h, -0.2]) cube([d, 0.01, 0.2]);
}

module floor_pilot(p, h, d) translate([p.x, p.y, -(wall - 1)]) cylinder(d = d, h = h + wall);

module floor_nub(x0, y0, sx, sy, h) hull() {
  translate([x0, y0, -0.2]) cube([sx, sy, h + 0.2]);
  translate([x0, y0 - h, -0.2]) cube([sx, 0.01, 0.2]);
}

function seg_hole(sx, sz) = [seg_c.x + sx * seg_holes.x / 2, seg_c.y + sz * seg_holes.y / 2];
function sp_hole(sx, sz) = [sp_c.x + sx * sp_holes.x / 2, sp_c.y + sz * sp_holes.y / 2];
function veml_hole(sx, sy) = [veml_c.x + sx * veml_hole_pitch.x / 2, veml_c.y + sy * veml_hole_pitch.y / 2];
function post_xz(cx, cz) = [cx ? in_w - post / 2 : post / 2, cz ? in_h - post / 2 : post / 2];

amp_holes = [[amp0.x + 2.54, amp0.y + 2.54], [amp0.x + 15.24, amp0.y + 2.54]];
rtc_holes = [[rtc0.x + 2.54, rtc0.y + 2.54], [rtc0.x + 2.54, rtc0.y + 22.86]];
snooze_bosses = [[snooze_c.x - snooze_boss_dx, snooze_c.y], [snooze_c.x + snooze_boss_dx, snooze_c.y]];
snooze_sw = [[snooze_c.x - snooze_sw_dx, snooze_c.y], [snooze_c.x + snooze_sw_dx, snooze_c.y]];
vol_bosses = [[vol_c.x, vol_boss_y[0]], [vol_c.x, vol_boss_y[1]]];
vol_keys = [[vol_c.x, vol_c.y - vol_dy], [vol_c.x, vol_c.y + vol_dy]]; // front = up, rear = down

module seg_bosses() {
  keep = seg_holes.y / 2 - seg_lens.y / 2 - 0.2; // boss is cut flat on the pane side
  for (sx = [-1, 1], sz = [-1, 1]) ext_y(-0.2, seg_standoff + 0.2) translate(seg_hole(sx, sz)) intersection() {
    circle(d = seg_boss_d);
    translate([-seg_boss_d, sz > 0 ? -keep : keep - 2 * seg_boss_d]) square(2 * seg_boss_d);
  }
}

module posts() {
  for (cx = [0, 1], cz = [0, 1]) hull() {
    translate([cx ? in_w - post : -0.2, post_y0, cz ? in_h - post : -0.2]) cube([post + 0.2, in_d - post_y0, post + 0.2]);
    translate([cx ? in_w : -0.2, post_y0 - post_taper, cz ? in_h : -0.2]) cube([0.2, 0.01, 0.2]);
  }
}

module body_add() {
  // 7-segment display: screw bosses, and a stop at each end of its pane
  seg_bosses();
  for (sx = [-1, 1]) translate([seg_c.x + sx * (seg_lens.x / 2 + 0.9) - 0.6, -0.2, seg_c.y - 4]) cube([1.2, lens_t + 0.2, 8]);
  // speaker: thicker wall behind the grille
  ext_y(-0.2, sp_pad_t + 0.2) translate(sp_c) rrect([sp.x + 4, sp.y + 4], 3);
  // Feather, and stops around its pane (front, both sides, rear)
  for (h = f_holes) top_boss(fxy(h), f_gap, f_boss_d);
  top_nub(fxy(f_disp_c).x - 4, tft_lens_y[0] - 1.3, 8, 1, lens_t);
  top_nub(tft_lens_x[0] - 1.1, fxy(f_disp_c).y - 1.5, 0.8, 3, lens_t);
  top_nub(tft_lens_x[1] + 0.3, fxy(f_disp_c).y - 1.5, 0.8, 3, lens_t);
  top_nub(fxy(f_disp_c).x - 4, tft_lens_y[1] + 0.3 + lens_t, 8, 1, lens_t);
  // light sensor
  for (sx = [-1, 1], sy = [-1, 1]) top_boss(veml_hole(sx, sy), veml_gap, f_boss_d);
  // switch carriers
  for (p = concat(snooze_bosses, vol_bosses)) top_boss(p, carrier_gap, carrier_boss_d);
  posts();
  // battery bay: two rails and a front stop on each
  for (x = [bat_x0 - rail_t, bat_x0 + bat.x + 0.6]) floor_nub(x, bat_y0, rail_t, bat.y + 1, rail_h);
  floor_nub(bat_x0, bat_y0 - rail_t, 6, rail_t, rail_h);
  floor_nub(bat_x0 + bat.x + 0.6 - 6, bat_y0 - rail_t, 6, rail_t, rail_h);
  // amp: two screws at the front end, two rests at the back corners
  for (h = amp_holes) floor_boss(h, amp_h, floor_boss_d);
  for (x = [amp0.x + 0.5, amp0.x + amp_pcb.x - 4.5]) floor_nub(x, amp0.y + amp_pcb.y - 1.7, 4, 1.2, amp_h);
  // RTC: two screws along the left edge, two rests along the right edge
  for (h = rtc_holes) floor_boss(h, rtc_h, floor_boss_d);
  for (y = [rtc0.y + 2, rtc0.y + 19.4]) floor_nub(rtc0.x + rtc_pcb.x - 1.5, y, 1.5, 4, rtc_h);
}

module body_cut() {
  // 7-segment opening (flared outward) and screw pilots
  hull() {
    ext_y(-0.01, 0.02) translate(seg_c) square(seg_open, center = true);
    ext_y(-wall - 0.1, 0.01) translate(seg_c) square([seg_open.x + 2, seg_open.y + 2], center = true);
  }
  for (sx = [-1, 1], sz = [-1, 1]) ext_y(-1.2, seg_standoff + 1.3) translate(seg_hole(sx, sz)) circle(d = seg_pilot);
  // speaker grille and screw pilots
  ext_y(-wall - 0.1, wall + sp_pad_t + 0.4) translate(sp_c)
    for (i = [0:grille.x - 1], j = [0:grille.y - 1])
      translate([(i - (grille.x - 1) / 2) * grille_pitch, (j - (grille.y - 1) / 2) * grille_pitch]) circle(d = grille_d, $fn = 16);
  for (sx = [-1, 1], sz = [-1, 1]) ext_y(-(wall - 0.8), wall - 0.8 + sp_pad_t + 0.1) translate(sp_hole(sx, sz)) circle(d = sp_pilot);
  // Feather: display opening (flared outward), buttons, reset pinhole, screws
  hull() {
    translate([fxy(f_disp_c).x, fxy(f_disp_c).y, in_h - 0.1]) linear_extrude(0.01) square(tft_open, center = true);
    translate([fxy(f_disp_c).x, fxy(f_disp_c).y, in_h + wall + 0.1]) linear_extrude(0.01) square([tft_open.x + 2.4, tft_open.y + 2.4], center = true);
  }
  for (b = f_btn) top_hole(fxy(b), f_btn_hole);
  top_hole(fxy(f_reset), 1.8);
  for (h = f_holes) top_pilot(fxy(h), f_gap, f_pilot);
  // USB-C through the left wall
  translate([-wall - 0.1, f_y0 + f_pcb.y - 11.43, in_h - f_gap - f_pcb.z - f_usb_drop])
    rotate([0, 90, 0]) linear_extrude(wall + 1.2) rrect([f_usb_cut.y, f_usb_cut.x], 2.5);
  // battery switch lever through the left wall
  translate([-wall - 0.1, sw_c[0] - sw_slot.x / 2, sw_c[1] - sw_slot.y / 2]) cube([wall + 0.2, sw_slot.x, sw_slot.y]);
  // light sensor
  for (sx = [-1, 1], sy = [-1, 1]) top_pilot(veml_hole(sx, sy), veml_gap, f_pilot);
  translate([veml_sensor.x, veml_sensor.y, in_h - 0.1]) cylinder(d1 = veml_light_d, d2 = veml_light_d + 3, h = wall + 0.2);
  // snooze bar and volume keys
  top_slot(snooze_c, snooze_open);
  for (k = vol_keys) top_slot(k, vol_open);
  for (p = concat(snooze_bosses, vol_bosses)) top_pilot(p, carrier_gap, carrier_pilot);
  // floor screws
  for (h = amp_holes) floor_pilot(h, amp_h, floor_pilot_d);
  for (h = rtc_holes) floor_pilot(h, rtc_h, floor_pilot_d);
  // feet
  for (p = foot_p) translate([p.x, p.y, -wall - 0.1]) cylinder(d = foot_d, h = 0.7);
  // lid screws
  for (cx = [0, 1], cz = [0, 1]) ext_y(in_d - 12, 12.1) translate(post_xz(cx, cz)) circle(d = lid_pilot);
}

module body() {
  difference() {
    union() {
      shell();
      inside() body_add();
    }
    inside() body_cut();
  }
}

module lid() {
  inside() difference() {
    union() {
      translate([fit, 0, fit]) ext_y(in_d, lid_t) profile(in_w - 2 * fit, in_h - 2 * fit, corner_r - wall - fit);
      // radio module corner guides
      ext_y(in_d - 2.5, 2.7) translate(radio_c) difference() {
        square([radio.x + 2.8, radio.y + 2.8], center = true);
        square([radio.x + 0.4, radio.y + 0.4], center = true);
        square([radio.x - 10, radio.y + 4], center = true);
        square([radio.x + 4, radio.y - 10], center = true);
      }
    }
    ext_y(in_d - 0.1, lid_t + 0.2) {
      for (cx = [0, 1], cz = [0, 1]) translate(post_xz(cx, cz)) circle(d = lid_screw_d);
      translate(ant_c) circle(d = ant_d);
      for (i = [-2:2], j = [-1:1]) translate([buzz_c.x + i * 3, buzz_c.y + j * 3]) circle(d = 1.6, $fn = 16);
    }
  }
}

// ---- Small printed parts ----------------------------------------------------
// One strip of three caps that sits between the Feather's buttons and the top
// wall. Prints as drawn: flanges on the bed, pins up.
module menu_buttons() {
  pitch = f_btn[1].y - f_btn[0].y;
  fl_d = 4.0;
  fl_t = 0.8;
  pin_h = (f_gap - btn_h - fl_t) + wall + 0.6;
  for (i = [0:2]) translate([0, i * pitch, 0]) {
    cylinder(d = fl_d, h = fl_t);
    cylinder(d = f_btn_hole - 0.4, h = fl_t + pin_h);
  }
  translate([-0.5, 0, 0]) cube([1, 2 * pitch, 0.4]);
}

// A cap, centred on the origin, flange on the bed. label is cut into the top.
module cap(open, label, size) difference() {
  union() {
    linear_extrude(cap_fl_t) rrect([open.x + 2 * cap_fl, open.y + 2 * cap_fl], cap_r);
    linear_extrude(cap_fl_t + wall + cap_proud) rrect([open.x - 2 * cap_clear, open.y - 2 * cap_clear], cap_r - cap_clear);
  }
  translate([0, 0, cap_fl_t + wall + cap_proud - 0.5]) linear_extrude(0.6)
    text(label, size = size, font = "Liberation Sans:style=Bold", halign = "center", valign = "center");
}

module tact_legs_at(p) for (sx = [-1, 1], sy = [-1, 1])
  translate([p.x + sx * tact_legs.x / 2, p.y + sy * tact_legs.y / 2]) circle(d = tact_leg_d, $fn = 12);

// The carriers are drawn in interior X/Y, as seen from above; print them flat.
module snooze_carrier() linear_extrude(carrier_t) difference() {
  translate([snooze_c.x, snooze_c.y]) rrect([2 * snooze_boss_dx + 7, 12], 2);
  for (p = snooze_bosses) translate(p) circle(d = 2.4);
  for (p = snooze_sw) tact_legs_at(p);
}

module vol_carrier() linear_extrude(carrier_t) difference() {
  translate([vol_c.x, (vol_boss_y[0] + vol_boss_y[1]) / 2]) rrect([14, vol_boss_y[1] - vol_boss_y[0] + 7], 2);
  for (p = vol_bosses) translate(p) circle(d = 2.4);
  for (p = vol_keys) tact_legs_at(p);
}

module small_parts() {
  cap(snooze_open, "SNOOZE", 8);
  translate([-14, 25, 0]) cap(vol_open, "VOL +", 4.5);
  translate([14, 25, 0]) cap(vol_open, "VOL -", 4.5);
  translate([-snooze_c.x, -snooze_c.y - 27, 0]) snooze_carrier();
  translate([48 - vol_c.x, -(vol_boss_y[0] + vol_boss_y[1]) / 2 + 8, 0]) vol_carrier();
  translate([-44, 19, 0]) menu_buttons();
}

// ---- Stand-ins for the parts, in interior coordinates -----------------------
module tact_ghost(p) translate([p.x - 3, p.y - 3, in_h - carrier_gap]) cube([6, 6, tact_h]);

module panes() inside() {
  translate([seg_c.x - seg_lens.x / 2, 0, seg_c.y - seg_lens.y / 2]) cube([seg_lens.x, lens_t, seg_lens.y]);
  translate([tft_lens_x[0], tft_lens_y[0], in_h - lens_t]) cube([tft_lens_x[1] - tft_lens_x[0], tft_lens_y[1] - tft_lens_y[0], lens_t]);
}

module fitted_caps() inside() {
  translate([snooze_c.x, snooze_c.y, in_h - cap_fl_t]) cap(snooze_open, "SNOOZE", 8);
  translate([vol_keys[0].x, vol_keys[0].y, in_h - cap_fl_t]) cap(vol_open, "VOL +", 4.5);
  translate([vol_keys[1].x, vol_keys[1].y, in_h - cap_fl_t]) cap(vol_open, "VOL -", 4.5);
}

module fitted_carriers() inside() translate([0, 0, in_h - carrier_gap - carrier_t]) {
  snooze_carrier();
  vol_carrier();
}

// One module per part, so the views at the bottom can colour them.
module g_display() inside() {
  translate([seg_c.x - seg_pcb.x / 2, seg_standoff, seg_c.y - seg_pcb.y / 2]) cube([seg_pcb.x, seg_pcb.z, seg_pcb.y]);
  translate([seg_c.x - seg_block.x / 2, lens_t, seg_c.y - seg_block.y / 2]) cube([seg_block.x, seg_block_t, seg_block.y]);
}

module g_speaker() inside() translate([sp_c.x - sp.x / 2, sp_pad_t, sp_c.y - sp.y / 2]) cube([sp.x, sp.z, sp.y]);

// Feather PCB, display module and onboard buttons
module g_feather() inside() {
  translate([f_usb_gap, f_y0, in_h - f_gap - f_pcb.z]) cube(f_pcb);
  translate([f_usb_gap + 11.29, f_y0 + f_pcb.y - 20.1, in_h - f_gap]) cube([31, 17.6, f_disp_t]);
  for (b = f_btn) translate([fxy(b).x - 2.1, fxy(b).y - 1.4, in_h - f_gap]) cube([4.2, 2.8, btn_h]);
}

// Room kept free under the Feather for its header and wiring
module g_feather_wiring() inside() translate([f_usb_gap + 4, f_y0, in_h - f_gap - f_pcb.z - 12]) cube([44, f_pcb.y, 12]);

module g_veml() inside() translate([veml_c.x - veml_pcb.x / 2, veml_c.y - veml_pcb.y / 2, in_h - veml_gap - veml_pcb.z]) cube(veml_pcb);

module g_switches() inside() for (p = concat(snooze_sw, vol_keys)) tact_ghost(p);

// Room kept free under each switch for its legs and wires
module g_switch_wiring() inside() for (p = concat(snooze_sw, vol_keys))
  translate([p.x - 5, p.y - 4, in_h - carrier_gap - carrier_t - 4]) cube([10, 8, 4]);

module g_amp() inside() translate([amp0.x, amp0.y, amp_h]) cube([amp_pcb.x, amp_pcb.y, amp_pcb.z + 10]);
module g_rtc() inside() translate([rtc0.x, rtc0.y, rtc_h]) cube([rtc_pcb.x, rtc_pcb.y, rtc_pcb.z + 3]);
module g_battery() inside() translate([bat_x0 + 0.3, bat_y0, 0]) cube(bat);
module g_radio() inside() translate([radio_c.x - radio.x / 2, in_d - 8, radio_c.y - radio.y / 2]) cube([radio.x, 8, radio.y]);

module ghosts() {
  g_display(); g_speaker(); g_feather(); g_feather_wiring(); g_veml();
  g_switches(); g_switch_wiring(); g_amp(); g_rtc(); g_battery(); g_radio();
}

module coloured_parts() {
  color("#c0392b") g_display();
  color("#2c3e50") g_speaker();
  color("#111111") g_feather();
  color("#8e44ad") g_veml();
  color("#e67e22") g_switches();
  color("#27ae60") g_amp();
  color("#2980b9") g_rtc();
  color("#7f8c8d") g_battery();
  color("#16a085") g_radio();
}

if (part == "body") rotate([90, 0, 0]) body();
else if (part == "lid") translate([0, 0, out_d]) rotate([-90, 0, 0]) lid();
else if (part == "small_parts") small_parts();
else if (part == "test_front") rotate([90, 0, 0]) intersection() {
  body();
  cube([out_w, wall + seg_standoff + 1, out_h]);
}
else if (part == "test_top") translate([0, 0, -(wall + 12)]) rotate([90, 0, 0]) intersection() {
  body();
  translate([0, wall + 12, out_h - 16]) cube([out_w, 55, 16]);
}
else if (part == "ghosts") ghosts();
else if (part == "interference") intersection() {
  union() { body(); lid(); panes(); fitted_caps(); fitted_carriers(); }
  ghosts();
}
// The printed and cut parts against the case itself. Faces that touch are
// expected; any volume is a clash.
else if (part == "interference_printed") intersection() {
  union() { body(); lid(); }
  union() { panes(); fitted_caps(); fitted_carriers(); }
}
// Pictures for the assembly manual.
else if (part == "view_inside") {
  // Top wall cut away, looking down: where every part goes.
  color("#ece4d2") difference() {
    body();
    translate([-1, -1, wall + in_h - 0.01]) cube([out_w + 2, out_d + 2, wall + 1]);
  }
  color("#ece4d2") lid();
  color("#3a2a26") panes();
  color("#bdc3c7") fitted_carriers();
  coloured_parts();
}
else if (part == "view_exploded") {
  color("#ece4d2") body();
  color("#ece4d2") translate([0, 45, 0]) lid();
  color("#f4eede") translate([0, 0, 22]) fitted_caps();
  color("#3a2a26") inside() {
    translate([seg_c.x - seg_lens.x / 2, -wall - 30, seg_c.y - seg_lens.y / 2]) cube([seg_lens.x, lens_t, seg_lens.y]);
    translate([tft_lens_x[0], tft_lens_y[0], in_h + wall + 14]) cube([tft_lens_x[1] - tft_lens_x[0], tft_lens_y[1] - tft_lens_y[0], lens_t]);
  }
  color("#c0392b") translate([0, -wall - 62, 0]) g_display();
  color("#2c3e50") translate([0, -wall - 45, 0]) g_speaker();
}
else {
  // What the finished clock looks like. Use part = "ghosts" to see inside.
  color("#ece4d2") body();
  color("#ece4d2") lid();
  color("#f4eede") fitted_caps();
  color("#1a1210") panes();
}
