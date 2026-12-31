# Rigenera la grafica cartoon: albero e pollaio dell'hub, ciuffo d'erba
# e le sorprese nel terreno. Forme piene, contorno scuro, pochi dettagli.
from PIL import Image, ImageDraw
A = 'assets/art/'
O = (52, 32, 24, 255)

def save(name, w, h, paint, spesso=False):
    im = Image.new('RGBA', (w, h))
    paint(ImageDraw.Draw(im))
    out = im.copy()
    for x in range(w):
        for y in range(h):
            if im.getpixel((x, y))[3]:
                continue
            for a, b in ((x-1, y), (x+1, y), (x, y-1), (x, y+1)):
                if 0 <= a < w and 0 <= b < h and im.getpixel((a, b))[3]:
                    out.putpixel((x, y), O)
                    break
    if spesso:  # secondo giro di nero, stile cartone animato
        base = out.copy()
        for x in range(w):
            for y in range(h):
                if not base.getpixel((x, y))[3] and any(
                        0 <= a < w and 0 <= b < h and base.getpixel((a, b))[3]
                        for a, b in ((x-1, y), (x+1, y), (x, y-1), (x, y+1))):
                    out.putpixel((x, y), (20, 14, 12, 255))
    out.save(A + name + '.png')

def tree(d):
    d.polygon([(42, 66), (54, 66), (57, 108), (63, 110), (33, 110), (39, 108)], fill=(146, 96, 52))
    blobs = [(6, 34, 50, 76), (46, 34, 90, 76), (20, 8, 76, 62), (28, 40, 68, 80)]
    for b in blobs:
        d.ellipse(b, fill=(78, 158, 74))
    for b in ((26, 14, 58, 36), (12, 40, 34, 56), (60, 40, 80, 54)):
        d.ellipse(b, fill=(116, 190, 86))
    for x, y in ((26, 56), (62, 26), (72, 60), (44, 68)):
        d.ellipse((x, y, x+7, y+7), fill=(216, 66, 52))
        d.point((x+2, y+2), fill=(255, 190, 170))

def coop(d):
    for x in (26, 130):
        d.rectangle((x, 88, x+6, 108), fill=(102, 62, 36))
    d.rectangle((18, 44, 142, 92), fill=(214, 92, 66))
    for x in range(34, 142, 16):
        d.line((x, 46, x, 90), fill=(176, 68, 50), width=2)
    for x in (18, 137):
        d.rectangle((x, 44, x+5, 92), fill=(246, 232, 200))
    d.polygon([(6, 48), (80, 6), (154, 48), (154, 56), (6, 56)], fill=(122, 76, 58))
    d.line((8, 50, 80, 9, 152, 50), fill=(170, 112, 80), width=4)
    d.ellipse((68, 25, 92, 49), fill=(246, 232, 200))
    d.ellipse((72, 29, 88, 45), fill=(62, 38, 30))
    d.ellipse((60, 60, 100, 94), fill=(246, 232, 200))
    d.rectangle((60, 77, 100, 92), fill=(246, 232, 200))
    d.ellipse((65, 65, 95, 91), fill=(62, 38, 30))
    d.rectangle((65, 78, 95, 92), fill=(62, 38, 30))
    d.polygon([(68, 92), (92, 92), (104, 109), (80, 109)], fill=(188, 136, 80))
    for i in range(4):
        d.line((71+i*3, 95+i*4, 95+i*3, 95+i*4), fill=(102, 62, 36))
    for x in (28, 112):
        d.rectangle((x, 62, x+20, 78), fill=(246, 232, 200))
        d.rectangle((x+3, 65, x+17, 75), fill=(255, 214, 110))
        d.ellipse((x+4, 68, x+11, 78), fill=(255, 250, 235))
    d.ellipse((112, 96, 146, 112), fill=(232, 190, 80))

save('hub_albero', 96, 112, tree)
save('hub_pollaio', 160, 112, coop)
save('ciuffo', 14, 9, lambda d: d.polygon([(1, 8), (2, 3), (5, 6), (7, 1), (9, 6), (12, 3), (12, 8)], fill=(92, 164, 66)))
save('sasso', 16, 11, lambda d: (d.ellipse((1, 2, 14, 9), fill=(168, 160, 164)), d.ellipse((3, 3, 8, 5), fill=(206, 200, 198))), True)

def bone(d):
    d.rectangle((4, 4, 15, 6), fill=(242, 232, 206))
    for x, y in ((1, 1), (1, 5), (14, 1), (14, 5)):
        d.ellipse((x, y, x+4, y+4), fill=(242, 232, 206))
save('osso', 20, 11, bone, True)

def chest(d):
    d.ellipse((1, 1, 18, 11), fill=(170, 108, 56))
    d.rectangle((1, 6, 18, 14), fill=(146, 90, 48))
    d.rectangle((1, 6, 18, 7), fill=(255, 206, 70))
    d.rectangle((8, 5, 11, 10), fill=(255, 206, 70))
    for x in (4, 14):
        d.ellipse((x, 2, x+3, 5), fill=(255, 224, 100))
save('tesoro', 20, 16, chest, True)

def bomb(d):
    d.polygon([(4, 6), (1, 2), (1, 13), (4, 10)], fill=(90, 96, 76))
    d.ellipse((3, 3, 21, 13), fill=(104, 116, 88))
    d.rectangle((9, 3, 11, 13), fill=(226, 184, 60))
    d.ellipse((14, 5, 18, 7), fill=(160, 172, 140))
    d.rectangle((21, 7, 22, 9), fill=(70, 70, 70))
save('bomba', 24, 17, bomb, True)

def skull(d):
    d.ellipse((2, 2, 17, 14), fill=(250, 244, 220))
    d.rectangle((6, 12, 13, 17), fill=(250, 244, 220))
    for x in (5, 11):
        d.ellipse((x, 7, x+3, 11), fill=(20, 14, 12))
    d.line((8, 15, 8, 17), fill=(20, 14, 12))
    d.line((11, 15, 11, 17), fill=(20, 14, 12))
save('teschio', 20, 20, skull, True)

# Il ladro: sagoma anonima incappucciata con un sacco.
# 12 fotogrammi 48x40: 0-3 passo furtivo, 4-7 infila le uova, 8-11 corsa.
def ladro():
    W, H = 40, 36
    strip = Image.new('RGBA', (W*11, H))
    body, edge, sack, fold = (14, 12, 24, 255), (52, 46, 78, 255), (84, 66, 62, 255), (58, 44, 44, 255)
    for f in range(11):
        im = Image.new('RGBA', (W, H)); d = ImageDraw.Draw(im)
        run = f >= 7
        step = (0, 2, 0, -2)[(f if f < 4 else f - 7) % 4] if f < 4 or run else 0
        bob = abs(step) // 2 * (2 if run else 1)
        lean = 4 if run else (0, 3, 5)[f - 4] if 4 <= f <= 6 else 0
        if run:  # sacco pieno sulle spalle
            d.ellipse((3, 8-bob, 19, 25-bob), fill=sack)
            d.line((8, 13-bob, 13, 21-bob), fill=fold, width=2)
        d.ellipse((13+step, 30, 19+step, 34), fill=body)
        d.ellipse((24-step, 30, 30-step, 34), fill=body)
        d.polygon([(12, 31-bob), (16+lean, 15-bob), (28+lean, 15-bob), (31, 31-bob)], fill=body)
        d.ellipse((15+lean, 5-bob+lean, 31+lean, 21-bob+lean), fill=body)
        d.arc((16+lean, 6-bob+lean, 30+lean, 20-bob+lean), 200, 330, fill=edge)
        if 4 <= f <= 6:  # sacco a terra e braccio che ci mette l'uovo
            d.ellipse((2, 22, 17, 34), fill=sack)
            d.line((5, 23, 14, 23), fill=fold, width=2)
            hand = [(36, 27), (27, 18), (13, 21)][f - 4]
            d.line((24+lean, 21, hand[0], hand[1]), fill=body, width=4)
            d.ellipse((hand[0]-3, hand[1]-4, hand[0]+2, hand[1]+2), fill=(255, 248, 228, 255))
        strip.paste(im, (f*W, 0))
    strip.save(A + 'ladro.png')
ladro()
