"""Print original industrial sign and poster textures with Pillow, NumPy and UE's Roboto fonts."""
from pathlib import Path
from random import Random
import sys
import numpy as np
from PIL import Image, ImageDraw, ImageFont

out = Path(__file__).resolve().parents[2]/"Saved"/"GornPrint"
out.mkdir(exist_ok=True,parents=True)
fonts=Path(sys.argv[1])/"Engine"/"Content"/"Slate"/"Fonts"
rng=Random(71)
noise=np.random.default_rng(77)
ink,cream,red,gold=(19,24,26),(237,226,194),(187,40,25),(242,178,65)


def text(p,x,y,s,size,col=cream,anchor="mm",style="BoldCondensed"):
    p.text((x,y),s,font=ImageFont.truetype(str(fonts/("Roboto-"+style+".ttf")),size),fill=col,anchor=anchor)


def print_plate(im,name):
    w,h=im.size
    p=ImageDraw.Draw(im)
    for i in range(w//3):
        x,y=rng.randrange(w),rng.randrange(h)
        p.line((x,y,x+rng.randint(-3,4),y+rng.randint(-2,3)),fill=rng.choice([ink,ink,cream]),width=rng.choice([1,1,2]))
    for i in range(50):
        x,y=rng.randrange(w),rng.choice((6,h-12,rng.randrange(h)))
        p.line((x,y,x+rng.randint(-33,33),y+rng.randint(-3,3)),fill=(73,57,44),width=rng.randint(1,3))
    def grain(x,y):
        return np.asarray(Image.fromarray(noise.standard_normal((y,x)).astype("float32")).resize((w,h)))
    vals=np.asarray(im,dtype=float)*(.93+grain(26,7)*.09+grain(w,h)*.083+grain(240,15)*.042)[:,:,None]
    vals+=grain(w,h)[:,:,None]*8
    Image.fromarray(np.uint8(np.clip(vals,0,255))).save(out/("T_"+name+".png"),compress_level=2)


def sign(name,label,serial,subtitle,kind):
    im=Image.new("RGB",(1536,256),ink)
    p=ImageDraw.Draw(im)
    p.rectangle((9,9,1527,247),outline=cream,width=5)
    p.rectangle((25,24,238,232),fill=red if kind!="BRIDGE" else (160,96,23))
    text(p,132,57,kind,30)
    text(p,132,150,serial,142,style="Black")
    text(p,278,108,label,min(148,1620//len(label)),anchor="lm",style="Black")
    p.line((278,187,1298,187),fill=gold,width=3)
    text(p,278,213,subtitle,29,gold,"lm")
    for x in range(1326,1480,55):
        p.polygon([(x,230),(x+31,230),(x+75,27),(x+44,27)],fill=gold)
    for x in (20,253,1309,1516):
        for y in (22,234):
            p.ellipse((x-8,y-8,x+8,y+8),fill=(83,75,64),outline=(189,179,161),width=2)
    print_plate(im,name)


for i,title in enumerate(["FURNACE","CINDER","RIVET","SALT PIT","MOURNING","COAL CUT","CUSTOMS"],1):
    kind="BRIDGE" if i<=3 else "TUNNEL"
    sign("Span%02d"%i,title+"  /  "+kind,"%02d"%i,
         "ARDEN     /     GORN    •    TRANSIT OFFICE     /     "+("LOAD LIMIT   12 T" if i<=3 else "LOW CLEARANCE   5.2 M"),kind)
sign("Ward","ST. JUDE HOSPITAL","09","CASUALTY   /   REPORT ALL SIGNS OF LIFE","WARD")
sign("Lock","IRONHOLD PRISON","12","ARDEN CORRECTIONS    /    RELEASE BY APPOINTMENT ONLY","UNIT")
sign("Park","THE UNDERCROFT","02","GORN    /    NO SKATING    •    BY ORDER OF THE COUNCIL","DECK")
for i,(title,sub) in enumerate([("REPORT TWICE","ONCE IS NOT ENOUGH"),("KEEP STILL","PROGRESS IS MANDATORY"),
                                ("WINDOW  ZERO","QUEUE BEFORE ARRIVAL"),("WORK MUST WAIT","IDLENESS IS A CRIME")]):
    im=Image.new("RGB",(384,768),cream)
    p=ImageDraw.Draw(im)
    p.rectangle((11,11,373,757),outline=ink,width=7)
    text(p,192,60,"ARDEN    /    0"+str(i+1),32,ink)
    p.ellipse((48,126,336,414),fill=red)
    for j in range(3):
        x=104+j*68
        p.rectangle((x,222-58*(j==1),x+41,461),fill=ink)
    p.polygon([(48,455),(336,455),(336,486),(48,486)],fill=ink)
    p.ellipse((161,274,223,336),fill=cream)
    p.polygon([(192,292),(169,415),(215,415)],fill=cream)
    text(p,192,556,title,45,ink)
    text(p,192,626,sub,26,red)
    text(p,192,714,"G O R N    /    I",20,ink)
    print_plate(im,"Decree"+str(i))
for i,(tag,col) in enumerate([("RUST",gold),("NO EXIT",red),("VOID",cream)]):
    im=Image.new("RGB",(768,320),(55,56,52))
    p=ImageDraw.Draw(im)
    for j in range(110):
        x,y=rng.randrange(50,720),rng.randrange(80,240)
        r=rng.randint(3,53)
        p.ellipse((x-r,y-r,x+r,y+r),fill=ink)
        p.line((x,y,x+1,y+r*2),width=3,fill=ink)
    font=ImageFont.truetype(str(fonts/"Roboto-BlackItalic.ttf"),210 if i!=1 else 158)
    p.text((388,176),tag,font=font,anchor="mm",fill=ink,stroke_width=12,stroke_fill=red)
    p.text((379,151),tag,font=font,anchor="mm",fill=col,stroke_width=7,stroke_fill=ink)
    p.line((42,273,550,229,406,282,710,232),fill=cream,width=9)
    for x in (147,379,589):
        p.line((x,51,x+23,15,x+59,47),fill=col,width=9)
    print_plate(im,"Tag"+str(i))
