"""One-metre navigation cells and first portals of shortest connected paths."""
from collections import deque
import numpy as np
import struct
import json

def bake(f,order,walls):
    def clear(x,z):
        return all(abs(x-u)>w/2+.39 or abs(z-v)>d/2+.39 for u,v,w,d,h in walls)
    cells=[(x,z) for x in range(-15,16) for z in range(-7,36) if clear(x,z)]
    lookup={p:i for i,p in enumerate(cells)}
    edges=[[] for p in cells]
    for i,(x,z) in enumerate(cells):
        for dx,dz in ((1,0),(0,1),(-1,0),(0,-1),(1,1),(1,-1),(-1,1),(-1,-1)):
            if (x+dx,z+dz) not in lookup: continue
            if (x+dx,z) in lookup and (x,z+dz) in lookup and clear(x+dx*.5,z+dz*.5):
                edges[i].append(lookup[x+dx,z+dz])
    n=len(cells)
    routes=np.full((n,n),-1,dtype=np.int32)
    for dest in range(n):
        q=deque([dest])
        routes[dest,dest]=dest
        while q:
            a=q.popleft()
            for b in edges[a]:
                if routes[b,dest]<0:
                    routes[b,dest]=a
                    q.append(b)
    island=routes[lookup[0,0]]>=0
    remap=np.cumsum(island)-1
    n=int(island.sum())
    print('nav cells',n,'orphan cells omitted',len(cells)-n)
    assert 700<n<=1400
    f.write(struct.pack(order+'I',n))
    f.write(np.asarray(cells,dtype=order+'f4')[island].tobytes())
    f.write(remap[routes[island][:,island]].astype(order+'u2').tobytes())
    weapons=json.load(open('assets/weapons.json'))
    assert len(weapons)==3
    for w in weapons:
        f.write(struct.pack(order+'16s4I3f',w['name'].encode('ascii'),w['capacity'],w['interval'],
                            w['reload'],w['power'],w['kick'],w['spread'],w['zoom']))
