from PIL import Image, ImageDraw, ImageFont
import math
W,H=1600,1250
img=Image.new('RGB',(W,H),(250,240,220)); d=ImageDraw.Draw(img)
def F(s,b=False):
    try: return ImageFont.truetype('DejaVuSans-Bold.ttf' if b else 'DejaVuSans.ttf',s)
    except: return ImageFont.load_default()
CREAM=(255,243,214);BROWN=(122,72,32);DB=(74,42,18);PET=(0,105,110);BRASS=(190,145,60);GREY=(150,150,155);GREEN=(62,120,58);RED=(205,45,45);BLUE=(70,160,220)
d.rectangle([0,0,W,72],fill=DB); d.text((28,16),'Coccode - un solo grande enigma per livello: Il mulino fermo',font=F(32,True),fill=(255,240,210))
def gear(cx,cy,r,a=0.4):
    for i in range(10):
        t=a+i*0.6283; d.ellipse([cx+math.cos(t)*r-r*.22,cy+math.sin(t)*r-r*.22,cx+math.cos(t)*r+r*.22,cy+math.sin(t)*r+r*.22],fill=BRASS)
    d.ellipse([cx-r*.92,cy-r*.92,cx+r*.92,cy+r*.92],fill=BRASS)
    d.ellipse([cx-r*.62,cy-r*.62,cx+r*.62,cy+r*.62],fill=CREAM)
    for i in range(4):
        t=a+i*1.5708; d.line([cx,cy,cx+math.cos(t)*r*.6,cy+math.sin(t)*r*.6],fill=DB,width=5)
    d.ellipse([cx-r*.2,cy-r*.2,cx+r*.2,cy+r*.2],fill=DB)
def sack(cx,cy,kg):
    d.ellipse([cx-38,cy-22,cx+38,cy+46],fill=(196,154,104))
    d.polygon([(cx-14,cy-16),(cx+14,cy-16),(cx,cy-34)],fill=(196,154,104))
    d.rectangle([cx-16,cy-18,cx+16,cy-11],fill=DB)
    d.text((cx,cy+8),f'{kg} KG',font=F(18,True),fill=DB,anchor='mm')
def panel(x,y,phase,title):
    d.rounded_rectangle([x,y,x+500,y+430],radius=18,fill=CREAM,outline=DB,width=4)
    d.rectangle([x,y,x+500,y+64],fill=BROWN)
    d.text((x+250,y+12),'GRANDE ENIGMA',font=F(16,True),fill=(250,200,60),anchor='ma')
    d.text((x+250,y+32),'IL MULINO FERMO',font=F(24,True),fill=(255,255,255),anchor='ma')
    names=['1 INGRANAGGI','2 CONTRAPPESO','3 ACQUA']
    for i,n in enumerate(names):
        c=GREEN if i<phase else (PET if i==phase else GREY)
        d.rounded_rectangle([x+18+i*160,y+76,x+168+i*160,y+106],radius=8,fill=c)
        d.text((x+93+i*160,y+91),n,font=F(13,True),fill=(255,255,255),anchor='mm')
    d.text((x+250,y+122),title,font=F(16,True),fill=DB,anchor='ma')
    for i,lab in enumerate(['SUGGERIMENTO','RESET FASE','CHIUDI']):
        bx=x+22+i*158
        d.rounded_rectangle([bx,y+376,bx+146,y+416],radius=10,fill=PET if i==2 else CREAM,outline=DB,width=3)
        d.text((bx+73,y+396),lab,font=F(14,True),fill=(255,255,255) if i==2 else DB,anchor='mm')
# phase 1
panel(28,96,0,'Rimetti gli ingranaggi: devono ingranare')
pins=[(150,300),(232,300),(342,300)]
for px,py in pins: d.ellipse([px-10,py-10,px+10,py+10],fill=DB)
gear(150,300,34); gear(232,300,48,0.9); gear(342,300,62,0.2)
d.line([150,404,232,404],fill=GREY,width=3); d.line([232,404,342,404],fill=GREY,width=3)
d.text((191,412),'82',font=F(16,True),fill=DB,anchor='ma'); d.text((287,412),'110',font=F(16,True),fill=DB,anchor='ma')
d.text((452,430),'INGRANA',font=F(16,True),fill=GREEN,anchor='mm')
# phase 2
panel(550,96,1,'Cassa 6 kg, il piatto regge solo due sacchi')
d.line([650,250,950,250],fill=DB,width=8); d.polygon([(800,250),(765,340),(835,340)],fill=DB)
d.ellipse([565,318,735,344],fill=BRASS); d.ellipse([855,318,1045,344],fill=BRASS)
d.rectangle([592,256,708,318],fill=BROWN,outline=DB,width=3); d.text((650,287),'CASSA 6 KG',font=F(17,True),fill=CREAM,anchor='mm')
sack(900,282,1); sack(1000,282,5)
d.text((800,356),'EQUILIBRIO: 1 + 5 = 6',font=F(19,True),fill=GREEN,anchor='ma')
for i,kg in enumerate([2,3]): sack(700+i*180,430,kg)
# phase 3 pipes solved path
panel(1072,96,2,"Ruota i tubi: acqua dal mulino alla serra")
gx,gy,cell=1176,222,60
masks=[6,10,12,12, 9,5,3,10, 3,12,10,9]
wet=[1,1,1,0,1,0,1,1,0,0,0,0]
d.text((gx-8,gy+cell+30),'ACQUA',font=F(15,True),fill=PET,anchor='ra')
d.text((gx+cell*4+8,gy+cell+30),'SERRA',font=F(15,True),fill=GREEN,anchor='la')
for idx,m in enumerate(masks):
    cx=gx+(idx%4)*cell+cell//2; cy=gy+(idx//4)*cell+cell//2
    d.rounded_rectangle([gx+(idx%4)*cell+3,gy+(idx//4)*cell+3,gx+(idx%4+1)*cell-3,gy+(idx//4+1)*cell-3],radius=10,fill=(205,235,248) if wet[idx] else (238,226,198),outline=BROWN,width=3)
    c=BLUE if wet[idx] else GREY
    if m&1: d.line([cx,cy,cx,gy+(idx//4)*cell+3],fill=c,width=16)
    if m&2: d.line([cx,cy,gx+(idx%4+1)*cell-3,cy],fill=c,width=16)
    if m&4: d.line([cx,cy,cx,gy+(idx//4+1)*cell-3],fill=c,width=16)
    if m&8: d.line([cx,cy,gx+(idx%4)*cell+3,cy],fill=c,width=16)
    d.ellipse([cx-12,cy-12,cx+12,cy+12],fill=c)
# world strip from level preview
lvl=Image.open('/home/hatch/workspace/your_files/platform2d/prototipi/livello-clean-anteprima.png').convert('RGB')
crop=lvl.crop((32,282,32+64*24,282+18*24)).resize((1544,434))
img.paste(crop,(28,560)); d.rectangle([28,560,1572,994],outline=DB,width=3)
# mill + gate overlay on world strip (x meters -> px: 28 + x/32*1544, ground y approx)
def WX(m): return 28+m/32*1544
gy2=560+434-150
mx=WX(26.75)
d.rectangle([mx-42,gy2-120,mx-30,gy2],fill=DB); d.rectangle([mx+30,gy2-120,mx+42,gy2],fill=DB)
d.rectangle([mx-52,gy2-132,mx+52,gy2-118],fill=BROWN)
d.ellipse([mx-38,gy2-112,mx+38,gy2-36],outline=BROWN,width=7)
for i in range(6):
    a=i*1.047; d.line([mx,gy2-74,mx+math.cos(a)*38,gy2-74+math.sin(a)*38],fill=BROWN,width=6)
d.text((mx,gy2-160),'IL MULINO FERMO',font=F(19,True),fill=DB,anchor='ma')
gx2=WX(28.7)
for yy in range(600,gy2,34): d.rectangle([gx2-8,yy,gx2+8,yy+12],fill=BROWN)
d.rectangle([gx2-14,590,gx2-6,gy2],fill=DB); d.rectangle([gx2+6,590,gx2+14,gy2],fill=DB)
d.text((gx2,640),'CHIUSO',font=F(16,True),fill=CREAM,anchor='ma')
# pickups markers
for m,lab in [(3.25,'ingr.'),(7.25,'ingr.'),(12.25,'ingr.'),(17.25,'1kg'),(18.25,'2kg'),(19.25,'3kg'),(21.25,'5kg'),(24.25,'maniglia')]:
    x=WX(m); d.ellipse([x-20,gy2-62,x+20,gy2-22],fill=CREAM,outline=DB,width=2)
    if 'ingr' in lab: gear(x,gy2-42,13)
    elif 'maniglia' in lab:
        d.ellipse([x-13,gy2-55,x+13,gy2-29],outline=RED,width=5); d.line([x-13,gy2-42,x+13,gy2-42],fill=RED,width=4); d.line([x,gy2-55,x,gy2-29],fill=RED,width=4)
    else:
        d.ellipse([x-17,gy2-58,x+17,gy2-26],fill=(196,154,104)); d.text((x,gy2-42),lab[0]+'K',font=F(13,True),fill=DB,anchor='mm')
    d.text((x,gy2-20),lab,font=F(13,True),fill=DB,anchor='ma')
d.text((28,1012),'Pezzi raccolti esplorando -> un pannello unico, tre fasi collegate -> un solo cancello si apre.',font=F(23,True),fill=DB)
d.text((28,1052),'Controlli: A/D corri, Spazio salta/plana, E o click al mulino apre il grande enigma, mouse trascina ingranaggi/sacchi e ruota i tubi, Esc chiude.',font=F(20),fill=DB)
img.save('/home/hatch/workspace/your_files/platform2d/prototipi/enigma-mulino-anteprima.png')
print('saved')
