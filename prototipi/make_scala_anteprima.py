from PIL import Image, ImageDraw, ImageFont
import json
base='/home/hatch/workspace/your_files/platform2d'
proj=base+'/coccode-cpp/pulito/assets'
tiles=Image.open(proj+'/tiles.png').convert('RGBA')
props=Image.open(proj+'/props.png').convert('RGBA')
coc=Image.open(proj+'/coccode.png').convert('RGBA').crop((0,0,16,16))
pollo=Image.open(proj+'/critters/coccode_pollo.png').convert('RGBA').crop((0,48,16,64))  # riga idle laterale
for im in (tiles,props,coc):
    px=im.load()
    for y in range(im.height):
        for x in range(im.width):
            if px[x,y][:3]==(255,0,255): px[x,y]=(0,0,0,0)
def tile(n): return tiles.crop(((n%16)*16,(n//16)*16,(n%16)*16+16,(n//16)*16+16))
def prop(n): return props.crop((n*32,0,n*32+32,32))
def font(s,bold=False):
    p='/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf' if bold else '/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf'
    return ImageFont.truetype(p,s)
W,H=1600,900
img=Image.new('RGB',(W,H),(255,244,220)); d=ImageDraw.Draw(img)
d.rectangle([0,0,W,78],fill=(74,42,24))
d.text((28,18),'Coccode - scala nel mondo: prima 64 px, dopo 32 px',font=font(34,True),fill=(255,240,205))
d.text((1120,28),'tile 20 px - porta 40 px',font=font(22),fill=(255,220,170))
level=json.load(open(base+'/livello-clean.json')); lw=level['width']
# house columns 19..25 rows 8..12 from real layers
def house(scale):
    out=Image.new('RGBA',(7*16*scale,4*16*scale),(0,0,0,0))
    for layer in ('terrain','scene','front'):
        for row in range(8,12):
            for col in range(19,26):
                v=level['layers'][layer][row*lw+col]
                if isinstance(v,str) and v.startswith('T'):
                    t=tile(int(v[1:])).resize((16*scale,16*scale),Image.NEAREST)
                    out.alpha_composite(t,((col-19)*16*scale,(row-8)*16*scale))
    return out

def panel(x,title,coc_h,pollo_h,accent):
    d.rounded_rectangle([x,105,x+740,805],18,fill=(155,205,235),outline=(120,80,45),width=3)
    d.rectangle([x,105,x+740,160],fill=accent)
    d.text((x+24,116),title,font=font(30,True),fill='white')
    ground=640
    # ground tiles: game tile 20px, preview x4 =80
    for i in range(9):
        t=tile(0).resize((80,80),Image.NEAREST); img.paste(t,(x+i*80,ground),t)
        t=tile(1).resize((80,80),Image.NEAREST); img.paste(t,(x+i*80,ground+80),t)
    # house at preview scale: tile80, house 560x400, base ground
    hs=house(5); img.paste(hs,(x+20,ground-320),hs)
    # tree prop is 40 game px ->160 preview, egg tile20->80
    tr=prop(2).resize((160,160),Image.NEAREST); img.paste(tr,(x+545,ground-160),tr)
    eg=tile(21).resize((80,80),Image.NEAREST); img.paste(eg,(x+650,ground-80),eg)
    # mill: frame + wheel, about 180 preview px tall
    mx=x+610
    d.rectangle([mx,ground-190,mx+18,ground],fill=(110,70,38)); d.rectangle([mx+92,ground-190,mx+110,ground],fill=(110,70,38))
    d.rectangle([mx-12,ground-205,mx+122,ground-188],fill=(90,55,30))
    d.ellipse([mx+8,ground-175,mx+102,ground-81],outline=(110,70,38),width=10)
    for a in range(4):
        import math; ang=a*math.pi/4
        d.line([mx+55-math.cos(ang)*42,ground-128-math.sin(ang)*42,mx+55+math.cos(ang)*42,ground-128+math.sin(ang)*42],fill=(110,70,38),width=7)
    # Coccode before door (door around house x+20+3*80=260..340), feet ground
    ch=coc_h*4; c=coc.resize((ch,ch),Image.NEAREST)
    cx=x+300-ch//2
    d.ellipse([cx+ch*0.25,ground-8,cx+ch*0.75,ground+8],fill=(70,90,55))
    img.paste(c,(cx,ground-ch),c)
    # pollo near tree/egg
    ph=pollo_h*4; p=pollo.resize((ph,ph),Image.NEAREST)
    px=x+505-ph//2
    d.ellipse([px+ph*0.3,ground-6,px+ph*0.7,ground+6],fill=(70,90,55))
    img.paste(p,(px,ground-ph),p)
    d.text((x+24,172),f'Coccode {coc_h} px = {coc_h/20:.1f} tile - Pollo {pollo_h} px',font=font(24,True),fill=(74,42,24))
    d.text((x+24,204),'porta 40 px - albero 40 px - uovo 20 px',font=font(21),fill=(110,70,38))
panel(30,'PRIMA - troppo grande',64,64,(170,60,45))
panel(830,'DOPO - sotto la porta',32,24,(35,120,90))
d.text((30,830),'Stessa casa, stesso terreno, stessa porta: cambia solo la scala di Coccode e del pollo.',font=font(25,True),fill=(74,42,24))
img.save(base+'/prototipi/scala-coccode-anteprima.png')
print('saved')
