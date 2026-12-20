"""Crête polaire. Field station at the edge of a frozen lake, 96 by 132 m."""
from math import sin, cos, pi, sqrt
from random import Random
import numpy as np
import geometry as g
from surfaces import panel
from geometry import box, tube, quad, face, cable, mul, add, sub, norm, cross, CAST, RUST, SHUTTER, ROAD

SNOW, ALPS = 13,14
walls=[]
roofs=[]
rng=Random(601)
u=rng.uniform
ice=(1.03,1.08,1.13)
rust=(1.17,.43,.197)
blue=(.24,.47,.61)
steel=(.225,.275,.312)
iron=(.09,.12,.143)
zinc=(.67,.73,.77)
amber=(1.32,.655,.23)

def ground():
    xs=np.linspace(-49,49,99)
    zs=np.linspace(-53,81,135)
    x,z=np.meshgrid(xs,zs)
    shade=np.ones_like(x)
    ao=np.ones_like(x)
    for X,Z,w,d,h in walls:
        dx=np.maximum(abs(x-X)-w/2,0)
        dz=np.maximum(abs(z-Z)-d/2,0)
        ao=np.minimum(ao,.54+.46*np.clip(np.hypot(dx,dz)*.74,0,1))
        a=np.maximum(np.maximum((X-x-w/2)/.73,(Z-z-d/2)/.95),0)
        b=np.minimum(np.minimum((X-x+w/2)/.73,(Z-z+d/2)/.95),h)
        shade=np.minimum(shade,1-np.clip((b-a)*4,0,1))
    v=ao*(1+.035*np.sin(x*.71+z*.55)+.031*np.cos(x*.17-z*.64))
    for X,Z in ((-25,37),(25,1)):
        shade*=1-.89*np.clip(np.minimum(5.1-abs(x-X+1.6),7.4-abs(z-Z+2.7)),0,1)
    # Packed tracks on the supply roads.
    for X in (-25,0,25):
        offset=abs(x-X-1.6*np.sin(z*.09))
        v*=1-.24*np.clip(1-abs(offset-1.35),0,1)
    rgb=np.stack([v*(.52+.58*shade),v*(.65+.43*shade),v*(.85+.22*shade)],axis=-1).tolist()
    for j in range(len(zs)-1):
        for i in range(len(xs)-1):
            corners=[(j,i),(j+1,i),(j+1,i+1),(j,i+1)]
            quad(SNOW,[(xs[b],-.014,zs[a]) for a,b in corners],[rgb[a][b] for a,b in corners],
                 [((xs[b]+zs[a]*.3)/5.7,(zs[a]-xs[b]*.3)/5.7) for a,b in corners])

def drift(x,z,w,d,h):
    prev=None
    for level,radius in ((-.09,1),(.48*h,.79),(.89*h,.47),(h,.04)):
        ring=[]
        for i in range(10):
            a=i*pi/5
            r=radius*u(.9,1.13)
            ring.append((x+w*r*sin(a),level,z+d*r*cos(a)))
        if prev:
            for i in range(10):
                face([prev[i-1],prev[i],ring[i],ring[i-1]],ice,SNOW,4)
        prev=ring

def lab(number,x,z,w,d,h,color):
    walls.append((x,z,w,d,h))
    box(x,.49,z,w,1,d,(.98,1.01,1.08),CAST,3,.32)
    box(x,h/2+.24,z,w-.19,h-.6,d-.19,color,SHUTTER,2,.19)
    for y,t,c in ((1.05,.17,steel),(h-1.95,.49,zinc),(h-.12,.33,iron),(h+.1,.17,ice)):
        box(x,y,z,w+.19,t,d+.2,c,SNOW if c==ice else CAST,3,.18)
    for s in (-1,1):
        Z=z+s*d/2
        # Warning placard, a frost-capped canopy and a serrated steel threshold.
        panel(5,x+1.29,1.94,Z-s*.054,.37,.55,0,s)
        box(x,3.08,Z+s*.31,2.63,.085,.89,ice,SNOW,1.4,.04)
        box(x,.04,Z+s*.44,2.3,.12,.88,steel,CAST,1.4,.05)
        for k in range(10):
            a=x-1.10+.22*k
            face([(a,.11,Z+s*.89),(a+.125,.11,Z+s*.89),
                  (a+.24,.11,Z+s*.69),(a+.115,.11,Z+s*.69)],amber,n=(0,1,0))
        for k in range(9):
            a=x-1.19+.284*k
            tube((a,3.07,Z+s*.742),(a,2.91-.17*sin(7*k+number)**2,Z+s*.754),
                 .037,ice,segments=4,r2=.003,caps=False)
        # Reinforced glazed band, portholes, insulated door and its heater.
        box(x,h-1.18,Z,w-.72,.91,.08,iron)
        for i in range(int(w/1.6)):
            X=x-w/2+1.16+i*1.52
            box(X,h-1.18,Z+s*.05,1.29,.68,.069,(1.64,1.1,.69) if i%4==1 else (.2,.33,.41))
            panel(13 if i%4==1 else 14,X,h-1.18,Z+s*.093,1.28,.68,0,s,1.12 if i%4==1 else .63)
            box(X,h-1.18,Z+s*.1,.057,.69,.048,steel)
        box(x,1.36,Z+s*.069,2.1,2.79,.16,iron)
        for j in (-1,1):
            box(x+.47*j,1.31,Z+s*.17,.9,2.47,.077,(.92,.98,1.06),RUST,2)
            box(x+.48*j,1.7,Z+s*.22,.44,.54,.04,iron)
            box(x+.13*j,1.17,Z+s*.23,.049,.39,.066,zinc)
        box(x,2.96,Z+s*.31,2.63,.18,.88,steel,CAST)
        box(x,2.87,Z+s*.49,1.29,.085,.12,(2.3,1.87,1.04))
        for j in (-1,1):
            X=x+(w/2-.49)*j
            tube((X,.12,Z),(X,h-.35,Z),.146,zinc,RUST,6)
            for y in (.22,.61,1):box(X,y,Z,.36,.19,.36,amber)
            drift(x+(w/2-1.9)*j,Z,1.99,.92,u(.34,.87))
        X=x+s*w/2
        for i in (-1,1):
            box(X,h*.5,z+i*(d*.5-1.5),.19,h,.29,zinc,CAST)
        box(X,2.4,z,.15,1.68,3.54,iron)
        for i in range(8):box(X+s*.13,1.74+.18*i,z,.095,.075,3.31,steel)
        # Service ladder, brackets and strip lights on the long sides.
        if x*s>0:
            Y=z+d*.26
            for j in (-1,1):
                tube((X+s*.21,.48,Y+j*.37),(X+s*.21,h+.86,Y+j*.37),.061,steel,segments=5)
            for k in range(int(h/.32)+1):
                y=.51+.32*k
                tube((X+s*.21,y,Y-.37),(X+s*.21,y,Y+.37),.045,zinc,segments=4,caps=False)
        # Recessed hazard plate, slatted vents and electrical conduit.
        X=x-2.84
        box(X,1.88,Z+s*.014,1.71,1.58,.12,iron)
        for k in range(7):
            box(X,1.32+k*.17,Z+s*.091,1.56,.076,.12,zinc,CAST,.79)
        for j in (0,1):
            tube((X-.94-j*.18,.2,Z+s*.07),(X-.94-j*.18,h-2.32,Z+s*.07),.054,steel,segments=5)
        box(x+2.53,2.01,Z+s*.04,1.81,1.52,.11,iron)
        strokes=("abcdef","bc","abged","abgcd","fgbc","afgcd","afgecd","abc","abcdefg","abcdfg")
        for idx,digit in enumerate(f"{number:02d}"):
            for k in strokes[int(digit)]:
                dx,dy,a,b={'a':(0,.57,.6,.112),'b':(.32,.3,.11,.5),'c':(.32,-.3,.11,.5),
                    'd':(0,-.57,.6,.112),'e':(-.32,-.3,.11,.5),'f':(-.32,.3,.11,.5),'g':(0,0,.62,.11)}[k]
                box(x+2.53-s*(.83*(idx-.5)+dx*.86),2.01+dy,Z+s*.107,a*.86,b,.032,ice)
        for k in range(int(w)):
            X=x-w*.5+.5+k
            tube((X,h-.02,Z+s*.16),(X,h-u(.16,.56),Z+s*.17),.064,ice,segments=4,r2=.005,caps=False)
        if z in (-13,-31,46,61):
            for j in (-1,1):
                face([(x+j*(w*.5+.27),h+.22,z-d*.5-.3),(x,h+2.33,z-d*.5-.3),
                      (x,h+2.33,z+d*.5+.3),(x+j*(w*.5+.27),h+.22,z+d*.5+.3)],ice,SNOW,4,(j*.28,.96,0))
            face([(x-w*.5,h+.13,Z),(x,h+2.36,Z),(x,h+2.36,Z),(x+w*.5,h+.13,Z)],color,SHUTTER,2,(0,0,s))
    for i in (0,1):
        X=x-w*.33+i*1.03
        tube((X,h,z),(X,h+1.65+i*.42,z),.34,zinc,RUST,8)
        tube((X,h+1.46+i*.42,z),(X,h+1.72+i*.42,z),.414,steel,segments=8)

def dish(x,z,y,r,a):
    # Paraboloid on a trussed, fixed elevation mount.
    axis=(cos(a)*.8,.6,sin(a)*.8)
    e=(-sin(a),0,cos(a))
    f=cross(e,axis)
    hub=(x,y+r*.97,z)
    tube((x,y-.1,z),hub,.71,steel,CAST,10,.53)
    for i in (-1,1):
        tube((x+i*r*.54,y,z),hub,.19,zinc,segments=6)
    def pt(i,b):
        theta=i*pi/14
        return add(hub,add(mul(axis,b*b*r*.31),add(mul(e,r*b*cos(theta)),mul(f,r*b*sin(theta)))))
    feed=add(hub,mul(axis,r*.88))
    for i in range(28):
        for j in range(5):
            p=[pt(i,j/5),pt(i+1,j/5),pt(i+1,(j+1)/5),pt(i,(j+1)/5)]
            face(p,(1.47,1.57,1.7) if i%7 else (1.14,1.25,1.3),CAST,2,axis)
        tube(pt(i,1),pt(i+1,1),.064,zinc,segments=5,caps=False)
        if i%2==0:tube(hub,pt(i,1),.087,steel,segments=5,caps=False)
        if i%7==0:tube(pt(i,.82),feed,.041,iron,segments=5)
    tube(add(feed,mul(axis,-.46)),feed,.39,rust,segments=8)

def mast(x,z,h):
    walls.append((x,z,3.5,3.5,h))
    box(x,.69,z,3.5,1.39,3.5,zinc,CAST,2,.21)
    def anchor(i,j):
        a=pi*.5*i+.785
        return (x+cos(a)*(2-.124*j),1.25+j*h/11,z+sin(a)*(2-.124*j))
    for i in range(4):
        tube(anchor(i,0),anchor(i,11),.095,iron,segments=6)
        for j in range(11):
            c=rust if j%4<2 else zinc
            tube(anchor(i,j),anchor(i+1,j+1),.084,c,segments=5,caps=False)
            tube(anchor(i,j),anchor(i+1,j),.066,c,segments=5,caps=False)
    for i in (-1,1):
        box(x+.97*i,h-.5,z,.29,3.2,.72,zinc,CAST)
        cable((x,h-3,z),(x+i*6,.3,z+5),.42,.022,iron)
    tube((x,h+1,z),(x,h+3,z),.069,iron)
    tube((x,h+3,z),(x,h+3.38,z),.161,(2,.19,.053))

def tanks(x,z):
    walls.append((x,z,6,3.75,4.9))
    box(x,.29,z,6,.58,3.75,steel,CAST,2,.25)
    for i in (-1,1):
        X=x+1.41*i
        tube((X,.4,z),(X,4.79,z),1.29,(1.4,1.52,1.62),CAST,16,scale=3)
        tube((X,4.75,z),(X,5.31,z),1.29,ice,SNOW,16,.47,3)
        for y in (.78,1.92,4.05):tube((X,y,z),(X,y+.17,z),1.317,rust,segments=16,caps=False)
        tube((X,.45,z-1.43),(X,4.9,z-1.43),.083,iron,segments=6)
    tube((x-1.43,5.33,z),(x+1.43,5.33,z),.127,steel,segments=6)
    drift(x,z-1.85,2.7,.8,.46)

def cover(x,z,side):
    w,d=(1.56,4.2) if side else (4.2,1.56)
    walls.append((x,z,w,d,1.33))
    box(x,.62,z,w,1.27,d,(.87,.93,1.05),CAST,2,.145)
    box(x,1.29,z,w,.16,d,ice,SNOW,2,.105)
    for i in (-1,1):
        X,Z=(x,z+i*1.39) if side else (x+i*1.39,z)
        box(X,.72,Z,w+.071 if side else .25,.88,.25 if side else d+.071,rust,RUST,.8,.025)
    drift(x-.4,z-.51,w*.56,d*.72,.41)

def gallery(x,z,color):
    # Both sides stay open between the three supporting frames.
    for j in (-1,0,1):
        Z=z+j*6
        for sign in (-1,1):
            X=x+sign*3.59
            walls.append((X,Z,.67,.67,4.6))
            box(X,.41,Z,.67,.82,.67,zinc,CAST,1.5,.1)
            box(X,2.49,Z,.34,4.22,.31,color,SHUTTER,2)
            tube((X,2.94,Z),(X-sign*1.73,4.5,Z),.162,steel,segments=4)
            for i in range(3):box(X,.24+i*.22,Z,.68,.118,.68,iron)
        box(x,4.44,Z,7.84,.27,.39,steel)
        box(x,4.27,Z,2.5,.084,.144,(2.3,1.83,1.44))
    for sign in (-1,1):
        X=x+sign*4.22
        for y,c,mat in ((4.62,color,SHUTTER),(4.79,ice,SNOW)):
            face([(X,y,z-7),(x,y+.84,z-7),(x,y+.84,z+7),(X,y,z+7)],c,mat,3,(sign*.17,1 if mat==SNOW else -1,0))
        box(X,4.63,z,.144,.43,14.4,steel,CAST)
        for j in (-1,1):cable((X,4.51,z),(X,4.51,z+j*6),.61,.043,iron)

def build():
    g.model=61
    for v in g.parts[0,g.SKY]:g.parts[61,ALPS].append((*v[:3],1,1,1,v[6]+.18,v[7]-.01))
    for lens in (22,23):
        g.parts[lens+40,ALPS]=[(*v[:6],v[6]+.039,v[7]) for v in g.parts[lens,g.SKY]]
    g.model=60
    # Open lanes along x = 0 and z = 0, service streets at x = ±25.
    for number,spec in enumerate([(-14,12,13,12,6,rust),(15,18,14,14,7,blue),
        (-34,-13,11,16,5.5,blue),(35,-20,12,12,6,rust),(-12,-31,14,13,7,blue),
        (13,-41,13,9,5,rust),(-12,46,16,11,6,blue),(12,57,14,13,6.5,rust),
        (-34,61,13,11,5,rust),(35,46,13,14,6,blue),(-34,28,12,11,5,rust)],1):
        lab(number,*spec)
    dish(-14,12,6,6.5,.4)
    dish(12,57,6.5,7.5,2.81)
    dish(35,-20,6,5.2,2)
    for x,z,h in [(-35,9,23),(34,21,26),(-27,-41,17),(24,68,22)]:mast(x,z,h)
    for x,z in [(-15,-12),(16,-14),(-12,31),(10,36),(-35,-34),(33,5),(37,65),(-12,68)]:tanks(x,z)
    for x,z in [(-4,7),(4,21),(-5,25),(4,4),(24,-11),(-24,17),(-21,32),(25,33),
                (26,55),(-25,58),(8,73),(-7,-44),(-25,-26),(22,-35),(-5,-19),(6,-24),
                (37,32),(-34,42),(-34,74),(37,-43),(-40,16),(40,-7),(33,74),(-40,-26)]:
        cover(x,z,abs(x)>20)
    gallery(-25,37,rust)
    gallery(25,1,blue)
    # Leeward banks leave the playable lanes and doorways clear.
    for x,z,w,d,h in walls[:11]:
        for s in (-1,1):
            drift(x+s*(w*.5-.98),z-d*.5,1.21,.49,.43+.21*sin(x))
    # Insulated overhead steam lines between the labs.
    for z in (14,48,-31):
        for i in (0,1):
            y=4.52+i*.76
            tube((-20,y,z),(22,y,z),.31,zinc,CAST,9,scale=2)
            for k in range(-19,22,3):tube((k,y,z),(k+.12,y,z),.357,iron,segments=8,caps=False)
        for x in (-5,5):
            if z==14 or (x==5 and z<0):
                walls.append((x,z,.5,.5,5.7))
                box(x,2.8,z,.5,5.6,.5,rust,RUST,2)
                for k in range(3):box(x,.32+k*.34,z,.54,.16,.54,amber)
    # The distant mountain panorama continues beyond the security perimeter.
    for x,z,w,d in ((0,-52.4,98,.68),(0,80.4,98,.68),(-48.4,14,.68,134),(48.4,14,.68,134)):
        box(x,.52,z,w,1.04,d,zinc,CAST)
        for i in range(int(max(w,d)/4)):
            X=x if w<1 else x-w/2+i*4
            Z=z if d<1 else z-d/2+i*4
            tube((X,.8,Z),(X,2.23,Z),.081,iron,segments=5)
            drift(X,Z,2.6 if w>1 else 1.1,2.6 if d>1 else 1.1,u(.38,1.43))
        for y in (1.42,1.77,2.12):
            tube((x-w*.5,y,z-d*.5),(x+w*.5,y,z+d*.5),.027,steel,segments=4)
    ground()
    g.model=64
    for _ in range(126):
        x,y,z=u(-12,12),u(-9,9),u(-12,12)
        a=u(.007,.023)
        quad(0,[(x,y,z),(x+a,y+2*a,z),(x+2*a,y+2*a,z+a),(x+a,y,z+a)],[(1,1,1)]*4,[(0,0)]*4)
    g.model=65
    for i in range(24):
        a=i*pi/12;b=(i+1)*pi/12
        tube((3.5*sin(a),.058,3.5*cos(a)),(3.5*sin(b),.058,3.5*cos(b)),.055,(1,1,1),segments=4,caps=False)
    g.model=66
    tube((0,0,0),(0,3.8,0),.044,(1,1,1),segments=6)
    for i in range(8):
        def at(j,h):return (.165*j,h+.079*sin(j*.92),.14*sin(j*1.38))
        face([at(i,3.1),at(i,3.78),at(i+1,3.78),at(i+1,3.1)],(1.43,1.43,1.43))
