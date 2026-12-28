"""Gorn, in metres. X east, Y south. Locations are centres, dimensions are full extents."""
from collections import defaultdict
from math import sin, cos, radians, degrees, atan2, hypot, sqrt
from random import Random

rng = Random(107)
groups = defaultdict(list)
labels = []
zone = "Roads"


def box(x,y,z,w,d,h,m,solid=False,yaw=0,shape="Cube",pitch=0,roll=0):
    groups[zone,m,shape,solid].append((x,y,z,w,d,h,yaw,pitch,roll))


def flat(x,y,w,d,m,z=.009,yaw=0):
    box(x,y,z-.005,w,d,.01,m,yaw=yaw)


def pole(x,y,z,h,r,m="Steel",solid=False):
    box(x,y,z+h/2,r,r,h,m,solid,shape="Cylinder")


def beam(x,y,z,a,b,c,r,m):
    dx,dy,dz=a-x,b-y,c-z
    box((x+a)/2,(y+b)/2,(z+c)/2,hypot(dx,dy,dz),r,r,m,False,degrees(atan2(dy,dx)),pitch=degrees(atan2(dz,hypot(dx,dy))))


box(0,0,0,1740,1740,1740,"Overcast",shape="Sphere")
box(0,0,-.3,506,506,.6,"Wet",True)
box(0,0,-1.7,1400,1400,2,"Soil",True)

def lamp(x,y,side=1):
    pole(x,y,0,6.4,.15,"Steel",True)
    pole(x,y,0,.7,.32,"Concrete")
    beam(x,y,5.9,x,y+side*1.35,6.7,.095,"Steel")
    box(x,y+side*1.4,6.7,.44,.84,.17,"Steel")
    box(x,y+side*1.4,6.59,.36,.78,.08,"Lamp")


def street(fixed, vertical, nodes, width, left, right, stripe=True):
    # Offset from axis is positive to the right for the north-south streets.
    def xy(t,offset):
        return (fixed+offset,t) if vertical else (t,fixed+offset)
    angle = 90 if vertical else 0
    for start,end in zip(nodes,nodes[1:]):
        lo,hi = start+10,end-10
        for sign,cuts in [(-1,left),(1,right)]:
            cursor = lo
            for centre,gap in sorted(cuts)+[(hi,0)]:
                if not lo<=centre<=hi:
                    continue
                edge = centre-gap/2
                if edge>cursor:
                    mid = (cursor+edge)/2
                    for shift,w,h,surf in [(1.37,2.38,.118,"Walk"),(.09,.18,.15,"Concrete")]:
                        box(*xy(mid,sign*(width/2+shift)),h/2,edge-cursor,w,h,surf,True,angle)
                    if stripe:
                        flat(*xy(mid,sign*(width/2-.28)),edge-cursor,.075,"Pale",.011,angle)
                cursor = centre+gap/2
        if stripe:
            for t in range(lo+2,hi,7):
                flat(*xy(t,0),2.85,.115,"Pale",.015,angle)
        for t in range(lo+6,hi-2,14):
            s = rng.choice([-1,1])
            x,y = xy(t,s*rng.uniform(.8,2.55))
            flat(x,y,rng.uniform(1,3),rng.uniform(.5,1.35),"Asphalt",.007,angle+rng.uniform(-6,6))
            box(*xy(t+3,s*(width/2-.51)),.008,rng.uniform(1.3,4),rng.uniform(.25,.68),.009,"Puddle",yaw=angle,shape="Cylinder")
            for j in range(4):
                a,b = xy(t-2+j*.24,s*.45+j*.24)
                flat(a,b,.41,.026,"Charcoal",.017,angle+rng.randint(19,68))
    for t in range(nodes[0]+22,nodes[-1]-12,42):
        if all(abs(t-k)>12 for k in nodes) and all(abs(t-k)>w/2+2 for k,w in left):
            lamp(*xy(t,-width/2-1.6))


for y in (-190,0,190):
    gaps = [(-100,14),(100,14)]
    street(y,False,[-190,0,190],7,gaps,gaps)
for x in (-190,0,190):
    street(x,True,[-190,-100,0,100,190],7,[(-49,14),(49,14)], [(-49,14),(49,14)])
for y in (-100,100):
    cuts = [(-116,25),(-69,14),(46,15),(100,18),(144,15)] if y<0 else [(-100,17),(46,15),(100,23),(144,15)]
    street(y,False,[-190,0,190],7,cuts,cuts,False)
for x in (-190,0,190):
    for y in (-100,0,100):
        for j in range(-4,5):
            flat(x+j*.72,y+7,.39,2.7,"Pale",.02)
for sx in [-1,1]:
    for sy in [-1,1]:
        for deg in range(5,90,20):
            a=radians(deg)
            flat(sx*(180+10*cos(a)),sy*(180+10*sin(a)),1.9,.12,"Pale",.014,90+deg*sx*sy)
        # Outer verge follows the ring, leaving future street continuations open.
        box(222*sx,126*sy,.055,51,242,.11,"Grass")
        box(100*sx,222*sy,.05,190,51,.1,"Soil")
        box(221*sx,0,.012,54,8,.014,"Asphalt")
        box(0,221*sy,.012,8,54,.014,"Asphalt")
        for t in range(8,246,8):
            box(sx*249,sy*t,1,.4,8,2,"Concrete",True)
            box(sx*t,sy*249,1,8,.4,2,"Concrete",True)
        for t in range(26,230,33):
            box(sx*229,t*sy,0,34,32,1.7,"Grass",shape="Sphere")
for sign in (-1,1):
    for k in range(-3,4):
        box(sign*240,k*1.22,.55,.72,1.2,1.1,"Concrete",True)
        box(k*1.22,sign*240,.55,1.2,.72,1.1,"Concrete",True)
        flat(sign*240,k*1.22,.75,.35,"Amber",1.109)


def number(x,y,z,text,size=.4,face=1):
    labels.append((str(text),x,y,z-size*.5,90*face,size))


def tree(x,y,h):
    pole(x,y,0,h*.53,.24,"Wood",True)
    for k in range(7):
        a=k*2.4
        ex,ey=x+h*.2*cos(a),y+h*.2*sin(a)
        z=h*(.55+.05*k)
        beam(x,y,z*.61,ex,ey,z,.13,"Wood")
        for j in [-1,1]:
            beam(ex,ey,z,ex+.81*cos(a+j),ey+.81*sin(a+j),z+h*.16,.059,"Wood")
        if rng.random()<.54:
            tint = rng.choice(["Leaf","Ochre"])
            for j in range(4):
                box(ex+.58*cos(j*2.7),ey+.59*sin(j*2.7),z+.21*j,h*.14,h*.11,h*.076,tint,
                    yaw=57*j,shape="Sphere",pitch=17*j)
        for j in [-1,1]:
            tx,ty=ex+.81*cos(a+j),ey+.81*sin(a+j)
            beam(tx,ty,z+h*.16,tx+.54*cos(a),ty+.54*sin(a),z+h*.27,.035,"Wood")


def bench(x,y):
    for k in range(4):
        box(x,y+k*.14,.48,2.1,.12,.08,"Wood")
    for k in range(3):
        box(x,y+.46,.67+.14*k,2.1,.08,.105,"Wood")
    for s in [-.79,.79]:
        box(x+s,y+.22,.45,.11,.44,.84,"Steel",True)


def home(x,y,floors,face,surface,index):
    h = floors*3+.55
    box(x,y,h/2,45,13,h,surface,True)
    box(x,y,.49,45.3,13.3,.96,"Concrete")
    box(x,y,h,45.6,13.6,.36,"Charcoal")
    box(x,y,h+.24,45.44,13.44,.22,"Concrete")
    for a in [-15,0,15]:
        box(x+a,y,h+1,2.8,3.8,1.8,"Concrete")
        box(x+a,y,h+1.93,3,4,.19,"Steel")
        pole(x+a,y,h+2,1.1,.33)
        door = y+face*6.66
        box(x+a,door,1.3,2.2,.36,2.6,"Sage",True)
        box(x+a,door+face*.22,1.76,1.35,.055,.7,"Window")
        box(x+a,door+face*.65,2.86,3.8,2.35,.3,"Concrete")
        box(x+a,door+face*.6,2.67,.61,.18,.09,"Lamp")
        box(x+a,door+face*.85,.14,3,2.1,.28,"Walk",True)
        flat(x+a,door+face*6,2.6,11,"Walk",.122)
    for side in (-1,1):
        for i in range(-7,8):
            xx = x+3*i
            landing = side==face and i%5==0
            balcony = i%5==2 and side==face
            if landing:
                box(xx,y+side*6.542,h*.5,2.53,.1,h-.2,"DarkBrick")
            for k in range(floors):
                if landing and k==0:
                    continue
                z=2.14+k*3-(.56 if landing else 0)
                yy=y+side*6.59
                tint = rng.choice(["Window","Window","Window","Glass","Glass","Warm"])
                box(xx,yy,z,1.84,.17,1.66,"Steel" if landing else "Cream")
                box(xx,yy+side*.1,z,1.67,.055,1.5,tint)
                box(xx+.29,yy+side*.14,z,.07,.06,1.57,"Cream")
                box(xx,yy+side*.16,z-.83,1.99,.29,.09,"Concrete")
                if balcony and k>0:
                    box(xx,yy+side*.7,z-1.42,3.12,1.7,.16,"Concrete")
                    box(xx,yy+side*1.51,z-.85,3.06,.12,1.07,rng.choice(["Tin","Sage","Panel","Blue"]))
                    for dx in [-1.47,1.47]:
                        box(xx+dx,yy+side*.81,z-.85,.1,1.52,1.09,"Concrete")
        for a in (-21.7,21.7):
            pole(x+a,y+side*6.7,.3,h-.4,.13)
    for side in [-1,1]:
        box(x+side*22.55,y,h*.5,.16,2.9,h-.4,"Brick")
        for k in range(floors):
            box(x+side*22.69,y,2+k*3,.17,1.57,1.61,"Window")
    number(x-2,y+face*6.8,2.6,index,.62,face)


zone="Court"
for side,y in [(1,-142),(-1,-51)]:
    for i,x in enumerate([-154,-94,-36]):
        home(x,y,[5,7,5][i] if side==1 else [6,5,7][i],side,["Panel","PanelGrey","Plaster"][i],(i+1)*2+(side==1))
        box(x,y,.043,50,45,.086,"Grass")
        flat(x,y+side*16,50,2,"Walk",.125)
        for k in range(6):
            tree(x-20+k*7.7,y+side*rng.uniform(17.6,21),rng.uniform(5.3,9))
        for t in range(11):
            box(x+rng.uniform(-22,22),y+side*11,.38,1.4,1.2,.95,"Leaf",shape="Sphere")
        for a in [-9,9]:
            bench(x+a,y+side*14)
        box(x,y-side*29,.055,50,11,.11,"Soil")
        for j in range(9):
            flat(x-15+3*j,y-side*14,.1,5.3,"Pale",.124)
            flat(x-13.5+3*j,y-side*14,2.9,5.3,"Asphalt",.103)

for x in [-159,-94,-35]:
    for j in range(12):
        flat(x-16+j*2.84,-110,.09,5.7,"Pale",.018)
    flat(x,-113,36,.12,"Pale",.019)
for x in [-159,-91,-35]:
    box(x,-84,.043,39,15,.086,"Grass")
    for k in range(3):
        tree(x-16+14*k,-81,7)
    for k in [-12,9]:
        bench(x+k,-89)
for x in [-130,-87]:
    lamp(x,-105,-1)
    lamp(x,-95)
for x in [-132,-130.35,-128.7]:
    box(x,-89,.64,1.4,1.15,1.2,"Sage",True)
    box(x,-89,1.29,1.5,1.25,.13,"Charcoal")
    box(x,-89.61,.91,.39,.04,.23,"Cream")
flat(-93,-85,14,9,"Soil",.108)
for xx in [-97,-93]:
    for yy in [-86,-84]:
        beam(xx,yy,0,xx,-85,2.8,.12,"Red")
box(-95,-85,2.8,4.2,.14,.14,"Amber")
for xx in [-96,-94]:
    for s in [-.29,.29]:
        pole(xx+s,-85,.53,2.27,.032)
    box(xx,-85,.55,.72,.44,.1,"Teal",True)
for y in [-86,-85]:
    beam(-90,y,1.68,-87,y,.16,.17,"Red")
box(-88.5,-85.5,.92,3.4,1,.1,"Amber",pitch=-27)
for k in range(6):
    box(-90,-85.5,.29*k+.2,.08,1,.09,"Teal")
for x,y in [(-115,-115),(-151,-93),(-54,-93),(-136,-116)]:
    box(x,y,.01,4.3,1.1,.015,"Puddle",shape="Cylinder")


zone="Works"
def factory(x,y,w,d,h,side,title):
    front=y+side*d/2
    box(x,y,h/2,w,d,h,"Brick",True)
    box(x,y,.59,w+.3,d+.3,1.18,"DarkBrick")
    box(x,y,h-.52,w+.32,d+.32,.42,"Concrete")
    box(x,y,h,w+.9,d+.9,.4,"Steel")
    for j in range(int(w/6)):
        a=x-w/2+3+j*6
        box(a-2.7,front+side*.24,h/2,.72,.56,h+.3,"DarkBrick")
        if j%5==1:
            box(a,front+side*.24,2.52,4.85,.56,5.04,"Steel",True)
            box(a,front+side*.56,2.42,4.57,.14,4.8,"Sage")
            box(a,front+side*.65,2.42,.09,.07,4.8,"Steel")
            box(a,front+side*.56,5.2,5.4,1.45,.17,"Rust")
            box(a,front+side*.87,5.04,1.1,.24,.14,"Lamp")
            for dx in [-2.4,2.4]:
                pole(a+dx,front+side*1,.01,1.1,.24,"Amber",True)
        else:
            box(a,front+side*.093,3.54,4.3,.22,3.23,rng.choice(["Window","Glass"]))
        box(a,front+side*.093,7.77,4.3,.22,3.18,rng.choice(["Window","Glass","Glass","Warm"]))
        for z in [3.54,7.77]:
            if z<5 and j%5==1:
                continue
            for k in range(-2,3):
                box(a+k*.83,front+side*.225,z,.075,.09,3.27,"Steel")
            for v in [-1,0,1]:
                box(a,front+side*.229,z+v*.93,4.4,.09,.08,"Steel")
            box(a,front+side*.19,z-1.68,4.55,.47,.21,"Concrete")
        if j%2==0:
            box(a,y,h+1.25,4.5,d*.63,2.5,"Tin")
            box(a,y,h+2.55,4.9,d*.66,.17,"Charcoal")
            pole(a,y+4,h+2.56,1.95,1.14,"Rust")
    for s in (-1,1):
        for k in range(int(d/5)):
            yy=y-d/2+2.5+k*5
            box(x+s*(w/2+.17),yy,5,.36,3.53,5,"Window")
            for z in (3.85,5,6.15):
                box(x+s*(w/2+.39),yy,z,.18,3.62,.12,"Steel")
            box(x+s*(w/2+.41),yy,5,.14,.12,5,"Steel")
    box(x,front+side*.35,h-1.74,21,.24,2.2,"Charcoal")
    number(x,front+side*.52,h-1.12,title,1.35,side)


factory(66,-141,84,38,12.7,1,"GORN   /   04")
factory(145,-143,48,42,15,1,"ARDEN   06")
factory(123,-49,84,36,13,-1,"DEPOT   2")
factory(42,-42,48,30,11.8,-1,"GORN")
for x,y,h in [(117,-153,65),(32,-70,39)]:
    pole(x,y,0,8,7.2,"DarkBrick",True)
    pole(x,y,7.8,h-8,5.12,"Brick",True)
    for k in range(10,int(h),5):
        pole(x,y,k,.27,5.32)
    for k in [h-10,h-5]:
        pole(x,y,k,2.4,5.2,"Cream")
    pole(x,y,h-.55,.74,5.6)
    pole(x,y,h+.18,.05,4.93,"Charcoal")
    pole(x+2.72,y,1,h-1,.21,"Rust")
for y in [-112,-78]:
    for x in range(21,179,8):
        if 39<x<54 or 88<x<111 or 134<x<155:
            continue
        box(x,y,1.15,7.98,.29,2.3,"Concrete",True)
        box(x-4,y,1.25,.47,.48,2.5,"Brick",True)
        box(x,y,2.4,8,.35,.15,"Rust")
    for x in (37,61,85,117,157,173):
        lamp(x,y)
for x in [26,54,82,110,138,166]:
    box(x,-114,3.48,.46,.58,6.96,"Rust",True)
    box(x,-114,6.93,.62,3,.43,"Steel")
for z,dy,m in [(7.52,0,"Rust"),(7.5,1.12,"Tin")]:
    box(96,-114+dy,z,.81,.81,141,m,shape="Cylinder",pitch=90)
    for x in range(27,166,7):
        box(x,-114+dy,z,.9,.9,.28,"Steel",shape="Cylinder",pitch=90)
for x,y in [(20,-70),(60,-65),(93,-72),(164,-72),(145,-87)]:
    for k in range(3):
        box(x+k*3,y,1.43,2.8,5.8,2.86,rng.choice(["Oxide","Sage","Tin","Blue"]),True)
        for a in [-.98,.98]:
            pole(x+k*3+a,y-2.98,.02,2.83,.08,"Steel")
for y in [-175,-168]:
    box(96,y,.04,171,4,.08,"Soil")
    for k in range(210):
        box(13+k*.8,y,.126,.24,2.75,.12,"Wood")
    for dy in [-.74,.74]:
        box(96,y+dy,.25,171,.13,.17,"Steel")
    for x in [12,180]:
        box(x,y,.72,.5,2.9,1.4,"Rust",True)
for x in range(18,185,26):
    pole(x,-179,0,8,.27,"Steel",True)
    box(x,-176,7.9,.21,6,.22,"Steel")
    if x<170:
        box(x+13,-175,7.7,26,.046,.046,"Charcoal")


zone="Garages"
def garage(x,y,face,index):
    future = index==17
    w = 5.85
    box(x,y,1.81,w,9.3,3.62,"Brick" if index%3 else "Concrete",True)
    box(x,y,3.72,w+.13,9.84,.22,"Charcoal")
    box(x,y,3.51,w+.09,9.62,.21,"Concrete")
    pole(x+2.7,y+face*4.82,.14,3.45,.096,"Rust")
    yy=y+face*4.76
    box(x,yy,1.59,4.52,.25,3.18,"Steel")
    mat="Teal" if future else rng.choice(["Tin","Oxide","Sage","Blue","Rust"])
    for s in [-1,1]:
        box(x+s*1.1,yy+face*.15,1.54,2.14,.12,3,mat)
        pole(x+s*.12,yy+face*.26,1.23,.43,.055)
        for z in [.38,2.65]:
            box(x+s*2.08,yy+face*.26,z,.29,.12,.19,"Rust")
        if future:
            box(x+s*2.44,yy+face*.14,1.63,.19,.3,3.26,"Amber")
    box(x,yy+face*.28,2.55,1.1,.07,.63,"Charcoal")
    number(x,yy+face*.34,2.81,"%02d"%index,.49,face)
    if future or index%4==0:
        box(x,yy+face*.14,3.33,1.32,.37,.11,"Lamp")
    if future:
        box(x,yy+face*.29,3.86,5,.24,.63,"Amber")
        for a in [-2.5,2.5]:
            flat(x+a,yy+face*4.4,.11,8.1,"Amber",.017)
    if index%4==1:
        pole(x-1.6,y-3,3.7,1.13,.37,"Rust")
        pole(x-1.6,y-3,4.83,.08,.54)


# Leave a through lane on both ends and a north-south access lane at x=-100.
for row,(y,face) in enumerate([(22,1),(54,-1),(73,1),(126,-1),(142,1),(173,-1)]):
    for j in range(20):
        x=-172+j*6 if j<10 else -83+(j-10)*6
        garage(x,y,face,row*20+j+1)
for y in [37,85,115,157]:
    for x in [-176,-105,-23]:
        lamp(x,y)
    for x in [-151,-123,-67,-38]:
        box(x,y,.012,4.6,1.32,.01,"Puddle",shape="Cylinder",yaw=rng.randint(-12,12))
for x in [-173,-124,-66,-30]:
    for y in [12,63.5,134,182]:
        box(x,y,.057,19,3,.114,"Grass")
        for n in range(5):
            box(x+n*1.52,y,.53,1.6,1.5,1.1,"Leaf",shape="Sphere")
for j in range(5):
    flat(-100,35+j*26,.13,4,"Pale",.021)

zone="Station"
# Pass under the canopies from the north or south along either side of a pump.
for y in [82,118]:
    box(100,y,5.58,28,12,.87,"Teal",True)
    box(100,y,5.98,28.25,12.25,.25,"Amber")
    box(100,y,5.13,28.18,12.18,.12,"Cream")
    for s in [-1,1]:
        number(100,y+s*6.14,5.8,"ARDEN    /    OIL",.55,s)
    for x in [91,100,109]:
        box(x,y,.12,1.84,8,.24,"Walk",True)
        box(x,y,2.6,.68,.78,5.2,"Cream",True)
        box(x,y,1,.71,.83,1.6,"Teal")
        for s in [-1,1]:
            yc=y+s*2.21
            box(x,yc,1.17,1.13,.95,1.81,"Teal",True)
            box(x,yc,1.84,1.24,1,1.15,"Cream")
            box(x,yc,2.47,1.29,1.11,.16,"Amber")
            box(x,yc+s*.52,1.94,.97,.08,.39,"Charcoal")
            number(x,yc+s*.58,2.09,"95   92",.23,s)
            for k in [-1,1]:
                beam(x+k*.72,yc,2.27,x+k*.89,yc,.52,.064,"Charcoal")
                beam(x+k*.89,yc,.52,x+k*.61,yc,1.47,.07,"Charcoal")
                box(x+k*.65,yc,1.44,.15,.19,.41,"Red")
            pole(x,y+s*3.65,.24,.83,.18,"Amber",True)
            box(x+2,y+s*3.2,5.04,2.67,.43,.08,"Lamp")
for x in [80,120]:
    flat(x,100,.12,32,"Pale",.021)
box(100,148,2.22,23,11,4.44,"Plaster",True)
box(100,148,4.43,24.3,12.4,.51,"Teal")
box(100,148,4.76,24.4,12.5,.19,"Amber")
for x in [91,94,97,103,106,109]:
    box(x,142.39,2.15,2.79,.18,2.56,"Glass")
    box(x,142.25,2.68,2.76,.14,.12,"Steel")
box(100,142.35,1.57,2.2,.36,3.14,"Sage")
box(100,142.11,2,1.72,.13,1.36,"Window")
number(100,141.68,4.6,"ARDEN  /  KASSA",.44,-1)
for x in [77,123]:
    for sign in (-1,1):
        yy=100+sign*13
        box(x,yy,3.84,3.8,.74,7.68,"Teal",True)
        box(x,yy,7.7,4,.83,.29,"Amber")
        number(x,yy-sign*.4,7.2,"ARDEN",.78,-sign)
        for i,k in enumerate(["95   1.24","92   1.16","D    1.05"]):
            box(x,yy-sign*.41,5-i*1.22,3.47,.12,1,"Charcoal")
            number(x,yy-sign*.51,5.4-i*1.22,k,.58,-sign)
for j in range(10):
    flat(83+j*3.4,135,.11,5.8,"Pale",.022)
for xx,yy,w,d in [(45,46,68,67),(148,46,61,64),(44,145,59,68),(151,144,55,69),(101,29,25,30)]:
    box(xx,yy,.045,w,d,.09,"Grass")
    for j in range(10):
        x=xx+rng.uniform(-w*.4,w*.4)
        y=yy+rng.uniform(-d*.4,d*.4)
        box(x,y,.01,8,7,rng.uniform(.36,1.48),"Soil",True,shape="Sphere")
        if j%2==0:
            tree(x,y,rng.uniform(6,10))
        for k in range(5):
            box(x+k-2,y+rng.uniform(2,3),.4,1.7,1.3,1,"Leaf",shape="Sphere")
    for j in range(56):
        x=xx+rng.uniform(-w*.47,w*.47)
        y=yy+rng.uniform(-d*.47,d*.47)
        for k in [-1,1]:
            box(x,y,.34,.046,.048,.55,"Ochre",pitch=k*23,yaw=j*36)
for x in [38,152]:
    for j in range(6):
        pole(x+j*1.65,66,0,.92,1.35,"Concrete",True)

zone="Edge"
for s in [-1,1]:
    for j in range(-4,5):
        if j==0:
            continue
        for x,y in [(s*286,j*64),(j*64,s*286)]:
            h=rng.uniform(11,28)
            box(x,y,h/2-1,46,36,h,rng.choice(["Panel","DarkBrick","Concrete"]))
            box(x,y,h-1,46.6,36.6,.87,"Steel")
            for z in range(2,int(h)-2,4):
                box(x,y,z,46.11,36.11,1.4,"Window")
    for t in range(-177,179,16):
        if abs(t)>12:
            tree(t,s*rng.uniform(200,218),rng.uniform(6,11))
            tree(s*rng.uniform(200,215),t,rng.uniform(6,11))


# Raised verges, short fences and cable runs keep the street edges legible.
zone="Verge"
for x in [-180,-9,9,180]:
    for y in [-145,-68,-29,29,69,130,165]:
        box(x,y,.049,4.6,22,.098,"Grass")
        for t in range(5):
            box(x+rng.uniform(-1,1),y+3*t-6,.41,rng.uniform(1,2),1.75,.95,"Leaf",shape="Sphere")
        pole(x,y-8,0,7.85,.23,"Wood",True)
        box(x,y-8,7.39,1.77,.16,.18,"Steel")
        for s in [-.67,.67]:
            pole(x+s,y-8,7.47,.26,.12,"Cream")
    for a,b in zip([-145,-68,-29,29,69,130],[-68,-29,29,69,130,165]):
        for s in [-.67,.67]:
            beam(x+s,a-8,7.7,x+s,(a+b)*.5-8,6.03,.044,"Charcoal")
            beam(x+s,(a+b)*.5-8,6.03,x+s,b-8,7.7,.044,"Charcoal")
for y in [-10,10]:
    for x in [-149,-50,51,146]:
        box(x,y,.058,64,5.2,.116,"Grass")
        for j in range(9):
            xx=x+j*7-28
            pole(xx,y,.1,.86,.085,"Rust")
            if j<8:
                for z in [.48,.91]:
                    box(xx+3.5,y,z,7,.065,.076,"Steel")
        tree(x+6,y,6)
for x in [20,62,136,172]:
    for y in [-89,-111]:
        box(x,y,.052,16,5.8,.104,"Soil")
        for j in range(5):
            box(x+j*2-4,y,.73,1.87,.62,1.22,"Concrete",True)
            box(x+j*2-4,y-.32,.91,.32,.021,.28,"Amber")
for x,y in [(-136,-124),(-77,-74),(-18,-124)]:
    pole(x,y,0,2.7,.077)
    box(x,y,2.57,.79,.087,.83,"Blue")
    number(x,y+.06,2.91,"P",.69)
for i in range(31):
    # Small irregular clusters of fallen leaves around the court.
    x=rng.uniform(-167,-23)
    y=rng.choice([-105,-95])+rng.uniform(-1,1)
    for k in range(10):
        flat(x+rng.uniform(-.57,.57),y+rng.uniform(-.28,.28),.125,.071,"Ochre",.139,rng.randint(0,180))
