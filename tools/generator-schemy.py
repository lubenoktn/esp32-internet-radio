from PIL import Image, ImageDraw, ImageFont
# Generátor obrázka docs/img/schema-zapojenia.png. Spustenie: python3 tools/generator-schemy.py docs/img/schema-zapojenia.png (treba Pillow + písmo DejaVu).
import sys
F="/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"; FB="/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"; FM="/usr/share/fonts/truetype/dejavu/DejaVuSansMono-Bold.ttf"
def f(s,b=False,m=False): return ImageFont.truetype(FM if m else (FB if b else F), s)
W,H=2400,1520
im=Image.new("RGB",(W,H),"#f7f5ef"); d=ImageDraw.Draw(im)
d.text((40,25),"Internetové rádio – schéma zapojenia",font=f(46,True),fill="#222")
d.text((40,85),"ESP32-S3 N16R8 (DevKitC-1) · displej 1,3\" ST7789 · zosilňovač MAX98357A · enkodér KY-040",font=f(24),fill="#555")
# board left header (real DevKitC-1 order, top = USB end opposite)
LH=["3V3","3V3","RST","4","5","6","7","15","16","17","18","8","3","46","9","10","11","12","13","14","5V","G"]
RH=["G","TX","RX","1","2","42","41","40","39","38","37","36","35","0","45","48","47","21","20","19","G","G"]
TOP=190; ST=46; BX0,BX1=1330,1640
py=lambda i: TOP+i*ST
d.rounded_rectangle((BX0,TOP-60,BX1,py(21)+60),18,fill="#1c3d6e",outline="#0d2140",width=4)
d.rounded_rectangle((BX0+70,TOP+120,BX1-70,TOP+330),8,fill="#b8bec6",outline="#777",width=2)
d.text(((BX0+BX1)//2,TOP+200),"ESP32-S3",font=f(30,True),fill="#222",anchor="mm")
d.text(((BX0+BX1)//2,TOP+245),"N16R8",font=f(24,True),fill="#333",anchor="mm")
d.text(((BX0+BX1)//2,py(21)+25),"USB",font=f(20,True),fill="#cfd8e6",anchor="mm")
d.rectangle(((BX0+BX1)//2-70,py(21)+40,(BX0+BX1)//2+70,py(21)+66),fill="#999",outline="#555")
used={}
def pin(i,side):
    return (BX0+20 if side=="L" else BX1-20, py(i))
for i,n in enumerate(LH):
    x,y=pin(i,"L"); d.ellipse((x-9,y-9,x+9,y+9),fill="#e0b84c",outline="#7a5a10",width=2)
    lab=n if not n.isdigit() else n
    d.text((x+20,y),lab,font=f(19,True),fill="#fff",anchor="lm")
for i,n in enumerate(RH):
    x,y=pin(i,"R"); d.ellipse((x-9,y-9,x+9,y+9),fill="#e0b84c",outline="#7a5a10",width=2)
    d.text((x-20,y),n,font=f(19,True),fill="#8fa3c2",anchor="rm")
idx=lambda n,k=0:[i for i,x in enumerate(LH) if x==n][k]
COL={"3V3":"#d62828","5V":"#ff6f00","G":"#222222"}
# components: (title, subtitle, y0, color, pins[(name,target or None,color)])
comps=[("Zosilňovač MAX98357A","I2S zvuk → reproduktor",150,"#6a1b9a",
   [("LRC","5","#2e7d32"),("BCLK","4","#1565c0"),("DIN","6","#ec407a"),("GAIN",None,None),("SD",None,None),("GND","G","G"),("Vin","5V","5V")]),
  ("Displej 1,3\" ST7789","240×240, SPI (bez CS)",600,"#0b3954",
   [("GND","G","G"),("VCC","3V3","3V3"),("SCL","18","#f9a825"),("SDA","17","#00897b"),("RES","16","#8d6e63"),("DC","15","#5e35b1"),("BLK","7","#039be5")]),
  ("Enkodér KY-040","otočný gombík s tlačidlom",1095,"#33691e",
   [("CLK","10","#455a64"),("DT","11","#7cb342"),("SW","12","#fb8c00"),("+","3V3","3V3"),("GND","G","G")])]
wires=[]
CX0,CX1=60,470
for title,sub,y0,c,pins in comps:
    h=100+len(pins)*44
    d.rounded_rectangle((CX0,y0,CX1,y0+h),16,fill=c,outline="#111",width=3)
    d.text((CX0+20,y0+16),title,font=f(25,True),fill="#fff")
    d.text((CX0+20,y0+52),sub,font=f(18),fill="#dde")
    for k,(n,t,col) in enumerate(pins):
        y=y0+100+k*44+10; x=CX1-20
        d.ellipse((x-9,y-9,x+9,y+9),fill="#e0b84c",outline="#7a5a10",width=2)
        d.text((x-22,y),n,font=f(20,True),fill="#fff",anchor="rm")
        if t is None:
            d.text((x+18,y),"nezapojené",font=f(16),fill="#999",anchor="lm"); continue
        col=COL.get(col,col)
        if t=="3V3": ti = idx("3V3",0) if title.startswith("Disp") else idx("3V3",1)
        else: ti=idx(t)
        wires.append(((x,y),ti,col,n,t))
# lane assignment: power outer lanes, signals inner; sort by target to reduce crossings
L0,L1=560,1290
sig=[w for w in wires if w[4] not in("3V3","5V","G")]
pw=[w for w in wires if w[4] in("3V3","5V","G")]
import random
order=list(wires)
def lanes_of(o): return {id(w):L0+30+k*(L1-L0-60)/(len(o)-1) for k,w in enumerate(o)}
def segs(w,lx):
    (x,y),ti,col,nm,t=w; px,pyy=pin(ti,"L")
    return [("h",y,x,lx),("v",lx,min(y,pyy),max(y,pyy)),("h",pyy,lx,px)],t
def cost(o):
    L=lanes_of(o); S=[segs(w,L[id(w)]) for w in o]; c=0
    for i in range(len(S)):
        for j in range(i+1,len(S)):
            same=S[i][1]==S[j][1]
            for a in S[i][0]:
                for b in S[j][0]:
                    if a[0]=="h" and b[0]=="v": a,b=a,b
                    elif a[0]=="v" and b[0]=="h": a,b=b,a
                    else:
                        if a[0]=="h" and not same and abs(a[1]-b[1])<14 and min(a[3],b[3])>max(a[2],b[2]): c+=50
                        continue
                    if b[2]<a[1]<b[3] and min(a[2],a[3])<b[1]<max(a[2],a[3]) and not same: c+=1
    return c
random.seed(1); best=cost(order)
for it in range(6000):
    i,j=random.sample(range(len(order)),2); order[i],order[j]=order[j],order[i]
    c=cost(order)
    if c<=best: best=c
    else: order[i],order[j]=order[j],order[i]
print("crossings",best)
L=lanes_of(order); lanes=L
# GND wires all go to the last G; offset their arrival y slightly? share pin -> end on same point; draw junction dots
for w in order:
    (x,y),ti,col,nm,t=w; lx=lanes[id(w)]; px,pyy=pin(ti,"L")
    pts=[(x+9,y),(lx,y),(lx,pyy),(px-9,pyy)]
    d.line(pts,fill="#ffffff",width=11,joint="curve")
    d.line(pts,fill=col,width=6,joint="curve")
    d.ellipse((lx-6,y-6,lx+6,y+6),fill=col) if False else None
    lab=("GPIO"+t) if t.isdigit() else ("GND" if t=="G" else t)
    tw=d.textlength(lab,font=f(15,True))
    bx=x+30; d.rounded_rectangle((bx,y-23,bx+tw+10,y-6),4,fill="#fff",outline=col)
    d.text((bx+5,y-15),lab,font=f(15,True),fill="#222",anchor="lm")
gx,gy=pin(idx('G'),'L')
# pin table
TX=1720; ty=150
d.text((TX,ty),"Tabuľka pinov",font=f(30,True),fill="#222"); ty+=55
rows=[("MAX98357A",None),("LRC","GPIO 5"),("BCLK","GPIO 4"),("DIN","GPIO 6"),("Vin","5V"),("GND","G"),("GAIN, SD","nezapájať"),
 ("Displej ST7789",None),("SCL","GPIO 18"),("SDA","GPIO 17"),("RES","GPIO 16"),("DC","GPIO 15"),("BLK","GPIO 7"),("VCC","3V3"),("GND","G"),
 ("Enkodér KY-040",None),("CLK","GPIO 10"),("DT","GPIO 11"),("SW","GPIO 12"),("+","3V3"),("GND","G")]
for a,b in rows:
    if b is None:
        d.rectangle((TX,ty,TX+620,ty+38),fill="#d8d2c2"); d.text((TX+12,ty+19),a,font=f(21,True),fill="#222",anchor="lm"); ty+=42
    else:
        d.text((TX+30,ty+17),a,font=f(20),fill="#333",anchor="lm"); d.text((TX+300,ty+17),"→  "+b,font=f(20,True),fill="#111",anchor="lm")
        d.line((TX,ty+36,TX+620,ty+36),fill="#e2ddd0"); ty+=38
ty+=20
notes=["• Všetky GND (G) spoj spolu.","• Reproduktor 4–8 Ω na + / − svorky MAX98357A.","• Napájanie cez 5Vin: na doske prepojka IN-OUT.","• Voľné piny: 8, 9, 13, 14 (napr. senzor AHT20)."]
for s in notes: d.text((TX,ty),s,font=f(19),fill="#444"); ty+=32
# legend
ly=H-55; lx=60
for nm,c in [("3V3","#d62828"),("5V","#ff6f00"),("GND","#222222"),("signály – každý vlastná farba",None)]:
    if c: d.line((lx,ly,lx+50,ly),fill=c,width=7); d.text((lx+60,ly),nm,font=f(20),fill="#333",anchor="lm"); lx+=170
    else: d.text((lx,ly),nm,font=f(20),fill="#333",anchor="lm")
im.save(sys.argv[1]); print("ok")
