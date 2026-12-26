# Generátor obrázka docs/img/schema-aht20.png (voliteľný senzor AHT20, viď docs/aht20.md).
# Spustenie: python3 tools/generator-schemy-aht20.py docs/img/schema-aht20.png (treba Pillow + písmo DejaVu).
import sys
from PIL import Image, ImageDraw, ImageFont

FD = "/usr/share/fonts/truetype/dejavu/"
def f(s, b=False): return ImageFont.truetype(FD + ("DejaVuSans-Bold.ttf" if b else "DejaVuSans.ttf"), s)

W, H = 1600, 860
im = Image.new("RGB", (W, H), "#f7f5ef"); d = ImageDraw.Draw(im)
d.text((40, 25), "Senzor teploty a vlhkosti AHT20", font=f(42, True), fill="#222")
d.text((40, 82), "Displej, enkodér a zosilňovač ostávajú zapojené ako doteraz, preto tu nie sú nakreslené.", font=f(23), fill="#555")

# (pin ESP32, pin senzora, farba)
WIRES = [("3V3", "VIN", "#d62828"), ("G", "GND", "#222222"), ("8", "SDA", "#1565c0"), ("9", "SCL", "#2e7d32")]
Y = [270, 370, 470, 570]
EX0, EX1, MX0, MX1 = 80, 440, 1080, 1480

def pad(x, y): d.ellipse((x-11, y-11, x+11, y+11), fill="#e0b84c", outline="#7a5a10", width=2)

d.rounded_rectangle((EX0, 180, EX1, 660), 18, fill="#1c3d6e", outline="#0d2140", width=4)
d.text((EX0+110, 400), "ESP32-S3", font=f(32, True), fill="#fff", anchor="mm")
d.text((EX0+110, 442), "N16R8", font=f(24), fill="#cfd8e6", anchor="mm")
d.rounded_rectangle((MX0, 180, MX1, 660), 18, fill="#00695c", outline="#111", width=4)
d.text((MX1-120, 380), "AHT20", font=f(34, True), fill="#fff", anchor="mm")
d.rectangle((MX1-160, 420, MX1-80, 500), fill="#e8e8e8", outline="#444", width=3)
d.ellipse((MX1-134, 446, MX1-106, 474), fill="#333")

for (e, s, c), y in zip(WIRES, Y):
    d.line([(EX1-24, y), (MX0+24, y)], fill=c, width=7)
    pad(EX1-24, y); pad(MX0+24, y)
    d.text((EX1-50, y), e, font=f(27, True), fill="#fff", anchor="rm")
    d.text((MX0+50, y), s, font=f(27, True), fill="#fff", anchor="lm")

for k, s in enumerate((
    "•  VIN patrí na 3V3, nie na 5V.   Pracuj pri odpojenom napájaní.",
    "•  Senzor daj mimo krabičky alebo k vetracím otvorom. ESP32 a zosilňovač ho inak ohrievajú.",)):
    d.text((40, 730+k*42), s, font=f(24), fill="#333")
im.save(sys.argv[1])
