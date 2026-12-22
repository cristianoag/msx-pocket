// Gradiente Expert XP-800 mock-up that carries the MSX Pocket monitor.
// No electronics. Scaled to the monitor case (about 1:3.2).
//
// Frame: x = right as seen from the front, y = depth (front face at y = 0),
// z = up. All sizes in mm.

use <msx-pocket-case.scad>

part = "assembly"; // [assembly, exploded, base, shell, fascia, top, keyboard]

monitor_y = 14;      // monitor front, measured back from the Expert front
brand = "gradiente";
font = "Arial:style=Bold";

/* [Hidden] */
$fn = 48;
W = 125;
D = 95;
H = 29;
base_h = 8.5;
top_z = 26;          // underside of the top plate
recess = 1.2;        // monitor seat depth
mx = W / 2;

grey = [0.45, 0.44, 0.42];
black = [0.11, 0.11, 0.12];
light = [0.70, 0.69, 0.65];
red = [0.72, 0.16, 0.12];
green = [0.35, 0.55, 0.35];
blue = [0.20, 0.45, 0.70];

fascia_pts = [[1.8, 22.3], [94, 22.3], [94, 11.2], [19, 11.2], [10, 20], [1.8, 20]];
doors = [18, 56.4];  // left edge of each cartridge door
door_w = 35;
door_z = [12.6, 18.6];

// ---------------------------------------------------------------- helpers

module ext(y0, y1) translate([0, y1, 0]) rotate([90, 0, 0]) linear_extrude(y1 - y0) children();
// Cuts into the back face; 2D coordinates are (x from the left seen from behind, z).
module rear(depth = 1) translate([W, D - depth, 0]) rotate([90, 0, 180]) linear_extrude(depth + 1) children();
module slab(z0, z1) translate([0, 0, z0]) linear_extrude(z1 - z0) children();
module box(x0, y0, x1, y1) translate([x0, y0]) square([x1 - x0, y1 - y0]);
module rbox(x0, y0, x1, y1, r = 0.6) translate([x0 + r, y0 + r]) offset(r) square([x1 - x0 - 2 * r, y1 - y0 - 2 * r]);
module frame(x0, y0, x1, y1, t = 0.5) difference() {
    box(x0, y0, x1, y1);
    box(x0 + t, y0 + t, x1 - t, y1 - t);
}
module ring(x, y, d, t = 0.7) translate([x, y]) difference() {
    circle(d = d);
    circle(d = d - 2 * t);
}
module words(x, y, s, size, halign = "left") translate([x, y])
    text(s, size = size, font = font, halign = halign, valign = "center");
module badge(x, y, r) {
    ring(x, y, 2 * r, 0.45);
    translate([x - r * 0.6, y - 0.25]) square([r * 1.4, 0.5]);
}

module plan() rbox(0, 0, W, D, 1.7);
module base_plan() rbox(1.5, 1.5, W - 1.5, D, 1.7);
module shell_inner(inset = 0) box(2 + inset, 2.6 + inset, W - 2 - inset, D - 2 - inset);
module tongue(grow = 0) difference() {
    box(0.6 - grow, 0.9 - grow, W - 0.6 + grow, D - 0.6 + grow);
    box(1.4 + grow, 1.7 + grow, W - 1.4 - grow, D - 1.4 - grow);
}

// ------------------------------------------------------------ back panel

module vents(x0, x1, z0, z1) for (x = [x0 : 1.8 : x1 - 0.8]) box(x, z0, x + 0.8, z1);

module back_details() {
    rear(3) {
        vents(4, 51, 19, 24.5);
        vents(4, 28, 11, 17);
        vents(99, 121, 19, 24.5);
    }
    rear() {
        rbox(36, 15, 66, 18);                       // bus expansion
        rbox(83, 15, 100, 18);                      // printer
        ring(75.6, 19.5, 5);                        // keyboard input
        translate([31.5, 14]) circle(d = 2);        // ground post
        frame(38, 9.2, 65, 13.4, 0.4);
        words(40, 11.3, brand, 2);
        words(58, 11.3, "C-1", 1.8);
        ring(11.5, 5.2, 4.5);                       // speaker level
        for (z = [7, 3.6]) ring(17.8, z, 2.8);      // audio and video
        for (x = [24.4, 31.6]) ring(x, 5.2, 5.2);   // tape and RGB
        ring(99.5, 6.5, 4.5);                       // fuse
        for (x = [103.5, 109.5]) frame(x, 3.5, x + 4.5, 11, 0.7);
        rbox(115, 13, 120.5, 15.4);                 // voltage selector
        translate([117.7, 6.5]) circle(d = 3.5);    // power cord
    }
}

// ----------------------------------------------------------------- parts

module base() {
    difference() {
        union() {
            slab(0, 2) base_plan();
            slab(2, base_h) difference() { base_plan(); shell_inner(1.45); }
            slab(base_h, base_h + 1.5) difference() { shell_inner(0.25); shell_inner(1.45); }
            for (x = [35, 90]) translate([x - 0.8, 3.9, 1.9]) cube([1.6, D - 7.4, top_z - 1.9]);
        }
        // Controller ports
        ext(0, 2.1) frame(6, 2.6, 36, 7.6);
        ext(0, 2.5) for (x = [15.8, 25.7]) translate([x, 5.1])
            polygon([[-2.8, 1.3], [2.8, 1.3], [2.2, -1.3], [-2.2, -1.3]]);
        ext(0, 2.1) { words(9, 5.1, "A", 2.2); words(31.5, 5.1, "B", 2.2); }
        // Warning plate
        ext(0, 2.1) {
            frame(88, 2.6, 120, 7.6);
            words(90, 5.1, "ATENÇÃO", 1.7);
            box(104, 3.1, 104.5, 7.1);
            for (z = [3.6, 4.9, 6.2]) box(106, z, 118, z + 0.5);
        }
        back_details();
    }
}

// Raised square plate at the right of the front, shared by shell and top.
module right_panel(z0, z1) intersection() {
    difference() {
        ext(-0.6, 0.2) rbox(95.5, 11, 123.2, 28.4);
        ext(-1, -0.2) frame(98, 13.2, 121, 23.5);
    }
    translate([0, -5, z0]) cube([W, 10, z1 - z0]);
}

module shell() {
    difference() {
        union() {
            slab(base_h, top_z) difference() { plan(); shell_inner(); }
            slab(top_z - 0.01, top_z + 1) tongue();
        }
        ext(-1, 1) offset(delta = 0.15) polygon(fascia_pts);
        ext(-1, 0.8) for (i = [0:4], j = [0:2]) translate([2.2 + i * 1.75, 13.2 + j * 1.75]) square(1.2);
        ext(-1, 0.5) {
            badge(4.2, 24.3, 1.3);
            words(6.3, 24.3, brand, 2.5);
            words(27, 24.1, "PERSONAL COMPUTER", 1.7);
        }
        back_details();
    }
    // Cartridge doors
    for (x = doors) difference() {
        ext(-0.3, 1.01) rbox(x, door_z[0], x + door_w, door_z[1], 0.5);
        ext(-1, 0.3) {
            words(x + door_w / 2, 15.6, "MSX", 2.8, "center");
            for (dx = [2.5, door_w - 3]) box(x + dx, door_z[0] - 1, x + dx + 0.5, door_z[1] + 1);
        }
    }
    right_panel(10, top_z);
}

module fascia() difference() {
    ext(0, 1) polygon(fascia_pts);
    for (x = doors) ext(-1, 2) rbox(x - 0.2, door_z[0] - 0.2, x + door_w + 0.2, door_z[1] + 0.2, 0.6);
    ext(-1, 0.4) {
        words(2.4, 21.1, "POWER", 1.4);
        translate([10.5, 21.1]) circle(d = 1);
        for (i = [0, 1]) let (x = doors[i]) {
            polygon([[x, 21.4], [x + 9, 21.4], [x + 11, 20.1], [x + 30.5, 20.1], [x + 30.5, 19.5], [x, 19.5]]);
            frame(x + 31.5, 19.3, x + 35, 22, 0.35);
            words(x + 33.25, 20.65, i == 0 ? "A" : "B", 1.7, "center");
        }
    }
}

module monitor_seat() translate([mx, monitor_y, H - recess]) linear_extrude(recess + 1) {
    box(-49.7, -0.3, 49.7, 24.8);   // cabinet and back plate
    box(-37.7, 24.5, 37.7, 59);     // bottom of the CRT hump
}

module top() {
    difference() {
        slab(top_z, H) plan();
        monitor_seat();
        slab(top_z - 1, top_z + 1.2) tongue(0.2);
        translate([8, 3.5, H - 0.4]) cube([22, 6, 1]);   // warning sticker
    }
    right_panel(top_z, H);
}

// -------------------------------------------------------------- keyboard

kw = 136;
kd = 55;
u = 6.3;             // key pitch
kx = 5;              // left edge of the main block
nx = kx + 15 * u + 6; // left edge of the numeric pad
tilt = atan(3 / kd);
field_pts = [[3.2, 3.5], [kx + 15 * u + 1.5, 3.5], [kx + 15 * u + 1.5, 37.3],
             [kx + 7.8 * u, 37.3], [kx + 6.4 * u, 45.8], [3.2, 45.8]];

module deck() translate([0, 0, 6.5]) rotate([tilt, 0, 0]) children();

// Tapered keycap; x and w are in key pitches from x0, y is in mm.
module key(x, y, w = 1, x0 = kx, z = -1, h = 2, d = u) {
    ax = x0 + x * u + 0.4;
    aw = w * u - 0.8;
    hull() {
        translate([ax, y + 0.4, z - 0.05]) cube([aw, d - 0.8, 0.1]);
        translate([ax + 0.5, y + 0.9, z + h - 0.1]) cube([aw - 1, d - 1.8, 0.1]);
    }
}

function row(n) = 5 + n * u;

module main_keys() {
    for (i = [0:4]) key(i * 1.2, 39, 1.2, d = 5.4);            // F1 to F5
    for (i = [0:14]) key(i, row(4));                           // number row
    key(0, row(3), 1.5);
    for (i = [0:11]) key(1.5 + i, row(3));
    key(13.5, row(3), 1.5);                                    // return
    key(13.75, row(2), 1.25);
    translate([kx + 13.75 * u + 0.4, row(3) - 1, -1]) cube([1.25 * u - 0.8, 2, 1.2]);
    key(0, row(2), 1.75);
    for (i = [0:11]) key(1.75 + i, row(2));
    key(0, row(1), 2.25);
    for (i = [0:10]) key(2.25 + i, row(1));
    key(13.25, row(1), 1.75);
    key(2, row(0));                                            // caps lock
    key(4, row(0), 8);                                         // space
}
module stop_key() key(8.3, 39, 1.3, z = 0, h = 1.3, d = 5.4);
module command_keys() for (i = [1:4]) key(8.3 + i * 1.3, 39, 1.3, z = 0, h = 1.3, d = 5.4);
module gra_keys() for (x = [3, 12]) key(x, row(0));
module pad_keys() for (i = [0:3], j = [0:3]) key(i, 16 + j * u, x0 = nx);

module cursor_keys() for (p = [
        [[0.3, 4.8], [6.4, 6.8], [6.4, 11.6], [0.3, 13.6]],
        [[7.2, 9.6], [18, 9.6], [19.2, 13.6], [6, 13.6]],
        [[6, 4.8], [19.2, 4.8], [18, 8.8], [7.2, 8.8]],
        [[24.9, 4.8], [18.8, 6.8], [18.8, 11.6], [24.9, 13.6]]])
    translate([nx, 0, -1.05]) linear_extrude(2) polygon(p);

module kb_body() difference() {
    intersection() {
        linear_extrude(15) rbox(0, 0, kw, kd, 1.7);
        deck() translate([-5, -10, -30]) cube([kw + 10, kd + 20, 30]);
    }
    deck() {
        translate([0, 0, -1]) linear_extrude(3) polygon(field_pts);
        translate([0, 0, -1]) linear_extrude(3) box(nx - 0.6, 3.5, nx + 4 * u + 0.6, 42.2);
        translate([0, 0, -0.5]) linear_extrude(2) {
            badge(6, 50.2, 1.3);
            words(8, 50.2, brand, 2.5);
            words(29, 50, "PERSONAL KEYBOARD", 1.7);
            words(kx + 15 * u, 50.2, "EXPERT", 3, "right");
            rbox(nx + 2 * u, 47.6, nx + 4 * u, 52.6);
        }
    }
}

module keyboard() {
    kb_body();
    deck() {
        main_keys();
        stop_key();
        command_keys();
        gra_keys();
        pad_keys();
        cursor_keys();
        translate([0, 0, -0.6]) linear_extrude(0.6) words(nx + 3 * u, 50.1, "MSX", 2.6, "center");
    }
}

// ------------------------------------------------------- preview helpers

module keyboard_preview() {
    color(grey) kb_body();
    deck() {
        color(black) translate([0, 0, -1.02]) linear_extrude(0.05) {
            polygon(field_pts);
            box(nx - 0.6, 3.5, nx + 4 * u + 0.6, 42.2);
        }
        color(light) { main_keys(); command_keys(); pad_keys(); }
        color(red) {
            stop_key();
            translate([0, 0, -0.52]) linear_extrude(0.1) rbox(nx + 2 * u, 47.6, nx + 4 * u, 52.6);
        }
        color(green) gra_keys();
        color(blue) cursor_keys();
        color(light) translate([0, 0, -0.45]) linear_extrude(0.5) words(nx + 3 * u, 50.1, "MSX", 2.6, "center");
    }
}

module fascia_colors() {
    for (i = [0, 1]) color(i == 0 ? blue : green) ext(0.37, 0.4) let (x = doors[i])
        polygon([[x, 21.4], [x + 9, 21.4], [x + 11, 20.1], [x + 30.5, 20.1], [x + 30.5, 19.5], [x, 19.5]]);
}

module expert(gap = 0) {
    color(black) base();
    translate([0, 0, gap]) {
        color(grey) shell();
        translate([0, -gap, 0]) { color(black) fascia(); fascia_colors(); }
    }
    translate([0, 0, 2 * gap]) color(grey) top();
    translate([mx, monitor_y, H - recess + 3.5 * gap]) assembly();
    translate([mx - kw / 2, -kd - 7 - 2 * gap, 0]) keyboard_preview();
}

// ------------------------------------------------- output (print oriented)

if (part == "assembly") expert();
else if (part == "exploded") expert(22);
else if (part == "base") base();
else if (part == "shell") translate([0, 0, -base_h]) shell();
else if (part == "fascia") translate([0, 0, 1]) rotate([-90, 0, 0]) fascia();
else if (part == "top") translate([0, 0, -top_z]) top();
else if (part == "keyboard") keyboard();
