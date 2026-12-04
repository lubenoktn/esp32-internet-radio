// =====================================================================
//  Internetove radio – 3D tlacena krabicka (koncept A "Retro stolove")
//  Parametricky model pre OpenSCAD 2021+.  Vsetky rozmery v mm.
//  Osi: X = sirka (zlava doprava pri pohlade spredu),
//       Y = hlbka (predna stena y=0, zadna hrana y=D),
//       Z = vyska (spodok z=0).
//  part = "front" | "lid" | "clamp" | "knob" | "assembly"
// =====================================================================
part = "assembly";
$fn = 64;

// ---------- Krabicka -------------------------------------------------
W      = 150;   // sirka
H      = 90;    // vyska
D      = 78;    // hlbka predneho dielu (bez veka)
R      = 12;    // zaoblenie rohov (pohlad spredu)
wall   = 2.4;   // bocne steny
front_t= 3.0;   // hrubka prednej steny
chamf  = 1.5;   // skosenie prednej hrany
lid_t  = 2.4;   // hrubka zadneho veka
lip_h  = 4;     // vystupok veka do krabicky (centrovanie)
lip_w  = 1.6;
tol    = 0.3;   // vola medzi vekom a krabickou

// ---------- Skrutky veka (4 rohy) ------------------------------------
boss_d     = 8;
boss_in    = 7.0;   // stred stlpika od vonkajsej hrany
screw_hole = 2.5;   // 2.5 = M3 samorezna skrutka; 4.0 = zalisovacia matica M3
screw_depth= 12;
lid_hole   = 3.4;   // priechod M3 vo veku
lid_csk    = 6.2;   // zapustenie hlavy

// ---------- Displej ST7789 1.3" (MJ130T-240240) -- ZMERAJ! -----------
disp_cx   = 38;     // stred aktivnej plochy (X) na prednom paneli
disp_cz   = 58;     // stred aktivnej plochy (Z)
disp_act  = 23.4;   // aktivna plocha 240x240 px
disp_win_m= 0.4;    // okraj okienka okolo aktivnej plochy
pcb_w     = 31.5;   // doska displeja – sirka  (ZMERAJ)
pcb_h     = 39.5;   // doska displeja – vyska vratane hlavicky (ZMERAJ)
pcb_off_z = 3.5;    // o kolko je stred dosky VYSSIE nez stred skla (hlavicka hore)
disp_stack= 4.2;    // sklo + doska (od zadnej strany prednej steny po zadok dosky)

// ---------- Ozdobny ramcek laveho panela ------------------------------
panel_cx  = 38;
panel_cz  = 45;
panel_w   = 50;
panel_h   = 76;

// ---------- Enkoder KY-040 -------------------------------------------
enc_cx    = 38;
enc_cz    = 22;
enc_hole  = 7.4;    // zavit M7 na hriadeli enkodera

// ---------- Reproduktor + mriezka ------------------------------------
spk_cx    = 106;
spk_cz    = 50;
spk_d     = 40;     // priemer reproduktora (40 mm 3 W 4 ohm) – ZMERAJ
grille_d  = 58;     // priemer mriezky na prednom paneli
slot_w    = 2.2;    // sirka strbin mriezky
slot_gap  = 2.0;

// ---------- Plosak (perfboard 5x7 cm) v drazkach ---------------------
pb_w      = 50;     // sirka dosky (X)
pb_l      = 70;     // dlzka dosky (Y)
pb_t      = 1.6;
pb_cx     = 106;    // stred dosky v X (pod reproduktorom)
pb_z      = 6;      // spodok dosky nad dnom
rail_d    = 1.6;    // hlbka drazky

// ---------- USB-C otvor vo veku --------------------------------------
// ESP32 na zenskych listach na plosaku, USB konce k veku
usb_cx    = 106;    // stred otvoru (X)
usb_cz    = 22;     // stred otvoru (Z) ~ dno+pb_z+1.6+8.5+1.6+1.6
usb_w     = 30;     // pokryje oba USB-C porty
usb_h     = 10;

// ---------- Gombik ---------------------------------------------------
knob_d    = 26;
knob_h    = 16;
shaft_d   = 6.0;    // hriadel enkodera
shaft_flat= 4.5;    // rozmer cez plosku D
shaft_len = 11;

// =====================================================================
module rrect(w,h,r){ offset(r) square([w-2*r,h-2*r],center=true); }
module prof(o=0){ translate([W/2,H/2]) rrect(W+2*o,H+2*o,max(0.5,R+o)); }
// extrudovat profil v smere +Y od y0 po y1
module ey(y0,y1){ translate([0,y1,0]) rotate([90,0,0]) linear_extrude(y1-y0) children(); }

boss_pos = [[boss_in,boss_in],[W-boss_in,boss_in],[boss_in,H-boss_in],[W-boss_in,H-boss_in]];

module outer(){
  hull(){
    ey(0,0.01) prof(-chamf);
    ey(chamf,D) prof(0);
  }
}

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
      difference(){
        outer();
        ey(front_t,D+1) prof(-wall);
      }
      // skrutkove stlpiky
      for(p=boss_pos) translate([p[0],front_t-0.1,p[1]]) rotate([-90,0,0]) cylinder(d=boss_d,h=D-front_t+0.1);
      // vodiace rebra displeja
      disp_guides();
      // kruh pre reproduktor
      translate([spk_cx,front_t-0.1,spk_cz]) rotate([-90,0,0]) difference(){
        cylinder(d=spk_d+0.6+2*1.6,h=4);
        translate([0,0,-1]) cylinder(d=spk_d+0.6,h=6);
      }
      // drazky pre plosak
      pb_rails();
    }
    // diery pre skrutky
    for(p=boss_pos) translate([p[0],D-screw_depth,p[1]]) rotate([-90,0,0]) cylinder(d=screw_hole,h=screw_depth+1);
    // okienko displeja so skosenim
    hull(){
      translate([disp_cx,front_t+0.01,disp_cz]) cube([disp_act+2*disp_win_m,0.02,disp_act+2*disp_win_m],center=true);
      translate([disp_cx,-0.01,disp_cz]) cube([disp_act+2*disp_win_m+2*front_t,0.02,disp_act+2*disp_win_m+2*front_t],center=true);
    }
    // ozdobna vgravirovana linka okolo laveho panela (uzka – tlaci sa bez problemov licom dole)
    ey(-0.01,0.7) translate([panel_cx,panel_cz]) difference(){ rrect(panel_w,panel_h,6); rrect(panel_w-2.4,panel_h-2.4,4.8); }
    // zapustena drazka okolo mriezky
    translate([spk_cx,-0.01,spk_cz]) rotate([-90,0,0]) difference(){
      cylinder(d=grille_d+6,h=0.8); translate([0,0,-1]) cylinder(d=grille_d+3,h=3);
    }
    grille_cut();
    // enkoder
    translate([enc_cx,-1,enc_cz]) rotate([-90,0,0]) cylinder(d=enc_hole,h=front_t+2);
    // vetranie v dne (stredna cast)
    for(x=[pb_cx-20:5:pb_cx+20]) translate([x-1.1,front_t+14,-1]) cube([2.2,D-front_t-24,wall+2]);
  }
}

// rebra okolo dosky displeja + 2 stlpiky pre pritlacnu listu
module disp_guides(){
  pz = disp_cz + pcb_off_z;
  translate([disp_cx,front_t-0.1,pz]) difference(){
    translate([0,(disp_stack+0.1)/2,0]) cube([pcb_w+0.6+2*1.6,disp_stack+0.1,pcb_h+0.6+2*1.6],center=true);
    cube([pcb_w+0.6,30,pcb_h+0.6],center=true);
    // vyrez pre hlavicku/kable hore
    translate([0,0,pcb_h/2]) cube([pcb_w-6,30,10],center=true);
  }
  for(s=[-1,1]) translate([disp_cx+s*(pcb_w/2+0.3+1.6+3.2),front_t-0.1,disp_cz]) rotate([-90,0,0])
    difference(){ cylinder(d=6,h=disp_stack+0.1); translate([0,0,-1]) cylinder(d=1.8,h=20); }
}

module pb_rails(){
  rh = pb_z+pb_t+2.5;               // vyska lisiny nad dnom
  e  = pb_cx - pb_w/2;              // lava hrana dosky
  for(m=[0,1]) translate([pb_cx,0,0]) mirror([m,0,0]) translate([-pb_cx,0,0])
    difference(){
      translate([e-3,front_t+2,wall-0.1]) cube([3+rail_d,D-front_t-2,rh+0.1]);
      translate([e-0.3,front_t,wall+pb_z-0.2]) cube([rail_d+2,D,pb_t+0.4]);
    }
}

// zadne veko
module lid_fixed(){
  difference(){
    union(){
      ey(D,D+lid_t) prof(0);
      difference(){
        ey(D-lip_h,D+0.01) prof(-wall-tol);
        ey(D-lip_h-1,D+1) prof(-wall-tol-lip_w);
        for(p=boss_pos) translate([p[0],D-lip_h-1,p[1]]) rotate([-90,0,0]) cylinder(d=boss_d+1.2,h=lip_h+2);
        translate([pb_cx-pb_w/2-6,D-lip_h-1,-1]) cube([pb_w+12,lip_h+2,wall+pb_z+pb_t+5]);
      }
    }
    for(p=boss_pos) translate([p[0],D-1,p[1]]) rotate([-90,0,0]){
      cylinder(d=lid_hole,h=lid_t+3);
      translate([0,0,1+lid_t-1.6]) cylinder(d1=lid_hole,d2=lid_csk,h=1.61);
    }
    ey(D-1,D+lid_t+1) translate([usb_cx,usb_cz]) rrect(usb_w,usb_h,3);
    for(i=[0:13]) translate([W/2-6.5*6.5+i*6.5+0.25,D-1,H-36]) cube([3,lid_t+2,22]);
  }
}

// pritlacna lista displeja (tlacit naplocho)
module clamp(){
  L = pcb_w+0.6+2*1.6+2*3.2*2;
  difference(){
    translate([-L/2,-4,0]) cube([L,8,2.4]);
    for(s=[-1,1]) translate([s*(pcb_w/2+0.3+1.6+3.2),0,-1]) cylinder(d=2.4,h=5);
  }
}

// retro gombik – tlacit hornou plochou dole
module knob(){
  difference(){
    union(){
      // sukna
      cylinder(d=knob_d+4,h=3,$fn=96);
      // telo s vrubkovanim
      difference(){
        cylinder(d=knob_d,h=knob_h,$fn=96);
        for(a=[0:12:359]) rotate(a) translate([knob_d/2+0.4,0,3.5]) cylinder(d=2.2,h=knob_h,$fn=16);
      }
      translate([0,0,knob_h-0.01]) cylinder(d1=knob_d,d2=knob_d-3,h=1.5,$fn=96);
    }
    // D-hriadel
    translate([0,0,-1]) intersection(){
      cylinder(d=shaft_d+0.25,h=shaft_len+1,$fn=40);
      translate([-shaft_d/2-1,-shaft_d/2-1,0]) cube([shaft_flat+0.15+1,shaft_d+2,shaft_len+1]);
    }
    // ryska na sukni a na vrchu
    translate([knob_d/2-2,-0.8,-1]) cube([8,1.6,1.6]);
    translate([2,-0.8,knob_h+1.5-0.8]) cube([knob_d/2-3,1.6,2]);
  }
}

sel=0;
module C(n,c){ if(sel==0||sel==n) color(c) children(); }
module assembly(){
  C(1,"#d9b98a") render() front_shell();
  C(2,"#6b4a2f") render() lid_fixed();
  // displej (len na nahlad)
  C(3,"#111") translate([disp_cx,front_t+0.5,disp_cz]) cube([27,1,27],center=true);
  C(4,"#1e5fa8") translate([disp_cx,front_t+0.2,disp_cz]) cube([disp_act,0.5,disp_act],center=true);
  // nahladove makety (netlacia sa)
  C(6,"#222") translate([spk_cx,front_t+4.5,spk_cz]) rotate([-90,0,0]) cylinder(d1=spk_d,d2=spk_d*0.5,h=18);
  C(7,"#2e7d32") translate([pb_cx-pb_w/2,D-pb_l-0.5,wall+pb_z]) cube([pb_w,pb_l,pb_t]);
  C(8,"#1b1b1b") translate([pb_cx-14,D-69.5,wall+pb_z+pb_t+8.5]) cube([28,69,1.6]);
  C(9,"#9e9e9e") for(dx=[-7.5,7.5]) translate([usb_cx+dx-4.5,D-8,usb_cz-1.6]) cube([9,8,3.2]);
  C(10,"#1565c0") translate([disp_cx-pcb_w/2,front_t+disp_stack-1.6,disp_cz+pcb_off_z-pcb_h/2]) cube([pcb_w,1.6,pcb_h]);
  C(11,"#6a1b9a") translate([enc_cx-9.5,front_t+7,enc_cz-13]) cube([19,1.6,26]);
  C(5,"#3a2a1e") translate([enc_cx,-2.5,enc_cz]) rotate([90,0,0]) render() knob();
}

if (part=="front") rotate([90,0,0]) front_shell();
else if (part=="lid") translate([0,0,D+lid_t]) rotate([-90,0,0]) lid_fixed();
else if (part=="clamp") clamp();
else if (part=="knob") translate([0,0,knob_h+1.5]) rotate([180,0,0]) knob();
else assembly();

// kontroly
esp_top = wall+pb_z+pb_t+8.5+1.6+3;
echo(str("Vonkajsie rozmery: ",W," x ",H," x ",D+lid_t," mm"));
echo(str("Volno medzi ESP32 a reproduktorom: ",(spk_cz-spk_d/2)-esp_top," mm (ma byt > 0)"));
