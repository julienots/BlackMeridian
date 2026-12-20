"""Static triangle batches in metres. +Z points into the yard."""
from math import sin, cos, pi, sqrt
from collections import defaultdict

WHITE, CAST, ROAD, RUST, BLUE, SHUTTER, SAND, SKY = range(8)
parts = defaultdict(list)
model = 1

def add(a,b): return tuple(x+y for x,y in zip(a,b))
def sub(a,b): return tuple(x-y for x,y in zip(a,b))
def mul(a,f): return tuple(x*f for x in a)
def tint(a,b): return tuple(x*y for x,y in zip(a,b))
def norm(a): return mul(a,1/max(1e-8,sqrt(sum(x*x for x in a))))
def cross(a,b):
    x,y,z=a
    u,v,w=b
    return (y*w-z*v,z*u-x*w,x*v-y*u)

def light(c,n):
    x,y,z=n
    if model in (2,3,4,20,21,25,26,27,28,29,38,46,47,48,49,58,59,67,68,69,78,79,86,87,88,89,92,107,108) or 70<=model<=77:
        # Warm edge light on anodised steel, softer response for the sleeve.
        gleam=.46*max(0,-.624*x+.772*y-.12*z)**16
        gleam+=.24*max(0,.39*x+.62*y-.68*z)**28
        if model==4:gleam*=.18
        if model in (107,108):gleam*=.22
        fill=.063*max(0,-x)
        sheen=add(c,mul((1.12,.99,.81),gleam+fill))
        return tint(sheen,(.88+.43*y,.93+.42*y,1.02+.31*y))
    sun=max(0,.63*x+.56*y+.54*z)
    return tint(c,(.51+.21*y+.77*sun,.59+.23*y+.53*sun,.69+.26*y+.29*sun))

def quad(mat,points,cols,uv):
    v=[(*p,*c,*t) for p,c,t in zip(points,cols,uv)]
    parts[model,mat].extend(v[i] for i in (0,1,2,0,2,3))

def face(points,c,mat=WHITE,scale=3,n=None,uv=None):
    if n is None:n=norm(cross(sub(points[1],points[0]),sub(points[2],points[0])))
    if uv is None:
        axis=max(range(3),key=lambda i:abs(n[i]))
        uv=[((z if axis==0 else x)/scale,(z if axis==1 else -y)/scale) for x,y,z in points]
    color=light(c,n)
    quad(mat,points,[mul(color,.68+.32*min(1,max(0,p[1])/.6)) if model==1 else color for p in points],uv)

def box(x,y,z,w,h,d,c,mat=WHITE,scale=3,b=0):
    # Vertical chamfers for cast panels, steel housings and receiver parts.
    a=w/2; e=d/2; l=y-h/2; u=y+h/2
    b=min(b,a*.95,e*.95)
    ring=[(-a+b,-e),(a-b,-e),(a,-e+b),(a,e-b),(a-b,e),(-a+b,e),(-a,e-b),(-a,-e+b)]
    if not b:ring=ring[::2]
    base=[(x+i,l,z+j) for i,j in ring]
    top=[(x+i,u,z+j) for i,j in ring]
    for i,point in enumerate(base):
        j=i-1
        face([base[j],top[j],top[i],point],c,mat,scale)
    for row,normal in [(top,(0,1,0)),(base,(0,-1,0))]:
        for i in range(1,len(row)-1,2):
            face([row[0],row[i],row[i+1],row[i+2]],c,mat,scale,normal)

def tube(a,b,r,c,mat=WHITE,segments=8,r2=None,scale=1,caps=True):
    axis=norm(sub(b,a))
    i=norm(cross(axis,(0,1,0) if abs(axis[1])<.9 else (0,0,1)))
    j=cross(axis,i)
    if r2 is None:r2=r
    ns=[add(mul(i,cos(k*2*pi/segments)),mul(j,sin(k*2*pi/segments))) for k in range(segments)]
    A=[add(a,mul(n,r)) for n in ns]; B=[add(b,mul(n,r2)) for n in ns]
    for k,n in enumerate(ns):
        p=k-1
        points=[A[p],B[p],B[k],A[k]]
        cols=[light(c,ns[p]),light(c,ns[p]),light(c,n),light(c,n)]
        quad(mat,points,cols,[((x+.4*z)/scale,(y+.6*z)/scale) for x,y,z in points])
        if caps and k%2==1 and k+2<segments:
            for row,normal in ((A,mul(axis,-1)),(B,axis)):
                face([row[0],row[k],row[k+1],row[k+2]],c,mat,scale,normal)

def cable(a,b,sag=.55,r=.017,c=(.10,.10,.10)):
    last=a
    for i in range(1,13):
        t=i/12
        p=add(add(mul(a,1-t),mul(b,t)),(0,-4*sag*t*(1-t),0))
        tube(last,p,r,c,segments=4,caps=False)
        last=p
