// rig power box — old, unused draft: rough JetKVM-style housing, e-ink on the front face.
// Rough draft for discussion: every dimension marked MEASURE is a guess.
// Axes: x = length (0 = front/screen face, L = rear/ports), y = width (centred), z = height (0 = bottom).
// Render a part: openscad -D 'part="body"' -o body.stl jetkvm_style_case.scad

part = "assembly";   // assembly | exploded | body | lid

$fn = 48;

// ---- outer shell (JetKVM published ≈ 60 x 43 x 31) ----
L      = 75;     // stretched from 60 to take the DevKitC
W      = 43;     // JetKVM width
H_jet  = 31;     // JetKVM published height
wall   = 1.6;    // side / top / lid wall
front  = 1.6;    // front wall (screen bezel)
R      = 4;      // radius on the four long edges (extrusion look)
clr    = 0.2;    // print clearance per side

// ---- e-ink: GoodDisplay GDEY0154D67 / Waveshare 1.54" raw panel, landscape ----
pan_w  = 37.32;  // along y
pan_h  = 31.8;   // along z
pan_t  = 1.05;
act    = 27.6;   // active area (square)  MEASURE
act_dy = 2.8;    // active area shifted away from the FPC side  MEASURE
win_m  = 0.4;    // window margin around active area

// Height has to hold the panel: 31.8 + clearance + 2 walls > JetKVM's 31.
H = max(H_jet, pan_h + 2*clr + 2*wall);
echo(str("outer L x W x H = ", L, " x ", W, " x ", H));

// ---- ESP32-S3 DevKitC-1 (dual USB-C) ----
pcb_l  = 63;     // MEASURE
pcb_w  = 25.4;   // MEASURE
pcb_t  = 1.6;
under  = 16;     // room under the board for header pins + Dupont housings  MEASURE
usb_w  = 24;     // one slot covering both USB-C ports  MEASURE spacing
usb_h  = 4.5;
usb_z  = 1.8;    // port centre above board top  MEASURE

pcb_x1 = L - wall - 0.3;          // USB end against the rear wall
pcb_x0 = pcb_x1 - pcb_l;
pcb_z  = wall + under;            // board bottom

// ---------------------------------------------------------------- helpers
module rbox(l, w, h, r) {          // box with rounded long (x) edges
    hull() for (sy = [-1, 1], sz = [0, 1])
        translate([0, sy*(w/2 - r), sz ? h - r : r])
            rotate([0, 90, 0]) cylinder(r = r, h = l);
}

// ---------------------------------------------------------------- body
boss_xy = [[18, 1], [18, -1], [L - 10, 1], [L - 10, -1]];
boss_y  = W/2 - wall - 3;

module body() {
    difference() {
        union() {
            difference() {
                rbox(L, W, H, R);
                // cavity, open at the bottom
                translate([front, 0, -1])
                    rbox(L - front - wall, W - 2*wall, H - wall + 1, max(R - wall, 0.5));
            }
            // panel retainer: frame just behind the panel
            translate([front + pan_t + clr, 0, 0])
                difference() {
                    translate([0, -(W/2 - wall), wall]) cube([1.2, W - 2*wall, H - 2*wall]);
                    translate([-1, -(pan_w/2 - 1.5), wall + 1.5])
                        cube([3.4, pan_w - 3, H - 2*wall - 3]);
                }
            // lid screw bosses
            for (b = boss_xy)
                translate([b[0], b[1]*boss_y, wall]) cylinder(d = 5, h = H - 2*wall);
        }
        // screen window, chamfered outward
        translate([-0.01, act_dy, H/2])
            hull() {
                translate([front - 0.01, 0, 0]) cube([0.02, act + 2*win_m, act + 2*win_m], center = true);
                cube([0.02, act + 2*win_m + 2*front, act + 2*win_m + 2*front], center = true);
            }
        // panel pocket (panel slides in from below before the lid goes on)
        translate([front - 0.01, -pan_w/2 - clr, wall - 0.01])
            cube([pan_t + clr + 0.02, pan_w + 2*clr, pan_h + 2*clr]);
        // M2 pilot holes in bosses
        for (b = boss_xy) translate([b[0], b[1]*boss_y, -1]) cylinder(d = 1.7, h = H - wall);
        // rear: USB-C slot
        translate([L - wall - 1, 0, pcb_z + pcb_t + usb_z])
            rotate([0, 90, 0]) hull() for (s = [-1, 1])
                translate([0, s*(usb_w - usb_h)/2, 0]) cylinder(d = usb_h, h = wall + 2);
        // rear: cable slot for the 3 wires to the board inside the rig
        translate([L - wall - 1, -5, wall + 3]) cube([wall + 2, 10, 4]);
    }
}

// ---------------------------------------------------------------- lid
module lid() {
    difference() {
        union() {
            // plate fills the bottom opening
            translate([front + clr, 0, 0])
                rbox(L - front - wall - 2*clr, W - 2*wall - 2*clr, wall, 0.5);
            // board posts under the two short ends (header pins run along the long edges)
            for (x = [pcb_x0, pcb_x1 - 5])
                translate([x, -pcb_w/2 + 2, wall]) cube([5, pcb_w - 4, under]);
        }
        for (b = boss_xy) translate([b[0], b[1]*boss_y, -1]) cylinder(d = 2.3, h = wall + 2);
    }
}

// ---------------------------------------------------------------- ghosts
module ghosts() {
    // e-ink panel + active area
    color("white") translate([front, -pan_w/2, wall + clr]) cube([pan_t, pan_w, pan_h]);
    color("black") translate([front - 0.05, act_dy - act/2, H/2 - act/2]) cube([0.1, act, act]);
    // DevKitC
    color("darkgreen") translate([pcb_x0, -pcb_w/2, pcb_z]) cube([pcb_l, pcb_w, pcb_t]);
    color("silver") for (s = [-1, 1])
        translate([pcb_x1 - 7, s*6 - 4.5, pcb_z + pcb_t]) cube([7.5, 9, 3.2]);
    color("goldenrod") for (s = [-1, 1])
        translate([pcb_x0 + 2, s*(pcb_w/2 - 1.27) - 0.5, pcb_z - 8.5]) cube([pcb_l - 6, 1, 8.5]);
}

// ---------------------------------------------------------------- output
if (part == "body") body();
else if (part == "lid") lid();
else if (part == "exploded") {
    color("#5a6270", 0.9) translate([0, 0, 25]) body();
    ghosts();
    color("#a78bfa") lid();
} else {
    color("#5a6270", 0.35) body();
    color("#a78bfa") lid();
    ghosts();
}
