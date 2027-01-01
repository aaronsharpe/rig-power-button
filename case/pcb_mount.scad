// titan: mount for the power-button board (titan-power-v3.kicad_pcb), inside the case.
// ASA, prints flat as drawn. One M3 flat head goes in from the back, flush with the base; nut on top of the board.
// Lips on the two long edges stop the board rotating. The two header edges stay open.
// To fit: right edge under the two hooks, left edge down, then the nut.
// Axes: x, y = board front view with 0,0 at the bottom left corner; z = 0 at the case.
// Export: openscad -D 'part="print"' -o stl/pcb_mount.stl pcb_mount.scad

part = "assembly";   // assembly | print | check (check = overlap of mount and board, should be empty)
$fn = 64;

// ---- board: outline measured, the rest from the KiCad file (41.1 x 26.4) ----
pcb_l  = 41.25;
pcb_w  = 26.5;
pcb_t  = 1.6;
ox     = (pcb_l - 41.1)/2;    // extra outline, split evenly
oy     = (pcb_w - 26.4)/2;
hole_x = 12.55 + ox;          // from the left edge
hole_y = pcb_w - 17.00 - oy;  // from the top edge

// ---- mount ----
base_t  = 2;
gap     = 2;      // space under the board for the clipped leads
clr     = 0.3;    // around the board, per side
lip_t   = 2;      // lip wall thickness
lip_up  = 1;      // lip height above the board's top face
ledge   = 1.2;    // how far the board edge rests on the ledge
boss_d  = 7;
screw_d = 3.4;    // M3 clearance
cs_d    = 6.4;    // countersink in the back (90 deg)   MEASURE screw head
cs_in   = 0.2;    // extra depth, so the head sits below the back face
nut_h   = 2.4;    // plain M3 nut

// ---- hooks over the right corners ----
hook_l    = 2;    // along x
hook_in   = 1;    // overhang from the lip's inner face
hook_gap  = 0.4;  // above the board
hook_t    = 1.6;

// ---- case side: NOT DECIDED, so the base has no case holes yet ----

z_pcb = base_t + gap;
z_top = z_pcb + pcb_t;
echo(str("footprint = ", pcb_l, " x ", pcb_w + 2*(clr + lip_t)));
echo(str("height = ", z_top + hook_gap + hook_t));
echo(str("board top above case = ", z_top));
echo(str("screw length to nut top = ", z_top + nut_h - cs_in));

module side() {   // bottom long edge; the top edge is its mirror image
    translate([0, -clr - lip_t, 0]) cube([pcb_l, lip_t, z_top + lip_up]);
    translate([0, -clr - 0.01, 0]) cube([pcb_l, clr + ledge + 0.01, z_pcb]);
    translate([pcb_l - hook_l, -clr - lip_t, 0])
        cube([hook_l, lip_t, z_top + hook_gap + hook_t]);
    translate([pcb_l - hook_l, -clr - lip_t, z_top + hook_gap])
        cube([hook_l, lip_t + hook_in, hook_t]);
}

module mount() {
    difference() {
        union() {
            translate([0, -clr - lip_t, 0]) cube([pcb_l, pcb_w + 2*(clr + lip_t), base_t]);
            side();
            translate([0, pcb_w, 0]) mirror([0, 1, 0]) side();
            translate([hole_x, hole_y, 0]) cylinder(d = boss_d, h = z_pcb);
        }
        translate([hole_x, hole_y, -1]) cylinder(d = screw_d, h = z_pcb + 2);
        translate([hole_x, hole_y, -0.01]) cylinder(d = cs_d, h = cs_in + 0.02);
        translate([hole_x, hole_y, cs_in]) cylinder(d1 = cs_d, d2 = screw_d, h = (cs_d - screw_d)/2);
    }
}

// ---------------------------------------------------------------- ghost board
// through-hole positions, y from the top edge as in KiCad
pins = [[7.93,3.4],[15.55,3.4],[7.93,8.48],[15.55,8.48],
        [18.55,3.4],[18.55,5.94],[26.17,3.4],[26.17,5.94],
        [18.55,17.37],[18.55,19.91],[26.17,17.37],[26.17,19.91],
        [4.05,11.02],[4.05,13.56],[4.05,16.1],
        [37.05,3.4],[37.05,5.94],[37.05,8.48],[37.05,11.02],
        [37.05,16.1],[37.05,18.64],[37.05,21.18],[37.05,23.72]];
lead = 1.8;         // clipped lead length under the board   MEASURE

module header(x, y0, n, s) {   // body on the board, pins past the edge (s = -1 left, 1 right)
    w = n*2.54;
    y = pcb_w - oy - y0 + 1.27 - w;
    color("#222222") translate([s > 0 ? x + 1.5 : x - 4.04, y, z_top + 0.01]) cube([2.54, w, 2.54]);
    color("goldenrod") for (i = [0:n-1])
        translate([s > 0 ? x + 4 : x - 10, y + 1.27 + i*2.54 - 0.32, z_top + 0.95]) cube([6, 0.64, 0.64]);
}
module board() {
    color("#6b3fa0") difference() {
        translate([0, 0, z_pcb]) cube([pcb_l, pcb_w, pcb_t]);
        translate([hole_x, hole_y, 0]) cylinder(d = 3.2, h = 30);
    }
    color("silver") for (p = pins)
        translate([p[0] + ox, pcb_w - oy - p[1], z_pcb - lead]) cylinder(d1 = 0.8, d2 = 1.7, h = lead);
    color("#222222") for (y = [4.67, 18.64])
        translate([19.1 + ox, pcb_w - oy - y - 2.4, z_top + 0.01]) cube([6.5, 4.8, 3.5]);
    color("silver") translate([hole_x, hole_y, z_top + 0.01]) difference() {
        cylinder(d = 6.35, h = nut_h, $fn = 6);
        translate([0, 0, -1]) cylinder(d = 3, h = 5);
    }
    header(4.05 + ox, 11.02, 3, -1);
    header(37.05 + ox, 3.4, 4, 1);
    header(37.05 + ox, 16.1, 4, 1);
}

if (part == "print") mount();
else if (part == "check") intersection() { mount(); translate([0, 0, 0.005]) board(); }
else { color("#a78bfa") mount(); board(); }
