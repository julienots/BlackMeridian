"""Ligne de Cendre. The walkable datum is the bottom of the trenches."""
from random import Random
from math import sin, cos, pi, ceil
import numpy as np
from PIL import Image
import geometry as g
from surfaces import panel
from geometry import box, face, quad, tube, mul, add, cable, SAND, CAST, RUST, WHITE, ROAD

rng=Random(6103)
u=rng.uniform
walls=[]
# Dugout roofs: (x, z, width, depth, underside height).
roofs=[(.5,3,4.6,3.9,2.56),(-1,16,4.6,3.9,2.56),(2,29,4.6,3.9,2.56)]
wood=(.54,.395,.25)
iron=(.21,.19,.175)
ash=(.66,.61,.535)
dirt=(.53,.49,.43)
sky, timber = 11,12

def texture(name):
    rand=np.random.default_rng(576)
    w,h=(2048,1024) if name=='firebreak' else (512,512)
    y,x=np.mgrid[:h,:w]/h
    def noise(a,b):
        arr=rand.normal(size=(a,b)).astype('float32')
        arr[:,-1]=arr[:,0]
        return np.array(Image.fromarray(arr).resize((w,h),Image.Resampling.BICUBIC))
    if name=='timber':
        grain=sum(noise(i,i//20+2)*.72**j for j,i in enumerate((24,80,180,460)))
        band=np.sin(y*440+grain*3+9*np.sin(x*6))*16
        values=148+grain*26+band+noise(512,512)*13
        return Image.fromarray(np.uint8(np.clip(values,12,230))).convert('RGB')
    # Sky panorama with low scud, backlit haze and wind-sheared columns.
    def rgb(a):return a[:,:,None]
    n=sum(noise(i,i*2)*.59**j for j,i in enumerate((12,24,48,96,192,384,768)))
    haze=np.clip(1-abs(y-.495)*5+.09*n,0,1)
    sun=np.hypot((x-1.11)*1.02,y-.442)
    light=np.exp(-sun*7)
    values=np.array([45,55,66])+rgb(haze)*[141,127,99]+rgb(light)*[130,83,40]
    values+=rgb(n*(15-6*haze))+rgb(np.clip((.017-sun)*340,0,1))*[184,185,158]
    for base,rise,width in ((.42,.19,.023),(.87,.24,.029),(1.05,.16,.017),(1.27,.28,.039),(1.71,.23,.023)):
        t=(.51-y)/rise
        edge=(width*(.32+2.32*t)+n*.009-abs(x-base-t*t*.078-n*.006))
        opacity=np.clip(edge*95,0,1)*np.clip((1-t)*3+.27*n,0,1)
        soot=rgb(46+16*n+39*t)+[8,5,4]
        values=values*(1-rgb(opacity)*.78)+soot*rgb(opacity)*.78
        values+=rgb(np.exp(-np.hypot(x-base,y-.494)*85))*[250,82,5]
    return Image.fromarray(np.uint8(np.clip(values,0,255)))

def sandbags(x,z,count,side=False,tiers=2,y=0):
    width=.83*count
    if y==0:walls.append((x,z,.57 if side else width,width if side else .57,tiers*.31))
    for k in range(tiers):
        for j in range(count):
            dx=(j-(count-1)*.5)*.83+(.08 if k%2 else -.08)
            c=mul((.68,.655,.55),u(.81,1.14))
            a=u(-.05,.05)
            def p(t,h,d):
                v=dx+t+a*d
                return (x+d if side else x+v,y+.31*k+h,z+v if side else z+d)
            last=None
            for b,w,d in ((-.043,.349,.22),(.059,.435,.275),(.176,.446,.292),(.297,.392,.261),(.35,.287,.18)):
                ring=[p(w*i,b,d*j) for i,j in [(-1,-.58),(-.78,-1),(.72,-1),(1,-.6),(1,.64),(.65,1),(-.7,1),(-1,.59)]]
                if last:
                    for m in range(8):
                        pts=[last[m-1],last[m],ring[m],ring[m-1]]
                        if not side:pts.reverse()
                        face(pts,mul(c,.71 if b<.1 else 1),10,.61)
                last=ring
            for m in (1,3,5):face([ring[0],ring[m],ring[m+1],ring[m+2]],c,10,.89,(0,1,0))

def bank(x0,x1,z0,z1,h):
    walls.append(((x0+x1)/2,(z0+z1)/2,x1-x0,z1-z0,h))
    center=((x0+x1)/2,h*.85,(z0+z1)/2)
    for x,z,dx,dz,length in ((x0,z0,1,0,x1-x0),(x1,z0,0,1,z1-z0),(x1,z1,-1,0,x1-x0),(x0,z1,0,-1,z1-z0)):
        def pt(t,y,r):return (x+t*dx-r*dz,y,z+t*dz+r*dx)
        count=ceil(length/.74)
        prev=None
        for i in range(count+1):
            t=length*i/count
            a=min(t,length-t,1)
            rim=h+u(-.16,.22)*a
            row=[pt(t,-.05,0),pt(t,h*.52,u(.04,.31)*a),pt(t,rim,.57*a),pt(t,rim-.08,1.6*a)]
            if prev:
                for m in range(3):
                    face([prev[m],prev[m+1],row[m+1],row[m]],mul(dirt,u(.81,1.08)*(.57 if m==0 else 1)),SAND,1.75)
                face([prev[-1],center,center,row[-1]],dirt,SAND,2.4,(0,1,0))
            prev=row
        # Rough revetments anchored by stakes. Wood grain follows the board.
        for j in range(ceil(length/2.5)):
            a=j*2.5
            b=min(length,a+2.5)
            if b-a<.25:continue
            if (dx==0 and abs(x)<7) or rng.random()<.54:
                for m in range(rng.randint(3,6)):
                    Y=.254*m+u(-.013,.013)
                    r=u(-.07,-.018)
                    v=u(0,1)
                    pts=[pt(a,Y,r),pt(a,Y+.246,r),pt(b,Y+.242,r),pt(b,Y,r)]
                    face(pts,mul((.95,.72,.49),u(.56,1.19)),timber,uv=[(0,v+.25),(0,v),(1,v),(1,v+.25)])
                tube(pt(a+.1,-.05,-.094),pt(a+.1,u(1.34,2.22),-.12),.096,wood,timber,5,.078)
        if length>6 and rng.random()<.36:
            start=pt(1,h+.14,.9)
            end=pt(length-1,h+.14,.9)
            for t in (1,length-1):tube(pt(t,h-.4,.9),pt(t,h+.52,.9),.041,iron,segments=4)
            for off in (0,.23):cable(add(start,(0,off,0)),add(end,(0,off,0)),.23,.014,iron)
            for t in np.arange(1,length-1,.42):
                a=(t-1)/(length-2)
                b=h+.37-.92*a*(1-a)
                tube(pt(t,b-.09,.9),pt(t+.12,b+.08,.9),.016,iron,segments=3,caps=False)

def dead_tree(x,z,h,y=0):
    col=mul((.33,.27,.20),u(.69,1.15))
    top=(x+u(-1,1),y+h,z+u(-1,1))
    tube((x,y-.25,z),top,.27,col,timber,7,.069,2)
    for _ in range(4 if abs(x)>32 or abs(z-14)>44 else 7):
        a=u(.24,.91)
        root=add(mul(top,a),mul((x,y,z),1-a))
        tip=add(root,(u(-1.75,1.75),u(.22,2.9),u(-1.55,1.55)))
        tube(root,tip,.097,col,timber,5,.018,caps=False)
        tip2=add(mul(add(root,tip),.5),(u(-1,1),u(.5,1.75),u(-1,1)))
        tube(mul(add(root,tip),.5),tip2,.05,col,timber,4,.012,caps=False)

def ruin(x,z,length,side=False):
    a,b=(.77,length) if side else (length,.77)
    walls.append((x,z,a,b,2.26))
    box(x,1.13,z,a,2.26,b,ash,CAST,2,.073)
    for i in range(int(length*2)):
        t=i*.5-length/2+.24
        h=.18+.067*(i-4)**2+u(0,.62)
        X,Z=(x,z+t) if side else (x+t,z)
        box(X,2.26+h*.5,Z,.71 if side else .5,h,.5 if side else .71,ash,CAST,2)
        if i%2:tube((X,2.25+h,Z),(X+u(-.3,.3),2.7+h,Z+.11),.033,iron,RUST,4)

def ground():
    xs=np.linspace(-65,65,131);zs=np.linspace(-75,103,179)
    X,Z=np.meshgrid(xs,zs)
    light=np.ones_like(X)
    ao=np.ones_like(X)
    for x,z,w,d,h in walls:
        dx=np.maximum(abs(X-x)-w/2,0)
        dz=np.maximum(abs(Z-z)-d/2,0)
        ao=np.minimum(ao,.38+.62*np.clip(np.hypot(dx,dz)*.95,0,1))
        a=np.maximum(np.maximum((x-X-w/2)/1.12,(z-Z-d/2)/.964),0)
        b=np.minimum(np.minimum((x-X+w/2)/1.12,(z-Z+d/2)/.964),h)
        light=np.minimum(light,1-np.clip((b-a)*6,0,1))
    for x,z in [(.5,3),(-1,16),(2,29)]:
        light*=1-.88*np.clip(np.minimum(2.5-abs(X-x+.53),2.6-abs(Z-z+.75)),0,1)
    v=ao*(.65+.13*np.cos(.69*X+.32*Z)+.13*np.sin(1.26*X-Z)+.08*np.sin(1.74*X+.56*Z))
    rgb=np.stack([v*(.50+.53*light),v*(.55+.385*light),v*(.58+.29*light)],axis=-1).tolist()
    for j,z in enumerate(zs[:-1]):
        for i,x in enumerate(xs[:-1]):
            corners=[(j,i),(j+1,i),(j+1,i+1),(j,i+1)]
            quad(SAND,[(xs[b],-.012,zs[a]) for a,b in corners],[rgb[a][b] for a,b in corners],[((xs[b]+zs[a]*.29)/4.3,(zs[a]-xs[b]*.29)/4.3) for a,b in corners])

def build():
    g.model=51
    for v in g.parts[0,g.SKY]:
        g.parts[51,sky].append((*v[:3],1,1,1,v[6]-.02,v[7]-.01))
    g.model=50
    for z0,z1,lo,hi in [(-25,-14,-6,1),(-9,5,-2,3),(10,19,-4,2),(24,37,-1,5),(42,52,-7,-1)]:
        bank(-18,lo,z0,z1,u(1.83,2.25))
        bank(hi,18,z0,z1,u(1.79,2.28))
        for s in (-1,1):
            x=s*u(9,15)
            dead_tree(x,u(z0+2,z1-2),u(3,9),1.72)
        sandbags(lo-2.6,z1-.96,4,y=walls[-2][4]-.14)
        sandbags(hi+3,z0+1.02,5,y=walls[-1][4]-.14)
    # Coiled wire silhouetted along the inner parapets. No wire in the walkable lane.
    for x,z0,length,h in [(-2,-8,12,walls[2][4]),(3,-8,12,walls[3][4]),
                          (-4,10,9,walls[4][4]),(2,10,9,walls[5][4]),
                          (-1,25,11,walls[6][4]),(5,25,11,walls[7][4])]:
        side=1 if x>0 else -1
        for i in range(length*16+1):
            a=i*pi/4
            p=(x+side*(.91+.30*cos(a)),h+.28+.35*sin(a),z0+i/16)
            if i:tube(last,p,.013,iron,segments=3,caps=False)
            last=p
        for i in range(0,length+1,3):
            X=x+side*.91
            tube((X,h-.35,z0+i),(X+.12,h+.62,z0+i),.04,iron,segments=4)
    # Duckboards with uneven edges on the centre approach.
    for a,b,x in [(-24,-12,-2.1),(-10,6,.52),(9,20,-1.2),(24,36,1.65),(41,52,-3.3)]:
        for i in range(int((b-a)/.33)):
            z=a+.33*i
            box(x+u(-.11,.11),.014,z,u(1.34,1.65),.058,u(.28,.319),mul(wood,u(.64,1.25)),timber,1.56)
    for x,z in [(-23,-14),(26,-6),(-25,13),(23,19),(-24,43),(26,48),(10,55),(12,-27)]:
        ruin(x,z,5)
        ruin(x-2.13,z+2.28,3.8,True)
    for x,z,side in [(-7,7,False),(10,8,False),(1,21,True),(-10,39,False),(8,40,False),
                     (-9,-11,False),(14,-11,False),(-21,2,True),(24,32,False),(-25,29,False),(24,-19,False)]:
        sandbags(x,z,5,side,4)
    for x,z in [(-27,-22),(24,6),(-23,23),(24,40),(-10,55)]:
        walls.append((x,z,2.9,2.9,1.91))
        for a,b in [((-1.4,0,0),(1.4,2.3,0)),((1.4,0,0),(-1.4,2.3,0)),((0,1,-1.5),(0,1,1.5))]:
            tube(add(a,(x,0,z)),add(b,(x,0,z)),.22,(.61,.56,.52),RUST,4)
    # Timber roof over a dugout, open at both ends.
    for sector,(x,z) in enumerate([(.5,3),(-1,16),(2,29)]):
        for s in (-1,1):
            box(x,2.63,z+s*2.17,1.14,.60,.12,wood,timber,1.1)
            panel(2+sector,x,2.63,z+s*2.235,1.06,.56,0,s,.76)
            for j in (-1,1):
                box(x+.36*j,2.66,z+s*1.96,.07,.29,.45,iron)
            for k in (-1,1):
                X=x+k*1.93
                # Lashed diagonal knee braces on each side of the entrance.
                tube((X,1.83,z+s*1.48),(X-k*.71,2.55,z+s*1.48),.087,wood,timber,6)
                for j in range(4):
                    y=1.73+.047*j
                    tube((X,y,z+s*1.51),(X,y+.039,z+s*1.51),.159,(.55,.47,.35),timber,6,caps=False)
        cable((x-1.9,2.42,z-1.66),(x+1.9,2.42,z-1.66),.29,.019,iron)
        for s in (-1,1):
            for d in (-1,1):
                X,Z=x+s*1.93,z+d*1.51
                walls.append((X,Z,.31,.31,2.7))
                tube((X,0,Z),(X,2.52,Z),.146,wood,timber,7)
            tube((x-2.29,2.55,z+s*1.5),(x+2.29,2.55,z+s*1.5),.17,wood,timber)
        for i in range(16):
            X=x-2.04+i*.267
            tube((X,2.79,z-1.91),(X,2.79,z+u(1.7,2.1)),.142,wood,timber,6)
        for i in (-1,1):
            tube((x+i*.75,2.6,z),(x+i*.75,2.32,z),.034,iron,segments=4)
            X=x+i*.75
            tube((X,2.32,z),(X,2.12,z),.067,(2.5,1.35,.49),segments=8)
            for y in (2.12,2.32):tube((X,y-.021,z),(X,y+.021,z),.092,iron,segments=8)
            for j in range(5):
                a=j*2*pi/5
                dx=.076*cos(a);dz=.076*sin(a)
                tube((X+dx,2.32,z+dz),(X+dx,2.12,z+dz),.008,iron,segments=4,caps=False)
            cable((X,2.49,z),(x+i*1.94,2.34,z+1.5),.19,.018,iron)
            for d in (-1,1):
                X=x+i*1.93
                Z=z+d*1.51
                tube((X,1.61,Z),(X-i*.91,2.59,Z),.086,wood,timber,5)
                for y in (1.3,1.35,1.4,1.45):tube((X,y,Z),(X,y+.047,Z),.151,(.54,.48,.34),RUST,7,caps=False)
    for x,z in [(-30,34),(29,12),(-21,-6),(23,-26),(28,55),(-30,-18)]:
        walls.append((x,z,.83,.83,6))
        dead_tree(x,z,u(4,8))
    flanks()
    # Shattered tree line beyond the earthworks.
    for i in range(55):
        a=i*2*pi/55
        x=sin(a)*u(108,124);z=14+cos(a)*u(134,148)
        dead_tree(x,z,u(5,18))
        tube((x,-3,z),(x,u(1,6),z),13,dirt,SAND,8,4,6)
    for x,z in [(-13,110),(70,61),(-89,31),(6,-83)]:
        for i in range(6):
            X=x+3.2*i
            h=u(3.4,11) if i!=2 else 14.5
            box(X,h*.5,z,3.2,h,6,(.43,.39,.33),CAST,3.5)
            for j in range(int(h/3)):
                box(X,3*j+.22,z,3.34,.32,6.45,iron,CAST)
                for s in (-1,1):
                    box(X+s*.735,2+3*j,z,1.06,1.72,6.06,(.11,.10,.08))
                    box(X,2+3*j,z+s*3.1,.26,2.65,.47,ash,CAST)
                box(X,2+3*j,z,3.29,1.68,3.84,(.06,.05,.04))
            for j in range(3):
                tube((X+j*.48-.72,h-.3,z+1),(X+j*.61-.61,h+u(.25,1.96),z+1.3),.062,iron,segments=4)
    for x,z,w,d in ((0,-74.6,131,1),(0,102.6,131,1),(-64.6,14,1,179),(64.6,14,1,179)):
        box(x,.62,z,w,1.24,d,dirt,SAND,1.8)
        for i in range(int(max(w,d)/1.5)):
            X=x+(-w/2+1.5*i if w>1 else 0)
            Z=z+(-d/2+1.5*i if d>1 else 0)
            tube((X,.78,Z),(X,u(1.4,2.59),Z),1.2,dirt,SAND,6,.54,1.5)
    g.model=57
    for i in range(540):
        x,z=u(-32,32),u(-30,58)
        a=u(.045,.275)
        tube((x,-.01,z),(x+.045,u(.035,.106),z),a,mul(dirt,u(.39,1.1)),SAND,5,a*.63)
    # Dry grasses and fragments collect against the shoring.
    for x,z,w,d,h in walls[:10]:
        for _ in range(32):
            X=x+rng.choice((-1,1))*(w/2+u(.04,.31))
            Z=z+u(-d/2,d/2)
            for _ in range(7):
                a,b=u(-.15,.15),u(-.11,.11)
                tip=(X+a*2,u(.12,.59),Z+b*2)
                face([(X+a-.022,0,Z+b),tip,tip,(X+a+.027,0,Z+b+.018)],mul((.31,.27,.15),u(.52,1.4)))
        for _ in range(36):
            X=x+rng.choice((-1,1))*(w/2+u(.05,.46))
            Z=z+u(-d/2,d/2)
            tube((X,-.06,Z),(X+.04,u(.04,.22),Z),u(.09,.24),mul(dirt,u(.46,.93)),SAND,5,.065)
    g.model=50
    # Downed communications line with ceramic insulators.
    for sign in (-1,1):
        for j in range(5):
            X,Z=sign*13,-20+16*j
            tube((X,0,Z),(X,6.3,Z),.16,wood,timber,7,.11)
            box(X,5.87,Z,2.34,.19,.16,wood,timber)
            for i in (-1,0,1):
                tube((X+i,5.92,Z),(X+i,6.21,Z),.093,ash,segments=6)
                if j:cable((X+i,6.2,Z-16),(X+i,6.2,Z),.89+.06*i,.023,iron)
    ground()
    # Occlusion along the foot of the banks and timber posts.
    for (model,mat),vertices in g.parts.items():
        if model in (50,57) and mat in (timber,SAND,CAST):
            for i,v in enumerate(vertices):
                y=v[1]
                if 0<=y<.85:
                    vertices[i]=(*v[:3],*mul(v[3:6],.52+.48*y/.85),*v[6:])
    for lens in (22,23):
        g.parts[lens+32,sky]=[(*v[:6],v[6]+.46,v[7]) for v in g.parts[lens,g.SKY]]
    g.model=56
    # A reusable field case with corner reinforcement, hinges and two orange straps.
    box(0,.176,0,.79,.34,.52,(.43,.49,.33),CAST,.67,.062)
    box(0,.357,0,.82,.09,.55,(.58,.59,.46),CAST,.71,.065)
    for i in (-1,1):
        box(.241*i,.212,0,.057,.414,.563,(1.27,.55,.09))
        box(.241*i,.275,-.29,.073,.12,.021,iron,RUST,.31)
        box(.241*i,.275,.29,.073,.12,.021,iron,RUST,.31)
        box(.098*i,.442,0,.027,.077,.035,iron)
    box(0,.476,0,.22,.025,.035,iron)
    for k in range(3):box(0,.12+k*.06,0,.21,.023,.541,iron)
    g.model=52
    tube((0,.02,0),(0,3.65,0),.059,(1.9,.26,.055),segments=5)
    g.model=53
    for i in range(62):
        x,y,z=u(-13,13),u(-7,9),u(-13,13)
        face([(x,y,z),(x+.037,y+.01,z),(x+.019,y+.047,z+.03),(x,y+.02,z+.03)],(.77,.74,.66))

def flanks():
    # Destroyed farmhouses with open doors and a blast wall on one side.
    for x,z in [(-49,-54),(-48,-14),(-46,24),(-46,70),(41,-47),(47,-6),(46,34),(46,80),(-16,82),(21,67),(5,-54)]:
        ruin(x-3.85,z,5);ruin(x+3.85,z,5)
        ruin(x-6,z+3.6,6,True)
        ruin(x+6,z+6.6,6,True)
        ruin(x-2,z+9,8)
        for j in (-1,1):
            X=x+j*3
            tube((X,2.51,z),(x,4.11,z),.136,wood,timber,5)
            for i in range(4):
                face([(X+j*i*.7,2.66-i*.08,z),(X+j*(i+1)*.7,2.57-i*.08,z),
                      (X+j*(i+1)*.7,2.57-i*.08,z+3.5),(X+j*i*.7,2.66-i*.08,z+u(2,4))],wood,timber,1.3,(0,1,0))
        for _ in range(32):
            a=x+u(-6,6);b=z+u(-.98,1.37)
            tube((a,-.06,b),(a+.07,u(.015,.23),b),u(.13,.41),ash,CAST,5,.078)
    # A second broken trench line to the south and the north.
    for z in (-65,-43,62,92):
        for X in (-27,19):
            bank(X-8,X+8,z-3,z+2,u(1.63,2.24))
    for z in (-29,9,53,85):
        for x in (-55,54):
            bank(x-3,x+3,z-6,z+6,1.69)
    for x,z in [(-36,-41),(36,-29),(-39,5),(38,11),(36,55),(-38,49),(-5,73),(9,85),(-4,-35),(25,-53),(-16,-54)]:
        sandbags(x,z,6,False,4)
        dead_tree(x+1.5,z+.02,u(4,8))
    # Burned-out tracked hulls. Static cover, with the collapsed turret inside the footprint.
    for x,z,a in [(-43,-32,.45),(45,14,-.38),(-34,88,-.25),(6,65,.4),(24,-37,.51)]:
        walls.append((x,z,3.74,7.55,2.25))
        box(x,.85,z,3.54,1.09,7.44,iron,RUST,2,.34)
        box(x,1.32,z,3.55,.37,7.21,(.35,.37,.31),CAST,2,.26)
        tube((x,1.42,z),(x,2.21,z),1.64,(.45,.42,.33),RUST,10,1.04,2)
        tube((x,2.21,z),(x,2.37,z),.54,iron,RUST,12)
        tube((x,1.89,z),(x+2*a,1.66,z+3.64),.134,iron,RUST,8,.096)
        for s in (-1,1):
            X=x+1.68*s
            for i in range(7):
                Z=z-2.95+.97*i
                tube((X,.56,Z),(X+s*.19,.56,Z),.47,iron,RUST,10)
                tube((X+s*.19,.56,Z),(X+s*.22,.56,Z),.21,ash,RUST,8)
            for i in range(18):box(X,.12,z-3.4+.4*i,.41,.13,.36,iron,RUST)
