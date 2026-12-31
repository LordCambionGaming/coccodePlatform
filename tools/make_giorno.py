# Grafica del villaggio di giorno: cielo dipinto col sole, due nuvole
# e il cancelletto della staccionata (5 fotogrammi, da chiuso ad aperto).
import math,random
from PIL import Image,ImageDraw
random.seed(3); A='assets/art/'
def lerp(a,b,t): return tuple(int(a[i]+(b[i]-a[i])*t+.5) for i in range(3))

# cielo: azzurro pieno in alto, pesca all'orizzonte, sole dove di notte c'e' la luna
sky=Image.new('RGB',(1280,720))
for y in range(720):
    base=lerp((104,184,240),(176,224,244),min(1,y/250)) if y<250 else lerp((176,224,244),(255,228,184),min(1,(y-250)/200))
    for x in range(1280):
        c=base; d=math.hypot(x-1085,y-108)
        if d<190: c=lerp(c,(255,244,190),.7*(1-d/190)**2)
        if d<52: c=(226,152,44)
        if d<48: c=(255,206,62)
        if d<36: c=(255,226,112)
        sky.putpixel((x,y),c)
sky.save(A+'cielo_giorno.png')

# nuvole: pixel art doppio, pancia in ombra e contorno azzurro
def cloud(name,w,h,puffs):
    m=Image.new('L',(w,h)); d=ImageDraw.Draw(m)
    for x,y,r in puffs: d.ellipse((x-r,y-r,x+r,y+r),fill=255)
    d.rectangle((0,h-4,w,h),fill=0)
    im=Image.new('RGBA',(w,h))
    for x in range(w):
        for y in range(h):
            if not m.getpixel((x,y)): continue
            edge=any(not(0<=a<w and 0<=b<h) or not m.getpixel((a,b)) for a,b in((x+1,y),(x-1,y),(x,y+1),(x,y-1)))
            im.putpixel((x,y),(112,160,206,255) if edge else (208,232,250,255) if y>h-12 else (255,253,246,255))
    im.save(A+name+'.png')
cloud('nuvola0',80,36,[(16,24,11),(32,18,15),(52,20,13),(66,26,9),(40,26,13)])
cloud('nuvola1',56,28,[(13,18,9),(27,13,11),(42,18,9),(28,20,9)])

# cancelletto: due ante incernierate ai pali, si aprono verso il villaggio.
# Stessi colori e altezze della staccionata (village_0).
W,H,LIFT=89,92,28          # LIFT: spazio sopra per le ante aperte
PICK,CAP,RAIL=(150,98,58,255),(112,70,38,255),(132,82,44,255)
OUT=(64,40,24,255)
def leaf(a):          # anta incernierata a sinistra, ruotata di a radianti
    im=Image.new('RGBA',(W,H)); d=ImageDraw.Draw(im); c=math.cos(a)
    def at(x,y): return (round(x*c), round(LIFT+y-LIFT*math.sin(a)*x/43))
    def quad(x0,y0,x1,y1,col): d.polygon([at(x0,y0),at(x1,y0),at(x1,y1),at(x0,y1)],fill=col,outline=OUT if a else None)
    for x in (2,17,34):
        quad(x,10,x+8,58,PICK); quad(x,8,x+8,15,CAP)
    for y in (24,44): quad(0,y,43,y+7,RAIL)
    d.line((at(4,49),at(38,29)),fill=CAP,width=4)
    return im
strip=Image.new('RGBA',(W*5,H))
for f in range(5):
    im=leaf(math.radians(62*f/4))
    im.alpha_composite(im.transpose(Image.FLIP_LEFT_RIGHT))
    if f==0: ImageDraw.Draw(im).rectangle((40,LIFT+32,48,LIFT+38),fill=(238,184,66,255)) # chiavistello
    strip.paste(im,(f*W,0))
strip.save(A+'cancelletto.png')
