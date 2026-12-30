"""Source artwork and original environmental Foley. Run with Pillow, NumPy and the UE root."""
from pathlib import Path
import math,sys,wave
import numpy as np
from PIL import Image,ImageDraw,ImageFont
from random import Random

out=Path(__file__).resolve().parents[2]/"Saved"/"BlackwoodSource"
out.mkdir(exist_ok=True,parents=True)
rng=Random(471)
gen=np.random.default_rng(42)
fonts=Path(sys.argv[1])/"Engine"/"Content"/"Slate"/"Fonts"


def noise(w,h):
    return gen.standard_normal((h,w)).astype("float32")


def paint(im,key):
    w,h=im.size
    def wash(a,b):
        return np.asarray(Image.fromarray(noise(a,b)).resize((w,h),Image.Resampling.BICUBIC))
    shade=(wash(44,11)*.025+wash(95,194)*.016+wash(w,h)*.029+1)
    arr=np.uint8(np.clip(np.asarray(im)*shade[:,:,None],0,255))
    Image.fromarray(arr).save(out/("T_"+key+".png"))


def lettering(key,label,colour,small):
    im=Image.new("RGB",(1024,176),colour)
    draw=ImageDraw.Draw(im)
    draw.rectangle((8,8,1015,167),outline="#d5cdaf",width=3)
    draw.rectangle((15,15,1008,160),outline="#b4a884",width=1)
    for x in (56,968):
        draw.polygon([(x-16,88),(x,55),(x+16,88),(x,121)],fill="#b5ac8a")
    for y,t,size in ((72,label,min(80,1250//len(label))),(132,small,22)):
        font=ImageFont.truetype(str(fonts/"Roboto-BoldCondensed.ttf"),size)
        draw.text((512,y),t,font=font,anchor="mm",fill="#eee9d6")
    paint(im,key)


for key,name,col,sub in [
    ("Baker","BELL  &  RYE","#624b41","F R E S H    B R E A D     /     N º   1 4"),
    ("Book","FOLIO   BOOKS","#34444a","P R I N T     •     P A P E R     •     B I N D I N G"),
    ("Tea","HART   TEA   ROOMS","#3c5045","T H E    A R C A D E     /     1 9 2 6"),
    ("Coat","NORTH   TAILORS","#51464a","C L O T H     /     R E P A I R S"),
    ("Hall","BLACKWOOD","#394745","C E N T R A L     S Q U A R E"),
    ("Entry","B L A C K W O O D","#34494b","R E P U B L I C    O F    A R D E N     /     T I E R    0 2"),
    ("Park","ELM   GARDENS","#394f42","B L A C K W O O D     /     S O U T H"),
    ("Parking","P    /    MOTOR   COURT","#34444a","P U B L I C    P A R K I N G"),
    ("West","G O R N","#403e39","R E P U B L I C    O F    A R D E N     /     T I E R    0 1")]:
    lettering("BW"+key,name,col,sub)

for key,base,n in [("Stone",(174,168,152),7),("Brick",(133,90,74),18),
                   ("Slate",(73,82,86),25),("Paving",(145,148,142),9)]:
    im=Image.new("RGB",(512,512),tuple(int(a*.76) for a in base))
    d=ImageDraw.Draw(im)
    for j in range(n):
        for i in range(-1,n//2+2):
            x=round((i*2+(j%2))*512/n)
            y=round(j*512/n)
            r=round((i*2+(j%2)+2)*512/n)-2
            b=round((j+1)*512/n)-2
            t=rng.uniform(.91,1.08)
            c=tuple(int(a*t) for a in base)
            d.rectangle((x,y,r,b),fill=c)
            d.line((x,y,r,y),fill=tuple(a+12 for a in c))
            d.line((x,b,r,b),fill=tuple(a-15 for a in c))
    paint(im,"BW"+key)

# Distant traffic, branches in a crosswind, a courtyard fountain, a mechanical shutter and a single air pulse.
sr=24000
def sound(name,seconds):
    n=int(sr*seconds)
    t=np.arange(n)/sr
    def air(lo,hi):
        f=np.fft.rfftfreq(n,1/sr)
        buf=np.fft.irfft(np.fft.rfft(gen.normal(size=n))*np.exp(-((f-lo)/hi)**2)*np.minimum(1,f/88))
        return buf/buf.std()
    def tone(cycles): return np.sin(2*np.pi*cycles)
    def tap(c,w): return np.exp(-((t-c)/w)**2)
    if name=="Avenue":
        buf=.15*air(165,119)+air(710,630)*(.09+.048*tone(t/7))+.04*air(4200,2110)*(1+.74*tone(t/3))
        buf+=.08*tone(97*t)+.06*tone(194*t)+.24*tap(7,2)*air(340,211)+.17*tap(15,1.7)*air(220,340)
    elif name=="Fountain":
        buf=.23*air(950,860)+.14*air(3770,2150)
        for _ in range(63):
            c=rng.uniform(.1,seconds-.1)
            buf+=.21*tap(c,.027)*tone(rng.uniform(690,1820)*t+1800*(t-c)**2)
    elif name=="Leaves":
        buf=.22*air(380,280)+(.13+.09*tone(t/4))*air(3900,2600)
    elif name=="Shutter":
        buf=.28*air(166,88)+.19*air(1110,430)*tone(9*t)+.23*tone(55*t+9*t*t)
        for c in (.07,.16,1.29,1.38):
            buf+=tap(c,.046)*(air(350,240)+tone(87*t)+.42*tone(807*t))
        buf*=np.minimum(1,np.maximum(0,(1.48-t)*12))
    else:
        buf=tap(.31,.19)*(.65*air(380,235)+.21*air(1520,660))+tap(.45,.22)*.69*tone(126*t-40*t*t)
    buf*=np.clip(np.minimum(t,seconds-t)*30,0,1)
    with wave.open(str(out/("SW_BW"+name+".wav")),"wb") as w:
        w.setparams((1,2,sr,0,"NONE",""))
        w.writeframes((buf*24100/max(abs(buf))).astype("<i2").tobytes())


for name,s in [("Avenue",21),("Fountain",11),("Leaves",12),("Shutter",1.5),("Cross",.93)]:
    sound(name,s)

# Painted, irregular leaf clusters. Brightness also controls small gaps between leaves.
im=Image.new("RGB",(512,512),(22,22,22))
d=ImageDraw.Draw(im)
for _ in range(999):
    x,y=rng.randint(0,511),rng.randint(0,511)
    for j in range(10):
        u,v=x+rng.randint(-23,23),y+rng.randint(-23,23)
        n=rng.randrange(99,243)
        d.polygon([(u-7,v+5),(u-3,v-4),(u+8,v-6),(u+5,v+2)],fill=(n,n,n))
paint(im,"BWCrown")
