import math,random
from PIL import Image
random.seed(11)
def lerp(a,b,t): return tuple(a[i]+(b[i]-a[i])*t for i in range(3))
stops=[(0,(7,10,30)),(.3,(17,26,62)),(.55,(38,54,100)),(1,(72,88,132))]
im=Image.new('RGB',(1280,720))
MX,MY,R=1085,108,34
for y in range(720):
    t=y/719
    for (a,ca),(b,cb) in zip(stops,stops[1:]):
        if a<=t<=b: base=lerp(ca,cb,(t-a)/(b-a)); break
    for x in range(1280):
        c=base
        d=math.hypot(x-MX,y-MY)
        if d<230: c=lerp(c,(150,170,215),.38*(1-d/230)**2.4)
        cover=max(0,min(1,R-d+.5))
        if cover:
            lit=max(0,min(1,math.hypot(x-(MX-17),y-(MY-9))-(R-3)+.5))
            m=lerp((36,46,82),(250,244,218),lit)
            for cx,cy,cr in((14,8,7),(20,-10,4),(4,20,5)):
                if math.hypot(x-MX-cx,y-MY-cy)<cr: m=lerp(m,(196,190,176),.4*lit)
            c=lerp(c,m,cover)
        n=random.random()-.5   # grana fine: niente bande
        im.putpixel((x,y),tuple(max(0,min(255,int(v+n+.5))) for v in c))
for _ in range(260):   # stelline fisse, deboli
    x,y=random.randrange(1280),int(random.random()**1.4*420)
    if math.hypot(x-MX,y-MY)>90: im.putpixel((x,y),tuple(int(v) for v in lerp(im.getpixel((x,y)),(225,232,255),random.uniform(.2,.6))))
im.save('assets/art/cielo_notte.png')
