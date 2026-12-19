"""One-metre walkable cells. Each cell has up to eight reversible portals."""
from collections import deque
import struct
import json

def bake(f,order,walls,extent):
    depth=extent*11//8
    def clear(x,z):
        return all(abs(x-u)>w/2+.39 or abs(z-v)>d/2+.39 for u,v,w,d,h in walls)
    cells=[(x,z) for x in range(1-extent,extent) for z in range(15-depth,14+depth) if clear(x,z)]
    lookup={p:i for i,p in enumerate(cells)}
    edges=[[] for p in cells]
    for i,(x,z) in enumerate(cells):
        for dx,dz in ((1,0),(0,1),(-1,0),(0,-1),(1,1),(1,-1),(-1,1),(-1,-1)):
            if (x+dx,z+dz) not in lookup: continue
            if (x+dx,z) in lookup and (x,z+dz) in lookup and clear(x+dx*.5,z+dz*.5):
                edges[i].append(lookup[x+dx,z+dz])
    seen={lookup[0,0]}
    q=deque(seen)
    while q:
        i=q.popleft()
        for j in edges[i]:
            assert i in edges[j]
            if j not in seen:
                q.append(j)
                seen.add(j)
    n=len(cells)
    print('nav cells',n,'orphan cells',n-len(seen),'portals',sum(map(len,edges)))
    assert n==len(seen) and 2200<n<=12500
    f.write(struct.pack(order+'I',n))
    for i,(x,z) in enumerate(cells):
        f.write(struct.pack(order+'ff8H',x,z,*edges[i],*([i]*(8-len(edges[i])))))

def loadout(f,order):
    weapons=json.load(open('assets/weapons.json'))
    assert len(weapons)==3
    for w in weapons:
        f.write(struct.pack(order+'16s4I3f',w['name'].encode('ascii'),w['capacity'],w['interval'],
                            w['reload'],w['power'],w['kick'],w['spread'],w['zoom']))
