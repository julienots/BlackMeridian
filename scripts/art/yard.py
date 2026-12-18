import geometry as g
from geometry import box,tube,quad,face,cable,mul,add,sin,cos,pi,CAST,WHITE,ROAD,BLUE,SHUTTER,RUST,SKY,SAND
import numpy as np
from random import Random

rnd=Random(702)
steel=(.32,.34,.36)
zinc=(.67,.66,.59)
black=(.105,.12,.14)
paint=(1.14,.6,.16)
warm=(1.45,1.24,.86)
wall=(1.3,1.26,1.18)
red=(.62,.225,.13)
blue=(.22,.385,.43)
obstacles=[]

def atmosphere():
    g.model=0
    def vertex(i,j):
        a=i*pi/32
        b=j*pi/32
        return (160*sin(a)*cos(b),160*sin(b),160*cos(a)*cos(b))
    for j in range(-5,16):
        for i in range(-32,32):
            corners=[(i,j),(i+1,j),(i+1,j+1),(i,j+1)]
            quad(SKY,[vertex(*p) for p in corners],[(1.12,1.05,1)]*4,[(.52+a/64,.51-b/32) for a,b in corners])
    g.model=1

def ground():
    xs=np.arange(-13,13.01,.25)
    zs=np.arange(-6,31.01,.25)
    x,z=np.meshgrid(xs,zs)
    light=np.ones_like(x)
    ao=np.ones_like(x)
    for cx,cz,w,d,h in obstacles:
        dx=np.maximum(abs(x-cx)-w/2,0)
        dz=np.maximum(abs(z-cz)-d/2,0)
        ao=np.minimum(ao,.58+.42*np.clip(np.hypot(dx,dz)*1.1,0,1))
        a=np.maximum(np.maximum((cx-x-w/2)/1.12,(cz-z-d/2)/.964),0)
        b=np.minimum(np.minimum((cx-x+w/2)/1.12,(cz-z+d/2)/.964),h)
        light=np.minimum(light,1-np.clip((b-a)*6,0,1))
    v=ao*(1+.07*np.cos(.38*x+.44*z)+.045*np.sin(1.9*x-z))
    rgb=np.stack([v*(.83+.96*light),v*(.94+.65*light),v*(1.07+.32*light)],axis=-1).tolist()
    for j,z0 in enumerate(zs[:-1]):
        for i,x0 in enumerate(xs[:-1]):
            corners=[(i,j),(i+1,j),(i+1,j+1),(i,j+1)]
            quad(ROAD,[(xs[a],0,zs[b]) for a,b in corners],[rgb[b][a] for a,b in corners],
                 [((xs[a]+.195*zs[b])/5,(zs[b]-.195*xs[a])/5) for a,b in corners])
    for x in (-9.8,-1.85,1.85,9.8):
        for z in range(-4,28,2):
            box(x,.004,z,.075,.005,1.72,(1.28,.97,.45) if abs(x)>2 else (1.33,1.37,1.41),CAST,1.1)
    for z in (1,9,17,25):
        box(0,.007,z,3.8,.005,.09,(1.65,1.2,.57),CAST,1)
    for _ in range(230):
        x=rnd.uniform(-10,10); z=rnd.uniform(-4,28)
        if abs(x)<2:continue
        r=rnd.uniform(.009,.058)
        tube((x,0,z),(x+.012,r*.56,z),r,(.66,.61,.53),SAND,6,r*.67)

def crane(x,z,h,s):
    for k in (-1,1):
        for l in (-1,1):
            tube((x+2.3*k,0,z+2*l),(x+1.1*k,h,z+1.1*l),.23,paint)
    for i in range(6):
        y=i*h/6
        for k in (-1,1):
            tube((x+1.7*k,y,z-1.6),(x-1.7*k,y+h/6,z-1.6),.10,paint)
    box(x,h,z,4.8,1.3,4,paint)
    box(x-3*s,h+1,z,3,2,2.4,steel)
    box(x+s,h+1.5,z-1.38,1.6,2.1,1.5,warm)
    box(x+s,h+1.83,z-2.16,1.35,1.0,.1,black)
    for k in (-1,1):
        tube((x+2*k,h,z),(x,h+7,z),.14,paint)
        tube((x-5*s,h+.3,z+k*.7),(x+18*s,h+2.1,z+k*.7),.12,paint)
        tube((x-5*s,h+1.5,z+k*.7),(x+18*s,h+3.3,z+k*.7),.091,paint)
        for i in range(-5,18):
            tube((x+i*s,h+.7+i*.078+1.2*(i%2),z+k*.7),(x+(i+1)*s,h+.778+i*.078+1.2*((i+1)%2),z+k*.7),.066,paint)
    for i in (-5,12,18):
        tube((x,h+7,z),(x+i*s,h+1.9+i*.078,z),.038,black)
    for k in (-1,1): tube((x+14*s,h+1,z+.3*k),(x+14*s,h-6,z+.18*k),.029,black)
    box(x+14*s,h-6,z,.6,.87,.7,steel)

def hangar(x,z,w,d,h):
    obstacles.append((x,z,w,d,h))
    box(x,h/2,z,w,h,d,wall,CAST,4,.09)
    box(x,h*.71,z,w+.07,h*.54,d+.08,(.67,.81,.84),SHUTTER,4)
    for y in (h,h*.46):
        box(x,y,z,w+.26,.25,d+.25,steel)
    for s in (-1,1):
        for i in range(0,int(d)+1,3):
            box(x+s*w/2,h/2,z-d/2+i,.21,h,.23,steel)
        for i in range(0,int(w),2):
            box(x-w/2+i,h*.73,z+s*(d/2+.1),.115,h*.53,.13,steel)
        box(x,h*.74,z+s*(d/2+.07),w-.32,h*.158,.08,(.105,.18,.23))
    for y in (h*.67,h*.805):
        box(x,y,z-d/2-.16,w,.085,.12,zinc)
    for s in (-1,1):
        a=(x+s*w/2,h,z-d/2)
        b=(x,h+1.6,z-d/2)
        face([a,b,add(b,(0,0,d)),add(a,(0,0,d))],steel,RUST,4,(s*.3,.9,0))
        tube(a,b,.12,black)
    face([(x-w/2,h,z-d/2),(x,h+1.6,z-d/2),(x+w/2,h,z-d/2),(x,h,z-d/2)],steel)
    for i in (-1,1):
        xx=x+i*w*.245
        box(xx,1.78,z-d/2-.12,w*.39,3.56,.18,(.88,.96,.96),SHUTTER,3)
        box(xx,3.68,z-d/2-.15,w*.42,.23,.3,steel)
        box(xx,3.89,z-d/2-.29,1.16,.09,.13,(2,1.8,1.4))

def container(x,z,base,colour):
    w,d,h=2.52,6,2.58
    a=z-3
    if base==0:obstacles.append((x,z,w+.14,d+.22,h))
    else:obstacles[-1]=(x,z,w+.14,d+.22,base+h)
    box(x,base+1.29,z,w,h,d,colour,CAST,3,.04)
    for k in (-1,1):
        xx=x+k*1.25
        for i in range(22):
            box(xx,base+1.3,a+.28+i*.26,.105,2.33,.115,mul(colour,1.3),CAST,2,.014)
        for y in (base+.067,base+2.52):
            box(xx,y,z,.17,.13,6.12,colour)
            box(x,y,z+k*3,2.56,.13,.14,colour)
        for end in (-1,1):
            zz=z+3*end
            box(xx,base+1.28,zz,.16,2.56,.16,colour)
            box(x+k*.583,base+1.3,zz,1.14,2.26,.085,mul(colour,1.24),CAST,2)
            for i in (.27,.91):
                tube((x+i*k,base+.14,zz+.081*end),(x+i*k,base+2.43,zz+.081*end),.028,zinc)
                box(x+i*k,base+.9,zz+.12*end,.29,.055,.05,steel)
            for y in (.37,1.3,2.2):box(xx-k*.12,base+y,zz+.1*end,.224,.098,.07,zinc)
    for side in (-1,1):
        for i in range(4):
            box(x+side*1.314,base+2.35,a+.48+i*.13,.012,.09,.08,warm)
        for t in (a+.24,a+5.76):
            for h0 in (.065,2.52):
                box(x+side*1.337,base+h0,t,.01,.079,.13,black)
    box(x+.58,base+1.8,a-.06,.43,.22,.022,paint)
    for i in range(5):box(x-.59,base+2.18-i*.065,a-.06,.32 if i%2 else .26,.033,.02,zinc)

def barrier(x,z,w):
    obstacles.append((x,z,w,.72,1.05))
    section=[(-.36,.018),(-.36,.26),(-.157,.62),(-.118,1.02),(-.08,1.06),(.08,1.06),(.118,1.02),(.157,.62),(.36,.26),(.36,.018)]
    for i in range(1,len(section)):
        p,q=section[i-1:i+1]
        a=(x-w/2,p[1],z+p[0]); b=(x-w/2,q[1],z+q[0])
        face([a,b,add(b,(w,0,0)),add(a,(w,0,0))],wall,CAST,1.75)
    for s in (-1,1):
        for i in range(1,len(section)):
            p,q=section[i-1:i+1]
            xx=x+s*w/2
            face([(xx,.35,z),(xx,p[1],z+p[0]),(xx,q[1],z+q[0]),(xx,.35,z)],wall,CAST,1.75,(s,0,0))
        for k in (-1,1):
            box(x+k*(w*.5-.3),.82,z+.152*s,.18,.16,.03,paint)
    for i in range(int(w/.38)-1):
        a=x-w*.5+.13+i*.38
        face([(a,.63,z-.16),(a+.22,.63,z-.16),(a+.43,1,z-.124),(a+.21,1,z-.124)],
             (.29,.28,.26) if i%2 else (2.2,1.45,.42),CAST,1,(0,0,-1))

def yard():
    atmosphere()
    hangar(0,35,18,12,8)
    hangar(-16,9,10,26,6.2)
    hangar(16,19,10,24,7.3)
    hangar(2,-11,28,12,6)
    crane(-17,42,19,1); crane(29,35,15,-1)
    for i in range(5):
        h=3.9+.68*i
        tube((-10.55,h,10),(-10.55,h,28),.16,steel,segments=12)
        for z in range(10,29,3):
            tube((-10.55,h,z),(-10.55,h,z+.095),.192,zinc,segments=12)
    for x,z,h in [(-9,33,12),(11,34,11),(13,42,15),(-25,29,18),(14,-1,13)]:
        tube((x,0,z),(x,h,z),2.9,(1.08,1.15,1.15),CAST,segments=32,scale=6)
        for y in (h-.25,h*.56,h*.31):tube((x,y,z),(x,y+.15,z),2.99,steel,segments=32)
        tube((x,h,z),(x,h+1.3,z),2.96,steel,segments=32,r2=.8)
        tube((x,h,z),(x,h+3,z),.35,steel)
    for x in (-10.9,10.9):
        box(x,1.42,12,.28,2.84,34,wall,CAST)
        for y in (2.96,3.36,3.8,4.25):
            tube((x,y,-5),(x,y,29),.032,black)
        for z in range(-5,30,3):
            tube((x,0,z),(x,4.36,z),.066,steel)
        for z in (2,22):
            tube((x,0,z),(x,8,z),.14,steel,r2=.073)
            box(x,7.79,z,1.79,1.1,.19,black)
            for i in range(4):
                for j in range(2):box(x-.63+i*.42,7.52+j*.53,z-.10,.35,.37,.08,(2.3,2,1.52))
            cable((x,7.23,z),(-x,7.56,z-.32),1.22 if x<0 else 1.57)
        for i in range(3):cable((x,7.2+i*.2,2),(x,7.6,22),1+i*.36)
    for x,z,c in [(-7,8,blue),(7,13,red),(-7,21,red),(5,24,blue),(8,24,blue)]:
        container(x,z,0,c)
        if z in (8,24):container(x,z,2.58,(.66,.59,.42) if z==8 else red)
    for x,z,w in [(-3,6,2.6),(3.3,8,2.8),(.2,14,3.7),(-3.3,20,2.4),(2.6,20,2.4),(-7,1,4),(7,4,3.5)]:
        barrier(x,z,w)
    for x,z in [(-8,3),(8,8),(-6,14),(4,16),(-4,25)]:
        for i in range(2):
            xx=x+.64*i
            tube((xx,0,z),(xx,.92,z),.299,(1.07,1.16,1.21),RUST,20,scale=2)
            for y in (.04,.29,.62,.9):tube((xx,y,z),(xx,y+.024,z),.316,steel,segments=20)
            tube((xx,.43,z),(xx,.54,z),.301,paint,segments=20)
        obstacles.append((x+.32,z,1.25,.62,.94))
    # Service bay stencil, fitted to the front of the centre shed.
    for i,mask in enumerate(("1110111","1010001","1010010","1010010","1110010")):
        for j,k in enumerate(mask):
            if k=="1":box((j-3)*.31,6.9-.32*i,28.57,.304,.317,.025,(1.8,1.48,.93))
    ground()
