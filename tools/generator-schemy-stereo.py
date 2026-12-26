# Generátor obrázka docs/img/schema-stereo.png (voliteľná úprava na stereo, viď docs/stereo.md).
# Spustenie: python3 tools/generator-schemy-stereo.py docs/img/schema-stereo.png (treba Pillow + písmo DejaVu).
import sys
from PIL import Image, ImageDraw, ImageFont

FD = "/usr/share/fonts/truetype/dejavu/"
def f(s, b=False): return ImageFont.truetype(FD + ("DejaVuSans-Bold.ttf" if b else "DejaVuSans.ttf"), s)

W, H = 2000, 1240
im = Image.new("RGB", (W, H), "#f7f5ef"); d = ImageDraw.Draw(im)
d.text((40, 25), "Úprava na stereo – dva zosilňovače MAX98357A", font=f(42, True), fill="#222")
d.text((40, 82), "Displej a enkodér ostávajú zapojené ako doteraz, preto tu nie sú nakreslené.", font=f(23), fill="#555")

COL = {"5": "#2e7d32", "4": "#1565c0", "6": "#ec407a", "3V3": "#d62828", "5V": "#ff6f00", "G": "#222222"}

def pad(x, y): d.ellipse((x-9, y-9, x+9, y+9), fill="#e0b84c", outline="#7a5a10", width=2)
def wire(pts, c):
    d.line(pts, fill="#f7f5ef", width=13); d.line(pts, fill=c, width=6)
def dot(x, y, c): d.ellipse((x-9, y-9, x+9, y+9), fill=c)

# ESP32
EX0, EX1 = 60, 330
d.rounded_rectangle((EX0, 330, EX1, 930), 18, fill="#1c3d6e", outline="#0d2140", width=4)
d.text((EX0+95, 600), "ESP32-S3", font=f(28, True), fill="#fff", anchor="mm")
d.text((EX0+95, 638), "N16R8", font=f(22), fill="#cfd8e6", anchor="mm")
ESP = {"5": 400, "4": 490, "6": 580, "3V3": 670, "G": 760, "5V": 850}
BUS = {"5": 480, "4": 550, "6": 620, "3V3": 690, "G": 760, "5V": 830}

# moduly
MX0, MX1 = 1130, 1480
PINS = ["LRC", "BCLK", "DIN", "GAIN", "SD", "GND", "Vin"]
NET = {"LRC": "5", "BCLK": "4", "DIN": "6", "GND": "G", "Vin": "5V"}
MODS = [("ĽAVÝ kanál", 150), ("PRAVÝ kanál", 660)]
def my(y0, p): return y0 + 115 + PINS.index(p) * 46

# zbernice (zvislé) a prívody z ESP32
for n, x in BUS.items():
    ys = [my(y0, p) for _, y0 in MODS for p, t in NET.items() if t == n]
    if n == "3V3": ys = [my(660, "SD")]
    if n == "5V": ys.append(my(150, "SD"))
    ys.append(ESP[n])
    wire([(x, min(ys)), (x, max(ys))], COL[n])
for n, x in BUS.items():
    wire([(EX1-20, ESP[n]), (x, ESP[n])], COL[n])
for n, x in BUS.items(): dot(x, ESP[n], COL[n])

for i, (name, y0) in enumerate(MODS):
    for p, n in NET.items():
        y = my(y0, p); wire([(BUS[n], y), (MX0+20, y)], COL[n]); dot(BUS[n], y, COL[n])
    y = my(y0, "SD"); n = "5V" if i == 0 else "3V3"
    wire([(BUS[n], y), (MX0+20, y)], COL[n]); dot(BUS[n], y, COL[n])
    if i:
        d.rounded_rectangle((900, y-17, 1060, y+17), 8, fill="#e8d3a2", outline="#7a5a10", width=3)
        d.text((980, y), "270 kΩ", font=f(21, True), fill="#222", anchor="mm")
    # modul
    d.rounded_rectangle((MX0, y0, MX1, y0+440), 16, fill="#6a1b9a", outline="#111", width=3)
    d.text((MX0+20, y0+14), "MAX98357A", font=f(25, True), fill="#fff")
    d.text((MX0+20, y0+50), name, font=f(22, True), fill="#ffd54f")
    for p in PINS:
        y = my(y0, p); pad(MX0+20, y)
        d.text((MX0+42, y), p, font=f(20, True), fill="#fff", anchor="lm")
    d.text((MX0-14, my(y0, "GAIN")), "nezapojené", font=f(17), fill="#888", anchor="rm")
    # reproduktor
    a, b = y0+190, y0+260
    for y, s, c in ((a, "+", "#c62828"), (b, "−", "#37474f")):
        wire([(MX1-20, y), (1620, y)], c); pad(MX1-20, y)
        d.text((MX1-42, y), s, font=f(26, True), fill="#fff", anchor="rm")
    d.rectangle((1620, a-20, 1665, b+20), fill="#555", outline="#111", width=3)
    d.polygon([(1665, a-20), (1750, a-85), (1750, b+85), (1665, b+20)], fill="#8d8d8d", outline="#111")
    d.text((1685, b+110), name.split()[0].capitalize() + " reproduktor", font=f(21, True), fill="#222", anchor="mm")
    d.text((1685, b+138), "4–8 Ω", font=f(19), fill="#444", anchor="mm")

# popisy pinov ESP32
for n, y in ESP.items():
    pad(EX1-20, y); d.text((EX1-42, y), n, font=f(21, True), fill="#fff", anchor="rm")

for k, s in enumerate((
    "•  Ľavý modul: SD priamo na Vin (5 V).   Pravý modul: SD cez odpor 270 kΩ na 3V3 (na SD má byť asi 0,9–1,2 V).",
    "•  Bodka = spoj. Kde sa čiary križujú bez bodky, káble sa nespájajú.   Mínusy reproduktorov nespájaj spolu ani s GND.")):
    d.text((40, 1150+k*36), s, font=f(21), fill="#333")
im.save(sys.argv[1])
