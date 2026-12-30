"""Roadside landmarks. Keep the two Cinder bridge piers and all three roads clear."""
from math import hypot, degrees, atan2
from random import Random

lots=((10,298,57,342),(-473,-588,-386,-519),(201,519,308,599))
barrels=((14,315),(21,326),(31,316),(35,329))


def reserved(x,y,w,d):
    return any(x+w/2>a and x-w/2<b and y+d/2>c and y-d/2<e for a,c,b,e in lots)


def build(box,beam,pole,flat):
    rng=Random(807)

    def paint(x,y,z,width,height,material,yaw=0):
        box(x,y,z,width,height,1,material,shape="Plane",roll=90,yaw=yaw)

    # The Undercroft. Two quarter pipes bent up in strips, with coping along each lip.
    flat(32,320,43,34,"Walk",.03)
    for side in (-1,1):
        y=320+side*13
        box(30,y,2.4,39,.45,4.8,"Concrete",True)
        for j in range(3):
            paint(17+12*j,y-side*.26,2.37,10,4.2,"Tag"+str((j+side)%3),180 if side>0 else 0)
        box(17,320+side*6,2.85,.36,.33,5.7,"Rust",True)
        beam(17,320+side*6,5.28,22,320+side*6,.04,.22,"Steel")
        for i in range(6):
            box(17,320+side*6,i*.4+.23,.38,.35,.19,"Amber" if i%2 else "Charcoal")
    box(17,320,5.45,.42,12.6,2.15,"Steel")
    paint(16.76,320,5.45,12.3,2.05,"Park",90)
    for j in range(3):
        box(47,320+(j-1)*9,2.55,.65,9,5.1,"PanelGrey",True)
        paint(46.65,320+(j-1)*9,2.6,8.7,3.8,"Tag"+str(j),90)
    for x,y,s in [(24,311,-1),(24,329,1),(40,320,1)]:
        path=[(0,.05),(1.6,.24),(2.8,.66),(3.6,1.43),(4,2.47)]
        for (a,b),(c,d) in zip(path,path[1:]):
            box(x+s*(c+a)/2,y,(b+d)/2-.09,hypot(c-a,d-b)+.04,6,.19,"PanelGrey",True,
                pitch=s*degrees(atan2(d-b,c-a)))
        box(x+s*4.85,y,1.22,1.72,6,2.44,"DarkBrick",True)
        beam(x+s*4,y-3,2.52,x+s*4,y+3,2.52,.11,"Tin")
    for j in range(7):
        box(28.6+.44*j,322,.1*(j+1),.45,5,.2*(j+1),"Concrete",True)
    for y in (320,324):
        for i in (0,1.5,3):
            pole(28.4+i,y,.13+i*.43,.87,.07,"Rust")
        beam(28.4,y,1,31.4,y,2.29,.085,"Tin")
    for x,y in barrels:
        pole(x,y,0,.94,.71,"Rust",True)
        for z in (.08,.29,.71,.92):
            pole(x,y,z,.045,.748,"Charcoal")
        for a in range(0,180,60):
            paint(x,y,1.52,1.1,1.32,"BarrelFire",a)
        pole(x,y,.951,.018,.65,"Warm")
        for i in range(3):
            box(x+.16*i,y,2.3+i*.93,.8+i*.35,.8+i*.35,1.7,"Smoke",shape="Sphere")
    for _ in range(30):
        flat(rng.uniform(12,46),rng.uniform(309,331),.19,.28,"Cream",.048,rng.randrange(180))

    # St. Jude. A surviving ward, a central stairwell and the exposed floors of the east wing.
    for j in range(11):
        x=-465+j*7
        floors=[4,5,5,5,5,7,7,5,4,2,1][j]
        y=-536 if j in (0,1,5,6,9,10) else -541
        box(x,y-12,2*floors,7,24,4*floors,"Plaster" if j%3 else "PanelGrey",True)
        box(x,y+.12,1,7,.28,2,"DarkBrick")
        for f in range(floors):
            z=f*4+2.35
            box(x,y+.18,z+1.6,7,.48,.28,"Concrete")
            for dx in (-1.6,1.6):
                box(x+dx,y+.19,z,2.21,.25,2.3,"Window" if rng.random()<.86 else "Warm")
                box(x+dx,y+.41,z-1.11,2.45,.6,.18,"PanelGrey")
                for k in range(-2,3):
                    box(x+dx+.45*k,y+.38,z,.066,.09,2.4,"Steel")
                for h in (-.68,.7):
                    box(x+dx,y+.4,z+h,2.14,.11,.08,"Steel")
                if rng.random()<.22:
                    box(x+dx,y+.52,z,2.63,.18,.33,"Wood",pitch=rng.choice((-21,28)))
        box(x,y-11.9,4*floors+.2,7.15,25,.4,"Charcoal")
        if j>=8:
            # Exposed concrete posts still carry the broken edge of the next floor.
            box(x-3.5,y,4*floors+1.96,.6,.7,4.14,"PanelGrey")
            for k in range(7):
                pole(x+rng.uniform(-3,3),y-1,4*floors,rng.uniform(1,3.5),.084,"Rust")
            beam(x-3.5,y,4*floors+4,x+4,y-.6,4*floors,.65,"PanelGrey")
    for i in range(48):
        box(rng.uniform(-410,-390),rng.uniform(-536,-524),rng.uniform(.24,1.1),
            rng.uniform(1,4),1.25,1.15,rng.choice(("Brick","PanelGrey","Concrete")),True,
            yaw=rng.randrange(180),pitch=rng.uniform(-29,29))
    for x in (-438,-422):
        beam(x,-529,5.55,x,-536,5.55,.55,"Steel")
        pole(x,-529,0,5.7,.58,"Concrete",True)
        box(x,-529,3,.65,.65,.89,"Red")
    for x in (-432,-428):
        box(x,-535,2.45,3.87,.63,4.9,"Steel",True)
        for a in (21,-25):
            box(x,-534.57,2.4,4.36,.16,.41,"Wood",pitch=a)
    box(-430,-532,5.73,19,10,.64,"Concrete")
    box(-430,-527,7.12,18.3,.52,3.25,"Steel")
    paint(-430,-526.7,7.12,18,3,"Ward")
    box(-426.5,-535.62,21,10,.55,10,"Charcoal")
    for w,h in [(2.36,8),(8,2.36)]:
        box(-426.5,-535.2,21,w,.38,h,"Red")
    for j in range(3):
        beam(-451,-539,20-j,-442,-534,11-j,.08,"Charcoal")
        beam(-442,-534,11-j,-430,-535,23-j,.08,"Charcoal")
    for x in (-456,-448,-440,-420,-412):
        flat(x,-526,.13,9,"Pale",.045)
    for i in range(6):
        flat(-430,-525+i*.72,1.7+i*.41,.36,"Amber",.044)

    # Ironhold. A double row of cell blocks behind the sally port and watchtowers.
    for y in (553,581):
        box(255,y,9,83,17,18,"DarkBrick",True)
        box(255,y,18,85,19,.62,"Steel")
        for x in range(216,296,3):
            for f in range(5):
                box(x,y-8.57,2+3.45*f,1.34,.16,1.45,"Warm" if rng.random()<.13 else "Window")
                for k in (-.31,.31):
                    box(x+k,y-8.7,2+3.45*f,.095,.15,1.53,"Charcoal")
        for x in (216,251,288):
            pole(x,y,18,4,3.8,"Rust")
            pole(x,y,22,.55,4,"Tin")
    for s in (-1,1):
        box(255+s*45,558,4,1.7,65,8,"PanelGrey",True)
        box(255+s*26,526,4,38,1.8,8,"Concrete",True)
        for i in range(10):
            x=255+s*(7+4*i)
            box(x,524.88,4,.65,.82,8.6,"Steel")
            beam(x,526,8,x,524.45,9.95,.16,"Rust")
            if i%3==0:
                paint(x+s*2,524.99,4,1.9,3.8,"Decree1",180)
        for i in range(4):
            box(255+26*s,525.8-.38*i,8.17+.5*i,38,.071,.071,"Charcoal")
        for i in range(52):
            x=255+s*(7+.72*i)
            beam(x,524.87,8.6,x+s*.73,525,9.62,.043,"Steel")
            beam(x,525,9.62,x+s*.73,524.87,8.6,.043,"Steel")
        for x,y in [(255+s*18,527),(255+s*44,570)]:
            box(x,y,7.2,5.6,6,14.4,"PanelGrey",True)
            box(x,y,14.6,8,8,.8,"Steel")
            box(x,y,16,6.8,6.8,2,"Warm")
            for a in range(-3,4):
                box(x+a,y-3.5,16,.21,.23,2.1,"Charcoal")
            box(x,y,17.42,8,8,.94,"Steel")
            pole(x,y,17.8,4,.14,"Rust")
            pole(x,y,21.8,.58,.34,"Red")
            for h in (6,10,12):
                box(x,y-3.1,h,.56,.27,1.4,"Window")
            box(x,y-4,14,.86,.54,.49,"Lamp",roll=-29)
    box(255,527,4,14,1.5,8,"Charcoal",True)
    for i in range(-14,15):
        box(255+i*.48,526,4,.135,.32,8,"Tin")
    for z in (1,3,7):
        box(255,525.78,z,14,.31,.34,"Steel")
    for s in (-1,1):
        beam(255,525.6,1,255+s*6.88,525.6,7,.25,"Rust")
        box(255+s*7,525.38,4,1.33,1.5,8,"Steel",True)
        box(255+s*7,524.49,5,.73,.4,1.2,"Red")
        for i in range(4):
            box(255+s*(5+i*2.7),521,.6,2.8,.91,1.2,"Concrete",True)
            for k in (-.91,0,.91):
                box(255+s*(5+i*2.7)+k,520.5,.65,.52,.11,1.08,"Amber",pitch=23)
    box(255,525,9,19,1,3.56,"Steel")
    paint(255,524.44,9,18.75,3.12,"Lock",180)
    for s in (-1,1):
        box(255+6*s,524.25,10.96,2.2,.51,.28,"Warm")
