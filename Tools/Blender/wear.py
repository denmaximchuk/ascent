"""Object-space projections, rasterized to linear RGB masks. All lengths in cm."""
import numpy as np
import struct
import zlib

# (pixel x, y, width, height, horizontal and vertical bounds). Origin bottom left.
SIDE = [(0, i * 1152, 3072, 1152, -260, 260, -2, 193) for i in range(2)]
END = [(3072, i * 1152, 1024, 1024, -123, 123, -3, 193) for i in range(2)]
TOP = (0, 2304, 3072, 1536, -260, 260, -130, 130)
SMALL = (0, 0, 1024, 1024, -41, 41, -41, 41)
GRIP = (0, 0, 1024, 1024, -22, 22, -22, 22)
CABIN = (0, 0, 2048, 2048, -275, 275, -150, 150)
INTERIOR = set('Trim Skin Carpet Headliner Seat_Cream Seat_Insert_Cream Wood Screen_Edge Speaker Belt Belt_Red Pedal'.split())


def project(mesh, kind):
    pos = np.empty(len(mesh.vertices)*3, np.float32)
    mesh.vertices.foreach_get('co', pos)
    indices = np.empty(len(mesh.loops), np.int32)
    mesh.loops.foreach_get('vertex_index', indices)
    xyz = pos.reshape(-1, 3)[indices].reshape(-1, 3, 3)
    x, y, z = xyz.transpose(2, 0, 1)
    uv = np.zeros((*x.shape, 2), np.float32)

    def put(sel, tile, size, a, b):
        i, j, w, h, l, r, low, high = tile
        uv[sel, :, 0] = (i+w*(a[sel]-l)/(r-l))/size
        uv[sel, :, 1] = (j+h*(b[sel]-low)/(high-low))/size

    if kind in ('Wheel', 'Steering'):
        put(slice(None), SMALL if kind == 'Wheel' else GRIP, 1024,
            x if kind == 'Wheel' else y, z)
        if kind=='Wheel':
            # Unroll tread across a band of the noise field to avoid radial streaking.
            outer=np.hypot(x,z).mean(axis=1)>37.5
            angle=np.unwrap(np.arctan2(z,x),axis=1)
            angle-=2*np.pi*np.floor((angle.mean(axis=1,keepdims=True)+np.pi)/(2*np.pi))
            uv[outer,:,0]=.5+.13*angle[outer]
            uv[outer,:,1]=.5+.011*y[outer]
    else:
        slots = np.empty(len(mesh.polygons), np.int32)
        mesh.polygons.foreach_get('material_index', slots)
        inside = np.array([m.name in INTERIOR for m in mesh.materials])[slots]
        # Continuous bands on each side including the curved corners of the doors.
        cx, cy, cz = xyz.mean(axis=1).T
        hood=(cx>82)&(cx<220)&(cz>94)&(np.abs(cy)<85)
        top = ~inside & (((np.abs(cy)<63) & (cz>120) & (np.abs(cx)<206)) | hood)
        ends = ~inside & ~top & (np.abs(cx)>212) & (np.abs(cy)<94)
        side = ~inside & ~top & ~ends
        put(side & (cy>0), SIDE[0], 4096, x, z)
        put(side & (cy<=0), SIDE[1], 4096, x, z)
        put(ends & (cx>0), END[0], 4096, y, z)
        put(ends & (cx<=0), END[1], 4096, y, z)
        put(top, TOP, 4096, x, y)
        # Oblique projection avoids collapsing vertical upholstery to one line.
        put(inside, CABIN, 2048, x+.38*(z-100), y+.15*(z-100))
    assert np.isfinite(uv).all() and uv.min() >= 0 and uv.max() <= 1,(kind,uv.min(),uv.max(),xyz[(uv>1).any(axis=2)][:3])
    layer = mesh.uv_layers.new(name='WearUV', do_init=False)
    layer.uv.foreach_set('vector', uv.ravel())
    mesh.uv_layers.active_index = 0
    mesh.uv_layers[0].active_render = True


def png(path, data):
    def chunk(tag, b):
        return struct.pack('>I',len(b))+tag+b+struct.pack('>I',zlib.crc32(tag+b))
    h, w, _ = data.shape
    raw = b''.join(b'\0'+row.tobytes() for row in data[::-1])
    path.write_bytes(b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',struct.pack('>IIBBBBB',w,h,8,2,0,0,0))+
                     chunk(b'IDAT',zlib.compress(raw, 6))+chunk(b'IEND',b''))


def sat(t):
    return np.clip(t, 0, 1)


def tile_data(tile, style, seed):
    rng = np.random.default_rng(seed)
    _, _, w, h, l, r, lo, hi = tile
    x = (np.arange(w,dtype='f')+.5)[None,:]*(r-l)/w+l
    y = (np.arange(h,dtype='f')+.5)[:,None]*(hi-lo)/h+lo

    def noise(nx, ny=None):
        ny = ny or max(2,round(nx*h/w))
        p = rng.random((ny+1,nx+1),dtype='f')
        a = np.arange(w,dtype='f')[None,:]*nx/w
        b = np.arange(h,dtype='f')[:,None]*ny/h
        i,j = a.astype('i'),b.astype('i')
        a,b = (a-i).astype('f'),(b-j).astype('f')
        a,b = a*a*(3-2*a),b*b*(3-2*b)
        return (p[j,i]*(1-a)+p[j,i+1]*a)*(1-b)+(p[j+1,i]*(1-a)+p[j+1,i+1]*a)*b

    def marks(count, long=False):
        result = np.zeros((h,w),'f')
        for _ in range(count):
            u,v = rng.integers([0,0],[w,h])
            length = int(4+rng.exponential(16)) if long else min(10,1+int(rng.exponential(1.25)))
            width = rng.uniform(.45,1.3) if long else length*rng.uniform(.35,1)
            slope = rng.uniform(-.45,.45) if long else rng.uniform(-1,1)
            dy = int(abs(slope)*length+width+2)
            sl = np.s_[max(0,v-dy):min(h,v+dy+1),max(0,u-length):min(w,u+length+1)]
            yy,xx=np.ogrid[sl]
            shape = sat((1-((xx-u)/length)**2-((yy-v-slope*(xx-u))/width)**2)*1.6)
            result[sl]=np.maximum(result[sl],shape*rng.uniform(.25,1))
        return result

    grain = rng.random((h,w),dtype='f')
    cloud = .42*noise(13)+.29*noise(49)+.18*noise(150)+.11*grain
    grit = noise(w//4)
    line = noise(w//5,12)
    scratch = marks(270,True)
    speck = marks(9500)
    if style in ('Side','End'):
        reach = sat((107-y)/79)
        rust_zone = np.exp(-((y-45)/6)**2)
        spray = np.zeros_like(cloud)
        seam = np.zeros_like(cloud)
        if style=='Side':
            for ax in (147,-150):
                radius = np.hypot(x-ax,y-39)
                lip = np.exp(-((radius-43.5)/3.2)**2)*sat((y-26)/11)
                rust_zone = rust_zone + lip
                cone = np.exp(-((x-ax+55+(y-38)*.9)/44)**2)*sat((115-y)/74)
                spray += .85*cone+.55*lip
            for ax in (-114,-17,91):
                seam += np.exp(-((x-ax)/1.8)**2)*sat((112-y)/15)
            # Uneven sill damage, local paint breakthroughs at arch lips.
            for u,v in [(-83,46),(-22,45),(92,47),(111,64),(-185,65)]:
                rust_zone += 1.1*np.exp(-((x-u)/5)**2-((y-v)/2.3)**2)
        salt_edge = 52+14*(noise(16,2)-.5)+5*(grit-.5)+4*spray
        salt = np.exp(-((y-salt_edge)/2.5)**2)*sat((cloud-.44)*6)
        crust = sat((rust_zone*(.43+cloud)+.95*grit+.62*grain-1.93)*3)
        dirt = (.012+.065*cloud+.07*line**4 + (reach**2+.65*spray)*
                (.08+.55*cloud+.25*grit+.19*grain+.91*speck)+.32*seam*cloud)
        wear = .34*scratch + .32*salt + (.025+reach+.5*spray)*speck*.44 + .084*reach*grain
        if style=='Side':
            # Small value differences between replacement panels.
            wear += np.where((x>-112)&(x<-18)&(y>44)&(y<111),.046 if seed%2 else .022,0)
        rust = crust*sat((cloud-.29)*5)*sat((114-y)/18)*(.42+.58*grain)
    elif style=='Top':
        dirt=.04+.15*cloud+.04*line
        wear=.55*scratch+.18*speck
        rust=0*cloud
    elif style=='Wheel':
        radius=np.hypot(x,y)
        rim=np.exp(-((radius-28.6)/1.45)**2)
        dirt=(.16+.42*cloud+.28*grain+.6*speck)*(.55+.4*sat((radius-26)/10))
        wear=.66*rim*sat((noise(32)-.45)*4)+.46*scratch+.16*speck
        rust=sat((grit+.6*grain+cloud-1.85)*4)*sat((32-radius)/6)
    elif style=='Grip':
        grip=np.exp(-((abs(x)-18)/5)**2-(y/12)**2)
        dirt=.1+.34*cloud+.22*grip
        wear=.1+.35*scratch+grip*(.25+.46*grit)+.24*speck
        rust=cloud*0
    else:
        seat=np.exp(-((x+22)/40)**2-((y-41)/22)**2)
        console=np.exp(-((x-12)/40)**2-(y/18)**2)
        foot=np.exp(-((x-34)/38)**2-((y-34)/21)**2)
        touch=sat(.18+.82*seat+.48*console+.52*foot+.4*sat((abs(y)-64)/14))
        bolster = np.exp(-((x+22)/26)**2-((y-56)/5)**2)
        cracks = sat(1-np.abs(noise(34,85)+.06*grit-.56)*39)*sat((cloud-.42)*7)
        dirt=.12*cloud+touch*(.18+.28*grit+.32*speck)+foot*(.22+.3*cloud)
        wear=touch*(.22*grain+.22*cloud+.83*scratch+.57*cracks)+bolster*(.36*grit+.54*cracks)
        rust=foot*(.3+.7*cloud)
    return (sat(np.stack((dirt,wear,rust),axis=-1))*255+.5).astype('uint8')


def generate(folder):
    for name,size,tiles in [('Exterior',4096,SIDE+END+[TOP]),('Cabin',2048,[CABIN]),
                            ('Wheel',1024,[SMALL]),('Grip',1024,[GRIP])]:
        data=np.zeros((size,size,3),'uint8')
        for i,tile in enumerate(tiles):
            x,y,w,h,*_=tile
            style = ('Side','Side','End','End','Top')[i] if name=='Exterior' else name
            data[y:y+h,x:x+w]=tile_data(tile,style,820+i)
        png(folder/(name+'.png'),data)
