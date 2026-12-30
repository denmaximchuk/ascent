"""Silent Order. SVG gate (160,105) is (578,-100)m. One grid unit equals three metres."""
from math import sin,cos,pi,radians
from random import Random


def build(box,beam,pole,flat,route):
    rng=Random(620)
    xs=[644,752,935,1103]
    ys=[-322,-235,-100,107,232]
    # The existing street slab ends at x=720. Share its slope exactly.
    for i in range(3):
        for j in range(4):
            box(795+i*150,-280+j*160,-.42,150,160,.84,"Wet",True)
    for i in range(6):
        for j in range(6):
            flat(658+i*92,-292+j*101,92,101,"BWRoad",.014)
    flat(605,-100,14,15,"BWRoad",.014)
    for s in (-1,1):
        box(620,-100+s*10,1.43,40,1.46,2.88,"BWGranite",True)
        box(620,-100+s*10,3,40,1.6,.24,"BWTrim")
        for x in range(602,640,6):
            box(x,-100+s*10,2.3,1.4,1.9,4.6,"BWAshlar",True)
            box(x,-100+s*10,4.88,.75,.75,.64,"BWAmber")
        for x in range(583,639,6):
            flat(x,-100+s*5.8,5.85,.13,"Pale",.03)
    route(8,(578,-100),(644,-100))
    for x in xs:
        route(9,(x,ys[0]-11),(x,ys[-1]+11))
    for y in ys:
        route(11 if y==-100 else 9,(644 if y==-100 else 632,y),(1115,y))
    for x in xs:
        for y in range(-331,242,6):
            if min(abs(y-t) for t in ys)>7:
                flat(x,y,.115,2.76,"Pale",.031)
    for y in ys:
        for x in range(651,1115,6):
            if min(abs(x-t) for t in xs)>6:
                flat(x,y,2.76,.115,"Pale",.031)
        for x in xs:
            for j in range(-4,5):
                flat(x+7,y+j*.86,2.5,.34,"Pale",.024)
    # Continuous boundary: no shortcut into Gorn around the customs hall.
    for x in (610,1124):
        for y in range(-350,260,20):
            if x==610 and abs(y+100)<20: continue
            box(x,y,3,2,20,6,"BWGranite",True)
            box(x,y,6,2.4,20,.43,"BWTrim")
        if x==610:
            for s in (-1,1):
                box(610,-100+s*20,3,2,20,6,"BWGranite",True)
    for y in (-348,256):
        box(867,y,2.4,516,2,4.8,"BWAshlar",True)
        box(867,y,4.87,516,2.4,.31,"BWTrim")

    def placard(x,y,z,w,key,angle=0):
        box(x,y,z,w,w*.172,1,"BW"+key,yaw=angle,roll=90,shape="Plane")

    def tree(x,y,h):
        scale=h/7
        box(x,y,0,scale,scale,scale,"Wood",yaw=rng.randrange(360),shape="Tree"+str(rng.choice((0,1,2,4))))
        pole(x,y,0,2,.23,"Wood",True)
        # Clusters of uneven volumes give the sparse autumn canopy a living crown.
        for j in range(5):
            a=2*pi*j/5
            size=rng.uniform(.31,.47)*h
            z=h*rng.uniform(.62,.85)
            yaw=rng.randrange(180)
            tilt=rng.randrange(-24,24)
            box(x+cos(a)*h*.16,y+sin(a)*h*.16,z,size,size*.93,size*1.19,
                "BWCrown",yaw=yaw,shape="Sphere",pitch=tilt)

    def lamp(x,y):
        pole(x,y,0,.81,.39,"BWIron",True)
        pole(x,y,.55,4.4,.14,"BWIron")
        for z,r,h in [(4.6,.24,.14),(4.89,.57,.13),(5.76,.64,.12)]:
            pole(x,y,z,h,r,"BWIron")
        box(x,y,5.38,.42,.42,.78,"BWAmber")
        for s in (-1,1):
            box(x+s*.21,y-.21,5.38,.044,.055,.8,"BWIron")
        box(x,y,6.03,.82,.82,.43,"BWIron",shape="Cone")

    def bench(x,y):
        for j in range(4):
            box(x,y+j*.15,.54,2.6,.14,.12,"Wood")
        for z in (.85,1.07):
            box(x,y+.55,z,2.6,.13,.16,"Wood")
        for s in (-1,1):
            box(x+s,y+.27,.22,.13,.56,.47,"BWIron")
            box(x+s,y+.53,.7,.08,.08,.95,"BWIron")

    def rail(x,y,length,yaw):
        a=radians(yaw)
        for i in range(int(length*2)+1):
            t=i*.5-length/2
            box(x+t*cos(a),y+t*sin(a),.73,.062,.062,1.5,"BWIron")
        for z in (.28,1.24):
            box(x,y,z,length,.09,.085,"BWIron",yaw=yaw)

    # Local +Y points out of the facade. Storeys, arches, roof pitch and bay depths are modular.
    shop_index=0
    def terrace(x,y,w,angle,shop=False,backdrop=False):
        a=radians(angle)
        def local(u,v): return x+u*cos(a)-v*sin(a),y+u*sin(a)+v*cos(a)
        def part(u,v,z,l,d,h,m,solid=False,yaw=0,**kw):
            box(*local(u,v),z,l,d,h,m,solid,yaw+angle,**kw)
        storeys=rng.choice((3,4,4,5)) if not backdrop else rng.choice((4,5,6))
        height=4+3.26*(storeys-1)
        stone=rng.choice(("BWClay","BWAshlar","BWGranite","BWClay"))
        reveal="BWTrim" if stone!="BWAshlar" else "BWGranite"
        part(0,-7,height/2,w-.05,14,height,stone,True)
        part(0,.15,2,w,.34,4,"BWGranite" if not shop else "BWDoor")
        part(0,-6.9,height,w+.36,14.95,.36,"BWTrim")
        part(0,-3.48,height+1.49,w+.2,7.92,.34,"BWRoof",roll=21)
        part(0,-10.52,height+1.49,w+.2,7.92,.34,"BWRoof",roll=-21)
        part(0,-7,height+1.18,w-.4,7,2.28,stone)
        part(0,-7,height+2.94,w+.18,.29,.26,"BWIron")
        for s in (-1,1):
            part(s*(w/2-1),-6,height+1.94,.97,1.61,4.37,"BWClay")
            part(s*(w/2-1),-6,height+4.1,1.21,1.82,.26,reveal)
            part(s*(w/2-.24),.31,height/2,.27,.25,height,"BWTrim")
        for z in (.35,4.05,height-.36):
            part(0,.24,z,w,.73,.24,"BWTrim")
        if not backdrop:
            for s in (-1,1):
                part(s*w*.235,-2.14,height+1.04,2.13,3,2.12,stone)
                part(s*w*.235,-.61,height+1.2,1.28,.19,1.58,"BWGlass")
                part(s*w*.235,-2.14,height+2.18,2.5,3.39,.19,"BWRoof",roll=6)
        bay=not shop and not backdrop and rng.random()<.77
        columns=5 if w>16 else 3
        step=w/columns
        for j in range(columns):
            u=(j-columns//2)*step
            proj=bay and j in (0,columns-1)
            offset=1.09 if proj else .15
            if proj:
                part(u,.5,height*.46,2.74,1.12,height*.92,"BWAshlar",True)
                part(u,.66,height*.92,3.02,1.65,.21,reveal)
            for f in range(0 if not shop else 1,storeys):
                z=2.05 if not f else 5.57+(f-1)*3.26
                if f==0 and j==columns//2:
                    part(0,.39,1.41,1.91,.37,2.8,"BWDoor")
                    part(0,.58,2.67,1.91,1.91,.14,"BWGlass",shape="Cylinder",roll=90)
                    for k in range(9):
                        b=k*pi/8
                        part(1.09*cos(b),.56,2.67+1.09*sin(b),.29,.29,.45,"BWTrim",pitch=b*180/pi)
                    for s in (-1,1): part(s*1.1,.46,1.37,.32,.5,2.74,"BWTrim")
                    part(0,.66,1.4,.083,.086,2.79,"BWIron")
                    part(0,.87,.15,2.8,1.42,.27,"BWGranite")
                    continue
                v=offset+(.27 if not f else 0)
                pane="BWLit" if rng.random()<.078 else "BWGlass"
                width=1.87 if proj else 1.49
                part(u,v,z,width+.29,.23,2.44,reveal)
                part(u,v+.126,z,width,.09,2.14,pane)
                if backdrop: continue
                part(u,v+.23,z-.04,.087,.13,2.13,"BWTrim")
                part(u,v+.23,z+.28,width,.13,.084,"BWTrim")
                part(u,v+.16,z-1.17,width+.53,.52,.153,"BWTrim")
                if f==1 or not f: part(u,v+.12,z+1.23,width+.54,.44,.187,"BWTrim")
        if shop:
            nonlocal shop_index
            key=("Baker","Tea","Book","Coat")[shop_index%4]
            shop_index+=1
            for s in (-1,1):
                part(s*w*.277,.4,1.52,w*.36,.19,2.37,"BWGlass")
                for k in range(4):
                    part(s*w*.277+(k-1.5)*w*.09,.53,1.57,.087,.14,2.44,"BWTrim")
                    part(s*w*.277+(k-1.5)*w*.09,.55,.72,w*.064,.14,rng.uniform(.31,.8),rng.choice(("Wood","BWLit","BWClay")))
                part(s*w*.277,.58,2.37,w*.36,.14,.094,"BWTrim")
                for k in range(9):
                    colour="BWTrim" if k%2 else ("BWDoor" if key in ("Book","Tea") else "BWClay")
                    part(s*w*.277+(k-4)*w*.043,1.31,2.94,w*.043,1.95,.121,colour,roll=16)
                    part(s*w*.277+(k-4)*w*.043,2.22,2.56,w*.043,.16,.28,colour)
            part(0,.39,1.45,1.86,.24,2.87,"BWIron")
            part(0,.61,1.85,1.4,.13,1.58,"BWLit")
            part(0,.51,3.96,9,.51,1.63,"BWIron")
            placard(*local(0,.8),3.96,8.88,key,angle)
            for s in (-1,1):
                part(s*1.95,1.52,.38,.77,.77,.76,"BWGranite")
                part(s*1.95,1.52,1.04,.93,.93,1.14,"BWHedge",shape="Sphere")
            if key=="Tea":
                for u in (-4.2,4.2):
                    for z,h,width in ((.5,1,.13),(1,.11,1.31)):
                        part(u,3.54,z,width,width,h,"Wood",shape="Cylinder")
                    for side in (-1,1):
                        part(u+.94*side,3.54,.34,.58,.54,.67,"BWIron")
                        part(u+1.18*side,3.54,.89,.12,.58,.61,"Wood")
        elif not backdrop:
            for s in (-1,1):
                rail(*local(s*w*.29,2.21),w*.39,angle)
                part(s*w*.29,1.88,.39,w*.37,.56,.76,"BWHedge")

    def row(left,right,line,angle,shops=False,backdrop=False):
        count=max(1,round((right-left)/18))
        w=(right-left)/count
        for i in range(count):
            mid=left+(i+.5)*w
            if angle in (0,180): terrace(mid,line,w,angle,shops,backdrop)
            else: terrace(line,mid,w,angle,shops,backdrop)

    for i,(l,r) in enumerate(zip(xs,xs[1:])):
        for j,(t,b) in enumerate(zip(ys,ys[1:])):
            x,y=(l+r)/2,(t+b)/2
            box(x,y,.06,r-l-11.65,b-t-11.65,.12,"BWPath",True)
            for s in (-1,1):
                box(x,y+s*((b-t)/2-5.92),.124,r-l-11.6,.18,.089,"BWTrim")
                box(x+s*((r-l)/2-5.92),y,.124,.18,b-t-11.6,.089,"BWTrim")
            for u in range(l+16,r-11,19):
                for v in (t+7.3,b-7.3):
                    if (i,j)==(1,2) and abs(u-842)<22: continue
                    if (i,j)==(0,2) and abs(u-690)<10: continue
                    if (u-l-16)%38==0: lamp(u,v)
                    else: tree(u,v,rng.uniform(6,9))
            for v in range(t+20,b-12,22):
                for u in (l+7.6,r-7.6):
                    if (i,j)==(0,2) and 23<v<62: continue
                    if (v-t-20)%44==0: tree(u,v,8.5)
                    else: lamp(u,v)
            if (i,j) in ((1,2),(2,3)): continue
            row(l+12,r-12,t+12,180,i==2 and j==2)
            if (i,j)!=(0,2):
                row(l+12,r-12,b-12,0,i==2 and j==1)
            else:
                continue
            for u,a in ((l+12,90),(r-12,-90)):
                row(t+27,b-27,u,a,i==2 and j==2)
            if b-t>115:
                row(l+30,r-30,y,0,False,True)
    # Opposite street walls hide the ends of the first playable grid.
    for a,b in zip(ys,ys[1:]):
        row(a+8,b-8,629,-90,False,True)
        row(a+7,b-7,1122,90,False,True)
    for a,b in zip(xs,xs[1:]):
        row(a+7,b-7,-340,0,False,True)
        row(a+7,b-7,250,180,False,True)
    for y in ys:
        for x in (620,1120):
            if x==620 and y==-100: continue
            box(x,y,.67,.91,14,1.34,"BWGranite",True)
            for j in range(-5,6,2): box(x,y+j,1.46,1,.62,.27,"Pale")
    for x in xs:
        for y in (-343,252):
            box(x,y,.71,14,.86,1.42,"BWGranite",True)
            for j in range(-5,6,2): box(x+j,y,1.49,.62,1,.24,"Pale")
    # Keep the customs approach open through the western return.
    for y in (-110,-90):
        box(627,y,4.52,1,1,9.04,"BWAshlar",True)
    box(627,-100,8.41,1.3,21,3.54,"BWIron")
    placard(626.31,-100,8.4,19.5,"Entry",90)
    placard(627.69,-100,8.4,19.5,"West",-90)

    # Central Square: flanking arcades, civic hall, clock lantern, terrace and fountain.
    row(-86,92,768,90)
    row(-86,92,919,-90)
    row(783,904,93,0)
    for s in (-1,1):
        for v in range(-76,86,17):
            tree(842+s*41,v,9.6)
            lamp(842+s*35,v)
            bench(842+s*31,v)
        for v in (-70,-36,53):
            box(842+s*47,v,.32,16,24,.43,"BWHedge",True)
        x=842+s*57
        box(x,7,9,23,126,18,"BWAshlar",True)
        box(x,7,18.3,24,127,.77,"BWTrim")
        for v in range(-53,69,5):
            box(x-s*12,v,3,1.5,4.24,6,"BWGlass")
            box(x-s*12,v,5.86,4.27,4.27,1.5,"BWGlass",shape="Cylinder",pitch=90)
            for z in (10,15):
                box(x-s*11.6,v,z,.46,2.4,3.3,"BWGlass")
                box(x-s*11.9,v,z,.18,.15,3.3,"BWTrim")
    for x in (819,865):
        box(x,14,10,19,28,20,"BWGranite",True)
        box(x,14,20.44,20,29,.92,"BWTrim")
        for u in range(-7,9,4):
            for z in (4,10,16):
                box(x+u,-.28,z,2.5,.57,4.4,"BWGlass")
                box(x+u,-.62,z,.19,.15,4.5,"BWTrim")
    box(842,10,12,30,31,24,"BWAshlar",True)
    for i in range(7):
        box(842,-9-i*.62,1.04-i*.141,34+i*.62,6,.29,"BWTrim",True)
    for x in range(828,858,4):
        pole(x,-10,1.15,14.4,1.49,"BWTrim",True)
        for z in (1.24,14.1,14.67):
            pole(x,-10,z,.61,2.12,"BWGranite")
        box(x,-5.7,7,2.9,.51,12,"BWIron")
        box(x,-5.95,9,1.6,.41,7,"BWLit")
    for z,w in ((15.6,35),(19.64,36),(23.8,31)):
        box(842,-6,z,w,12,.87,"BWTrim")
    box(842,-6,17.6,33,11,3.6,"BWGranite")
    placard(842,-11.57,17.59,17.66,"Hall",180)
    box(842,6,30,11,12,18,"BWAshlar",True)
    box(842,6,39.2,12.5,13,.75,"BWIron")
    box(842,6,41.8,14,14,5.3,"BWRoof",shape="Cone")
    pole(842,6,44,4,.25,"BWIron")
    for y,d,m in [(-.22,7.36,"BWIron"),(-.34,6.86,"BWLit")]:
        box(842,y,33,d,d,.24,m,roll=90,shape="Cylinder")
    for j in range(12):
        a=j*pi/6
        box(842+sin(a)*2.92,-.55,33+cos(a)*2.92,.17,.14,.58,"BWIron",pitch=-30*j)
    beam(842,-.66,33,840.1,-.66,34,.21,"BWIron")
    beam(842,-.66,33,843.62,-.66,35.17,.14,"BWIron")
    for z,h,w,m in [(.12,.77,15,"BWGranite"),(.9,.06,14.1,"BWWater"),(.97,2.48,1.28,"BWTrim"),
                    (3.4,.33,5.1,"BWGranite"),(3.75,.09,4.77,"BWWater"),(3.8,1.48,.57,"BWTrim")]:
        pole(842,-31,z,h,w,m,m=="BWGranite")
    for i in range(18):
        a=i*pi/9
        beam(842+2.35*sin(a),-31+2.35*cos(a),3.64,842+3.1*sin(a),-31+3.1*cos(a),.91,.068,"BWWater")
    for u in (829,855):
        box(u,-48,.145,.35,77,.048,"BWGranite")
    for v in (-82,-68,-54,-40,-26):
        box(842,v,.145,26,.36,.046,"BWGranite")
    for u in (823,861):
        for v in (-79,-47,-19):
            bench(u,v)
            lamp(u-2,v)
    # A hedged promenade, oblique paths and a bandstand in the southeast.
    box(1019,170,.15,140,99,.09,"BWLawn")
    for u in (-1,1):
        for v in (-1,1):
            box(1019+u*32,170+v*19,.47,26,2,.61,"BWHedge")
            for j in range(11):
                box(1008+2.2*j+u*32,170+v*19,.84,1.52,1.9,.45,"BWLeaves",shape="Sphere")
    for yaw in (-31,31):
        box(1019,170,.217,154,4.3,.07,"BWPath",yaw=yaw)
    for yaw in (0,90):
        box(1019,170,.22,144 if not yaw else 110,4.7,.095,"BWPath",yaw=yaw)
    for i in range(40):
        a=i*pi/20
        x=1019+cos(a)*55
        y=170+sin(a)*35
        tree(x,y,rng.uniform(6.6,11.9))
        if i%4==0:
            bench(x,y-3)
            lamp(x-2,y-3)
    for i in range(8):
        a=i*pi/4
        pole(1019+6*cos(a),170+6*sin(a),.6,5.1,.31,"BWIron",True)
    pole(1019,170,.14,.58,15,"BWTrim",True)
    box(1019,170,7.15,18,18,4,"BWRoof",shape="Cone")
    for u in (970,1068):
        box(u,116,1.42,11,.5,2.46,"BWIron",True)
        placard(u,115.68,1.42,10.7,"Park",180)
    for v in (-83,-64,-47):
        for x in (831,853):
            box(x,v,.26,6,6,.38,"BWGranite")
            box(x,v,.71,5.51,5.51,.66,"BWHedge")
            lamp(x,v)
    for u in range(646,1111,24):
        if min(abs(u-x) for x in xs)>14:
            box(u,-96,.019,3.8,1.11,1,"Puddle",shape="Pool")
    # Motor court has usable parking lanes and a sheltered booth.
    flat(697,41,88,103,"BWRoad",.14)
    for x in range(662,739,13):
        for j in range(12):
            flat(x,21+3.26*j,6.28,.099,"BWTrim",.17)
    box(689,78,2.22,19,8,4.44,"BWAshlar",True)
    box(689,73.85,2.26,16,.39,1.74,"BWGlass")
    box(689,77,4.57,22,12,.59,"BWIron")
    placard(689,70.88,4.61,11,"Parking",180)
    for x in (669,714):
        for y in (-26,80): tree(x,y,8)
