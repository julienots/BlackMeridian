"""Static scenery. Shared 1024 atlas, local wear and ambient lighting at asset build."""
import numpy as np
from PIL import Image, ImageDraw
import geometry as g

ATLAS = 16
# Hand-drawn service lettering. Rows are 5-bit masks, left to right.
glyphs = {
    'Q':(14,17,17,17,21,18,13),'H':(17,17,17,31,17,17,17),
    '0':(14,17,19,21,25,17,14),'1':(4,12,4,4,4,4,14),'2':(14,17,1,6,8,16,31),
    '3':(30,1,1,14,1,1,30),'7':(31,1,2,4,8,8,8),'A':(14,17,17,31,17,17,17),
    'B':(30,17,17,30,17,17,30),'C':(15,16,16,16,16,16,15),'D':(30,17,17,17,17,17,30),
    'E':(31,16,16,30,16,16,31),'F':(31,16,16,30,16,16,16),'I':(14,4,4,4,4,4,14),
    'K':(17,18,20,24,20,18,17),'L':(16,16,16,16,16,16,31),'N':(17,25,25,21,19,19,17),
    'O':(14,17,17,17,17,17,14),'P':(30,17,17,30,16,16,16),'R':(30,17,17,30,20,18,17),
    'S':(15,16,16,14,1,1,30),'T':(31,4,4,4,4,4,4),'U':(17,17,17,17,17,17,14),
    'V':(17,17,17,17,17,10,4),'X':(17,17,10,4,10,17,17),'-':(0,0,0,31,0,0,0)
}

def atlas():
    image = Image.new('RGB',(1024,1024))
    rng = np.random.default_rng(763)
    y,x = np.mgrid[:256,:256]
    signs = [('QUAI','07'),('FUEL','12'),('SECT','01'),('SECT','02'),('SECT','03'),
             ('LAB','N-7'),('PORT','EST'),('RUE','DU SEL'),('ACCES','B-2'),('DEPOT','A-1'),
             ('CAFE','PORT'),('HOTEL','BLEU')]
    for index in range(16):
        plate = Image.new('RGB',(256,256),(30,52,59))
        pen = ImageDraw.Draw(plate)
        if index < len(signs):
            upper,lower = signs[index]
            paper = (234,227,201)
            orange = (240,155,42)
            def line(word,mid,h,col):
                w = min(h,213//(6*len(word)-1))
                left = (256-(len(word)*6-1)*w)//2
                for i,letter in enumerate(word):
                    if letter==' ': continue
                    for j,mask in enumerate(glyphs[letter]):
                        for k in range(5):
                            if mask & (16>>k):
                                a,b = left+(i*6+k)*w,mid+j*h-h*7//2
                                pen.rectangle((a,b,a+w-1,b+h-1),col)
            if index in (6,7,10,11):
                pen.rectangle((0,0,255,255),(24,63,101) if index!=10 else (118,43,29))
                pen.rounded_rectangle((14,14,241,241),radius=15,outline=paper,width=5)
                line(upper,80,12,paper)
                line(lower,175,10,paper)
            else:
                pen.rectangle((0,0,255,66),orange)
                line(upper,39,7,(32,31,25))
                line(lower,139,17,paper)
                for i in range(-1,8):
                    a=i*38
                    pen.polygon([(a,255),(a+19,255),(a+44,213),(a+25,213)],orange)
            for a in (18,237):
                for b in (18,237):
                    pen.ellipse((a-5,b-4,a+5,b+6),(11,18,20))
                    pen.ellipse((a-4,b-4,a+3,b+3),(159,153,139))
        else:
            # Glazing with upper transom, changing curtain folds and reflected skyline.
            t = np.clip(1-y/244+.11*np.sin(x*.025),0,1)
            t *= np.where(y>rng.integers(93,173,16)[x//16],.62,1.)
            rgb = np.array([21,31,36])+t[:,:,None]*[122,147,167]
            if index==13:
                rgb = (1+.1*np.sin(x*.31)-y/650)[:,:,None]*[255,191,98]
            if index in (12,13):
                curtain = abs(x-128)>62+25*np.sin(y/75)
                rgb[curtain] *= (.48+.25*np.sin(x[curtain]/3))[:,None]
            plate = Image.fromarray(np.uint8(np.clip(rgb,0,255)))
            pen = ImageDraw.Draw(plate)
            pen.rectangle((7,7,248,248),outline=(37,44,47),width=17)
            pen.rectangle((12,12,243,243),outline=(140,137,123),width=6)
            for a,b,c,d in [(126,21,132,232),(21,78,233,85)]:
                pen.rectangle((a,b,c,d),(32,34,32))
                pen.line((a,b,c,b),fill=(156,149,130),width=2)
            if index==15:
                for k in range(28,220,10):
                    pen.rectangle((23,k,232,k+8),(46,63,62))
                    pen.line((23,k,232,k),fill=(92,103,92),width=2)
        rgb = np.asarray(plate,dtype=float)
        noise = rng.normal(0,9,x.shape)
        def noise_map(w,h):
            return np.asarray(Image.fromarray(rng.normal(size=(h,w)).astype('float32')).resize((256,256),Image.Resampling.BICUBIC))
        wear = noise_map(18,16)+.53*noise_map(75,70)+.04*noise
        streak = noise_map(88,4)
        edge = np.minimum.reduce([x,y,255-x,255-y])
        rust = np.clip(wear+np.maximum(0,1-edge*.04)*2.1-1.95,0,.98) if index<12 else 0
        rgb *= (1+.05*streak+.04*wear)[:,:,None]
        rgb += noise[:,:,None]
        rgb += (np.array([105,58,32])-rgb)*np.asarray(rust)[...,None]
        image.paste(Image.fromarray(np.uint8(np.clip(rgb,0,255))),((index%4)*256,(index//4)*256))
    return image

def panel(tile,x,y,z,w,h,nx=0,nz=-1,exposure=1):
    """Oriented rectangular face. Inset the UVs to protect the mip border."""
    corners = [(-1,1),(1,1),(1,-1),(-1,-1)]
    points = [(x-a*nz*w/2,y+b*h/2,z+a*nx*w/2) for a,b in corners]
    uv = [((tile%4+.5+.47*a)/4,(tile//4+.5-.47*b)/4) for a,b in corners]
    g.quad(ATLAS,points,[(exposure,)*3]*4,uv)

def bake():
    # World-space gradients stay continuous across material batches and LOD cuts.
    for (model,mat),vertices in list(g.parts.items()):
        if model not in (1,50,57,60,100) or not vertices or mat==ATLAS:continue
        v = np.asarray(vertices,dtype=np.float32)
        x,y,z = v[:,:3].T
        base = np.clip(1-y/1.65,0,1)
        flow = np.sin(x*.71+z*.55)+np.cos(x*1.41-z*.23)+np.sin(z*1.71+x*.34)
        wet = np.clip(.47+.23*flow+.13*np.cos(x*4.4+z*2.7),0,1)
        ground = np.clip(1-y*11,0,1)
        if model==60:
            # Cool contact bounce, with interrupted bands of hard wind crust.
            packed = ground*np.clip(.55+.35*np.sin(z*1.3+x*.19+flow*.47),0,1)
            v[:,3:6] *= 1-packed[:,None]*[.18,.12,.065]+base[:,None]*[.01,.015,.025]
        else:
            occlusion = .2*base+.32*base*wet
            if model==1:occlusion *= .58 # existing shadow pass in the port
            if model in (50,57):
                # Damp dirt at the base of the walls, cinders further up.
                occlusion += .07*np.sin(4*x-3*z+2*y)*np.clip(y,0,1)
            if model==100:
                # A shallow reflected sky tint on rain-soaked tarmac.
                if mat==g.ROAD:
                    v[:,3:6] += (ground*wet**3)[:,None]*[.17,.23,.33]
                occlusion *= .85
            v[:,3:6] *= 1-occlusion[:,None]*[1,.89,.73]
        g.parts[model,mat] = v

def patina(name,base):
    """Tileable, fine-scale weathering of the existing scanned materials."""
    if name not in ('concrete_layers_02','asphalt_02','painted_metal_shutter','gravel_ground_01'):
        return base
    h,w = base.shape[:2]
    rng = np.random.default_rng(1284)
    def layer(u,v):
        # Extend by a full period before filtering to prevent a bright seam at the wrap.
        field = rng.normal(size=(v,u)).astype('float32')
        tiled = np.tile(field,(3,3))
        return np.asarray(Image.fromarray(tiled).resize((3*w,3*h),Image.Resampling.BICUBIC))[h:2*h,w:2*w].copy()
    cloud = layer(7,7)+.71*layer(18,18)+.36*layer(52,52)+.19*layer(130,130)
    specks = rng.normal(size=(h,w)).astype('float32')
    if name in ('concrete_layers_02','painted_metal_shutter'):
        runoff = np.clip(layer(97,5)+.4*layer(161,9)+.5*cloud+.15*specks-1,0,1)
        oxide = np.clip(cloud+.21*specks-1.6,0,1)
        base *= 1-.27*runoff[:,:,None]
        base *= 1-oxide[:,:,None]*[.09,.20,.31]
    else:
        # Wet aggregate and soot collecting in patches of uneven tarmac and mud.
        wet = np.clip(.81*cloud+.12*specks-.21,0,1)
        base *= 1-.36*wet[:,:,None]
        base += (np.maximum(0,specks-1.28)*wet)[:,:,None]*[8,10,14]
    return base


def nature(name):
    """Island ground: meadow grass, beach sand, lagoon water. 512 px, tiling, original."""
    rng = np.random.default_rng({'grass': 1717, 'sand': 1818, 'water': 1919}[name])
    n = 512
    def layer(sizes):
        out = np.zeros((n, n), dtype=np.float32)
        for size, weight in sizes:
            small = rng.normal(size=(size, size)).astype('float32')
            # Wrap the small grid so the bicubic upscale tiles seamlessly.
            tiled = np.tile(small, (3, 3))
            big = np.array(Image.fromarray(tiled).resize((3 * n, 3 * n), Image.Resampling.BICUBIC))[n:2 * n, n:2 * n]
            out += weight * big
        return out
    if name == 'grass':
        base = layer(((8, .5), (32, .35), (128, .25)))
        blades = rng.normal(size=(n, n)).astype('float32')
        # Short vertical streaks: blades of grass seen from above at a slant.
        streak = sum(np.roll(blades, k, axis=0) for k in range(6)) / 6
        v = 150 + 22 * base + 26 * streak
        rgb = np.stack([v * .74, v * .95, v * .52], -1)
    elif name == 'sand':
        base = layer(((6, .4), (24, .3), (96, .2)))
        grain = rng.normal(0, 1, (n, n))
        y = np.arange(n)[:, None]
        ripple = np.sin(y * 2 * np.pi / 32 + 2.2 * layer(((4, 1),))) * .5
        v = 196 + 10 * base + 12 * grain + 9 * ripple
        rgb = np.stack([v * 1.0, v * .93, v * .78], -1)
    else:
        base = layer(((8, .5), (16, .4), (64, .25)))
        crest = np.abs(np.sin(base * 3.1))
        v = 150 + 40 * (1 - crest) ** 6 + 14 * base
        rgb = np.stack([v * .78, v * .96, v * 1.0], -1)
    return Image.fromarray(np.clip(rgb, 0, 255).astype('uint8'))
