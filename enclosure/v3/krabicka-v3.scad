// =====================================================================
//  Internetove radio – 3D tlacena krabicka v3 (koncept A "Retro stolove")
//  v3 (2026-12-04): ESP32 otocene o 90° – lezi pozdlz sirky, USB-C z pravej
//  bocnice, krabicka je o 14 mm plytsia.
//  Upravene podla skutocnych dielov (2026-12-04):
//   - ESP32-S3 N16R8 doska 63,5 x 28 mm, naletovane kolikove listy,
//     2x USB-C na kratsej strane
//   - reproduktor 40 mm
//  Osi: X = sirka (zlava doprava pri pohlade spredu), Y = hlbka
//  (predna stena y=0, zadna hrana y=D), Z = vyska (spodok z=0).
//  part = "front" | "lid" | "clamp" | "knob" | "assembly"
// =====================================================================
part = "assembly";
$fn = 64;

// ---------- Krabicka -------------------------------------------------
W      = 122;   // sirka   (v1: 150)
H      = 84;    // vyska   (v1: 90)
D      = 56;    // hlbka predneho dielu bez veka (v1: 78, v2: 70)
R      = 10;    // zaoblenie rohov
wall   = 2.4;
front_t= 3.0;
chamf  = 1.5;
lid_t  = 2.4;
lip_h  = 4;
lip_w  = 1.6;
tol    = 0.3;

// ---------- Skrutky veka ---------------------------------------------
boss_d     = 8;
boss_in    = 7.0;
screw_hole = 2.5;   // 2.5 = M3 samorezna; 4.0 = zalisovacia matica M3
screw_depth= 12;
lid_hole   = 3.4;
lid_csk    = 6.2;
boss_rz    = 37;    // vyska praveho dolneho stlpika (nad USB otvorom)

// ---------- Displej ST7789 1.3" (MJ130T-240240) ----------------------
disp_cx   = 30;
disp_cz   = 55;
disp_act  = 23.4;
disp_win_m= 0.4;
pcb_w     = 31.5;
pcb_h     = 39.5;
pcb_off_z = 3.5;
disp_stack= 4.2;

// ---------- Ozdobna linka laveho panela ------------------------------
panel_cx  = 30;
panel_cz  = 44;
panel_w   = 46;
panel_h   = 72;

// ---------- Enkoder KY-040 -------------------------------------------
enc_cx    = 30;
enc_cz    = 20;
enc_hole  = 7.4;

// ---------- Reproduktor 40 mm + mriezka ------------------------------
spk_cx    = 87;
spk_cz    = 49;
spk_d     = 40;     // priemer kosa reproduktora
spk_rim   = 2.5;    // hrubka okraja kosa (+ tesnenie) – na zapadky
spk_depth = 20;     // hlbka reproduktora (magnet)
grille_d  = 50;
slot_w    = 2.2;
slot_gap  = 2.0;

// ---------- Plosak v drazkach (lezi naprieco) -------------------------
pb_lx     = 66;     // dlzka v smere X (5x7 cm skratit na 66 x 50)
pb_ly     = 50;     // hlbka v smere Y
pb_t      = 1.6;
pb_x1     = W - wall - 3.6;        // prava hrana plosaka (pri pravej bocnici)
pb_x0     = pb_x1 - pb_lx;
pb_cx     = (pb_x0+pb_x1)/2;
pb_z      = 5;      // medzera pod plosakom
rail_d    = 1.6;

// ---------- ESP32-S3 N16R8 (podla vykresu) – pozdlz osi X ------------
esp_w     = 28;     // 27,94
esp_l     = 63.5;   // s presahom anteny
esp_t     = 1.6;
esp_over  = -0.2;   // USB koniec vs. prava hrana plosaka (zenske listy musia byt mimo drazky)
esp_x1    = pb_x1 + esp_over;           // USB koniec (vpravo)
esp_cy    = D - 0.5 - 1.5 - esp_w/2;    // vzadu na plosaku, vpredu ostane miesto pre MAX98357A
esp_socket= true;   // true = ESP v zenskych listach 8,5 mm; false = naletovane priamo
pin_plastic = 2.5;
esp_z     = wall + pb_z + pb_t + (esp_socket ? 8.5 : 0) + pin_plastic;
usb_off   = 7.0;    // USB-C porty ~ +-7 mm od stredu dosky
usb_h_c   = 3.2;

// ---------- USB-C otvor v pravej bocnici -----------------------------
usb_cy    = esp_cy;
usb_cz    = esp_z + esp_t + usb_h_c/2;
usb_w     = 2*usb_off + 13;   // v smere Y
usb_h     = 9;

// ---------- Gombik ---------------------------------------------------
knob_d    = 26;
knob_h    = 16;
shaft_d   = 6.0;
shaft_flat= 4.5;
shaft_len = 11;

// =====================================================================
module rrect(w,h,r){ offset(r) square([w-2*r,h-2*r],center=true); }
module prof(o=0){ translate([W/2,H/2]) rrect(W+2*o,H+2*o,max(0.5,R+o)); }
module ey(y0,y1){ translate([0,y1,0]) rotate([90,0,0]) linear_extrude(y1-y0) children(); }

// pravy dolny stlpik je vyssie – dole vpravo lezi plosak s ESP32
boss_pos = [[boss_in,boss_in],[W-boss_in,boss_rz],[boss_in,H-boss_in],[W-boss_in,H-boss_in]];

module outer(){ hull(){ ey(0,0.01) prof(-chamf); ey(chamf,D) prof(0); } }

module grille_cut(){
  intersection(){
    translate([spk_cx,0,spk_cz]) rotate([-90,0,0]) cylinder(d=grille_d,h=20,center=true);
    for(z=[-grille_d/2:slot_w+slot_gap:grille_d/2])
      translate([spk_cx-grille_d/2,-5,spk_cz+z-slot_w/2]) cube([grille_d,20,slot_w]);
  }
}

module front_shell(){
  difference(){
    union(){
      difference(){ outer(); ey(front_t,D+1) prof(-wall); }
      for(p=boss_pos) translate([p[0],front_t-0.1,p[1]]) rotate([-90,0,0]) cylinder(d=boss_d,h=D-front_t+0.1);
      disp_guides();
      spk_holder();
      pb_rails();
    }
    for(p=boss_pos) translate([p[0],D-screw_depth,p[1]]) rotate([-90,0,0]) cylinder(d=screw_hole,h=screw_depth+1);
    // okienko displeja
    hull(){
      translate([disp_cx,front_t+0.01,disp_cz]) cube([disp_act+2*disp_win_m,0.02,disp_act+2*disp_win_m],center=true);
      translate([disp_cx,-0.01,disp_cz]) cube([disp_act+2*disp_win_m+2*front_t,0.02,disp_act+2*disp_win_m+2*front_t],center=true);
    }
    // ozdobne linky
    ey(-0.01,0.7) translate([panel_cx,panel_cz]) difference(){ rrect(panel_w,panel_h,6); rrect(panel_w-2.4,panel_h-2.4,4.8); }
    translate([spk_cx,-0.01,spk_cz]) rotate([-90,0,0]) difference(){
      cylinder(d=grille_d+6,h=0.7); translate([0,0,-1]) cylinder(d=grille_d+3.6,h=3);
    }
    grille_cut();
    translate([enc_cx,-1,enc_cz]) rotate([-90,0,0]) cylinder(d=enc_hole,h=front_t+2);
    // vetranie: dno pod plosakom (nasavanie)
    for(x=[pb_cx-25:5:pb_cx+25]) translate([x-1.1,front_t+10,-1]) cube([2.2,D-front_t-18,wall+2]);
    // USB-C otvor v pravej bocnici
    translate([W-wall-5,usb_cy,usb_cz]) rotate([0,90,0]) linear_extrude(wall+10) rotate(90) rrect(usb_w,usb_h,3);
    // vetranie: horna stena vzadu (komin – teply vzduch von)
    for(x=[W/2-35:5:W/2+35]) translate([x-1.1,D-28,H-wall-1]) cube([2.2,22,wall+2]);
  }
}

module disp_guides(){
  pz = disp_cz + pcb_off_z;
  translate([disp_cx,front_t-0.1,pz]) difference(){
    translate([0,(disp_stack+0.1)/2,0]) cube([pcb_w+0.6+2*1.6,disp_stack+0.1,pcb_h+0.6+2*1.6],center=true);
    cube([pcb_w+0.6,30,pcb_h+0.6],center=true);
    translate([0,0,pcb_h/2]) cube([pcb_w-6,30,10],center=true);
  }
  for(s=[-1,1]) translate([disp_cx+s*(pcb_w/2+0.3+1.6+3.2),front_t-0.1,disp_cz]) rotate([-90,0,0])
    difference(){ cylinder(d=6,h=disp_stack+0.1); translate([0,0,-1]) cylinder(d=1.8,h=20); }
}

// kruh s 3 pruznymi zapadkami – reproduktor sa len zacvakne
module spk_holder(){
  ri = (spk_d+0.6)/2; t = 1.2; hh = spk_rim + 0.2;   // vyska po zapadku
  translate([spk_cx,front_t-0.1,spk_cz]) rotate([-90,0,0]) {
    difference(){
      cylinder(r=ri+t,h=hh+0.1+2);
      translate([0,0,-1]) cylinder(r=ri,h=10);
      // prerezy, aby zapadky pruzili
      for(a=[90,210,330]) for(s=[-1,1]) rotate(a+s*13) translate([ri-1,-0.6,0.6]) cube([t+2,1.2,10]);
    }
    // zuby zapadiek (spodok vodorovny 0,8 mm previs, vrch nabeh 45°)
    for(a=[90,210,330]) rotate(a) intersection(){
      translate([0,0,hh+0.1]) difference(){
        cylinder(r1=ri+0.1,r2=ri+0.1,h=2);
        translate([0,0,-0.01]) cylinder(r1=ri-0.8,r2=ri+0.1,h=2.02);
      }
      translate([0,-3.5,0]) cube([ri+3,7,10]);
    }
  }
}

module pb_rails(){
  rh = pb_z+pb_t+2.5;
  y_stop = D - pb_ly - 0.8;
  for(m=[0,1]) translate([pb_cx,0,0]) mirror([m,0,0]) translate([-pb_cx,0,0])
    difference(){
      translate([pb_x0-3,y_stop-2,wall-0.1]) cube([3+rail_d,D-y_stop+2,rh+0.1]);
      translate([pb_x0-0.3,y_stop,wall+pb_z-0.2]) cube([rail_d+2,D,pb_t+0.4]);
    }
}

module lid(){
  difference(){
    union(){
      ey(D,D+lid_t) prof(0);
      difference(){
        ey(D-lip_h,D+0.01) prof(-wall-tol);
        ey(D-lip_h-1,D+1) prof(-wall-tol-lip_w);
        for(p=boss_pos) translate([p[0],D-lip_h-1,p[1]]) rotate([-90,0,0]) cylinder(d=boss_d+1.2,h=lip_h+2);
        translate([pb_x0-6,D-lip_h-1,-1]) cube([pb_lx+12,lip_h+2,wall+pb_z+pb_t+5]);
      }
      // pritlacne zuby – drzia plosak v drazkach
      for(x=[pb_x0+4,pb_x1-8]) translate([x,D-0.6,wall+pb_z]) cube([4,0.61,pb_t]);
    }
    for(p=boss_pos) translate([p[0],D-1,p[1]]) rotate([-90,0,0]){
      cylinder(d=lid_hole,h=lid_t+3);
      translate([0,0,1+lid_t-1.6]) cylinder(d1=lid_hole,d2=lid_csk,h=1.61);
    }
    // vetracie strbiny hore
    for(i=[0:10]) translate([W/2-5*6+i*6-1.5,D-1,H-30]) cube([3,lid_t+2,18]);
    // vetranie pre senzor AHT20 (vlavo dole – daleko od ESP32)
    for(i=[0:3]) translate([14+i*5,D-1,10]) cube([2.2,lid_t+2,14]);
  }
  // 2 stlpiky pre AHT20 (M2, rozostup 10 mm) – senzor pri strbinach
  for(x=[16,36]) translate([x,D-5,30]) rotate([-90,0,0]) difference(){
    cylinder(d=5,h=5.01); translate([0,0,-1]) cylinder(d=1.8,h=7);
  }
}

module clamp(){
  L = pcb_w+0.6+2*1.6+2*3.2*2;
  difference(){
    translate([-L/2,-4,0]) cube([L,8,2.4]);
    for(s=[-1,1]) translate([s*(pcb_w/2+0.3+1.6+3.2),0,-1]) cylinder(d=2.4,h=5);
  }
}

module knob(){
  difference(){
    union(){
      cylinder(d=knob_d+4,h=3,$fn=96);
      difference(){
        cylinder(d=knob_d,h=knob_h,$fn=96);
        for(a=[0:12:359]) rotate(a) translate([knob_d/2+0.4,0,3.5]) cylinder(d=2.2,h=knob_h,$fn=16);
      }
      translate([0,0,knob_h-0.01]) cylinder(d1=knob_d,d2=knob_d-3,h=1.5,$fn=96);
    }
    translate([0,0,-1]) intersection(){
      cylinder(d=shaft_d+0.25,h=shaft_len+1,$fn=40);
      translate([-shaft_d/2-1,-shaft_d/2-1,0]) cube([shaft_flat+0.15+1,shaft_d+2,shaft_len+1]);
    }
    translate([knob_d/2-2,-0.8,-1]) cube([8,1.6,1.6]);
    translate([2,-0.8,knob_h+1.5-0.8]) cube([knob_d/2-3,1.6,2]);
  }
}

sel=0;
module C(n,c){ if(sel==0||sel==n) color(c) children(); }
module assembly(){
  C(1,"#d9b98a") render() front_shell();
  C(2,"#6b4a2f") render() lid();
  C(3,"#111") translate([disp_cx,front_t+0.5,disp_cz]) cube([27,1,27],center=true);
  C(4,"#1e5fa8") translate([disp_cx,front_t+0.2,disp_cz]) cube([disp_act,0.5,disp_act],center=true);
  C(5,"#3a2a1e") translate([enc_cx,-2.5,enc_cz]) rotate([90,0,0]) render() knob();
  // makety (netlacia sa)
  C(6,"#222") translate([spk_cx,front_t,spk_cz]) rotate([-90,0,0]) { cylinder(d=spk_d,h=spk_rim); cylinder(d1=spk_d-4,d2=spk_d*0.55,h=spk_depth); }
  C(7,"#2e7d32") translate([pb_x0,D-pb_ly-0.5,wall+pb_z]) cube([pb_lx,pb_ly,pb_t]);
  C(8,"#1b1b1b") {
    translate([esp_x1-esp_l,esp_cy-esp_w/2,esp_z]) cube([esp_l,esp_w,esp_t]);
    if(esp_socket) for(s=[-1,1]) translate([esp_x1-1.9-55.9,esp_cy+s*12.7-1.27,wall+pb_z+pb_t]) cube([55.9,2.54,8.5+pin_plastic]);
  }
  C(9,"#9e9e9e") for(dy=[-usb_off,usb_off]) translate([esp_x1-7.3,usb_cy+dy-4.5,esp_z+esp_t]) cube([7.3,9,usb_h_c]);
  C(10,"#1565c0") translate([disp_cx-pcb_w/2,front_t+disp_stack-1.6,disp_cz+pcb_off_z-pcb_h/2]) cube([pcb_w,1.6,pcb_h]);
  C(11,"#6a1b9a") translate([enc_cx-9.5,front_t+7,enc_cz-13]) cube([19,1.6,26]);
  C(12,"#c62828") translate([pb_x1-22,D-pb_ly+2,wall+pb_z+pb_t]) cube([18,19,4]);  // MAX98357A
}

if (part=="front") rotate([90,0,0]) front_shell();
else if (part=="lid") translate([0,0,D+lid_t]) rotate([-90,0,0]) lid();
else if (part=="clamp") clamp();
else if (part=="knob") translate([0,0,knob_h+1.5]) rotate([180,0,0]) knob();
else if (part=="assembly") assembly();

// ---------- kontroly ---------------------------------------------------
esp_top = esp_z + esp_t + usb_h_c;     // vrch USB-C / spicky kolikov
echo(str("USB-C konektor je ",W-wall-esp_x1," mm za vnutornou stenou"));
echo(str("Vonkajsie rozmery: ",W," x ",H," x ",D+lid_t," mm"));
echo(str("Spodok dosky ESP32 nad stolom: ",esp_z," mm, stred USB-C: ",usb_cz," mm"));
echo(str("Volno ESP32 -> reproduktor: ",(spk_cz-spk_d/2)-esp_top," mm (ma byt > 1)"));
echo(str("Volno ESP32 -> hornu stenu: ",(H-wall)-esp_top," mm"));
