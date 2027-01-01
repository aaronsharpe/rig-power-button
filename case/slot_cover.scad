// titan: PCI slot cover with a 3.5 mm TRS panel jack. ASA.
// Outline from the PCI Express CEM spec rev 4.0, figure 65 (same as the PCI bracket).
// Axes: seen from inside the case, x = right, y = up toward the screw tab, z = into the case.
//       y = 0 is the underside of the screw tab, z = 0 the outside face.
// Prints on its long edge; needs support under the screw tab and the tongue.
// Export: openscad -D 'part="print"' -o stl/slot_cover.stl slot_cover.scad

part = "assembly";   // assembly | print
$fn = 64;

// ---- from the spec ----
w        = 18.42;    // plate width
tab_x0   = 2.54;     // screw tab, left and right edges
tab_x1   = 21.59;
tab_l    = 11.43;    // tab length, from the outside face
tab_r    = 1.9;
neck     = 2.92;     // tab-width part below the tab
neck_end = 4.56;
scr_x    = 18.42;    // screw notch centre
scr_z    = 5.08;
scr_d    = 4.42;
slot_x0  = 10.92;    // small alignment notch in the tab's end
slot_x1  = 13.97;
slot_z   = 7.24;
tongue_x = 4.11;     // tongue inset, each side
taper_y  = 112.75;   // tongue starts
tip_y    = 120.02;   // tongue ends
tip_r    = 1.9;
open_y0  = 10.16;    // connector opening allowed by the spec
open_y1  = 100.06;

// ---- print choices (the metal part is 0.86 throughout) ----
plate_t  = 2;        // grows into the case
tab_t    = 2.5;      // grows away from the case
tongue_t = 1.2;
tongue_clr = 0.1;    // per side
thin_y   = 107;      // thinned to tongue_t from here down

// ---- jack ----
jack_d   = 5.8;      // threaded part, measured
jack_clr = 0.3;
jack_top = 90;       // jack centre below the top face of the screw tab (~1 inch off the motherboard)
jack_y   = jack_top - tab_t;   // below the tab's underside
nut_d    = 8;        // MEASURE, ghost only
jack_body = [7.9, 14]; // barrel diameter measured; depth MEASURE, ghost only

module outline() {
    difference() {
        polygon([
            [tab_x0, 0.01], [tab_x0, -neck], [0, -neck - tab_x0],
            [0, -(taper_y - tongue_x)], [tongue_x, -taper_y],
            [w - tongue_x, -taper_y], [w, -(taper_y - tongue_x)],
            [w, -neck_end], [tab_x1 - (neck_end - neck), -neck_end],
            [tab_x1, -neck], [tab_x1, 0.01]]);
    }
    tx0 = tongue_x + tongue_clr; tx1 = w - tongue_x - tongue_clr;
    hull() {
        translate([tx0, -taper_y - 0.01]) square([tx1 - tx0, 0.02]);
        for (x = [tx0 + tip_r, tx1 - tip_r]) translate([x, -tip_y + tip_r]) circle(r = tip_r);
    }
}

module tab2d() {     // x, distance out from the outside face
    difference() {
        hull() {
            translate([tab_x0, -plate_t]) square([tab_x1 - tab_x0, 1]);
            for (x = [tab_x0 + tab_r, tab_x1 - tab_r]) translate([x, tab_l - tab_r]) circle(r = tab_r);
        }
        hull() for (x = [scr_x, tab_x1 + 5]) translate([x, scr_z]) circle(d = scr_d);
        polygon([[slot_x0, slot_z], [slot_x1, slot_z], [slot_x1, tab_l + 1], [slot_x0 - 2.4, tab_l + 1], ]);
    }
}

module cover() {
    difference() {
        union() {
            linear_extrude(plate_t) outline();
            // tab: 2D (x, out) to (x, y, -z)
            translate([0, tab_t, 0]) rotate([90, 0, 0]) mirror([0, 0, 0])
                linear_extrude(tab_t) mirror([0, 1]) tab2d();
        }
        translate([-1, -tip_y - 1, tongue_t]) cube([w + 2, tip_y + 1 - thin_y, plate_t]);
        translate([w/2, -jack_y, -1]) cylinder(d = jack_d + jack_clr, h = plate_t + 2);
    }
}

assert(jack_y + nut_d/2 < open_y1, "nut runs past the case opening");
echo(str("nut edge to end of opening = ", open_y1 - jack_y - nut_d/2));

if (part == "print") rotate([0, -90, 0]) cover();
else {
    color("#a78bfa") cover();
    translate([w/2, -jack_y, 0]) {
        color("goldenrod") translate([0, 0, -3.5]) difference() {
            cylinder(d = jack_d, h = 5.5); translate([0, 0, -1]) cylinder(d = 3.5, h = 8); }
        color("silver") translate([0, 0, -2]) difference() {
            cylinder(d = nut_d, h = 1.99); translate([0, 0, -1]) cylinder(d = jack_d, h = 4); }
        color("#222222") translate([0, 0, plate_t + 0.01]) cylinder(d = jack_body[0], h = jack_body[1]);
    }
}
