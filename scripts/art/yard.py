import geometry as g
from surfaces import panel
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
# Roof undersides that are not obstacles: (x, z, width, depth, height).
roofs=[(0,46,30.6,18,5.4)]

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
    xs=np.linspace(-64,64,129)
    zs=np.linspace(-74,102,177)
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
    light*=1-.83*np.clip(np.minimum(14-abs(x+3.1),9-abs(z-43)),0,1)
    v=ao*(1+.07*np.cos(.38*x+.44*z)+.045*np.sin(1.9*x-z))
    rgb=np.stack([v*(.6+1.06*light),v*(.735+.82*light),v*(.885+.52*light)],axis=-1).tolist()
    for j,z0 in enumerate(zs[:-1]):
        for i,x0 in enumerate(xs[:-1]):
            corners=[(i,j),(i+1,j),(i+1,j+1),(i,j+1)]
            quad(ROAD,[(xs[a],0,zs[b]) for a,b in corners],[rgb[b][a] for a,b in corners],
                 [((xs[a]+.195*zs[b])/5,(zs[b]-.195*xs[a])/5) for a,b in corners])
    for x in (-29.5,-14.65,-1.85,1.85,14.65,24):
        for z in range(-28,57,2):
            box(x,.004,z,.075,.005,1.72,(1.28,.97,.45) if abs(x)>2 else (1.33,1.37,1.41),CAST,1.1)
    for z in (-5,1,9,17,25,33):
        box(0,.007,z,3.8,.005,.09,(1.65,1.2,.57),CAST,1)
    for _ in range(230):
        x=rnd.uniform(-31,31); z=rnd.uniform(-29,57)
        if abs(x)<2:continue
        r=rnd.uniform(.009,.058)
        tube((x,0,z),(x+.012,r*.56,z),r,(.66,.61,.53),SAND,4,r*.67)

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
        panel(0,x,h*.59,z+s*(d/2+.18),min(w*.23,2.46),h*.17,0,s)
        for k in range(int(w/2)):
            panel(14,x-w/2+1+k*2,h*.74,z+s*(d/2+.12),1.81,h*.134,0,s,.79)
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
            # Folded corrugation, without hidden backs or caps.
            t=a+.28+i*.26
            for (u,r),(v,q),shade in [((-.081,0),(-.05,.049),.69),((-.05,.049),(.05,.049),1.18),((.05,.049),(.081,0),.88)]:
                xa=xx+k*(r+.012)
                xb=xx+k*(q+.012)
                face([(xa,base+.14,t+u),(xa,base+2.44,t+u),(xb,base+2.44,t+v),(xb,base+.14,t+v)],
                     mul(colour,shade),CAST,2,(k,0,0))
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
    panel(9,x+.58,base+1.8,a-.06,.51,.47)
    panel(8,x-.58,base+1.8,z+3.06,.51,.47,0,1)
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

def tank(x,z,h):
    """Oil storage drums on a square retaining plinth, with a service catwalk."""
    obstacles.append((x,z,5.6,5.6,h))
    box(x,.39,z,5.6,.78,5.6,wall,CAST,3,.18)
    tube((x,.75,z),(x,h,z),2.72,(1.18,1.22,1.19),CAST,24,scale=5)
    tube((x,h,z),(x,h+.76,z),2.73,steel,WHITE,24,1.14)
    for y in (1,2.4,h*.58,h-.23):
        tube((x,y,z),(x,y+.14,z),2.75,steel,WHITE,24,caps=False)
    tube((x,2.6,z),(x,3.37,z),2.74,(.89,.38,.16),CAST,24,scale=3,caps=False)
    for side in (-1,1):
        for i in (-1,1):
            tube((x+side*.31,.78,z+2.74*i),(x+side*.31,h+.67,z+2.74*i),.046,paint,segments=6)
    # Fuel manifests and a storm drain on the service side.
    for s in (-1,1):
        box(x+s*2.718,3.98,z,.08,1.1,1.54,steel)
        panel(1,x+s*2.764,3.98,z,1.49,1.04,s,0,.88)
        panel(8,x+1.22,1.76,z+s*2.51,.79,.64,.45,s*.893)
    tube((x+2.75,.83,z+1.21),(x+2.75,h-.1,z+1.21),.106,steel,RUST,8)
    for y in (1,1.45,3.14,h-.22):
        tube((x+2.75,y,z+1.21),(x+2.75,y+.09,z+1.21),.148,paint,segments=8,caps=False)
        box(x+2.52,y,z+1.21,.56,.05,.06,zinc)
    for i in range(3,int(h*3)):
        tube((x-.3,i/3,z+2.74),(x+.3,i/3,z+2.74),.033,steel,segments=4,caps=False)
    for i in range(12):
        def rim(j,y):return (x+2.64*cos(j*pi/6),y,z+2.64*sin(j*pi/6))
        tube(rim(i,h),rim(i,h+1),.033,paint,segments=4,caps=False)
        tube(rim(i,h+1),rim(i+1,h+1),.039,paint,segments=4,caps=False)

def rail(x):
    for s in (-1,1):
        box(x+s*.86,.019,14,.118,.043,88,zinc,RUST,1.9)
    for i in range(-29,58):
        box(x,.009,i,2.51,.018,.23,(.46,.39,.33),CAST,.73)

def wagon(x,z,c):
    obstacles.append((x,z,2.9,10.6,3.62))
    box(x,.89,z,2.9,.37,10.6,steel,RUST,2,.12)
    box(x,.43,z,2.08,.82,10.14,black,CAST,2)
    tube((x,2.35,z-4.77),(x,2.35,z+4.77),1.25,c,CAST,24,scale=4)
    for t in (-4.65,-2.36,0,2.36,4.65):
        tube((x,2.35,z+t-.048),(x,2.35,z+t+.048),1.276,steel,WHITE,16,caps=False)
    for s in (-1,1):
        tube((x,2.35,z+s*4.77),(x,2.35,z+s*5.13),1.25,c,CAST,20,.62,scale=2)
        panel(1,x,2.35,z+s*5.14,.86,.75,0,s,.82)
        box(x+s*1.41,.84,z,.073,.135,9.92,paint)
        for t in (-4.1,-3,3,4.1):
            tube((x+.93*s,.43,z+t),(x+1.23*s,.43,z+t),.426,black,RUST,12)
            tube((x+1.23*s,.43,z+t),(x+1.29*s,.43,z+t),.17,steel,WHITE,8)
        for t in (-.37,.37):
            tube((x+s*1.34,.8,z+t),(x+s*1.34,4.03,z+t),.043,paint,segments=6)
        for i in range(10):
            tube((x+s*1.34,1+i*.31,z-.37),(x+s*1.34,1+i*.31,z+.37),.028,steel,segments=4)
    box(x,3.64,z,2.72,.105,1.03,steel)
    tube((x,3.6,z),(x,3.86,z),.42,black,segments=12)

def transit():
    # Open sorting hall, multiple entrances on all four sides.
    for z in (38,46,54):
        for x in (-14,-5,5,14):
            obstacles.append((x,z,.88,.88,6.6))
            box(x,.7,z,.88,1.4,.88,wall,CAST,1.5,.1)
            box(x,3.9,z,.47,5.4,.47,steel,RUST,2)
            for s in (-1,1):
                box(x,3.9,z+s*.24,.65,5.4,.085,red)
                tube((x,4.7,z),(x+1.8*s,6.38,z),.13,steel,segments=6)
            for h in (.24,.67,1.1):box(x,h,z,.897,.15,.897,paint,CAST,1.7)
        box(0,6.43,z,31,.38,.42,red)
        for x in (-9,0,9):
            box(x,6.22,z,3.3,.16,.28,black)
            box(x,6.13,z,3.19,.075,.22,(2.3,1.98,1.66))
    for s in (-1,1):
        face([(0,8.48,37),(s*15.3,6.62,37),(s*15.3,6.62,55),(0,8.48,55)],(.52,.56,.58),SHUTTER,3,(s*.12,.97,0))
        box(s*15.3,6.62,46,.18,.42,18.3,red)
        box(0,5.95,46+s*8,30.5,1.22,.13,(.16,.33,.37),CAST,3)
        for x in (-9,0,9):
            for j in range(3):
                y=5.56+.26*j
                for d in (-1,1):
                    box(x+d*.23*j,y,46+s*8.095,.24,.25,.034,paint)
    # Shadows underneath the sheet metal roof are baked into the ground.
    for x,z in [(-9,42),(8,49),(-1,51)]:
        container(x,z,0,blue if x<0 else red)
    for x,z,w in ((-9,51,3.7),(1,43,3.4),(9,40,4.7)):
        barrier(x,z,w)

def switchyard():
    # Southern transfer station with cooling fins and overhead feeder cables.
    for x,z in ((-18,-18),(-6,-24),(7,-17),(20,-23)):
        obstacles.append((x,z,5,3.4,3.32))
        box(x,.32,z,5,.64,3.4,wall,CAST,2,.12)
        box(x,1.87,z,4.18,2.65,2.73,(.28,.4,.34),CAST,2,.13)
        box(x,3.23,z,4.48,.21,2.96,steel)
        for side in (-1,1):
            for j in range(11):
                box(x-1.82+j*.36,1.93,z+1.45*side,.091,1.85,.38,steel)
            box(x,1.94,z+1.655*side,1.02,.54,.035,paint,CAST,.63)
        for i in (-1,0,1):
            tube((x+i,3.3,z),(x+i,4.6,z),.09,black)
            for j in range(4):tube((x+i,3.59+.19*j,z),(x+i,3.71+.19*j,z),.19,zinc,segments=8)
            cable((x+i,4.6,z),(x+i,7.26,-29.68),.85)
    for x in (-22,-10,3,15,27):
        tube((x,0,-29.79),(x,7.45,-29.79),.15,steel)
    box(0,7.22,-29.79,54,.22,.2,steel)

def outer():
    for x,z,h in [(-25,-20,8),(-22,-7,11),(-26,5,9),(-21,17,7),(-26,29,12),(-21,42,10),(-27,51,7)]:
        tank(x,z,h)
    for x in (20,28):rail(x)
    for x,z,c in [(20,-8,red),(20,13,(.89,.84,.69)),(20,38,blue),(28,-17,blue),(28,1,(.83,.77,.53)),(28,26,red),(28,48,(.69,.75,.73))]:
        wagon(x,z,c)
    for z in (-2,20,44):
        for x in (16,31):
            obstacles.append((x,z,.62,.62,8))
            box(x,4,z,.62,8,.62,paint,CAST,2,.08)
            for y in (.2,.57,.94):box(x,y,z,.63,.18,.63,black)
        box(23.5,7.75,z,15.7,.58,1.2,paint)
        for i in range(9):box(17+i*1.67,7.41,z,.35,.15,.84,steel)
        for s in (-1,1):
            cable((16,7.7,z+s*.52),(31,7.7,z+s*.52),1.5)
    transit()
    switchyard()
    for x,z,c in [(-16,-11,red),(15,-15,blue),(-2,-13,blue),(-17,5,blue),(-16,29,red),(11,-24,red),(-16,50,blue)]:
        container(x,z,0,c)
    for x,z,w in [(-26,-13,4),(-27,13,4.7),(-22,24,3.6),(-25,37,4.7),(-18,55,5),
                  (24,-24,3),(24,-3,2.9),(24,17,3.3),(24,33,3),(24,55,4),(-3,-8,4),
                  (3,-25,4),(-11,-15,3.8),(15,-6,4.2),(-12,36,3.2),(3,35,3.2)]:
        barrier(x,z,w)
    # Lower walls close the actual perimeter, not the former combat area.
    for z in (-73.94,101.94):
        box(0,1.4,z,128,2.8,.12,wall,CAST,3)
        for x in range(-63,64,3):
            tube((x,0,z),(x,4.28,z),.064,steel,segments=6)
        for y in (3,3.42,3.9,4.2):tube((-64,y,z),(64,y,z),.028,black,segments=4)


def office(cx,cz):
    """Harbour master's office, 12 x 8 m, two rooms, doors and windows open.

    Thin walls with real gaps, window sills low enough to vault, a flat roof whose
    underside is listed in roofs, interior lit by its own fluorescent tubes.
    """
    W,D,H,t=12.,8.,3.3,.25
    x0,x1,z0,z1=cx-W/2,cx+W/2,cz-D/2,cz+D/2
    plaster=(1.05,1.0,.9)
    inside=(.42,.47,.44)
    floor=(.36,.35,.33)
    trim=(.2,.21,.22)
    def run(axis,fixed,a0,a1,gaps):
        """One facade along x (axis 0) or z (axis 1); gaps: (centre, width, sill, head)."""
        cuts=sorted(gaps)
        edges=[a0]+[v for c,w,_,_ in cuts for v in (c-w/2,c+w/2)]+[a1]
        for i in range(0,len(edges),2):
            lo,hi=edges[i],edges[i+1]
            if hi-lo<.02:continue
            mid,span=(lo+hi)/2,hi-lo
            if axis==0:
                obstacles.append((mid,fixed,span,t,H))
                box(mid,H/2,fixed,span,H,t,plaster,CAST,3,.02)
            else:
                obstacles.append((fixed,mid,t,span,H))
                box(fixed,H/2,mid,t,H,span,plaster,CAST,3,.02)
        for c,w,sill,head in cuts:
            # Lintel, sill block, frame.
            if axis==0:
                box(c,(head+H)/2,fixed,w,H-head,t,plaster,CAST,3)
                box(c,head+.03,fixed,w+.08,.06,t+.06,trim)
                for sgn in (-1,1):box(c+sgn*w/2,head/2,fixed,.06,head,t+.06,trim)
                if sill>0:
                    obstacles.append((c,fixed,w,t,sill))
                    box(c,sill/2,fixed,w,sill,t,plaster,CAST,3)
                    box(c,sill+.02,fixed,w+.1,.05,t+.12,(.55,.55,.52))
                    for k in (1,2):box(c-w/2+w*k/3,(sill+head)/2,fixed,.04,head-sill,.04,trim)
            else:
                box(fixed,(head+H)/2,c,t,H-head,w,plaster,CAST,3)
                box(fixed,head+.03,c,t+.06,.06,w+.08,trim)
                for sgn in (-1,1):box(fixed,head/2,c+sgn*w/2,t+.06,head,.06,trim)
                if sill>0:
                    obstacles.append((fixed,c,t,w,sill))
                    box(fixed,sill/2,c,t,sill,w,plaster,CAST,3)
                    box(fixed,sill+.02,c,t+.12,.05,w+.1,(.55,.55,.52))
                    for k in (1,2):box(fixed,(sill+head)/2,c-w/2+w*k/3,.04,head-sill,.04,trim)
    door,window=(1.4,0,2.2),(1.4,1.0,2.15)
    run(0,z0+t/2,x0,x1,[(cx+3,)+door,(cx-3,)+window,(cx,)+window])
    run(0,z1-t/2,x0,x1,[(cx-3,)+window,(cx+3,)+window])
    run(1,x0+t/2,z0+t,z1-t,[(cz,)+window])
    run(1,x1-t/2,z0+t,z1-t,[(cz+1,)+door])
    # Partition with a doorway.
    run(1,cx-.5,z0+t,z1-t,[(cz-1,1.2,0,2.1)])
    # Floor, ceiling, roof slab and parapet.
    box(cx,.015,cz,W-2*t,.03,D-2*t,floor,ROAD,2)
    box(cx,H-.12,cz,W-2*t,.24,D-2*t,(.6,.6,.58),CAST,4)
    box(cx,H+.1,cz,W+.3,.2,D+.3,(.55,.56,.55),CAST,4,.03)
    for sgn in (-1,1):
        box(cx,H+.38,cz+sgn*(D/2+.1),W+.3,.36,.12,plaster,CAST,3)
        box(cx+sgn*(W/2+.1),H+.38,cz,.12,.36,D+.1,plaster,CAST,3)
    # Inner skin: a painted dado and shaded plaster above it, so rooms read as indoors.
    upper=(.62,.6,.55)
    def skin(axis,fixed,sgn,a0,a1,gaps):
        cuts=sorted(gaps)
        edges=[a0]+[v for c,w,_,_ in cuts for v in (c-w/2,c+w/2)]+[a1]
        spans=[(edges[i],edges[i+1],0,H-.24) for i in range(0,len(edges),2)]
        spans+=[(c-w/2,c+w/2,head,H-.24) for c,w,_,head in cuts]
        spans+=[(c-w/2,c+w/2,0,sill) for c,w,sill,_ in cuts if sill>0]
        for lo,hi,y0,y1 in spans:
            if hi-lo<.02 or y1-y0<.02:continue
            mid,span=(lo+hi)/2,hi-lo
            for ya,yb,c in ((y0,min(y1,1.1),inside),(max(y0,1.1),y1,upper)):
                if yb-ya<.01:continue
                if axis==0:box(mid,(ya+yb)/2,fixed+sgn*.135,span,yb-ya,.02,c)
                else:box(fixed+sgn*.135,(ya+yb)/2,mid,.02,yb-ya,span,c)
    skin(0,z0+t/2,1,x0+t,x1-t,[(cx+3,)+door,(cx-3,)+window,(cx,)+window])
    skin(0,z1-t/2,-1,x0+t,x1-t,[(cx-3,)+window,(cx+3,)+window])
    skin(1,x0+t/2,1,z0+t,z1-t,[(cz,)+window])
    skin(1,x1-t/2,-1,z0+t,z1-t,[(cz+1,)+door])
    for sgn in (-1,1):skin(1,cx-.5,sgn,z0+t,z1-t,[(cz-1,1.2,0,2.1)])
    for z,sgn in ((z0+t,1),(z1-t,-1)):box(cx,.06,z+sgn*.03,W-2*t,.12,.03,trim)
    # Fluorescent tubes, one per room, and their housings.
    for rx in (cx-3.2,cx+2.8):
        box(rx,H-.27,cz,1.3,.05,.22,(.5,.5,.5))
        box(rx,H-.3,cz,1.22,.02,.12,(2.4,2.35,2.1))
    # Furniture that counts: desk, lockers, filing cabinet, a table by the window.
    def solid(x,z,w,d,h,c,mat=WHITE):
        obstacles.append((x,z,w,d,h))
        box(x,h/2,z,w,h,d,c,mat,2,.02)
    solid(cx-4.2,cz+2.6,1.6,.8,.76,(.45,.36,.25))
    box(cx-4.2,.92,cz+2.75,.5,.32,.06,(.08,.09,.1))
    box(cx-4.2,.78,cz+2.4,.45,.03,.18,(.12,.12,.13))
    for k in range(3):solid(cx-5.45,cz-2.6+.62*k,.5,.6,1.9,(.34,.42,.4),SHUTTER)
    solid(cx+5.4,cz-2.9,.6,.7,1.3,(.42,.43,.4),SHUTTER)
    solid(cx+.9,cz-2.6,1.8,.9,.74,(.5,.42,.3))
    for sgn in (-1,1):box(cx+.9+sgn*.5,.45,cz-1.8,.42,.9,.42,(.16,.17,.18))
    # Sign over the main door and a light above it.
    box(cx+3,2.55,z0-.04,2.2,.38,.05,(.12,.2,.26))
    for k in range(9):box(cx+2.1+k*.225,2.55,z0-.07,.12,.18,.01,(1.4,1.35,1.2))
    box(cx+3,2.35,z0-.2,.3,.06,.3,(.3,.3,.3))
    box(cx+3,2.32,z0-.2,.22,.02,.22,warm)
    roofs.append((cx,cz,W-2*t,D-2*t,H-.24))


def yard():
    atmosphere()
    office(-48,-36)
    hangar(0,64,32,12,8)
    hangar(-39,12,10,21,6.2)
    hangar(39,19,10,23,7.3)
    hangar(0,-36,32,12,6)
    for x,z,h,s in [(-23,66,21,1),(38,51,17,-1),(48,-51,20,-1),(-51,-25,19,1)]:
        crane(x,z,h,s)
        for k in (-1,1):
            for l in (-1,1):
                obstacles.append((x+2.3*k,z+2*l,.78,.72,h))
                box(x+2.3*k,.47,z+2*l,.78,.94,.72,wall,CAST,1.3,.09)
    outer()
    for i in range(5):
        h=3.9+.68*i
        tube((-31.56,h,10),(-31.56,h,28),.16,steel,segments=12)
        for z in range(10,29,3):
            tube((-31.56,h,z),(-31.56,h,z+.095),.192,zinc,segments=12)
    for x,z,h in [(-36,33,12),(36,35,11),(39,42,15),(-39,29,18),(36,-1,13)]:
        obstacles.append((x,z,5.9,5.9,h))
        tube((x,0,z),(x,h,z),2.9,(1.08,1.15,1.15),CAST,segments=32,scale=6)
        for y in (h-.25,h*.56,h*.31):tube((x,y,z),(x,y+.15,z),2.99,steel,segments=32)
        tube((x,h,z),(x,h+1.3,z),2.96,steel,segments=32,r2=.8)
        tube((x,h,z),(x,h+3,z),.35,steel)
    for x in (-63.9,63.9):
        box(x,1.42,14,.28,2.84,176,wall,CAST)
        for y in (2.96,3.36,3.8,4.25):
            tube((x,y,-74),(x,y,102),.032,black)
        for z in range(-74,103,3):
            tube((x,0,z),(x,4.36,z),.066,steel)
        for z in (2,22):
            tube((x,0,z),(x,8,z),.14,steel,r2=.073)
            box(x,7.79,z,1.79,1.1,.19,black)
            for i in range(4):
                for j in range(2):box(x-.63+i*.42,7.52+j*.53,z-.10,.35,.37,.08,(2.3,2,1.52))
            cable((x,7.23,z),(-x,7.56,z-.32),1.22 if x<0 else 1.57)
        for i in range(3):cable((x,7.2+i*.2,2),(x,7.6,22),1+i*.36)
    for x,z,c in [(-12,15,red),(12,4,blue),(12,28,red),(-7,8,blue),(7,13,red),(-7,21,red),(5,24,blue),(8,24,blue)]:
        container(x,z,0,c)
        if z in (8,24):container(x,z,2.58,(.66,.59,.42) if z==8 else red)
    for x,z,w in [(-3,6,2.6),(3.3,8,2.8),(.2,14,3.7),(-3.3,20,2.4),(2.6,20,2.4),(-7,1,4),(7,4,3.5),(-12,5,3.8),(12,13,3.5),(-12,25,3.9),(12,20,3.6),(-6,30,4),(2,31,4),(7,-3,4),(-4,-4,4)]:
        barrier(x,z,w)
    for x,z in [(-8,3),(8,8),(-6,14),(4,16),(-4,25)]:
        for i in range(2):
            xx=x+.64*i
            tube((xx,0,z),(xx,.92,z),.299,(1.07,1.16,1.21),RUST,20,scale=2)
            for y in (.04,.29,.62,.9):tube((xx,y,z),(xx,y+.024,z),.316,steel,segments=20)
            tube((xx,.43,z),(xx,.54,z),.301,paint,segments=20)
        obstacles.append((x+.32,z,1.25,.62,.94))
    # Two pump islands break up the new outer routes. Keep all pipework
    # inside the same collision footprint as the concrete plinth.
    for x,z in ((-11,-2),(10,33),(-11,31),(12,17)):
        obstacles.append((x,z,3.5,2.2,3.4))
        box(x,.24,z,3.5,.48,2.2,wall,CAST,1.6,.15)
        for side in (-1,1):
            xx=x+side*.84
            tube((xx,.47,z),(xx,3.15,z),.78,(.62,.76,.76),CAST,20,scale=2)
            tube((xx,3.15,z),(xx,3.4,z),.78,steel,WHITE,20,.36)
            for y in (.63,1.31,2.99):
                tube((xx,y,z),(xx,y+.075,z),.795,paint if y==1.31 else steel,WHITE,16,caps=False)
            tube((xx,.55,z-.82),(xx,2.8,z-.82),.061,steel)
        tube((x-.84,2.8,z-.82),(x+.84,2.8,z-.82),.062,paint)
    # Service bay stencil, fitted to the front of the centre shed.
    for i,mask in enumerate(("1110111","1010001","1010010","1010010","1110010")):
        for j,k in enumerate(mask):
            if k=="1":box((j-3)*.31,6.9-.32*i,57.57,.304,.317,.025,(1.8,1.48,.93))
    # Cast drains and bundles of service hoses at the lane entrances.
    for x,z in [(-2,3),(7,6),(-10,22),(10,10),(-1,28),(8,19),(-6,13)]:
        box(x,.008,z,1.34,.011,.375,black,CAST,.43)
        for j in range(19):
            box(x-.63+j*.07,.016,z,.036,.012,.342,steel,RUST,.43)
        for s in (-1,1):
            box(x,.017,z+s*.181,1.36,.017,.024,steel,RUST,.48)
    for x,z in [(-6,4),(7,9),(-7,17),(12,23)]:
        for i in range(2):
            last=(x,.027,z)
            for k in range(1,33):
                t=k/32
                angle=t*2*pi
                end=(x+sin(angle)*(1+t*.23)+i*.052,.026+.012*i,z+(cos(angle)-1)*(.54+.08*t))
                tube(last,end,.024,black if not i else (.34,.205,.117),segments=6,caps=False)
                last=end
    # Dry docks, sheltered maintenance apron and fuel terminal outside the old fence.
    for x,z in [(-47,60),(50,74),(-47,-54),(37,-34),(-12,89),(20,-61)]:
        hangar(x,z,16,12,7.5)
    for x,z in [(-54,8),(-48,24),(-56,39),(52,8),(52,31),(49,55),
                (-23,-47),(-12,-63),(24,75),(32,89)]:
        tank(x,z,8+(x+z)%6)
    for x,z in [(-24,80),(6,84),(54,-16),(-40,-8),(-29,-62),(10,-52),(-43,85),(33,-60),(-32,53)]:
        for i in (-1,1):
            X=x+3*i
            container(X,z,0,red if i<0 else blue)
            if x%2==0 and i<0:container(X,z,2.58,(.73,.67,.53))
    for x,z in [(-54,-11),(-39,-30),(52,-38),(37,-11),(47,18),(-43,43),
                (35,68),(11,70),(-9,78),(5,94),(-49,76),(52,91),(-31,93),
                (-12,-48),(4,-56),(36,-45),(-57,-64),(-36,-44),(54,-62)]:
        barrier(x,z,5.4)
    for x in (-60,-32,31,60):
        for z in range(-69,100,5):
            box(x,.008,z,.135,.009,3.8,(1.38,.93,.22),CAST,2)
    for z in (-67,-42,72,97):
        for x in range(-57,60,5):
            box(x,.008,z,3.75,.008,.135,(1.37,1.34,1.24),CAST,2)
    for x,z in [(-53,82),(47,-6),(-32,-42),(21,92)]:
        for j in (-1,1):
            X=x+j*6
            obstacles.append((X,z,.74,.74,6))
            box(X,3,z,.74,6,.74,paint,RUST,1.8)
            for i in range(3):box(X,.3+i*.42,z,.77,.15,.77,black)
        box(x,6,z,13,.83,1.2,paint,CAST)
        cable((x-6,5.5,z),(x+6,5.5,z),1)
    ground()
