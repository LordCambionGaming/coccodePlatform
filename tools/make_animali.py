# Cane sdraiato ricavato dalla sprite del villaggio, e sagoma del ladro.
from PIL import Image,ImageDraw
def outline(im,col):
    o=im.copy(); w,h=im.size
    for x in range(w):
        for y in range(h):
            if not im.getpixel((x,y))[3] and any(0<=a<w and 0<=b<h and im.getpixel((a,b))[3] for a,b in((x+1,y),(x-1,y),(x,y+1),(x,y-1))): o.putpixel((x,y),col)
    return o
dog=Image.open('assets/critters/crt_dog.png').convert('RGBA').crop((0,96,32,128))
line,mid,shade,light=(58,36,24,255),(191,149,96,255),(156,113,66,255),(220,184,134,255)
S=Image.new('RGBA',(64,32))
for f in range(2):
    im=Image.new('RGBA',(32,32)); d=ImageDraw.Draw(im)
    body=dog.crop((0,14,19,23)); head=dog.crop((19,14,32,23))
    im.alpha_composite(body,(0,19-f)); d.rectangle((10,26,19,27),fill=shade)
    d.rectangle((11,25,17,26),fill=mid); d.line((10,27,20,27),fill=line)
    d.rectangle((20,26,28,27),fill=light); d.line((20,27,29,27),fill=line); d.point((29,26),fill=line)
    im.alpha_composite(head,(19,18))
    for x in range(19,32):          # occhio chiuso
        for y in range(18,27):
            if im.getpixel((x,y))[:3]==(26,18,32): im.putpixel((x,y),(122,84,50,255))
    S.paste(im,(f*32,0))
S.save('assets/art/cane_dorme.png')
# ladro: animale snello, orecchie a punta, muso e coda; resta in ombra
B,D,R=(44,38,72,255),(30,26,52,255),(116,126,196,255)
L=Image.new('RGBA',(440,36))
for f in range(11):
    im=Image.new('RGBA',(40,36)); d=ImageDraw.Draw(im)
    steal=4<=f<7; dy=2 if steal else 0; step=(0,2,0,-2)[f%4]
    for x,s in((14,step),(23,-step)):
        d.line((x,29+dy,x+s,34),fill=D,width=2); d.line((x+s,34,x+s+2,34),fill=D)
    d.line([(13,28+dy),(8,29+dy),(5,27+dy+f%2),(5,24+dy+f%2)],fill=B,width=2)
    d.ellipse((11,23+dy,26,31+dy),fill=B)
    hy=(8 if steal else 0)+dy
    d.polygon([(22,25+dy),(25,19+hy),(30,21+hy),(26,28+dy)],fill=B)
    d.ellipse((23,16+hy,32,25+hy),fill=B); d.ellipse((29,20+hy,35,24+hy),fill=B)
    d.ellipse((23,14+hy,26,18+hy),fill=B); d.ellipse((29,14+hy,32,18+hy),fill=B)
    d.polygon([(25,23+dy),(16,21+dy),(9,25+dy),(8,30+dy),(12,29+dy),(17,31+dy),(25,28+dy)],fill=D)
    im=outline(im,R); d=ImageDraw.Draw(im)
    d.point((30,20+hy),fill=(255,214,90,255)); d.point((35,22+hy),fill=D)
    if f>=7: d.ellipse((10,15,21,25),fill=(128,94,66,255),outline=(62,40,30,255)); d.line((18,17,23,23),fill=(62,40,30,255))
    if steal:
        d.ellipse((5,29,13,35),fill=(128,94,66,255),outline=(62,40,30,255))
        x,y=[(36,31),(26,19),(13,24)][f-4]; d.ellipse((x-1,y-2,x+2,y+2),fill=(250,240,214,255))
    L.paste(im,(f*40,0))
# un po' piu' scuro: solo il colore, non la trasparenza
L=Image.merge('RGBA',[c.point(lambda v:int(v*.72)) for c in L.split()[:3]]+[L.split()[3]])
L.save('assets/art/ladro.png'); L.save('assets/art/ladro_fase2.png')
