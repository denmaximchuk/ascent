"""Eastern highway from the factory to the Tier 02 crossing. Metres, same grade as District."""
from math import hypot, degrees, atan2
from random import Random

LAMP_STATIONS = range(231,470,32)

# Strokes on a 4 x 6 grid, lower left first. Raised metal lettering shares the
# district's instanced cubes.
STROKES = {
    "A":"00 16 36 40/02 42", "B":"00 06 36 45 44 33 03/33 42 41 30 00",
    "C":"45 36 16 05 01 10 30 41", "D":"00 06 36 45 41 30 00", "E":"46 06 00 40/03 33",
    "F":"00 06 46/03 33", "G":"45 36 16 05 01 10 30 41 43 23",
    "H":"00 06/03 43/40 46", "I":"06 46/26 20/00 40", "J":"06 46/36 31 20 10 01",
    "K":"06 00/46 13 40/03 13", "L":"06 00 40", "M":"00 06 23 46 40", "N":"00 06 40 46",
    "O":"01 05 16 36 45 41 30 10 01", "P":"00 06 36 45 44 33 03",
    "Q":"01 05 16 36 45 41 30 10 01/22 40", "R":"00 06 36 45 44 33 03/13 40",
    "S":"45 36 16 05 04 13 33 42 41 30 10 01", "T":"06 46/26 20", "U":"06 01 10 30 41 46",
    "V":"06 20 46", "W":"06 00 23 40 46", "X":"00 46/06 40", "Y":"06 23 46/23 20", "Z":"06 46 00 40",
    "0":"01 05 16 36 45 41 30 10 01",
    "1":"04 26 20/00 40", "2":"05 16 36 45 44 00 40", "3":"06 46 23 33 42 41 30 10 01",
    "5":"46 06 03 33 42 41 30 10 01", "8":"10 01 02 13 33 44 45 36 16 05 04 13/33 42 41 30 10",
    "4":"06 02 42/36 30", "6":"46 16 05 01 10 30 41 42 33 03", "7":"06 46 10",
    "↑":"03 26 43/26 20", "/":"00 46", " ":""
}


def inscription(box, x, y, z, text, height, paint="Enamel", face=1):
    # The front of a board is its western face. Y increases to the driver's right.
    unit = height / 6
    for i, char in enumerate(text):
        mid = y + face * (i-(len(text)-1)/2) * 5.85 * unit
        for line in STROKES[char].split("/"):
            points = [(mid+face*(int(p[0])-2)*unit, z+(int(p[1])-3)*unit) for p in line.split()]
            for (a,b),(c,d) in zip(points,points[1:]):
                box(x,(a+c)/2,(b+d)/2,hypot(c-a,d-b)+unit*.62,unit*.85,unit*.85,paint,
                    yaw=90,pitch=degrees(atan2(d-b,c-a)))


def build(box, beam, pole, flat, cable, use_zone):
    rng = Random(202)
    axis = -100

    def label(x,y,z,text,h,paint="Enamel",face=1):
        inscription(box,x,y,z,text,h,paint,face)

    def board(x,y,z,w,h,top,bottom="",face=1):
        box(x,y,z,.24,w,h,"Charcoal")
        for s in (-1,1):
            box(x-face*.13,y,z+s*(h/2-.1),.05,w-.18,.065,"Tin")
            box(x-face*.14,y+s*(w/2-.2),z,.05,.16,h-.24,"Red")
        size = min(h*(.37 if bottom else .58),(w-1)/len(top))
        label(x-face*(.16+size*.07),y,z+(.17*h if bottom else 0),top,size,face=face)
        if bottom:
            size = min(h*.21,(w-1)/len(bottom))
            label(x-face*(.16+size*.07),y,z-.26*h,bottom,size,"Warm",face)

    # Continuous road surface, wet patched shoulders, broken passing lines and rumble markings.
    for s in (-1,1):
        flat(363,axis+s*10,332,4,"Tar",.007)
        flat(361,axis+s*8.15,328,.19,"Pale",.016)
        flat(387,axis+s*.14,374,.095,"Amber",.017)
        for x in range(207,514,8):
            flat(x,axis+4*s,3.8,.14,"Pale",.016)
            flat(x,axis+s*8.5,.23,.55,"Pale",.013)
            if rng.random()<.48:
                box(x,axis+s*rng.uniform(6,8),0,rng.uniform(2,7),.68,.01,"Puddle",yaw=rng.uniform(-6,6))
            flat(x+2,axis+s*rng.uniform(1,7),rng.uniform(.8,2.4),.15,"Tar",.009,rng.uniform(-13,13))
        for x in (216,308,397,480):
            y=axis+2*s
            flat(x,y,4,.28,"Pale",.02)
            for a in (-1,1):
                flat(x+s*1.12,y+a*.43,1.94,.26,"Pale",.021,-s*a*30)
        # A continuous retaining wall joins the opening in the old perimeter to the checkpoint.
        box(394,axis+15.6*s,1.25,292,1,2.5,"Concrete",True)
        box(394,axis+15.6*s,2.53,292,1.3,.24,"Steel")
        for x in range(204,521,8):
            y=axis+11.7*s
            box(x,y,.49,7.99,.85,.98,"Concrete",True)
            box(x,y,1.15,8,.27,.25,"Steel")
            for dx in (-3,1):
                box(x+dx,y,1.08,.14,.31,.52,"Rust")
            box(x-3,y-s*.45,.68,.26,.05,.25,"Enamel")
            if x>=252:
                pole(x,axis+s*15.6,2.6,2.3,.13)
                beam(x,axis+s*15.6,4.9,x,axis+s*14.9,5.6,.09,"Steel")
        for z in (3,3.7,4.4,5.05,5.45):
            box(392,axis+s*(15.6-max(0,z-4.9)),z,280,.045,.045,"Charcoal")
        # A dark service trench beyond each parapet. Stacks recede as the gate comes into view.
        for x in range(319,500,40):
            y=axis+s*rng.randint(35,51)
            h=rng.randint(13,28)
            box(x,y,h/2-1,36,23,h,"DarkBrick")
            for z in range(4,h-1,5):
                box(x,y,z,36.4,23.4,1.8,"Window")
            for dx in range(-16,17,4):
                box(x+dx,y-12*s,h/2,.68,1.4,h,"Concrete")
            pole(x,y,0,h+9,3,"Rust")
            pole(x,y,h+9,.6,3.4,"Charcoal")
            pole(x,y,h+9.6,.48,.42,"Red")
    for x in (448,488,517):
        for i in range(4):
            flat(x+i*1.37,axis+4, .37,7.7,"Pale",.021)

    # Factory exit, suspension piers, suspended notices and road lights.
    for x,top,bottom in [(211,"BLACKWOOD  ↑","TIER 02   /   350 M"),
                         (345,"PAPERS READY","PERMIT TO REQUEST A PERMIT"),
                         (461,"GATE 02","FREE RIDE  /  BOTH WAYS")]:
        for s in (-1,1):
            box(x,axis+s*11.7,5,.88,.92,10,"Steel",True)
            beam(x,axis+s*11.7,4,x,axis+s*8,8,.46,"Steel")
        for z in (7.2,9.8):
            box(x,axis,z,.75,24,.29,"Steel")
        for i in range(12):
            beam(x,axis-12+i*2,7.2,x,axis-10+i*2,9.8,.17,"Rust")
        board(x-.61,axis,8.35,15,3.9,top,bottom)
        if x==211:
            board(x+.61,axis,8.35,14,3.7,"GORN","WELCOME BACK",face=-1)
    for s in (-1,1):
        for x in LAMP_STATIONS:
            y=axis+s*10.8
            pole(x,y,0,9,.21,"Steel",True)
            beam(x,y,7.8,x,y-s*4,9.95,.19,"Steel")
            beam(x,y,9,x,y-s*4,9.95,.105,"Steel")
            box(x,y-s*4,9.88,1.12,1.8,.24,"Charcoal")
            box(x,y-s*4,9.73,.95,1.56,.09,"Lamp")
        for x in (266,410):
            y=axis+s*13.4
            box(x,y,17,7,3.8,34,"Concrete",True)
            for dx in (-3,0,3):
                box(x+dx,y,17,.58,4.25,34,"Steel")
            for z in (2,12,30,34):
                box(x,y,z,7.8,4.6,1,"Charcoal")
            box(x,y,34.8,2,2,.75,"Red")
            beam(x,y,8,x,axis+s*7,15,1.54,"Steel")
            for dx in (-1,1):
                for i in range(1,7):
                    beam(x,y,31-i*.69,x+dx*(8+i*8),axis+s*12,1.2,.17,"Charcoal")
        for j in range(3):
            cable(266,axis+s*12,30+j,410,axis+s*12,30+j,16)
    for x in (266,410):
        for z in (15,18,28):
            box(x,axis,z,6,26,.94,"Steel")
        for i in range(-12,12,3):
            beam(x,axis+i,15,x,axis+i+3,18,.44,"Steel")
            beam(x,axis+i,18,x,axis+i+3,15,.44,"Steel")
        for y in (-7,0,7):
            box(x,axis+y,14.4,2,2,.21,"Lamp")
        for s in (-1,1):
            box(x-3.63,axis+s*13.4,21,.27,2.6,14,"Red")
            box(x-3.81,axis+s*13.4,18,.12,1.62,7,"Charcoal")
    for x,text in [(244,"80"),(383,"50"),(493,"30")]:
        pole(x,axis+9.5,0,4,.17,"Steel",True)
        board(x-.16,axis+9.5,3.2,2.5,1.9,text)

    # Twin watchtowers, a heavy lintel and the three keys of the registry.
    for s in (-1,1):
        y=axis+s*18
        box(553,axis+s*63,9.5,23,82,21,"PanelGrey",True)
        for i in range(9):
            b=axis+s*(27+i*9)
            box(541,b,10,5,2,23,"Concrete")
            box(541,b,21.5,6,2.4,.8,"Steel")
            box(540,b,6,3,1,12,"Steel")
        box(556,y,22,32,18,44,"Concrete",True)
        box(555,y,47,19,12,8,"PanelGrey")
        for a in range(-8,9,4):
            box(539.5,y+a,22,2.6,.83,44,"Steel")
        for z in (2,18,37,44,51):
            box(554,y,z,32 if z<45 else 18,19 if z<45 else 13,1.15,"Charcoal")
        for z in (19.5,35,41):
            box(538,y,z,2,18.3,1.55,"Window")
            for j in range(-8,9):
                if rng.random()<.2:
                    box(536.95,y+j,z,.13,.74,1.31,"Warm")
                box(536.95,y+j+.45,z,.17,.13,1.58,"Steel")
        box(537,y,27,1.1,13,13,"Charcoal")
        for side in (-1,1):
            box(536.36,y+side*6,27,.2,.26,12,"Red")
        label(535.78,y,27,"0" if s<0 else "2",8)
        box(537,y,10,1.3,9,14,"Steel")
        box(536.28,y,10,.23,7.4,13.8,"Red")
        for i in (-1,0,1):
            box(536.07,y+1.6*i,10,.24,.63,9-2*abs(i),"Charcoal")
        for a in (-4,0,4):
            pole(552,y+a,50,12-abs(a),.33,"Steel")
            pole(552,y+a,62-abs(a),.5,.4,"Red")
        # Angled floodlights and low guard rooms on the inspection apron.
        pole(526,y-s*5,0,14,.32,"Steel",True)
        box(526,y-s*5,14,.76,4,2.2,"Charcoal")
        for offset in (-1.35,0,1.35):
            for z in (13.55,14.45):
                box(525.55,y-s*5+offset,z,.22,1,.62,"Lamp",pitch=-24)
        b=axis+s*9.85
        box(533,b,1.36,8,4,2.72,"Concrete",True)
        box(533,b,3.54,8,4,1.65,"Warm",True)
        box(533,b,4.52,9.6,5.3,.51,"Steel")
        for i in range(-4,5):
            box(533+i,b-s*2,3.54,.12,.19,1.8,"Charcoal")
        for i in range(-2,3):
            box(528.95,b+i,3.54,.16,.12,1.78,"Charcoal")
        board(528.84,b,1.76,3.94,1.14,"DESK 0")
        for i in range(5):
            box(528.7,b-1.6+i*.8,.58,.12,.38,.77,"Red",roll=25)
        pole(529,b-s*2.35,0,5.3,.19,"Steel",True)
        box(529,b-s*2.35,4.38,.47,.86,2.24,"Charcoal")
        for j in range(3):
            box(528.7,b-s*2.35,5.09-j*.69,.21,.56,.56,"Window",shape="Sphere")
        for end,sign in [(528.59,-1),(601.2,1)]:
            if sign>0:
                box(600.9,axis+s*7.5,4.38,.47,.86,2.24,"Charcoal")
            for zone,z,m in [("GateRed",5.09,"Red"),("GateGreen",3.71,"BWGo")]:
                use_zone(zone)
                box(end,axis+s*7.5,z,.21,.56,.56,m,shape="Sphere")
        use_zone("Border")
    box(556,axis,15,32,18,10,"Concrete",True)
    box(552,axis,20.8,29,25,1.6,"Steel")
    board(538,axis,15.2,21,6.6,"BLACKWOOD","TIER 02")
    box(550,axis,25,14,9,9,"Charcoal")
    for a in (-1,0,1):
        box(542.8,axis+1.9*a,25,.5,1.02,6-abs(a)*2,"Enamel")
    box(542.4,axis,24.8,.58,2,2,"Charcoal",shape="Sphere")
    box(542.4,axis,23.5,.36,.78,2.06,"Charcoal")
    for i in range(-4,5):
        box(540,axis+2*i,10,.9,1.5,.33,"Red")

    # Tunnel, chamfered section with repeated steel ribs, lamps and wall conduits.
    for s in (-1,1):
        box(571,axis+s*8.6,5,62,1.2,10,"PanelGrey",True)
        box(570,axis+s*7.7,.45,60,.75,.9,"Concrete",True)
        box(570,axis+s*7.93,2.4,60,.17,.5,"Red")
        for z in (4.4,4.78,5.16):
            box(570,axis+s*7.76,z,60,.27,.25,"Rust")
        for x in range(540,578,5):
            box(x,axis+s*7.63,3.6,.68,.68,7.2,"Steel")
            beam(x,axis+s*7.63,7,x,axis+s*5,9.7,.72,"Steel")
            box(x,axis+s*7.24,2.32,.27,.1,.76,"Enamel")
            box(x+2,axis+s*4,9.6,3.7,.68,.29,"Charcoal")
            box(x+2,axis+s*4,9.41,3.5,.48,.12,"Lamp")
    box(585,axis,10.5,30,18,1,"Concrete",True)
    for x in range(540,578,5):
        box(x,axis,9.76,.66,16,.47,"Steel")
    flat(570,axis,1.1,14,"Pale",.024)
    # Enclose the raised panel above the existing roof.
    box(578,axis,16,5.2,18.3,11,"Steel")
    box(578,axis,21.6,6,19,.52,"Concrete")
    box(600,axis,11.5,2.5,20,4,"PanelGrey")
    board(601.5,axis,11.48,15,3.8,"GORN","TIER 01",face=-1)
    use_zone("GateLift")
    box(578,axis,4.98,1.1,16,10,"Steel",True)
    for i in range(-7,8):
        box(577.27,axis+i,4.92,.38,.22,9.84,"Charcoal")
        box(577,axis+i,1.55,.14,.53,1.2,"Red",roll=29)
    for z in (.57,2.48,7.14,9.34):
        box(577.05,axis,z,.46,15.9,.45,"Charcoal")
    for s in (-1,1):
        for j in (-1,1):
            beam(576.7,axis+4*s+j,7.4,576.7,axis+4*s-j,9.1,.38,"Red")
    board(576.63,axis,4.92,14.1,4.12,"GATE 02","FREE RIDE")
    board(578.84,axis,4.92,12,3.4,"GATE 02","FREE RIDE",face=-1)
    use_zone("Border")
