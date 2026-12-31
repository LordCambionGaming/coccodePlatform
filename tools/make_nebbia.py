# Banco di nebbia senza cuciture orizzontali (512x128, solo trasparenza).
import math,random
from PIL import Image
random.seed(8); W,H=512,128
def grid(cx,cy): return [[random.random() for _ in range(cx)] for _ in range(cy+1)]
def noise(g,x,y):
    cx,cy=len(g[0]),len(g)-1; fx,fy=x/W*cx,y/H*cy; i,j=int(fx),int(fy)
    u,v=fx-i,fy-j; u,v=u*u*(3-2*u),v*v*(3-2*v)
    a=g[j][i%cx]*(1-u)+g[j][(i+1)%cx]*u; b=g[j+1][i%cx]*(1-u)+g[j+1][(i+1)%cx]*u
    return a*(1-v)+b*v
gs=[(grid(3,6),.6),(grid(6,14),.3),(grid(12,28),.1)]  # filamenti orizzontali
im=Image.new('RGBA',(W,H))
for y in range(H):
    fade=math.sin(math.pi*y/(H-1))**1.5
    for x in range(W):
        n=sum(noise(g,x,y)*k for g,k in gs)
        im.putpixel((x,y),(214,224,246,int(255*fade*max(0,min(1,(n-.28)*2.2)))))
im.save('assets/art/nebbia.png')
