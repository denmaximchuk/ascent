"""Generate original tileable paint and particle masks from analytic brush shapes."""
from pathlib import Path
import numpy as np
import struct, zlib

base=Path(__file__).resolve().parents[2]/'SourceAssets'
rng=np.random.default_rng(71)
def chunk(tag,b):
    return struct.pack('>I',len(b))+tag+b+struct.pack('>I',zlib.crc32(tag+b))

def write(name,r,g=None,b=None):
    target=base/('Vehicles/GornMuscleCar' if name=='Patina' else 'DrivingFX')
    target.mkdir(exist_ok=True,parents=True)
    pixels=np.uint8(np.clip(np.stack([r,g if g is not None else r,b if b is not None else r],2),0,1)*255)
    raw=b''.join(b'\0'+row.tobytes() for row in pixels)
    (target/('T_'+name+'.png')).write_bytes(b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',n,n,8,2,0,0,0))+chunk(b'IDAT',zlib.compress(raw,9))+chunk(b'IEND',b''))

def grain(w,h):
    grid=rng.uniform(-1,1,(h,w))
    a,b=x*w,y*h
    i,j=a.astype(int),b.astype(int)
    def row(k):return grid[k%h,i%w]*(1-a+i)+grid[k%h,(i+1)%w]*(a-i)
    return row(j)*(1-b+j)+row(j+1)*(b-j)

n=1024
y,x=np.indices((n,n))/n
drag=grain(7,48)+.62*grain(23,232)+.25*grain(88,512)
haze=grain(5,5)+grain(15,13)*.6
fleck=grain(92,88)+.7*grain(260,270)
wash=.48+.13*np.floor(2*haze+.88*drag)+.055*drag
oxide=np.clip((haze+.34*fleck+.28*drag-1.08)*5,0,1)
scrape=np.zeros_like(x)
for i in range(68):
    cx,cy=rng.integers(0,n,2)
    a,b=np.mgrid[-32:32,-80:80]
    q=np.abs(a+b*rng.uniform(-.25,.25)+np.sin(b*.05))+np.abs(b)*.032
    j,k=(a+cy)%n,(b+cx)%n
    scrape[j,k]=np.maximum(scrape[j,k],(q<rng.uniform(.8,2.1)+.46*fleck[j,k])*.9)
write('Patina',wash,oxide,np.maximum(scrape,(fleck+.22*drag>1.46)*.74))

n=256
y,x=np.indices((n,n))/n
u,v=2*x-1,2*y-1
rough=grain(20,21)*.065+grain(64,78)*.034+grain(126,127)*.017
bristle=grain(9,110)
edge=np.minimum(1,np.maximum(0,(1-np.maximum(abs(u),abs(v)))*17))
def puff(name,count,size):
    cloud=np.full_like(u,-1)
    for i in range(count):
        a,b=rng.uniform(-.57,.57,2)
        d=np.hypot(u-a,v-b+.16*(u-a))
        cloud=np.maximum(cloud,size*rng.uniform(.25,1)-d)
    d=cloud+rough+.033*bristle
    mask=np.where(d>0,.48+.17*(d>.08)+.17*bristle,np.where(d>-.035,.94,0))
    write(name,mask*edge)
puff('Chalk',17,.45)
puff('Silt',56,.19)
puff('Breath',10,.34)
for name in ['Spray','Hatch','Rush']:
    rays=np.zeros_like(x)
    for i in range(48 if name=='Spray' else 8):
        if name=='Spray':
            a,b=rng.uniform(-.8,.8,2)
            dist=np.hypot((u-a)*1.6,v-b)
            ray=dist<rng.uniform(.015,.105)+rough*.44
        else:
            t=u+rng.uniform(-.5,.5)
            ray=abs(v+rng.uniform(-.54,.54)+u*(.29 if name=='Hatch' else .06)+.008*bristle)<rng.uniform(.012,.065)-abs(t)*.052
        rays=np.maximum(rays,ray*rng.uniform(.4,1))
    write(name,rays*edge)
grooves=(np.cos(v*17+rough)>.77)*.42+(np.cos(v*53)>.85)*.21
write('Tread',(.96-grooves+.21*bristle+rough)*(abs(v)+.08*bristle<.94))

# Contact shade with four deeper pools under the tyres.
shade=np.clip((1-(u/.92)**6-(v/.84)**4)*1.6,0,1)*.84
for cx in (-.51,.51):
    for cy in (-.64,.64):
        shade=np.maximum(shade,np.clip(1.48-((u-cx)/.16)**2-((v-cy)/.24)**2,0,1))
write('Shadow',shade*edge)
