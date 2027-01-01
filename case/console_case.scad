// titan power box, console style. Draft for discussion.
// 2.9" e-ink leans back under a hood; flat strip on its right with the LED fiber and the button.
// Axes: x = width (0 = left), y = depth (0 = front, D = back), z = height (0 = bottom). Kept under 1U (43.66 mm).
// Dimensions marked MEASURE are guesses until the parts are here.
// Render a part: openscad -D 'part="body"' -o stl/console_body.stl console_case.scad

part = "assembly";   // assembly | body | base | check (check = module and board against the walls, should be empty)
$fn = 48;

// ---- outside ----
W     = 112;
D     = 84;
H     = 42.4;
wall  = 1.6;
side  = 2.4;     // thicker, for the M3 side holes
R     = 4;       // vertical edges and the top edges
// ---- screen: Waveshare 2.9" e-Paper Module, on its driver board ----
tilt  = 10;
mod   = [89.5, 38, 5];       // thickness with parts   MEASURE
act   = [66.89, 29.05];
act_dx = 0;                  // active area centre from the board centre   MEASURE
clr   = 0.3;
face  = 1.4;                 // plate in front of the screen
mod_x = side + clr + 0.4;
bay_w = mod[0] + 2*clr;      // tilted bay
strip_x = mod_x + bay_w + 1.6;   // flat strip starts here
lip   = 1.2;                 // bottom edge of the tilted face, behind the front plane
// ---- strip ----
strip_c = (strip_x + W)/2;
btn_d = 10;  btn_z = 14;     // cap over a 6 mm pushbutton
led_d = 3;   led_z = 30;     // fiber hole   MEASURE
// ---- ESP32-S3 DevKitC-1 ----
esp   = [28, 63, 1.6];       // MEASURE
under = 14;                  // header pins + Dupont plugs   MEASURE
esp_x = 30;
usb_pitch = 13;              // MEASURE
jack_d = 6.1;  jack_x = 88;

module rbox(s, r) {          // rounded vertical edges and top, flat bottom
    hull() for (x = [r, s[0]-r], y = [r, s[1]-r]) translate([x, y, 0]) { cylinder(r=r, h=1); translate([0,0,s[2]-r]) sphere(r=r); }
}
// frame of the tilted face: origin at its lower left front edge, x right, y up the face, z out toward the viewer
module on_face() translate([mod_x, lip, wall + 0.9]) rotate([90 - tilt, 0, 0]) children();

module bay() {               // space in front of the tilted face, under the hood
    intersection() {
        on_face() translate([0, -5, 0]) cube([bay_w, 60, 40]);
        translate([0, -1, wall + 1.2]) cube([W, D, H - 2*wall - 1.2]);
    }
}
module inner() translate([side, wall, -1]) rbox([W - 2*side, D - 2*wall, H - wall + 1], R - 1.6);

module body() {
    difference() {
        union() {
            difference() { rbox([W, D, H], R); inner(); }
            // tilted face plate and the cheek between it and the strip
            intersection() {
                rbox([W, D, H], R);
                union() {
                    on_face() translate([-2, -3, -face]) cube([bay_w + 4, 50, face]);
                    translate([strip_x - 1.6, 0, 0]) cube([1.6, lip + 9, H]);
                    cube([mod_x, lip + 9, H]);
                }
            }
            for (x = [side + 3.2, W - side - 3.2], y = [22, D - wall - 3.2]) translate([x, y, wall]) cylinder(d=6.4, h=12);
        }
        bay();
        // window, chamfered
        on_face() translate([bay_w/2 + act_dx, mod[1]/2 + 0.3, 0]) hull() {
            translate([-act[0]/2 - 0.3, -act[1]/2 - 0.3, -face - 0.01]) cube([act[0] + 0.6, act[1] + 0.6, 0.01]);
            translate([-act[0]/2 - 1.3, -act[1]/2 - 1.3, 0]) cube([act[0] + 2.6, act[1] + 2.6, 0.01]);
        }
        translate([strip_c, -1, btn_z]) rotate([-90, 0, 0]) cylinder(d=btn_d + 0.5, h=5);
        translate([strip_c, -1, led_z]) rotate([-90, 0, 0]) cylinder(d=led_d, h=5);
        for (s = [-1, 1]) translate([esp_x + esp[0]/2 + s*usb_pitch/2 - 5, D - 5, wall + under + esp[2] - 0.6]) cube([10, 10, 4.6]);
        translate([jack_x, D + 1, 20]) rotate([90, 0, 0]) cylinder(d=jack_d, h=5);
        for (x = [-1, W - 4], y = [D*0.35, D*0.75]) translate([x, y, H/2]) rotate([0, 90, 0]) cylinder(d=2.8, h=5);   // later rack adapter
        for (x = [side + 3.2, W - side - 3.2], y = [22, D - wall - 3.2]) translate([x, y, 0]) cylinder(d=2.5, h=11);
        translate([-1, -1, -1]) cube([W + 2, D + 2, 1]);
        translate([side + 0.0, wall, -1]) cube([W - 2*side, D - 2*wall, wall + 1]);   // base plate sits in here
    }
}
module base() difference() {
    union() {
        translate([side + 0.2, wall + 0.2, 0]) cube([W - 2*side - 0.4, D - 2*wall - 0.4, wall]);
        for (y = [D - wall - 1 - esp[1], D - wall - 5]) translate([esp_x + 4, y, 0]) cube([esp[0] - 8, 4, wall + under]);
    }
    for (x = [side + 3.2, W - side - 3.2], y = [22, D - wall - 3.2]) translate([x, y, -1]) { cylinder(d=3.4, h=5); }
}
module module_2in9() on_face() translate([clr, 0.3, -face - mod[2]]) cube(mod);
module esp32() translate([esp_x, D - wall - 0.5 - esp[1], wall + under]) cube(esp);

module ghosts() {
    on_face() translate([bay_w/2 + act_dx - act[0]/2, mod[1]/2 + 0.3 - act[1]/2, -face - 0.1]) {
        color("#e9e8e2") cube([act[0], act[1], 0.1]);
        k = act[0]/296;
        color("#111") translate([0, 0, 0.12]) scale([k, k, 1]) linear_extrude(0.05) {
            translate([0, 106]) difference() { square([296, 22]); translate([5, 4]) offset(0.1) text("TITAN", size=13, font="DejaVu Sans:bold"); translate([291, 4]) text("23:41", size=13, font="DejaVu Sans:bold", halign="right"); }
            translate([86, 64]) text("ONLINE", size=27, font="DejaVu Sans:bold", halign="center");
            translate([86, 40]) text("Array OK", size=14, font="DejaVu Sans:bold", halign="center");
            for (i = [0:2]) translate([186, 84 - 22*i]) { text(["Array","Mutt","SSD"][i], size=12, font="DejaVu Sans:bold"); translate([106, 0]) text(["31°","29°","34°"][i], size=14, font="DejaVu Sans:bold", halign="right"); }
            translate([4, 4]) text("203.0.113.77", size=11, font="DejaVu Sans:bold"); translate([292, 4]) text("192.168.1.50", size=11, font="DejaVu Sans:bold", halign="right");
        }
    }
    color("#2fdc5a") translate([strip_c, 1.5, led_z]) rotate([90, 0, 0]) cylinder(d=led_d - 0.1, h=1.6);
    color("#d9482b") translate([strip_c, 3, btn_z]) rotate([90, 0, 0]) { cylinder(d=btn_d, h=4); translate([0,0,4]) cylinder(d1=btn_d, d2=btn_d - 1.5, h=0.8); }
}
if (part == "body") body();
else if (part == "base") base();
else if (part == "check") intersection() { union() { module_2in9(); esp32(); } body(); }
else if (part == "check2") intersection() { module_2in9(); union() { esp32(); base(); } }
else { color("#3b4048") body(); color("#3b4048") base(); ghosts(); }
