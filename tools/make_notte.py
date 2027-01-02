from PIL import Image,ImageDraw
# cane sdraiato, 2 fotogrammi (respiro), colori del cane del villaggio
O,B,D,L=(74,44,30,255),(218,180,128,255),(170,126,86,255),(242,218,172,255)
S=Image.new('RGBA',(60,20))
for f in range(2):
    im=Image.new('RGBA',(30,20)); d=ImageDraw.Draw(im)
    d.line((2,14,7,17),fill=D,width=2)
    d.ellipse((4,7-f,21,18),fill=B); d.ellipse((5,9-f,13,18),fill=D); d.ellipse((7,10-f,12,16),fill=B)
    d.ellipse((17,9,27,18),fill=B); d.rectangle((24,14,29,18),fill=L)
    d.polygon([(19,9),(22,10),(20,15),(17,13)],fill=D)
    d.rectangle((16,17,27,18),fill=L); d.line((23,13,25,13),fill=O); d.rectangle((28,14,29,15),fill=O)
    o=im.copy()
    for x in range(30):
        for y in range(20):
            if not im.getpixel((x,y))[3] and any(0<=a<30 and 0<=b<20 and im.getpixel((a,b))[3] for a,b in((x+1,y),(x-1,y),(x,y+1),(x,y-1))): o.putpixel((x,y),O)
    S.paste(o,(f*30,0))
S.save('assets/art/cane_dorme.png')
