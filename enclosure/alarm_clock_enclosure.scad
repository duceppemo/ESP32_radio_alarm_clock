// ESP32 radio alarm clock enclosure -- parametric draft for a fit check.
// Units: mm. Assembled case axes: X = width, Y = depth (front face at Y = 0),
// Z = height. Feature positions below are in "interior" coordinates, measured
// from the inside left / front / floor surfaces.
//
// Values marked MEASURE are guesses for parts with no published drawing or no
// chosen part number. Check them with calipers before printing the full body.

part = "assembly"; // assembly | body | lid | buttons | test_front | test_feather | ghosts
$fn = 48;

// ---- Shell ---------------------------------------------------------------
wall = 2.4;
lid_t = 2.4;
in_w = 125.2;
in_d = 70;
in_h = 54;
corner_r = 5;
fit = 0.25; // clearance between lid and body

out_w = in_w + 2 * wall;
out_h = in_h + 2 * wall;
out_d = wall + in_d + lid_t;

// ---- 7-segment display, Adafruit 1270 (front wall) --------------------------
// PCB 119.63 x 50.8, four 2.0 mm holes on 112.776 x 45.72 (from the board file).
seg_pcb = [119.634, 50.8, 1.6];
seg_holes = [112.776, 45.72];
seg_block = [121.0, 40.8]; // MEASURE: LED block width x height
seg_block_t = 9.5;         // MEASURE: LED block height above the PCB
seg_win_clear = 0.4;
seg_boss_d = 5;
seg_pilot = 1.7;           // M2 self-tapping
seg_c = [in_w / 2, in_h / 2];
seg_standoff = seg_block_t - wall; // LED face ends up flush with the front
seg_win = [seg_block.x + 2 * seg_win_clear, seg_block.y + 2 * seg_win_clear];

// ---- Feather, Adafruit 5691 (top wall, display facing up) -------------------
// All positions from the board file; origin at the USB-end corner.
f_pcb = [50.8, 22.86, 1.6];
f_usb_gap = 2.5; // USB edge of the PCB to the inside of the left wall
f_y0 = 17;       // front edge of the PCB
f_gap = 3.0;     // PCB display face to the inside of the top wall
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

// ---- Light sensor, Adafruit 4162 (top wall) ---------------------------------
veml_pcb = [25.4, 17.78, 1.6];
veml_sensor = [108.5, 22]; // light hole position
veml_gap = 3.2;
veml_c = [veml_sensor.x, veml_sensor.y + 4.826];
veml_hole_pitch = [20.32, 12.7];
veml_light_d = 4;

// ---- Panel buttons (top wall) -- parts not chosen yet ----------------------
snooze_p = [78, 32];
snooze_d = 12.2; // MEASURE: snooze button thread
vol_p = [[98, 42], [112, 42]];
vol_d = 7.2;     // MEASURE: volume button thread

// ---- Floor: battery, amp (5647), RTC (5188) --------------------------------
bat = [62, 37, 8]; // MEASURE: battery length x width x thickness
bat_y0 = 18;
bat_x0 = (in_w - bat.x - 0.6) / 2;
rail_t = 1.6;
rail_h = 6;
amp_pcb = [17.78, 25.4, 1.6]; // as mounted: long axis front to back
amp0 = [9, 22];
amp_h = 3;
rtc_pcb = [17.78, 25.4, 1.6];
rtc0 = [98, 22];
rtc_h = 5; // clears the coin-cell holder underneath
floor_boss_d = 5.5;
floor_pilot_d = 2.1; // M2.5 self-tapping

// ---- Lid: speaker (3351), radio module, switch, antenna ---------------------
post = 8;
post_y0 = 48;
post_taper = 10;
lid_pilot = 2.6;  // M3 self-tapping
lid_screw_d = 3.4;
sp = [70, 30, 17];
sp_c = [45, 25];
sp_holes = [63, 24];
sp_hole_d = 3.4;
radio = [22, 30]; // MEASURE: radio module width x height
radio_c = [102, 27];
sw_slot = [8, 4]; // MEASURE: slide-switch lever opening
sw_c = [25, 48];
ant_c = [62, 48];
ant_d = 3;
buzz_c = [45, 47.5];

// ---------------------------------------------------------------------------
module rrect(size, r) offset(r) square([size.x - 2 * r, size.y - 2 * r], center = true);

module profile(w, h, r) translate([w / 2, h / 2]) rrect([w, h], r);

// Extrude a 2D shape drawn in X/Z along +Y, from y0 to y0 + len.
module ext_y(y0, len) translate([0, y0 + len, 0]) rotate([90, 0, 0]) linear_extrude(len) children();

module inside() translate([wall, wall, wall]) children();

module shell() {
  difference() {
    hull() {
      ext_y(0, 0.01) translate([0.8, 0.8]) profile(out_w - 1.6, out_h - 1.6, corner_r - 0.8);
      ext_y(0.8, out_d - 0.8) profile(out_w, out_h, corner_r);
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
function veml_hole(sx, sy) = [veml_c.x + sx * veml_hole_pitch.x / 2, veml_c.y + sy * veml_hole_pitch.y / 2];
function post_xz(cx, cz) = [cx ? in_w - post / 2 : post / 2, cz ? in_h - post / 2 : post / 2];

amp_holes = [[amp0.x + 2.54, amp0.y + 2.54], [amp0.x + 15.24, amp0.y + 2.54]];
rtc_holes = [[rtc0.x + 2.54, rtc0.y + 2.54], [rtc0.x + 2.54, rtc0.y + 22.86]];

module seg_bosses() {
  keep = seg_holes.y / 2 - seg_win.y / 2 - 0.2; // boss is cut flat on the window side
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
  seg_bosses();
  for (h = f_holes) top_boss(fxy(h), f_gap, f_boss_d);
  for (sx = [-1, 1], sy = [-1, 1]) top_boss(veml_hole(sx, sy), veml_gap, f_boss_d);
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
  // 7-segment window and screw pilots
  ext_y(-wall - 0.1, wall + 0.2) translate(seg_c) square(seg_win, center = true);
  for (sx = [-1, 1], sz = [-1, 1]) ext_y(-1.2, seg_standoff + 1.3) translate(seg_hole(sx, sz)) circle(d = seg_pilot);
  // Feather: display window (flared outward), buttons, reset pinhole, screws
  win = [f_disp.x + 2 * f_disp_clear, f_disp.y + 2 * f_disp_clear];
  hull() {
    translate([fxy(f_disp_c).x, fxy(f_disp_c).y, in_h - 0.1]) linear_extrude(0.01) square(win, center = true);
    translate([fxy(f_disp_c).x, fxy(f_disp_c).y, in_h + wall + 0.1]) linear_extrude(0.01) square([win.x + 2.4, win.y + 2.4], center = true);
  }
  for (b = f_btn) top_hole(fxy(b), f_btn_hole);
  top_hole(fxy(f_reset), 1.8);
  for (h = f_holes) top_pilot(fxy(h), f_gap, f_pilot);
  // USB-C through the left wall
  translate([-wall - 0.1, f_y0 + f_pcb.y - 11.43, in_h - f_gap - f_pcb.z - f_usb_drop])
    rotate([0, 90, 0]) linear_extrude(wall + 0.2) rrect([f_usb_cut.y, f_usb_cut.x], 2.5);
  // light sensor
  for (sx = [-1, 1], sy = [-1, 1]) top_pilot(veml_hole(sx, sy), veml_gap, f_pilot);
  translate([veml_sensor.x, veml_sensor.y, in_h - 0.1]) cylinder(d1 = veml_light_d, d2 = veml_light_d + 3, h = wall + 0.2);
  // panel buttons
  top_hole(snooze_p, snooze_d);
  for (p = vol_p) top_hole(p, vol_d);
  // floor screws
  for (h = amp_holes) floor_pilot(h, amp_h, floor_pilot_d);
  for (h = rtc_holes) floor_pilot(h, rtc_h, floor_pilot_d);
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
      // speaker locating frame
      ext_y(in_d - 3, 3.2) translate(sp_c) difference() {
        square([sp.x + 3, sp.y + 3], center = true);
        square([sp.x + 0.6, sp.y + 0.6], center = true);
        square([sp.x - 20, sp.y + 4], center = true);
        square([sp.x + 4, sp.y - 14], center = true);
      }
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
      for (sx = [-1, 1], sz = [-1, 1]) translate([sp_c.x + sx * sp_holes.x / 2, sp_c.y + sz * sp_holes.y / 2]) circle(d = sp_hole_d);
      for (i = [-4:4]) translate([sp_c.x + i * 5.5, sp_c.y]) rrect([2.4, 19], 1.1);
      translate(sw_c) square(sw_slot, center = true);
      translate(ant_c) circle(d = ant_d);
      for (i = [-1:1]) translate([buzz_c.x + i * 3, buzz_c.y]) circle(d = 1.6);
    }
  }
}

// One strip of three caps that sits between the Feather's buttons and the top
// wall. Prints as drawn: flanges on the bed, pins up.
module buttons() {
  pitch = f_btn[1].y - f_btn[0].y;
  fl_d = 4.2;
  fl_t = 0.8;
  pin_h = (f_gap - btn_h - fl_t) + wall + 0.6;
  for (i = [0:2]) translate([0, i * pitch, 0]) {
    cylinder(d = fl_d, h = fl_t);
    cylinder(d = f_btn_hole - 0.4, h = fl_t + pin_h);
  }
  translate([-0.5, 0, 0]) cube([1, 2 * pitch, 0.4]);
}

// Stand-ins for the parts, in interior coordinates, for interference checks.
module ghosts() {
  inside() {
    // 7-segment PCB and LED block
    translate([seg_c.x - seg_pcb.x / 2, seg_standoff, seg_c.y - seg_pcb.y / 2]) cube([seg_pcb.x, seg_pcb.z, seg_pcb.y]);
    translate([seg_c.x - seg_block.x / 2, seg_standoff - seg_block_t, seg_c.y - seg_block.y / 2]) cube([seg_block.x, seg_block_t, seg_block.y]);
    // Feather PCB, display glass, onboard buttons, header and wiring zone
    translate([f_usb_gap, f_y0, in_h - f_gap - f_pcb.z]) cube(f_pcb);
    translate([f_usb_gap + 11.29, f_y0 + f_pcb.y - 20.1, in_h - f_gap]) cube([31, 17.6, 1.9]);
    for (b = f_btn) translate([fxy(b).x - 2.1, fxy(b).y - 1.4, in_h - f_gap]) cube([4.2, 2.8, btn_h]);
    translate([f_usb_gap + 4, f_y0, in_h - f_gap - f_pcb.z - 12]) cube([44, f_pcb.y, 12]);
    // light sensor
    translate([veml_c.x - veml_pcb.x / 2, veml_c.y - veml_pcb.y / 2, in_h - veml_gap - veml_pcb.z]) cube(veml_pcb);
    // amp, RTC, battery
    translate([amp0.x, amp0.y, amp_h]) cube([amp_pcb.x, amp_pcb.y, amp_pcb.z + 10]);
    translate([rtc0.x, rtc0.y, rtc_h]) cube([rtc_pcb.x, rtc_pcb.y, rtc_pcb.z + 3]);
    translate([bat_x0 + 0.3, bat_y0, 0]) cube(bat);
    // speaker and radio module on the lid
    translate([sp_c.x - sp.x / 2, in_d - sp.z, sp_c.y - sp.y / 2]) cube([sp.x, sp.z, sp.y]);
    translate([radio_c.x - radio.x / 2, in_d - 8, radio_c.y - radio.y / 2]) cube([radio.x, 8, radio.y]);
  }
}

if (part == "body") rotate([90, 0, 0]) body();
else if (part == "lid") translate([0, 0, out_d]) rotate([-90, 0, 0]) lid();
else if (part == "buttons") buttons();
else if (part == "test_front") rotate([90, 0, 0]) intersection() {
  body();
  cube([out_w, wall + seg_standoff + 1, out_h]);
}
else if (part == "test_feather") translate([0, 0, -(wall + 12)]) rotate([90, 0, 0]) intersection() {
  body();
  translate([0, wall + 12, out_h - 16]) cube([wall + f_usb_gap + f_pcb.x + 5, f_pcb.y + 12, 16]);
}
else if (part == "ghosts") ghosts();
else if (part == "interference") intersection() {
  union() { body(); lid(); }
  ghosts();
}
else {
  color("gainsboro") body();
  color("silver") translate([0, 25, 0]) lid();
  color("tomato", 0.6) ghosts();
}
