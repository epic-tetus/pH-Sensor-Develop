// pH sensor enclosure, refill type (electrode wired straight to the PCB, RS485 cable out)
// OpenSCAD 2026+ (Manifold backend). All dimensions in mm.
//
// Sections from top to bottom:
//   cap + vented refill plug     refill by syringe through the plug port without opening anything else
//   refill chamber (neck)        electrode head, fill hole, silicone tube from the cap port to the fill hole
//   partition                    electrode O-ring rod seal + epoxy potting well around the cable pass-through
//   circuit chamber (body)       30 x 50 PCB on edge rails, M16 gland for the RS485 cable, vent
//   floor                        M20 cable gland clamps the electrode body (IP68 seal)
//   guard                        screws onto the floor boss, protects the glass bulb
//
// Select what to render with -D part="body" etc. (see bottom of file).

part = "assembly";      // assembly | section | section_x | body | head | cap | plug | guard

/* ---------- electrode: MEASURE THE REAL ONE AND UPDATE ---------- */
elec_d            = 12;    // PC body diameter (E-201-C: 12)
elec_len          = 120;   // body length without the cap (E-201-C: 120)
elec_cap_d        = 14;    // head cap diameter (assumed)
elec_cap_len      = 22;    // head cap length (assumed)
fill_from_top     = 10;    // fill hole: distance below the top of the body (assumed)
exposure          = 30;    // electrode length below the M20 gland

/* ---------- PCB (landscape, standing on its long edge) ---------- */
pcb_w      = 50;   // along x
pcb_h      = 30;   // along z
pcb_t      = 1.6;
pcb_front  = 12;   // tallest part on the front face (RSOK DC-DC is 11.1)
pcb_back   = 2;    // parts on the back face (towards the electrode)

/* ---------- bought parts ---------- */
g20_hole   = 20.4;  // M20x1.5 nylon cable gland, 10-14 mm clamp insert (electrode)
g20_drop   = 22;    // gland length below the floor (hex + dome)
g20_nut_r  = 14;    // lock nut corner radius
g16_hole   = 16.4;  // M16x1.5 nylon cable gland, 4-8 mm (RS485 4-core shielded)
insert_d   = 4.0;   // M3 heat-set insert hole
screw_d    = 3.4;
vent_d     = 12;    // adhesive ePTFE vent sticker diameter

/* ---------- shell ---------- */
wall   = 3;
floor_t = 4;
part_t = 6;        // partition thickness
flange = 10;       // body/head flange width beyond the inner wall
neck_id = 40;
neck_h  = 45;
cl = 0.4;          // print clearance (diameter) for threads and fits
boss_z = 8;        // height of the chamfer between the body and the guard thread

$fn = 96;

/* ---------- derived layout ---------- */
pcb_y0   = elec_d/2 + 1.5 + pcb_back;          // back face of the PCB
pcb_y1   = pcb_y0 + pcb_t;
y_max    = pcb_y1 + pcb_front + 2;              // inner wall behind the PCB parts
y_min    = -16;                                 // inner wall in front of the electrode
rib_t    = 2.5;  slot_d = 1.5;
hx       = pcb_w/2 + 0.3 + (rib_t - slot_d);    // inner half width
r_in     = 5;
pcb_z0   = floor_t + 6 + 2;                     // clears the M20 lock nut
z_top    = pcb_z0 + pcb_h + 3;                  // top of the body = bottom of the partition
z_part   = z_top + part_t;                      // floor of the refill chamber
z_neck   = z_part + neck_h;                     // top of the neck = bottom of the cap
cable_xy = [-11, 6];                            // electrode cable pass-through
tip_z    = -g20_drop - exposure;
etop_z   = tip_z + elec_len;
fill_z   = etop_z - fill_from_top;

echo(str("body inner ", 2*hx, " x ", y_max - y_min, ", body top z=", z_top,
         ", fill hole z=", fill_z, " (refill floor z=", z_part, "), total height ",
         z_neck + 7 + 8 + 6 - (tip_z - 5)));
assert(fill_z > z_part + 2, "fill hole is below the refill-chamber floor: reduce exposure or the PCB height");
assert(etop_z + elec_cap_len < z_neck - 3, "electrode head hits the cap: raise neck_h");

/* ---------- helpers ---------- */
module rrect(y0, y1, hx, r, d = 0)
    offset(r = r + d) offset(delta = -r) translate([-hx, y0]) square([2*hx, y1 - y0]);
module inner2d(d = 0) rrect(y_min, y_max, hx, r_in, d);

// single-start rounded thread made from a twisted eccentric circle (prints well at pitch >= 2)
module thread_ext(dmaj, pitch, len, depth) {
    linear_extrude(height = len, twist = -360 * len / pitch, slices = ceil(len / pitch * 48))
        translate([depth/2, 0]) circle(d = dmaj - depth);
}
module thread_int(dmaj, pitch, len, depth) {   // the hole to subtract
    linear_extrude(height = len, twist = -360 * len / pitch, slices = ceil(len / pitch * 48))
        translate([depth/2, 0]) circle(d = dmaj - depth + cl);
}

// horizontal hole that prints without support (pointed top); axis along the local z
module teardrop(d, h) {
    linear_extrude(h) union() { circle(d = d); rotate(45) square(d/2); }
}

function flange_bolts() = [for (sx = [-1, 1], sy = [-1, 1])
    let(c = [sx * (hx - r_in), sy > 0 ? y_max - r_in : y_min + r_in], rr = r_in + flange - 2.4)
    [c[0] + sx * rr * 0.7071, c[1] + sy * rr * 0.7071]];

/* ---------- body: circuit chamber + floor + guard boss ---------- */
module body() {
    difference() {
        union() {
            linear_extrude(z_top) inner2d(wall);
            translate([0, 0, z_top - 5]) linear_extrude(5) inner2d(flange);
            // 45-degree-ish chamfer under the flange so the body prints upright without support
            hull() {
                translate([0, 0, z_top - 15]) linear_extrude(0.01) inner2d(wall);
                translate([0, 0, z_top - 5]) linear_extrude(0.01) inner2d(flange);
            }
            // transition from the guard boss to the body outline (prints upright)
            hull() {
                translate([0, 0, -boss_z]) cylinder(d = 40, h = 0.01);
                linear_extrude(0.01) inner2d(wall);
            }
            // guard boss under the floor, centred on the electrode
            translate([0, 0, -boss_z - 10]) thread_ext(40, 3, 10, 1.2);
        }
        // chamber
        translate([0, 0, floor_t]) linear_extrude(z_top) inner2d();
        // electrode gland, boss bore
        translate([0, 0, -boss_z - 11]) cylinder(d = g20_hole, h = boss_z + 20);
        translate([0, 0, -boss_z - 11]) cylinder(d = 32, h = boss_z + 11);
        // RS485 gland in the front wall
        translate([12, y_min - wall - 1, (pcb_z0 + z_top) / 2]) rotate([-90, 0, 0]) rotate(180) teardrop(g16_hole, wall + 2);
        // chamber vent: sticker recess outside, hole through the side wall
        translate([hx - 1, -6, z_top - 14]) rotate([0, 90, 0]) rotate(90) teardrop(3, wall + 2);
        translate([hx + wall - 0.5, -6, z_top - 14]) rotate([0, 90, 0]) cylinder(d = vent_d + 0.5, h = 1);
        // face groove for 2 mm O-ring cord
        translate([0, 0, z_top - 1.4]) linear_extrude(2)
            difference() { inner2d(4.6); inner2d(2.4); }
        // M3 heat-set inserts
        for (p = flange_bolts()) translate([p[0], p[1], z_top - 8]) cylinder(d = insert_d, h = 9);
    }
    // PCB rails
    difference() {
        for (s = [-1, 1]) translate([s * (hx - rib_t/2), (pcb_y0 + pcb_y1)/2, floor_t + (pcb_z0 + pcb_h - floor_t)/2])
            cube([rib_t, 6, pcb_z0 + pcb_h - floor_t], center = true);
        for (s = [-1, 1]) translate([s * (hx - rib_t + slot_d/2) - slot_d/2 - (s > 0 ? 0 : 0), pcb_y0 - 0.2, pcb_z0])
            translate([s > 0 ? 0 : -slot_d, 0, 0]) cube([slot_d + 0.01, pcb_t + 0.4, pcb_h + 1]);
    }
}

/* ---------- head: partition + refill neck ---------- */
module head() {
    difference() {
        union() {
            translate([0, 0, z_top]) linear_extrude(part_t) inner2d(flange);
            cylinder(d = neck_id + 2*wall, h = z_neck);
            translate([0, 0, z_neck - 5]) cylinder(d = 58, h = 5);
            translate([0, 0, z_neck - 11]) cylinder(d1 = neck_id + 2*wall, d2 = 58, h = 6);
            // potting well around the cable pass-through
            translate([cable_xy[0], cable_xy[1], z_part]) cylinder(d = 12, h = 6);
        }
        translate([0, 0, -1]) cylinder(d = 200, h = z_top + 1);              // keep only the head
        translate([0, 0, z_part]) cylinder(d = neck_id, h = neck_h + 1);
        // electrode bore with O-ring rod seal (O-ring 12 x 2)
        translate([0, 0, z_top - 3]) cylinder(d = elec_d + cl, h = part_t + 4);
        translate([0, 0, z_top + part_t/2 - 1.3]) cylinder(d = elec_d + 3.2, h = 2.6);
        // cable pass-through (potting well inside the ring)
        translate([cable_xy[0], cable_xy[1], z_top - 3]) cylinder(d = 5.5, h = part_t + 4);
        translate([cable_xy[0], cable_xy[1], z_part]) cylinder(d = 8, h = 7);
        // flange screws, counterbored from the top
        for (p = flange_bolts()) {
            translate([p[0], p[1], z_top - 3]) cylinder(d = screw_d, h = part_t + 4);
            translate([p[0], p[1], z_part - 2.5]) cylinder(d = 6.5, h = 10);
        }
        // drain hole for spilt KCl at the refill floor, front side
        translate([0, -neck_id/2 + 1, z_part + 1.5]) rotate([90, 0, 0]) rotate(-135) teardrop(2.5, wall + 2);
        // cap: O-ring 42 x 2 groove + 3 heat-set inserts
        translate([0, 0, z_neck - 1.4]) difference() { cylinder(d = 46.6, h = 2); cylinder(d = 42.2, h = 2); }
        for (a = [90, 210, 330]) rotate(a) translate([25.5, 0, z_neck - 8]) cylinder(d = insert_d, h = 9);
    }
}

/* ---------- cap with syringe port and hose barb ---------- */
cap_t = 7;
module cap() {
    difference() {
        union() {
            translate([0, 0, z_neck]) cylinder(d = 58, h = cap_t);
            translate([0, 0, z_neck + cap_t]) cylinder(d = 22, h = 8);
        }
        for (a = [90, 210, 330]) rotate(a) translate([25.5, 0, z_neck - 1]) {
            cylinder(d = screw_d, h = 10);
            translate([0, 0, 4]) cylinder(d = 6.5, h = 10);
        }
        // underside socket for a 3 x 5 mm silicone tube (press in + glue) down to the electrode fill hole
        translate([0, 0, z_neck - 0.01]) cylinder(d = 4.8, h = 4.01);
        // luer-slip taper: a syringe tip seals here when the plug is out
        translate([0, 0, z_neck + 4]) cylinder(d1 = 3.9, d2 = 4.4, h = 4.01);
        // plug thread
        translate([0, 0, z_neck + 8]) thread_int(14, 2, cap_t + 8 - 8 + 0.01, 1.0);
    }
}

/* ---------- vented plug ---------- */
module plug() {
    zb = z_neck + cap_t + 8;   // top of the port boss
    difference() {
        union() {
            translate([0, 0, zb]) cylinder(d = 20, h = 6);
            translate([0, 0, zb - 6.5]) thread_ext(14, 2, 6.5, 1.0);
        }
        for (a = [0 : 30 : 359]) rotate(a) translate([10.4, 0, zb - 1]) cylinder(d = 2, h = 8);   // knurl
        translate([0, 0, zb - 7]) cylinder(d = 1.5, h = 14);                                      // vent path
        translate([0, 0, zb - 6.6]) cylinder(d = 10.4, h = 0.5);                                   // vent sticker recess
        translate([0, 0, zb - 0.01]) difference() { cylinder(d = 17.4, h = 1.1); cylinder(d = 14.4, h = 1.1); } // O-ring 14 x 1.5
    }
}

/* ---------- guard ---------- */
module guard() {
    zb = tip_z - 5;
    difference() {
        translate([0, 0, zb]) cylinder(d = 46, h = -boss_z - zb);
        translate([0, 0, -boss_z - 10 - 0.01]) thread_int(40, 3, 10.02, 1.2);
        translate([0, 0, zb + 3]) cylinder(d = 34, h = -zb);
        // water slots
        for (a = [0 : 60 : 359]) rotate(a) hull() {
            translate([0, 0, zb + 8]) rotate([0, 90, 0]) cylinder(d = 7, h = 30);
            translate([0, 0, -g20_drop - 4]) rotate([0, 90, 0]) cylinder(d = 7, h = 30);
        }
        // open bottom between two cross bars
        translate([0, 0, zb - 1]) linear_extrude(5)
            difference() { circle(d = 34); square([3, 40], center = true); square([40, 3], center = true); }
    }
}

/* ---------- dummies for the assembly view ---------- */
module dummies() {
    color("white", 0.9) {
        translate([0, 0, tip_z + 6]) cylinder(d = elec_d, h = elec_len - 6);
        translate([0, 0, tip_z + 6]) sphere(d = 9);
        translate([0, 0, etop_z]) cylinder(d = elec_cap_d, h = elec_cap_len);
    }
    color("orange") translate([elec_d/2 - 0.5, 0, fill_z]) rotate([0, 90, 0]) cylinder(d = 3, h = 2);
    color("green") translate([-pcb_w/2, pcb_y0, pcb_z0]) cube([pcb_w, pcb_t, pcb_h]);
    color("dimgray") translate([-12, pcb_y1, pcb_z0 + 8]) cube([22, 9.2, 11.1]);       // RSOK DC-DC
    color("black") {
        translate([0, 0, -g20_drop]) cylinder(d = 26, h = g20_drop);                      // M20 gland
        translate([0, 0, floor_t]) cylinder(d = 2 * g20_nut_r, h = 6, $fn = 6);
        translate([12, y_min - wall, (pcb_z0 + z_top) / 2]) rotate([90, 0, 0]) cylinder(d = 22, h = 18); // M16 gland
    }
    color("silver", 0.6) hull() {                                                         // silicone tube
        translate([0, 0, z_neck - 1]) sphere(d = 4.5);
        translate([elec_d/2 + 1, 0, fill_z]) sphere(d = 4.5);
    }
}

module assembly() {
    color("SteelBlue") body();
    color("LightSteelBlue") head();
    color("SkyBlue") cap();
    color("Gold") plug();
    color("SlateGray") guard();
    dummies();
}

if (part == "assembly") assembly();
else if (part == "section") difference() { assembly(); translate([-100, 0, -200]) cube([200, 200, 400]); }
else if (part == "section_x") difference() { assembly(); translate([0, -100, -200]) cube([200, 200, 400]); }
else if (part == "body") body();
else if (part == "head") head();
else if (part == "cap") cap();
else if (part == "plug") rotate([180, 0, 0]) plug();   // knurled head on the bed
else if (part == "guard") guard();
