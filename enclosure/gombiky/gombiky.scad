// =====================================================================
//  Gombiky pre enkoder KY-040 (EC11) – 3 varianty, ktore sadnu k celu
//  variant = "A" (kompakt) | "B" (plochy, treba skratit hriadel) | "C" (kohutik)
//  Lokalne osi: z=0 je spodok gombika (strana ku krabicke), z rastie od krabicky.
//  Tlacit vrchom dole: part="print".
// =====================================================================
variant = "A";
part    = "print";   // "print" | "model" | "hw" (maketa hriadela a matice pre nahlad)
$fn = 96;

// ---------- Hriadel enkodera (meraj od vonkajsej plochy cela) --------
shaft_from_panel = 17;   // koniec hriadela nad celom (KY-040: 20 mm od tela - 3 mm stena)
shaft_cut        = 11;   // pre variant B: na kolko skratit hriadel nad celom
bush_out         = 4;    // o kolko trci zavitove puzdro M7 nad celo
nut_d            = 15;   // dutina pre maticu + podlozku (priemer)
gap              = 1.0;  // medzera medzi gombikom a celom
shaft_d   = 6.0;
shaft_flat= 4.5;         // rozmer cez plosku D
flat_len  = 8;           // dlzka plosky D na konci hriadela (nizsie je hriadel okruhly)
fit       = 0.25;        // vola diery

sfp       = (variant=="B") ? shaft_cut : shaft_from_panel;
bore      = sfp - gap;                  // hlbka diery = gombik dosadne 1 mm od cela
recess    = bush_out - gap + 0.6;       // hlbka dutiny na maticu/puzdro

module shaft_hole(){
  // okruhla cast
  translate([0,0,-1]) cylinder(d=shaft_d+fit,h=bore+1,$fn=40);
  // D cast na konci
  translate([0,0,bore-flat_len]) intersection(){
    cylinder(d=shaft_d+fit,h=flat_len+0.01,$fn=40);
    translate([-shaft_d/2-1,-shaft_d/2-1,0]) cube([shaft_flat+fit/2+1,shaft_d+2,flat_len+1]);
  }
}
// plna D diera po celej dlzke by na okruhlu cast nesla – preto dve casti
module bore_cut(){
  difference(){
    translate([0,0,-1]) cylinder(d=shaft_d+fit,h=bore+1,$fn=40);
    // zaplnit plosku len na konci
    translate([0,0,bore-flat_len]) translate([shaft_flat+fit/2-shaft_d/2,-shaft_d,0]) cube([shaft_d,2*shaft_d,flat_len+0.01]);
  }
}
module nut_cut(){ translate([0,0,-1]) cylinder(d=nut_d,h=recess+1); }

module knurl(d,h,n=30,r=0.9){ for(a=[0:360/n:359]) rotate(a) translate([d/2+0.35,0,0]) cylinder(r=r,h=h,$fn=12); }

// ---- A: kompakt Ø22, zakryje maticu, hriadel netreba skracovat
module knobA(){
  h = bore + 2;
  difference(){
    union(){
      cylinder(d1=23,d2=21,h=h-1.2);
      translate([0,0,h-1.2]) cylinder(d1=21,d2=19,h=1.2);
    }
    translate([0,0,2]) knurl(23,h,30,0.8);
    bore_cut(); nut_cut();
    // ryska na vrchu
    translate([2.5,-0.7,h-0.8]) cube([7.5,1.4,1]);
  }
}

// ---- B: plochy retro Ø25, nizky (hriadel skratit pilkou na shaft_cut)
module knobB(){
  h = bore + 2;
  difference(){
    cylinder(d=25,h=h);
    translate([0,0,1.5]) knurl(25,h,36,0.7);
    bore_cut(); nut_cut();
    // sustredne drazky na vrchu
    for(r=[8.5,10.5]) translate([0,0,h-0.5]) difference(){ cylinder(r=r+0.4,h=1); translate([0,0,-1]) cylinder(r=r-0.4,h=3); }
    translate([2,-0.7,h-0.8]) cube([10.5,1.4,1]);
    // jemne skosenie hrany
    translate([0,0,h-1]) difference(){ cylinder(d=27,h=2); cylinder(d1=25,d2=23,h=1.01); }
  }
}

// ---- C: "kohutik" – retro gombik s ukazovatelom (chicken head)
module knobC(){
  skirt_h = recess + 1.4;
  h = bore + 2;
  difference(){
    union(){
      cylinder(d=21,h=skirt_h);
      translate([0,0,skirt_h-0.01]) cylinder(d1=21,d2=18.5,h=1.2);
      // ukazovatel
      hull(){
        translate([0,0,skirt_h]) cylinder(d=12,h=h-skirt_h);
        translate([13,0,skirt_h]) cylinder(d=4,h=h-skirt_h-3);
        translate([-7,0,skirt_h]) cylinder(d=8,h=h-skirt_h-1);
      }
    }
    bore_cut(); nut_cut();
    // ryska na spicke
    translate([4,-0.6,h-4]) rotate([0,-12,0]) cube([10,1.2,1.5]);
  }
}

module knob(){ if(variant=="A") knobA(); else if(variant=="B") knobB(); else knobC(); }

module hw(){ // puzdro, matica, hriadel – len nahlad
  color("#b8b8b8"){
    cylinder(d=7,h=bush_out);
    cylinder(d=11/cos(30),h=2,$fn=6);
    cylinder(d=12,h=0.5);
    cylinder(d=6,h=sfp);
  }
}

if(part=="print") translate([0,0,bore+2]) rotate([180,0,0]) knob();
else if(part=="model") knob();
else if(part=="hw") hw();
