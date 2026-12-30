"""Road centrelines, civil works and workers' housing. All distances in district metres."""
from math import hypot, atan2, degrees, cos, sin, ceil
from random import Random

# Endpoints, road width and relative level. Also saved on AGornStreetPlan for Slate and route tests.
streets = []
lights = []
# (crossing centre, direction of travel, deck height). The east bore runs under the border road.
crossings = [(-340,-320,0,9), (0,320,0,8), (-590,0,90,9),
             (0,-510,0,-9), (-340,510,0,-9), (-340,0,90,-9), (453,-100,90,-9)]


def route(w,*nodes):
    for (x,y),(a,b) in zip(nodes,nodes[1:]):
        streets.append(((x,y,0),(a,b,0),w,0))


def plan():
    for t in (-190,0,190):
        route(7,(t,-190),(t,190))
        route(7,(-190,t),(190,t))
    for t in (-100,100):
        route(4.4 if t<0 else 5.8,(-190,t),(0,t))
        route(5.8,(0,t),(190,t))
    for x in (-124,-65):
        route(4.2,(x,-171),(x,-114))
    route(6,(-100,0),(-100,190))
    for y in (37,85,115,157):
        route(6,(-175,y),(-21,y))
    route(6,(100,56),(100,142))
    route(18,(190,-100),(540,-100),(578,-100))

    # Fast outer circuit with changing radii and two S bends, closed under the east highway.
    route(14,(453,80),(453,190),(487,267),(496,320),(466,425),(466,510),
          (450,579),(389,650),(313,690),(190,700),(90,726),(0,730),(-168,700),
          (-340,716),(-512,730),(-590,708),(-701,651),(-773,565),(-793,510),
          (-810,406),(-788,320),(-766,245),(-775,190),(-811,80),(-816,0),
          (-785,-132),(-783,-190),(-816,-320),(-811,-423),(-775,-510),
          (-706,-621),(-590,-694),(-458,-724),(-340,-700),(-200,-731),
          (-91,-737),(0,-720),(126,-693),(190,-698),(275,-722),(340,-716),
          (424,-659),(470,-568),(479,-510),(453,-320),(453,-280))
    for side in (-1,1):
        route(11,(-783 if side<0 else -775,side*190),(-190,side*190))
        route(11,(190,side*190),(340,side*190))
        route(10,(-590,side*180),(-590,side*320),(-607,side*392),
              (-596,side*446),(-590,side*510),(-590,708 if side>0 else -694))
        route(9,(190,side*190),(223,side*247),(213,side*280),(190,side*320),
              (190,side*510),(190,side*(700 if side>0 else 698)))
        route(11,(0,side*190),(0,side*(730 if side>0 else 720)))
        route(9,(340,side*190),(340,side*320),(315,side*390),(315,side*446),
              (340,side*510),(313,690) if side>0 else (340,-716))
    route(11,(-816,0),(-190,0))
    route(10,(190,0),(340,0),(371,41),(371,114),(340,190),(453,190))
    route(10,(-340,-180),(-340,-700))
    route(10,(-340,180),(-340,716))
    route(11,(-816,-320),(-520,-320))
    route(11,(-160,-320),(453,-320))
    route(12,(-788,320),(-180,320))
    route(12,(180,320),(496,320))
    route(11,(-775,-510),(-180,-510))
    route(11,(180,-510),(479,-510))
    route(11,(-793,510),(-520,510))
    route(11,(-160,510),(466,510))

    # Oblique local routes give the driver choices between the through streets.
    route(8,(-590,-510),(-486,-456),(-407,-460),(-340,-510),(-254,-624),(-200,-731))
    route(9,(-811,-423),(-684,-401),(-590,-320),(-504,-236),(-340,-190))
    route(8,(0,-320),(71,-373),(147,-446),(208,-510),(260,-559),(340,-570))
    route(9,(-775,190),(-701,128),(-693,-38),(-730,-120),(-783,-190))
    route(8,(-590,320),(-490,374),(-384,383),(-274,356),(-190,320))
    route(9,(0,510),(111,463),(190,393),(270,412),(340,510))
    route(8,(-701,651),(-590,598),(-478,648),(-340,618),(-126,615),(0,666),(190,587),(313,690))


def crossing_geometry(box,beam,flat,cx,cy,angle,height):
    high = height>0
    def point(u,v,z):
        return (cx-v,cy+u,z) if angle else (cx+u,cy+v,z)
    def slab(u,v,z,l,w,h,m,solid=False,yaw=0,**kw):
        box(*point(u,v,z),l,w,h,m,solid,yaw+angle,**kw)
    def girder(u,v,z,a,b,c,r,m):
        beam(*point(u,v,z),*point(a,b,c),r,m)
    def grade(t):
        f=min(1.,(180-abs(t))/120.)
        return height*f*f*(3-2*f)
    for u in range(-180,180,12):
        z,end=grade(u),grade(u+12)
        dz=end-z
        pitch=degrees(atan2(dz,12))
        length=hypot(12,dz)
        mid=(z+end)*.5
        streets.append((point(u,0,z),point(u+12,0,end),11,1 if high else -1))
        # Offset the centre along the local normal. Keep the wheel-contact line continuous.
        def section(v,up,width,thick,paint,solid=False):
            slab(u+6-up*dz/length,v,mid+up*12/length,length+.035,width,thick,paint,solid,pitch=pitch)
        section(0,-.32,14,.64,"Wet",True)
        slab(u+6,0,mid+.019,5,.14,.012,"Amber",pitch=pitch)
        for s in (-1,1):
            section(5.48*s,.019,.15,.012,"Pale")
            section(6.43*s,.56,.95,1.15,"Concrete",True)
            section(6.43*s,1.24,.32,.28,"Steel")
            slab(u+6,5.91*s,mid+.82,.64,.08,.23,"Enamel",pitch=pitch)
            if high:
                section(6.4*s,-.92,.94,1.15,"Rust")
                if 20<abs(u+6)<138 and u%36==0:
                    slab(u,5.3*s,z*.5-1,2.4,2.4,z,"PanelGrey",True)
                    slab(u,0,z-1.6,2.9,14.4,1.1,"Steel")
            else:
                # The transverse street above the covered section must stay flush.
                cap=-.3 if abs(u+6)<60 else 1.4
                base=min(z,end)-1
                slab(u+6,6.88*s,(base+cap)*.5,12,.87,cap-base,"Concrete",True)
                if abs(u+6)<60:
                    section(s*6.28,3,.14,.39,"Red")
                    for h in (4.1,4.52):
                        section(s*6.18,h,.23,.22,"Rust")
        if abs(u+6)<60:
            if high:
                for s in (-1,1):
                    girder(u,s*6.4,height+1,u+12,s*6.4,height+10,.53,"Steel")
                    girder(u,s*6.4,height+10,u+12,s*6.4,height+1,.47,"Rust")
                    slab(u+6,s*6.4,height+10,12,.92,.97,"Charcoal")
                girder(u,-6.4,height+10,u+12,6.4,height+10,.33,"Rust")
            else:
                slab(u+6,0,-.57,12,14,1.14,"Wet",True)
                slab(u+6,0,height+7.61,12,13,.83,"Charcoal")
                for s in (-1,1):
                    slab(u+6,4*s,height+7.05,8,.35,.15,"Warm")
            lights.append((*point(u+6,0,height+5.35),95 if high else 74,14))
    for u in range(-60,61,12):
        h=10 if high else 6.84
        for s in (-1,1):
            slab(u,s*6.35,height+h/2,.67,.67,h,"Steel")
            girder(u,s*6.35,height+h-2.8,u,s*3.5,height+h,.5,"Steel")
            slab(u,s*5.96,height+2.25,.68,.09,1.7,"Red",pitch=4)
        slab(u,0,height+h,.92,14,.72,"Steel")
        slab(u,0,height+h-.45,.79,2,.13,"Lamp")
    for s in (-1,1):
        # Signs face the approaching car on both ends.
        u=60*s
        z=height+8.8 if high else -.78
        slab(u,0,z,1.2,15,2.56,"Charcoal")
        if not high:
            slab(u-s*.42,0,.57,.72,14,1.14,"Concrete",True)
        index=1+crossings.index((cx,cy,angle,height))
        slab(u+s*.65,0,z,14.7 if high else 12.62,2.4,1,"Span%02d"%index,yaw=-90*s,roll=90,shape="Plane")
        for i in (-1,1):
            slab(u+s*.62,0,z+1.25*i,.2,15.2,.09,"Rust")
            slab(u+s*.85,i*4.8,z+1.38,.67,2.1,.18,"Steel")
            slab(u+s*.97,i*4.8,z+1.27,.33,1.9,.05,"Warm")
        for t in range(72,174,24):
            y=(6.55 if t%48 else -6.55)
            z=grade(t)
            slab(s*t,y,z+3.75,.18,.18,7.5,"Rust",pitch=s*2.7)
            girder(s*t,y,z+6.6,s*t,y*.56,z+7.4,.15,"Steel")
            slab(s*t,y*.56,z+7.35,.67,1.55,.14,"Lamp")
            lights.append((*point(s*t,y*.56,z+7.1),125,14))


def ground(box):
    # Cut the four trenches out of the street plane. Each roof carries the transverse road.
    # Keep one uninterrupted pad under the original district and its ring.
    box(0,0,-.3,506,506,.6,"Wet",True)
    tiles=[(-920,-830,-253,830),(253,-830,720,830),
           (-253,-830,253,-253),(-253,253,253,830)]
    for x,y,angle,h in crossings:
        if h>0:
            continue
        w,d=(7,180) if angle else (180,7)
        clipped=[]
        for a,b,c,e in tiles:
            left,right=max(a,x-w),min(c,x+w)
            top,bottom=max(b,y-d),min(e,y+d)
            if left>=right or top>=bottom:
                clipped.append((a,b,c,e))
                continue
            clipped.extend([(a,b,left,e),(right,b,c,e),(left,b,right,top),(left,bottom,right,e)])
        tiles=clipped
    for a,b,c,d in tiles:
        # Bound box extents to keep Chaos sweep precision at street level.
        nx,ny=ceil((c-a)/260),ceil((d-b)/260)
        for i in range(nx):
            for j in range(ny):
                w,h=(c-a)/nx,(d-b)/ny
                box(a+(i+.5)*w,b+(j+.5)*h,-.33,w,h,.66,"Wet",True)


def clearance(x,y,wx,wy,ignore=None,extra=0):
    # Separating axes for an axis-aligned footprint and each oriented street.
    for road in streets:
        if road is ignore:
            continue
        (a,b,_),(c,d,_),w,level=road
        r=(8 if level else w*.5)+extra
        if x+wx+r<min(a,c) or x-wx-r>max(a,c) or y+wy+r<min(b,d) or y-wy-r>max(b,d):
            continue
        dx,dy=c-a,d-b
        if abs((x-a)*dy-(y-b)*dx)<=abs(dy)*wx+abs(dx)*wy+r*hypot(dx,dy):
            return False
    return True


def streetscape(box,beam,flat,rng):
    for road in streets:
        (x,y,_),(a,b,_),width,level=road
        if level or width<8 or width>15:
            continue
        angle=atan2(b-y,a-x)
        yaw=degrees(angle)
        length=hypot(a-x,b-y)
        def xy(t,side):
            return (x+t*cos(angle)-side*sin(angle),y+t*sin(angle)+side*cos(angle))
        for t in range(6,int(length)-3,9):
            if clearance(*xy(t,0),1,1,road):
                flat(*xy(t,0),4,.16,"Amber" if width>=11 else "Pale",.021,yaw)
            s=rng.choice((-1,1))
            flat(*xy(t,s*rng.uniform(.8,width*.42)),rng.uniform(1,4),rng.uniform(.24,1.3),"Tar",.012,yaw+rng.randint(-6,6))
            for s in (-1,1):
                # Leave the curb open at the three landmark approaches.
                edge=width*.5
                if not clearance(*xy(t,s*(edge+.6)),5,5,road,1.5):
                    continue
                flat(*xy(t,s*(edge-.2)),8.75,.14,"Pale",.018,yaw)
                a1,b1=xy(t,s*(edge+1))
                if ((abs(a1-255)<9 and 514<b1<519) or (abs(a1+430)<8 and -519<b1<-514)
                        or (5<a1<9 and abs(b1-320)<10)):
                    if width!=14:
                        rng.random()
                    if (t-6)%45==0 and s==1:
                        rng.uniform(-3,3)
                    continue
                box(*xy(t,s*(edge+1)),.064,8.97,1.84,.13,"Walk",True,yaw)
                box(*xy(t,s*(edge+.08)),.09,8.95,.19,.18,"Concrete",True,yaw)
                if width==14 or rng.random()<.24:
                    box(*xy(t,s*(edge+.6)),.55,8.68,.74,.91,"Concrete",True,yaw)
                    box(*xy(t,s*(edge+.6)),1.08,8.78,.41,.19,"Steel",False,yaw)
                    for dx in (-3,3):
                        box(*xy(t+dx,s*(edge+.18)),.68,.38,.07,.29,"Enamel",False,yaw)
                if (t-6)%45==0 and s==1:
                    p=xy(t,edge+1.6)
                    q=xy(t,edge-1.6)
                    box(*p,3.8,.19,.21,7.6,"Steel",True,yaw,roll=rng.uniform(-3,3))
                    beam(*p,7.4,*q,8,.18,"Steel")
                    box(*q,7.87,1.35,.67,.19,"Lamp",yaw=yaw)
                    if width>=11:
                        lights.append((*q,7.6,136,15))
                if width==14 and (t-6)%27==0:
                    # Raised red reflectors and diagonal warning cuts along the outer highway.
                    box(*xy(t,s*(edge+.6)),1.62,.17,.22,1.44,"Charcoal",False,yaw,pitch=5*s)
                    box(*xy(t,s*(edge+.6)),2.24,.24,.31,.43,"Red",yaw=yaw)
                    for j in range(3):
                        flat(*xy(t+j*.86,s*(edge-.95)),1.23,.22,"Amber",.026,yaw+s*49)
        # Uneven cables and disused pipe galleries enclose local streets.
        for t in range(38,int(length)-14,91):
            off=width*.5+2.6
            if not all(clearance(*xy(t,s*off),2,2,road) for s in (-1,1)):
                continue
            h=rng.uniform(8.7,12.5)
            for s in (-1,1):
                box(*xy(t,off*s),h*.5,.41,.42,h,"Steel",True,yaw)
                for k in range(3):
                    beam(*xy(t+k*.35,off*s),h-k*.45,*xy(t+k*.35,0),h-1.6-k*.5,.065,"Charcoal")
            if width>10:
                box(*xy(t,0),h,1.7,2*off+1,.75,"Rust",yaw=yaw,roll=-1)
                for i in (-1,1):
                    box(*xy(t,i*off*.8),h-.6,.77,.94,.33,"Red",yaw=yaw)


def housing(box,pole,rng):
    # Repeated tenements share a single window ribbon per floor, divided by facade ribs.
    # Fit the largest possible house on each lot, leaving the full road corridor open.
    from GornLandmarks import reserved
    emit=(box,pole)
    skip=lambda *args,**kwargs: None
    detail=Random(72)
    for x in range(-843,517,38):
        for y in range(-765,776,32):
            if abs(x)<269 and abs(y)<269 or x>242 and abs(y+100)<80:
                continue
            for w,d in [(34,28),(24,24),(16,19),(13,13)]:
                if clearance(x,y,w/2,d/2,extra=3.1):
                    break
            else:
                continue
            # Consume the same random choices on reserved lots to preserve neighbouring blocks.
            box,pole=(skip,skip) if reserved(x,y,w,d) else emit
            floors=rng.choice([4,5,6,7,9,10,12])
            if abs(x)>750 or abs(y)>670:
                floors+=4
            height=floors*3.1+1.5
            material=rng.choice(["Panel","PanelGrey","PanelGrey","Brick","DarkBrick","Concrete"])
            box(x,y,height/2,w,d,height,material,True)
            box(x,y,height,w+.83,d+.85,.65,"Charcoal")
            box(x,y,1.42,w+.28,d+.28,2.84,"DarkBrick")
            box(x,y,height+1.46,w*.48,d*.67,2.57,"Steel")
            for j in range(1,floors+1):
                z=j*3.1
                box(x,y,z,w+.14,d+.14,1.47,"Window")
                if rng.random()<.35:
                    box(x+rng.choice([-1,1])*w*.22,y,z,1.33,d+.21,1.25,"Warm")
            for i in range(-int(w/2)+2,int(w/2),3):
                box(x+i,y,height*.5,1.03,d+.53,height,material)
            for i in range(-int(d/2)+2,int(d/2),3):
                box(x,y+i,height*.5,w+.52,.93,height,material)
            for s in (-1,1):
                box(x,y+s*d*.5,1.32,2.1,.69,2.64,"Charcoal")
                box(x,y+s*(d*.5+.58),2.73,3.4,1.82,.29,"Steel")
                if rng.random()<.32:
                    box(x,y+s*(d*.5+.78),2.51,.85,.53,.12,"Warm")
                box(x+s*w*.5,y,1.34,.66,3.6,2.68,"Steel")
                if d>19 and rng.random()<.48:
                    box(x+s*(w*.5+.35),y+5,6.35,.44,3.2,6.4,"Charcoal")
                    box(x+s*(w*.5+.6),y+5,6.35,3,6,1,"Decree"+str(rng.randrange(4)),yaw=-90*s,roll=90,shape="Plane")
            if rng.random()<.46:
                pole(x-3,y+1,height,6,.22,"Rust")
                box(x-3,y+1,height+5,.09,3,.12,"Steel")
            if rng.random()<.22:
                box(x,y,height+3,.52,.52,.56,"Red")
            # Fire balconies, leaking downpipes and mismatched repairs break up the standard plan.
            side=detail.choice((-1,1))
            if w>=24:
                for j in range(2,min(floors,7)):
                    z=j*3.1-1
                    box(x+w*.28,y+side*(d/2+.63),z,4.6,1.68,.22,"Concrete")
                    box(x+w*.28,y+side*(d/2+1.4),z+.53,4.64,.18,.98,
                        detail.choice(["Rust","Steel","PanelGrey"]),roll=detail.uniform(-4,4))
                pole(x-w*.4,y+side*(d/2+.42),0,height,.23,"Rust")
            if d>=19:
                box(x+side*(w/2+.52),y-4,4.5,1.3,4.1,9,"DarkBrick")
                box(x+side*(w/2+.66),y-4,9.3,1.9,4.5,.51,"Steel")
                box(x+side*(w/2+1.22),y-4,4.3,.19,2.7,7.2,"Charcoal")
                box(x+side*(w/2+1.32),y-4,6.6,.11,1.63,.67,"Warm" if detail.random()<.17 else "Rust")


def boundary(box,beam,pole):
    # Retaining wall, sloping supports and red beacons. The eastern break meets the checkpoint wings.
    for x,y,dx,dy,count in [(-870,-796,1,0,70),(-870,796,1,0,70),
                             (-870,-796,0,1,80),(530,-796,0,1,32),(530,-36,0,1,42)]:
        for i in range(count):
            a,b=x+dx*(10+i*20),y+dy*(10+i*20)
            angle=90*dy
            h=10+i%3*.38
            box(a,b,h*.5,20.05,3,h,"Concrete",True,angle)
            box(a,b,h,20.2,3.56,.94,"Steel",yaw=angle)
            box(a,b,4,20.1,3.12,.42,"Red",yaw=angle)
            for side in (-1,1):
                beam(a+side*dy*5,b+side*dx*5,0,a,b,12,1.4,"Steel")
            if i%4==0:
                box(a,b,10,6,6,20,"DarkBrick",yaw=angle)
                box(a,b,18,7,7,1.88,"Window",yaw=angle)
                box(a,b,20,7.9,7.9,.76,"Charcoal",yaw=angle)
                pole(a,b,20,6,.21)
                pole(a,b,26,.76,.53,"Red")
    for y in (-163,-32):
        box(538,y,5,19,3,10,"Concrete",True)


def build(box,beam,pole,flat):
    rng=Random(513)
    plan()
    ground(box)
    for crossing in crossings:
        crossing_geometry(box,beam,flat,*crossing)
    streetscape(box,beam,flat,rng)
    housing(box,pole,rng)
    boundary(box,beam,pole)
