"""Generate tileable district surfaces and a quiet, non-musical industrial sound bed."""
from pathlib import Path
import math
import random
import struct
import wave
import zlib
from array import array

root = Path(__file__).resolve().parents[2] / "SourceAssets/Gorn"


def chunk(tag, data):
    return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag+data))


def surface(name, base, n=256):
    rng = random.Random(name)
    grids = {s: [rng.uniform(-1, 1) for _ in range(s*s)] for s in (4, 8, 16, 32, 64)}

    def noise(s, x, y):
        g = grids[s]
        a, b = x*s/n, y*s/n
        i, j = int(a), int(b)
        a -= i
        b -= j
        def row(r):
            return g[r%s*s+i%s]*(1-a)+g[r%s*s+(i+1)%s]*a
        return row(j)*(1-b)+row(j+1)*b

    raw = bytearray()
    for y in range(n):
        raw.append(0)
        for x in range(n):
            grain = rng.gauss(0, 1)
            cloud = sum(noise(s, x, y)*w for s,w in zip(grids,(15,10,7,5,4)))
            value = cloud + grain*9
            color = base
            if name == "Brick":
                r = y//8
                u = (x + (r%2)*16) % n
                value += grids[32][r*16+u//32]*20
                if u%32 < 1 or y%8 < 1:
                    color = (141,126,112)
                elif y%8 == 1 or u%32 == 1:
                    value -= 35
            elif name == "Panel":
                if min(x,y)<2:
                    value -= 66
                elif min(x,y)==2:
                    value += 21
                value += 7*noise(64,x,y*.05)
            elif name == "Gate":
                value += (-33 if x%16<2 else 12 if x%16<4 else 0)
                value += 10*noise(32,x,y*.12)
                if cloud+grain*3>17:
                    color = (100,61,40)
            elif name == "Road":
                value = cloud*.5+grain*10
                if grain>2:
                    value += 15
            elif name == "Sky":
                value = cloud*1.35 - 43*abs(2*y/n-1)
            raw.extend(max(0,min(255,int(c+value))) for c in color)
    data = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR",struct.pack(">IIBBBBB",n,n,8,2,0,0,0))
    (root/("T_"+name+".png")).write_bytes(data+chunk(b"IDAT", zlib.compress(raw))+chunk(b"IEND", b""))


def ambient():
    rng = random.Random(1906)
    buf = array("h")
    low = wind = 0.
    for i in range(24000*16):
        t = i/24000
        low += .027*(rng.uniform(-1,1)-low)
        wind += .18*(low-wind)
        gust = .65+.19*math.sin(math.tau*t/8)+.12*math.sin(math.tau*3*t/16)
        hum = math.sin(math.tau*73*t) + .42*math.sin(math.tau*109*t)
        fade = min(1.,t*6,(16-t)*6)
        buf.append(int(fade*(wind*13200*gust + hum*375 + low*2200)))
    with wave.open(str(root/"SW_GornWind.wav"),"wb") as w:
        w.setparams((1,2,24000,0,"NONE",""))
        w.writeframes(buf.tobytes())


if __name__ == "__main__":
    root.mkdir(exist_ok=True, parents=True)
    for name,color in dict(Brick=(120,67,48), Concrete=(133,129,117), Panel=(165,163,151),
                           Gate=(79,97,88), Road=(62,65,66), Soil=(94,83,60),
                           Rust=(110,64,43), Sky=(151,163,177)).items():
        surface(name,color,512 if name=="Brick" else 256)
    ambient()
