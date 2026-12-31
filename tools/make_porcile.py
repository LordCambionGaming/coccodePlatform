# Tile e sprite del porcile (assets/art/porcile): pixel art 1x, in gioco x2.
# Stessa palette di make_art.py: contorno scuro, nessuna sfumatura.
import os, random
from PIL import Image, ImageDraw
random.seed(7)
A = 'assets/art/porcile/'; os.makedirs(A, exist_ok=True)
O = (24,18,14,255); W1, W2, W3 = (102,62,36), (146,96,52), (188,136,80)
G, GL, GD = (126,211,33), (184,240,70), (78,148,74)
D1, D2, D3 = (214,154,92), (176,112,72), (190,134,82)
M1, M2 = (126,86,52), (154,110,68); Y1, Y2 = (250,200,60), (214,160,44)
RED, WHITE, CREAM = (205,45,45), (255,255,255), (248,232,196)
PET, PET2, ORA, ORA2 = (0,105,110), (40,140,140), (240,140,40), (200,104,24)

def new(w, h, fill=(0,0,0,0)):
    im = Image.new('RGBA', (w, h), fill); return im, ImageDraw.Draw(im)
def outline(im):
    o = im.copy(); w, h = im.size
    for x in range(w):
        for y in range(h):
            if im.getpixel((x,y))[3] == 0 and any(0 <= a < w and 0 <= b < h and im.getpixel((a,b))[3]
                    for a, b in ((x-1,y),(x+1,y),(x,y-1),(x,y+1))):
                o.putpixel((x,y), O)
    return o
def save(name, im): im.save(A + name + '.png')
def speckle(d, w, y0, y1, c, n):
    for _ in range(n):
        x, y = random.randrange(1, w-2), random.randrange(y0, y1-1)
        d.rectangle((x, y, x+1, y), fill=c)

# Terreno: la superficie sta a riga 10 (a sinistra), 2 a destra in salita.
def grass(name, rise, drips):
    im, d = new(16, 32)
    for x in range(16):
        top = 10 - round(rise * (x + .5) / 16)
        low = top + drips[x]
        d.line((x, top, x, 31), fill=D1)
        d.line((x, low, x, low + 1), fill=O)
        d.line((x, top, x, low - 1), fill=G)
        d.line((x, top, x, top + 1), fill=GL)
        d.point((x, top - 1), fill=O)
    save(name, im)
grass('erba',  0, [8,8,9,11,12,12,11,9,8,8,8,9,10,10,9,8])
grass('erba2', 0, [8,9,10,10,9,8,8,8,9,11,13,13,12,10,9,8])
grass('erba_salita', 8, [8,8,9,11,12,11,9,8,8,8,9,10,10,9,8,8])
for name, base, dot in (('terra', D1, D3), ('terra_fonda', D2, M1), ('fango', M2, M1)):
    im, d = new(16, 16, base + (255,)); speckle(d, 16, 1, 16, dot, 7); save(name, im)
im, d = new(16, 16, D2 + (255,)); d.rectangle((0,0,15,1), fill=O); speckle(d, 16, 3, 16, M1, 6); save('strato', im)
im, d = new(16, 16, G + (255,)); speckle(d, 16, 1, 16, (112,194,30), 8); speckle(d, 16, 1, 16, GL, 3); save('prato', im)
im, d = new(16, 16, (74,46,28,255))
for y in (0, 8): d.line((0,y,15,y), fill=(52,32,24))
d.line((4,1,4,7), fill=(52,32,24)); d.line((12,9,12,15), fill=(52,32,24)); save('parete', im)

# Piattaforme, pali e staccionate.
im, d = new(16, 10); d.rectangle((0,0,15,9), fill=O); d.rectangle((0,1,15,7), fill=W3); d.line((0,6,15,6), fill=W2)
d.line((15,1,15,7), fill=W1); d.point((2,3), fill=W1); save('asse', im)
im, d = new(16, 17); d.rectangle((0,0,15,16), fill=O); d.rectangle((0,1,15,15), fill=Y1)
for y in (5, 11): d.line((0,y,15,y), fill=Y2)
d.line((5,1,5,15), fill=W2); speckle(d, 16, 2, 15, CREAM, 6); save('balla', im)
im, d = new(8, 16); d.rectangle((2,0,5,15), fill=W1); d.line((3,0,3,15), fill=W2); save('palo', outline(im))
im, d = new(10, 16); d.rectangle((2,2,7,14), fill=W3); d.line((3,1,6,1), fill=W3); d.line((6,2,6,14), fill=W2)
save('paletto', outline(im))
im, d = new(20, 20); d.ellipse((0,0,19,19), fill=Y1); d.ellipse((3,3,16,16), fill=CREAM); save('paletto_scelto', im)
im, d = new(16, 6); d.rectangle((0,0,15,5), fill=O); d.rectangle((0,1,15,4), fill=W3); d.line((0,4,15,4), fill=W2)
save('traversa', im)

# Oggetti.
im, d = new(48, 14); d.ellipse((1,1,46,12), fill=M1); d.ellipse((8,3,30,8), fill=M2); d.line((32,5,38,5), fill=CREAM)
d.point((14,5), fill=CREAM); save('pozzanghera', outline(im))
im, d = new(48, 18); d.rectangle((2,3,45,12), fill=W3); d.rectangle((5,4,42,7), fill=(150,205,235))
d.line((8,5,14,5), fill=WHITE); d.line((2,10,45,10), fill=W2); d.rectangle((6,13,9,16), fill=W1)
d.rectangle((38,13,41,16), fill=W1); save('abbeveratoio', outline(im))
im, d = new(64, 42)
for x in (3, 57): d.rectangle((x,2,x+3,41), fill=W1)
d.line((6,6,30,9), fill=CREAM); d.line((30,9,57,6), fill=CREAM)
d.polygon([(12,9),(25,10),(23,29),(11,28)], fill=PET); d.line((13,13,23,14), fill=PET2)
for x in (38, 49): d.rectangle((x,6,x+2,13), fill=RED)
save('stendino', outline(im))
im, d = new(40, 14)
for i in range(4):
    x = 2 + i*9
    d.polygon([(x,11),(x+6,6),(x+8,9)], fill=ORA); d.line((x+7,7,x+9,3), fill=GD, width=2)
save('carote', outline(im))
im, d = new(22, 14); d.polygon([(1,1),(11,6),(1,12)], fill=RED); d.polygon([(20,1),(10,6),(20,12)], fill=RED)
d.rectangle((9,4,12,9), fill=(150,30,30)); save('fiocco', outline(im))
im, d = new(30, 16); d.ellipse((1,8,28,14), fill=Y1); d.rounded_rectangle((8,1,21,11), 4, fill=Y1)
d.rectangle((8,7,21,9), fill=RED); save('cappello', outline(im))
im, d = new(26, 16)
for x, y, s in ((2,2,4),(10,8,5),(19,3,3),(17,11,3),(6,11,2)): d.ellipse((x,y,x+s,y+s), fill=M1)
save('macchie', im)
im, d = new(24, 7); d.ellipse((0,0,23,6), fill=(30,60,20,80)); save('ombra', im)

# Riquadri a nove tasselli (angoli 8x8).
for name, edge, fill in (('pannello', (74,42,18), CREAM), ('bottone', O[:3], PET),
                         ('bottone_arancio', O[:3], ORA), ('etichetta', O[:3], (40,32,30))):
    im, d = new(24, 24); d.rounded_rectangle((0,0,23,23), 6, fill=fill, outline=edge, width=2); save(name, im)
