# Rigenera assets/art: stessa palette, contorno scuro, nessuna sfumatura.
import os,random
from PIL import Image,ImageDraw
random.seed(5); A='assets/art/'; os.makedirs(A,exist_ok=True)
O=(52,32,24,255); W1,W2,W3=(102,62,36),(146,96,52),(188,136,80)
S1,S2,S3=(104,98,108),(146,138,142),(186,178,172); R1,R2,R3=(132,52,40),(176,76,52),(208,104,68)
C1,C2=(206,174,128),(240,220,178); Y=(255,214,110); G1,G2,G3=(52,112,62),(78,148,74),(120,180,88)
def save(name,w,h,paint,line=True):
    im=Image.new('RGBA',(w+2,h+2)); d=ImageDraw.Draw(im)
    class P:
        def r(s,x0,y0,x1,y1,c): d.rectangle((x0+1,y0+1,x1+1,y1+1),fill=c)
        def p(s,pts,c): d.polygon([(x+1,y+1) for x,y in pts],fill=c)
        def e(s,x0,y0,x1,y1,c): d.ellipse((x0+1,y0+1,x1+1,y1+1),fill=c)
        def l(s,x0,y0,x1,y1,c,t=1): d.line((x0+1,y0+1,x1+1,y1+1),fill=c,width=t)
    paint(P()); im=im.crop((1,1,w+1,h+1))
    if line:
        o=im.copy()
        for x in range(w):
            for y in range(h):
                if im.getpixel((x,y))[3] and (x in(0,w-1) or y==0 or any(not im.getpixel(q)[3] for q in((x-1,y),(x+1,y),(x,y-1)))): o.putpixel((x,y),O)
        im=o
    im.save(A+name+'.png')
def bricks(q,x0,y0,x1,y1,base,dark,bw=12,bh=6):
    q.r(x0,y0,x1,y1,base)
    for j,y in enumerate(range(y0,y1+1,bh)):
        q.l(x0,y,x1,y,dark)
        for x in range(x0+(j%2)*bw//2,x1,bw): q.l(x,y,x,min(y+bh,y1),dark)
def window(q,x,y,s=14):
    q.r(x,y,x+s,y+s,W1); q.r(x+2,y+2,x+s-2,y+s-2,Y); q.l(x+s//2,y+2,x+s//2,y+s-2,W1); q.l(x+2,y+s//2,x+s-2,y+s//2,W1); q.r(x+3,y+3,x+4,y+4,(255,246,200)); q.r(x-1,y+s+1,x+s+1,y+s+2,W3)
def roof(q,pts,x0,x1,y1):
    q.p(pts,R2)
def shingles(name):
    im=Image.open(A+name+'.png')
    for y in range(im.height):
        for x in range(im.width):
            if im.getpixel((x,y))[:3]==R2 and (y%5==0 or (x+(y//5)%2*4)%8==0): im.putpixel((x,y),R1+(255,))
    im.save(A+name+'.png')
# casa 4x2 m: il tetto segue esattamente la collisione
def casa(q):
    bricks(q,16,30,111,63,C2,C1,32,11); bricks(q,16,54,111,63,S2,S1,10,5)
    for x in(16,44,82,108): q.r(x,32,x+3,53,W1)
    window(q,24,36); window(q,90,36)
    q.r(62,38,82,63,S2); q.r(64,40,80,63,W2)
    for x in(68,72,76): q.l(x,41,x,63,W1)
    q.r(76,51,77,52,Y)
    q.p([(0,32),(32,16),(64,0),(96,16),(127,32),(127,36),(0,36)],R2); q.l(0,35,127,35,W1,2)
save('casa',128,64,casa); shingles('casa')
def mulino(q):
    bricks(q,8,36,71,95,S2,S1,14,7); q.r(8,36,71,39,W1)
    q.p([(0,38),(40,4),(79,38)],R2); q.l(2,37,40,5,R3,2); q.r(56,8,64,22,S1); window(q,33,20,12)
    window(q,14,50,12); window(q,54,50,12)
    q.r(28,64,51,95,S3); q.r(30,66,49,95,W2); q.l(40,66,40,95,W1); q.r(29,70,50,71,S1); q.r(29,88,50,89,S1)
save('mulino',80,96,mulino); shingles('mulino')
def lampione(q):
    q.r(5,14,8,47,W1); q.r(3,44,10,47,S1); q.r(2,4,11,14,(70,62,70)); q.r(4,6,9,12,Y); q.p([(0,5),(7,0),(13,5)],R2)
save('lampione',14,48,lampione)
def pozzo(q):
    for x in(4,25): q.r(x,8,x+3,28,W1)
    q.p([(0,11),(16,0),(31,11)],R2); q.l(8,13,24,13,W2,2); q.l(16,13,16,19,C1); q.r(13,19,19,23,W3); bricks(q,2,24,29,35,S2,S1,8,6); q.r(1,22,30,24,S3)
save('pozzo',32,36,pozzo)
def cassa(q):
    q.r(0,0,15,15,W2); q.r(2,2,13,13,W3); q.l(3,12,12,3,W1,2); q.r(0,0,15,1,W1); q.r(0,14,15,15,W1)
save('cassa',16,16,cassa)
def barile(q):
    q.e(1,0,12,5,W3); q.r(0,3,13,15,W2); q.e(1,12,12,17,W2)
    for x in(4,9): q.l(x,3,x,16,W1)
    q.r(0,4,13,5,S1); q.r(0,12,13,13,S1)
save('barile',14,18,barile)
def fieno(q):
    q.e(0,0,23,30,(222,176,70))
    for _ in range(45):
        x,y=random.randrange(3,19),random.randrange(3,15); q.l(x,y,x+3,y+random.choice((-1,1)),random.choice([(176,126,48),(250,214,112)]))
save('fieno',24,16,fieno)
def cartello(q):
    q.r(7,8,10,19,W1); q.r(0,1,17,11,W2); q.l(1,2,16,2,W3)
    for y in(5,8): q.l(3,y,14,y,O)
save('cartello',18,20,cartello)
def fiori(q):
    for x,h,c in((2,3,(236,100,128)),(7,1,(250,214,80)),(12,4,(180,130,224))):
        q.l(x+1,h+2,x+1,9,G1); q.r(x,h,x+2,h+2,c); q.r(x+1,h+1,x+1,h+1,(255,250,230))
save('fiori',16,10,fiori,False)
def cespuglio(q):
    q.e(0,4,13,19,G1); q.e(6,0,19,17,G2); q.e(12,5,23,19,G1); q.e(9,2,15,8,G3)
save('cespuglio',24,14,cespuglio)
def bandiera(q):
    q.r(2,0,3,27,W1); q.p([(4,1),(15,5),(4,10)],(22,128,124))
save('bandiera',16,28,bandiera)
def ruota(q):
    import math
    for i in range(8):
        a=i*math.pi/4; c,s=math.cos(a),math.sin(a)
        q.l(30,30,30+25*c,30+25*s,W2,4)
        q.p([(30+22*c-5*s,30+22*s+5*c),(30+29*c-5*s,30+29*s+5*c),(30+29*c+2*s,30+29*s-2*c),(30+22*c+2*s,30+22*s-2*c)],W3)
    for r,c in((24,W1),(23,W2)):
        for k in range(120): a=k*math.pi/60; q.r(int(30+r*math.cos(a)),int(30+r*math.sin(a)),int(31+r*math.cos(a)),int(31+r*math.sin(a)),c)
    q.e(24,24,36,36,S2); q.e(28,28,32,32,S1)
save('ruota',61,61,ruota)
def cancello(q):
    for x in(0,5,10):
        q.p([(x,39),(x,5),(x+2,1),(x+4,5),(x+4,39)],W2); q.l(x+1,6,x+1,38,W3)
    for y in(10,31): q.r(0,y,14,y+2,S1)
save('cancello',15,40,cancello)
def lucchetto(q):
    q.e(2,0,9,9,S3); q.e(4,2,7,8,(0,0,0,0)); q.r(1,5,10,13,(236,184,66)); q.r(5,8,6,11,O)
save('lucchetto',12,14,lucchetto)
def fiammifero(q): q.r(0,1,11,2,(214,162,92)); q.r(11,0,14,3,(200,56,42))
save('fiammifero',16,5,fiammifero)
# ---- interno: tile 16x16 da ripetere (scala 3x)
def muro(q):
    q.r(0,0,15,15,C2); q.l(2,3,6,3,(228,204,160)); q.l(10,11,13,11,(228,204,160))
save('muro',16,16,muro,False)
def boiserie(q):
    q.r(0,0,15,15,W2); q.l(0,0,0,15,W1); q.l(1,0,1,15,W3); q.l(8,3,8,6,(132,86,46))
save('boiserie',16,16,boiserie,False)
def pavimento(q):
    q.r(0,0,15,15,(128,82,46))
    for y,x in((0,4),(5,12),(10,7)): q.l(0,y,15,y,W1); q.l(x,y,x,y+5,W1); q.l(0,y+1,15,y+1,(150,100,58))
save('pavimento',16,16,pavimento,False)
def trave(q): q.r(0,0,15,9,W1); q.r(0,1,15,3,W2); q.l(5,6,10,6,O)
save('trave',16,10,trave,False)
def porta(q):
    q.r(0,0,27,43,W1); q.r(3,3,24,43,W2)
    for x in(8,13,19): q.l(x,3,x,43,W1)
    for y in(9,34): q.r(3,y,24,y+2,S1)
    q.r(20,23,22,25,Y)
save('porta',28,44,porta)
def finestra(q):
    q.r(0,0,27,23,W1); q.r(2,2,25,21,(150,196,226)); q.p([(2,21),(10,13),(17,18),(25,12),(25,21)],G2)
    q.l(13,2,13,21,W1,2); q.l(2,11,25,11,W1,2); q.r(0,22,27,25,W3)
    q.p([(2,2),(7,2),(2,17)],R2); q.p([(25,2),(20,2),(25,17)],R2)
save('finestra',28,26,finestra)
def tavolo(q):
    for x in(5,50): q.r(x,5,x+4,21,W1); q.l(x+1,5,x+1,21,W2)
    q.r(0,0,59,5,W2); q.l(1,1,58,1,W3); q.r(8,10,51,11,W1)
save('tavolo',60,22,tavolo)
def mensola(q):
    q.r(0,10,39,12,W2); q.l(4,13,9,17,W1,2); q.l(35,13,30,17,W1,2)
    for x,c in((3,(22,128,124)),(13,R2),(23,C1)): q.r(x,3,x+7,9,c); q.r(x+1,1,x+6,3,W3)
    q.e(33,5,38,10,S3)
save('mensola',40,18,mensola)
def quadro(q): q.r(0,0,17,21,W3); q.r(2,2,15,19,(150,196,226)); q.p([(2,19),(8,10),(15,19)],G1); q.e(10,4,13,7,Y)
save('quadro',18,22,quadro)
def camino(q):
    bricks(q,10,0,33,22,S2,S1,10,5); bricks(q,2,22,41,55,S2,S1,10,5)
    q.r(0,19,43,23,W2); q.l(1,20,42,20,W3); q.e(10,28,33,50,(40,24,24)); q.r(10,39,33,55,(40,24,24))
save('camino',44,56,camino)
def fuoco(f):
    def paint(q):
        t=(0,1,2,1,0,-1)[f]
        q.p([(2,17),(1,11),(4,7),(5,10),(8+t//2,1+abs(t)),(11,9),(12,7-t//2),(14,12),(13,17)],(224,88,34))
        q.p([(4,17),(4,12),(6,10),(8+t//2,6+abs(t)//2),(10,11),(11,13),(11,17)],(250,150,42))
        q.p([(6,17),(6,14),(8,11+(f%2)),(9,14),(9,17)],(255,220,96))
        q.l(1,19,14,17,W1,3); q.l(2,17,15,19,W2,2)
    save('fuoco%d'%f,16,21,paint,False)
for f in range(6): fuoco(f)
def tappeto(q):
    q.e(0,0,71,11,(22,108,110)); q.e(6,2,65,9,(38,140,134)); q.e(18,4,53,7,C2)
save('tappeto',72,12,tappeto,False)
def lampada(q): q.p([(0,10),(5,0),(10,0),(15,10)],(22,128,124)); q.r(5,11,10,13,Y)
save('lampada',16,14,lampada)
def foglio(q):
    q.r(0,0,21,9,(248,234,198))
    for x in(3,5,7,9): q.l(x,2,x,6,O)
    q.e(13,2,17,7,C1)
save('foglio',22,10,foglio)
