// MSX Pocket case for the ESP32-4848S040 (Guition 4" 86-box panel),
// inspired by the Gradiente MBW-12 monitor of the Expert MSX.
//
// Frame: x = right as seen from the front, y = depth (front face at y = 0),
// z = up. All sizes in mm.

part = "assembly"; // [assembly, exploded, front, bezel, panel, back, hump, coupon]

/* [Board - check against yours] */
board = 86;          // square stock shell, width and height
board_t = 10;        // glass to the back of the stock rear cover
usb_up = 35.5;       // port centres, measured from the bottom edge of the board
button_up = 44;
tf_up = 63.5;
port_depth = 7;      // port centres behind the glass
screen_window = 74;  // visible square; the panel's active area is about 72 x 70
screen_offset = [0, 0]; // [right, up] if the image is off-centre

/* [Fit] */
fit = 0.4;           // clearance around the board, per side
wall = 2;

/* [Screws: M3 x 10 socket head cap] */
head_d = 6.2;        // counterbore for the 5.7 mm head
head_h = 3.2;        // counterbore depth; the head is 3 mm tall
pilot_d = 2.8;       // the screw cuts its own thread; printed holes shrink a bit

/* [Labels] */
brand = "gradiente";
model = "MONOCHROME MONITOR MBW-12";
font = "Arial:style=Bold";

/* [Hidden] */
$fn = 48;
W = 100;
H = 108;
zc = 58;            // screen centre height
glass_y = 6;        // depth of the screen recess
shell_d = 22;       // depth of the front cabinet
plate_t = 2.5;
hump_d = 34;
bezel_w = 90;
bezel_h = 84;
board_z0 = zc - board / 2;
bay_x = board / 2 + fit; // inner face of the port bay wall
hy0 = shell_d + plate_t;
hy1 = hy0 + hump_d;
seat_y = hy0 - head_h;  // underside of the screw head
pad_y = seat_y - 2;     // front bosses meet the back plate pads here
bosses_xz = [[-45, 5], [45, 5], [-45, 103], [45, 103]];
panel_pts = [[-24, 13], [47, 13], [47, 3], [-17, 3]];

grey = [0.45, 0.44, 0.42];
black = [0.11, 0.11, 0.12];

// ---------------------------------------------------------------- helpers

// Extrudes a front-view (x, z) profile from depth y0 to y1.
module ext(y0, y1) translate([0, y1, 0]) rotate([90, 0, 0]) linear_extrude(y1 - y0) children();
module at(z, x = 0) translate([x, z]) children();
module rrect(w, h, r) offset(r) square([w - 2 * r, h - 2 * r], center = true);
module outline(inset = 0) at(H / 2) rrect(W - 2 * inset, H - 2 * inset, max(3 - inset, 0.5));

// Rounded-rectangle frustum centred on the screen.
module taper(y0, y1, a, b) hull() {
    ext(y0, y0 + 0.01) at(zc) rrect(a[0], a[1], a[2]);
    ext(y1 - 0.01, y1) at(zc) rrect(b[0], b[1], b[2]);
}

// ---------------------------------------------------------- front cabinet

module bay(g) translate([bay_x + 1.5 - g, glass_y + 1 - g, 40 - g]) cube([10, 30, 51 + 2 * g]);

// Inner wall of the port bay. Its underside is a 45 degree ramp so that it
// prints without support and clears the screen surround.
module bay_liner() intersection() {
    translate([0, 0, 38.5]) linear_extrude(54)
        polygon([[bay_x, 50 - bay_x], [48, 2], [52, 2], [52, shell_d], [bay_x, shell_d]]);
    ext(0.8, shell_d) outline();
}

// Screw boss profile, webbed into the nearest corner
module boss_2d(b, d) {
    cx = b[0] > 0 ? 47.6 : -47.6;
    cz = b[1] > H / 2 ? 105.6 : 2.4;
    hull() {
        at(b[1], b[0]) circle(d = d);
        at(cz, cx) square(1, center = true);
    }
}

// Ramped fins that centre the board in the cabinet.
module side_fin(s, z) translate([0, 0, z - 0.75]) linear_extrude(1.5) {
    tip = board / 2 + fit;
    polygon([[s * 48.01, 3.8], [s * tip, 3.8 + 48 - tip], [s * tip, 16], [s * 48.01, 16]]);
}
module yz_fin(x, pts) translate([x - 0.75, 0, 0]) rotate([90, 0, 90]) linear_extrude(1.5) polygon(pts);

module locators() {
    for (z = [24, 96], s = [-1, 1]) side_fin(s, z);
    top = board_z0 + board + fit;
    for (x = [-30, 30])
        yz_fin(x, [[3.8, 106.01], [3.8 + 106 - top, top], [16, top], [16, 106.01]]);
    low = board_z0 - 0.2;
    for (x = [-25, 25])
        yz_fin(x, [[1.9, 1.9], [1.9, 13.8], [4, 13.8], [4 + low - 13.8, low], [14, low], [14, 1.9]]);
}

module port_slot(up, len, tall)
    translate([40, glass_y + port_depth, board_z0 + up]) rotate([0, 90, 0])
        linear_extrude(8) rrect(len, tall, 1.5);

module ports() {
    port_slot(usb_up, 13, 8);   // USB-C, sized for the cable's moulded plug
    port_slot(tf_up, 15, 5);    // microSD
    translate([40, glass_y + port_depth, board_z0 + button_up]) rotate([0, 90, 0])
        cylinder(d = 3.5, h = 8);
}

module label(z, x, s, size) ext(-1, 0.6) at(z, x)
    text(s, size = size, font = font, valign = "center");

module front_details() {
    // Badge and lettering on the top rim
    ext(-1, 0.6) at(104, -43) difference() { circle(r = 2.4); circle(r = 1.6); }
    ext(-1, 0.6) at(104, -43) square([3.6, 0.7], center = true);
    label(104, -39, brand, 3.8);
    label(103.8, -11, model, 2.3);
    // Speaker grille, open so an optional speaker can be heard
    for (i = [0:4], j = [0:2])
        ext(-1, wall + 0.5) at(3.6 + j * 2.8, -41 + i * 2.6) square(1.8);
    label(13.8, -42, "POWER", 2.1);
    ext(-1, 0.6) at(13.8, -27) circle(d = 1.6);
    // Pocket for the control strip insert
    ext(-1, 1) offset(delta = 0.15) polygon(panel_pts);
}

module front() {
    difference() {
        union() {
            difference() {
                hull() {
                    ext(0, 0.01) outline(0.8);
                    ext(0.8, shell_d) outline();
                }
                ext(wall, shell_d + 1) outline(wall);
            }
            bay_liner();
            for (b = bosses_xz) ext(1.9, pad_y) boss_2d(b, 6);
            locators();
        }
        ext(-1, wall + 0.01) at(zc) rrect(bezel_w, bezel_h, 1.5);
        bay(0);
        ports();
        for (b = bosses_xz) {
            ext(pad_y - 10, pad_y + 1) at(b[1], b[0]) circle(d = pilot_d);
            translate([b[0], pad_y - 1, b[1]]) rotate([-90, 0, 0]) // lead-in
                cylinder(d1 = pilot_d, d2 = 3.4, h = 1.01);
        }
        front_details();
    }
}

// ------------------------------------------------- black screen surround

// Drops in from behind; the glass presses its back face against the cabinet.
module bezel() {
    outer = [bezel_w - 0.4, bezel_h - 0.4, 1.5];
    difference() {
        union() {
            ext(0.8, 3.6) at(zc) rrect(outer[0], outer[1], outer[2]);
            difference() {
                ext(wall, 3.6) at(zc) rrect(bezel_w + 4, bezel_h + 4, 2);
                for (b = bosses_xz) ext(1, 5) at(b[1], b[0]) circle(d = 6.8);
                translate([45.8, 1, 38]) cube([5, 5, 55]); // port bay wall
            }
            taper(3.6, glass_y, outer, [80, 80, 3]);
        }
        ext(0, 1.85) at(zc) rrect(bezel_w - 3.4, bezel_h - 3.4, 2);
        taper(1.8, 4.8, [bezel_w - 3.4, bezel_h - 3.4, 2], [screen_window + 3, screen_window + 3, 5]);
        ext(4.79, glass_y + 1) at(zc + screen_offset[1], screen_offset[0])
            rrect(screen_window, screen_window, 4);
    }
}

// ----------------------------------------------------- black control strip

module panel() {
    difference() {
        ext(0, 1) polygon(panel_pts);
        for (x = [21, 36]) ext(-1, 0.7) at(7.2, x) square([10, 1.6], center = true);
        ext(-1, 0.4) at(11.4, 11.5) square([64, 0.6], center = true);
        for (x = [-9, 4]) ext(-1, 0.4) at(7.2, x) square([7, 4.6], center = true);
    }
    // Two small rocker switches
    for (x = [-9, 4]) ext(-0.9, 0.5) at(7.2, x) square([4.6, 2.4], center = true);
}

// -------------------------------------------------------------- back plate

module back() {
    difference() {
        union() {
            ext(shell_d, hy0) outline();
            difference() { // locating lip
                ext(shell_d - 1.5, shell_d) difference() {
                    outline(wall + 0.25);
                    outline(wall + 1.45);
                }
                translate([40, shell_d - 2, 37]) cube([20, 2, 57]);
            }
            // Pads that give the recessed screw heads something to clamp
            for (b = bosses_xz) ext(pad_y, shell_d + 0.01) intersection() {
                boss_2d(b, 7.6);
                outline(wall + 0.25);
            }
            // Pegs that hold the stock rear cover (leave room for 0.2 mm of foam)
            for (x = [-36.5, 36.5], z = [board_z0 + 6, board_z0 + board - 6])
                ext(glass_y + board_t + 0.2, shell_d + 0.01) at(z, x) circle(d = 6);
        }
        for (b = bosses_xz) translate([b[0], 0, b[1]]) {
            translate([0, pad_y - 1, 0]) rotate([-90, 0, 0]) cylinder(d = 3.4, h = 10);
            translate([0, seat_y, 0]) rotate([-90, 0, 0]) cylinder(d = head_d, h = head_h + 0.01);
        }
        ext(shell_d - 3, hy0 + 1) at(53) rrect(60, 48, 6); // opening into the hump
        ext(hy0 - 0.8, hy0 + 1) difference() {             // groove for the hump
            offset(0.2) hump_base();
            offset(-2.2) hump_base();
        }
    }
}

// --------------------------------------------------------------- CRT hump

module hump_base() {
    at(56) rrect(88, 84, 8);
    at(15) rrect(76, 30, 3);
}

module hump_body(i) {
    y0 = hy0 - (i > 0 ? 1 : 0); // the cavity overshoots to open the base
    hull() {
        ext(y0, hy0 + 0.01) at(56) rrect(88 - 2 * i, 84 - 2 * i, 8 - i);
        ext(hy1 - i - 0.01, hy1 - i) at(51) rrect(68 - 2 * i, 50 - 2 * i, 8 - i);
    }
    ext(y0, hy1 - i) at(15) rrect(76 - 2 * i, 30 - 2 * i, max(3 - i, 0.5));
}

// Channel between the two shoulders
module trough(g) hull() {
    translate([-14 - g, hy0 + 4 - g, 90 - g]) cube([28 + 2 * g, 0.1, 30]);
    translate([-17 - g, hy1, 66 - g]) cube([34 + 2 * g, 3, 40]);
}

module hump() {
    ext(hy0 - 0.8, hy0 + 0.01) difference() { // tongue that sits in the plate groove
        hump_base();
        offset(-wall) hump_base();
    }
    difference() {
        difference() {
            hump_body(0);
            trough(0);
        }
        difference() {
            hump_body(wall);
            trough(wall);
        }
        for (s = [-1, 1], x = [21, 24.5, 28, 31.5])
            translate([s * x - 0.75, hy0 + 8, 72]) cube([1.5, 40, 18]); // vents
        // Rear connector panel details
        ext(hy1 - 0.6, hy1 + 1) at(28.5) square([80, 1], center = true);
        for (x = [-26, -15, -4]) ext(hy1 - 0.8, hy1 + 1) at(12, x)
            difference() { circle(d = 6); circle(d = 3); }
        ext(hy1 - 0.6, hy1 + 1) at(17, 18) difference() {
            rrect(24, 12, 1);
            rrect(22, 10, 0.5);
        }
    }
}

// ------------------------------------------------------- preview helpers

module board_dummy() {
    color([0.7, 0.71, 0.72]) ext(glass_y, glass_y + board_t) at(zc) rrect(board, board, 4);
    color([0.01, 0.02, 0.02]) ext(glass_y - 0.02, glass_y) at(zc) rrect(board - 2, board - 2, 3);
    color([0.3, 1, 0.45]) {
        for (l = [["MSX BASIC version 1.0", 28], ["28815 Bytes free", 22], ["Ok", 16]])
            ext(glass_y - 0.06, glass_y - 0.02) at(zc + l[1], -31)
                text(l[0], size = 3.6, font = "Courier New:style=Bold");
        ext(glass_y - 0.06, glass_y - 0.02) at(zc + 10, -31) square([3, 4]);
        for (k = [["color", -31], ["auto", -18], ["goto", -5], ["list", 9], ["run", 21]])
            ext(glass_y - 0.06, glass_y - 0.02) at(zc - 32, k[1])
                text(k[0], size = 3, font = "Courier New:style=Bold");
    }
}

module assembly(gap = 0) {
    translate([0, -2 * gap, 0]) color(black) panel();
    translate([0, -gap, 0]) color(grey) front();
    color(black) translate([0, gap * 0.7, 0]) bezel();
    translate([0, gap * 1.8, 0]) board_dummy();
    translate([0, gap * 3, 0]) color(black) back();
    translate([0, gap * 4, 0]) color(black) hump();
}

// ------------------------------------------------- output (print oriented)

if (part == "assembly") assembly();
else if (part == "exploded") assembly(30);
else if (part == "front") rotate([90, 0, 0]) front();
else if (part == "bezel") translate([0, 0, -0.8]) rotate([90, 0, 0]) bezel();
else if (part == "panel") translate([0, 0, 1]) rotate([-90, 0, 0]) panel();
else if (part == "back") translate([0, 0, hy0]) rotate([-90, 0, 0]) back();
else if (part == "hump") translate([0, 0, hy1]) rotate([-90, 0, 0]) hump();
else if (part == "coupon") rotate([90, 0, 0]) intersection() {
    front();
    translate([30, -1, -1]) cube([25, 19, H + 2]);
}
