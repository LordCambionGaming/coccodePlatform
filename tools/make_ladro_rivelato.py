# Ladro versione "rivelata" (orecchie a punta, coda folta): per piu' avanti nella storia.
# Cane sdraiato ricavato dalla sprite del villaggio, e sagoma del ladro.
from PIL import Image,ImageDraw
def outline(im,col):
    o=im.copy(); w,h=im.size
    for x in range(w):
        for y in range(h):
            if not im.getpixel((x,y))[3] and any(0<=a<w and 0<=b<h and im.getpixel((a,b))[3] for a,b in((x+1,y),(x-1,y),(x,y+1),(x,y-1))): o.putpixel((x,y),col)
    return o
B,D,R=(44,38,72,255),(30,26,52,255),(116,126,196,255)
L=Image.new('RGBA',(440,36))
for f in range(11):
    im=Image.new('RGBA',(40,36)); d=ImageDraw.Draw(im)
    steal=4<=f<7; dy=2 if steal else 0; step=(0,2,0,-2)[f%4]
    for x,s in((14,step),(23,-step)):
        d.line((x,29+dy,x+s,34),fill=D,width=2); d.line((x+s,34,x+s+2,34),fill=D)
    d.polygon([(13,27+dy),(7,25+dy),(2,19+dy+f%2),(4,26+dy),(9,30+dy),(14,30+dy)],fill=B)
    d.ellipse((11,23+dy,26,31+dy),fill=B)
    hy=(8 if steal else 0)+dy
    d.polygon([(22,25+dy),(25,19+hy),(30,21+hy),(26,28+dy)],fill=B)
    d.polygon([(24,18+hy),(29,17+hy),(32,20+hy),(37,22+hy),(31,24+hy),(25,23+hy)],fill=B)
    d.polygon([(24,19+hy),(24,12+hy),(28,18+hy)],fill=B); d.polygon([(28,18+hy),(31,13+hy),(31,19+hy)],fill=B)
    im=outline(im,R); d=ImageDraw.Draw(im)
    d.point((30,20+hy),fill=(255,214,90,255)); d.point((37,22+hy),fill=D)
    if f>=7: d.ellipse((10,15,21,25),fill=(128,94,66,255),outline=(62,40,30,255)); d.line((18,17,23,23),fill=(62,40,30,255))
    if steal:
        d.ellipse((5,29,13,35),fill=(128,94,66,255),outline=(62,40,30,255))
        x,y=[(36,31),(26,19),(13,24)][f-4]; d.ellipse((x-1,y-2,x+2,y+2),fill=(250,240,214,255))
    L.paste(im,(f*40,0))
L.save('assets/art/ladro_fase3.png')
