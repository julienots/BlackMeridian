"""Walkable cells, one metre apart (two on the island). Each cell has up to eight reversible portals."""
from collections import deque
import numpy as np
import struct
import json

def bake(f,order,walls,extent,grid=1,land=None):
    depth=extent*11//8
    # Rasterize all whole and half-metre samples once, including diagonal portals.
    mask=np.ones((4*extent+1,4*depth+1),dtype=bool)
    for x,z,w,d,h in walls:
        low=int(np.ceil(2*(x+extent-w/2-.39)))
        high=int(np.floor(2*(x+extent+w/2+.39)))
        top=int(np.ceil(2*(z+depth-14-d/2-.39)))
        bottom=int(np.floor(2*(z+depth-14+d/2+.39)))
        mask[max(0,low):max(0,high+1),max(0,top):max(0,bottom+1)]=False
    def clear(x,z):
        return mask[int((x+extent)*2),int((z+depth-14)*2)]
    cells=[(x,z) for x in range(1-extent,extent,grid) for z in range(15-depth,14+depth,grid) if clear(x,z) and (land is None or land(x,z))]
    lookup={p:i for i,p in enumerate(cells)}
    edges=[[] for p in cells]
    for i,(x,z) in enumerate(cells):
        for dx,dz in ((1,0),(0,1),(-1,0),(0,-1),(1,1),(1,-1),(-1,1),(-1,-1)):
            dx,dz=dx*grid,dz*grid
            if (x+dx,z+dz) not in lookup: continue
            if (x+dx,z) in lookup and (x,z+dz) in lookup and clear(x+dx*.5,z+dz*.5) and (grid==1 or (clear(x+dx*.25,z+dz*.25) and clear(x+dx*.75,z+dz*.75))):
                edges[i].append(lookup[x+dx,z+dz])
    def flood(start):
        seen={start}
        q=deque(seen)
        while q:
            i=q.popleft()
            for j in edges[i]:
                assert i in edges[j]
                if j not in seen:
                    q.append(j)
                    seen.add(j)
        return seen
    if grid==1:seen=flood(lookup[0,0])
    else:
        # Keep the largest connected area; closed rooms and islets are dropped.
        seen,left=set(),set(range(len(cells)))
        while left and len(seen)<len(left):
            part=flood(next(iter(left)))
            left-=part
            if len(part)>len(seen):seen=part
    n=len(cells)
    if n!=len(seen):
        # Pockets closed off by walls (between a building and a garden wall, say) are
        # dropped: the player can still vault in, bots never path there.
        print("dropping pockets",[v for i,v in enumerate(cells) if i not in seen][:12])
        assert n-len(seen)<=(64 if grid==1 else 6000),n-len(seen)
        keep=sorted(seen)
        remap={old:new for new,old in enumerate(keep)}
        cells=[cells[i] for i in keep]
        edges=[[remap[j] for j in edges[i]] for i in keep]
        n=len(cells)
    print('nav cells',n,'portals',sum(map(len,edges)))
    assert 2200<n<=65000
    f.write(struct.pack(order+'I',n))
    for i,(x,z) in enumerate(cells):
        f.write(struct.pack(order+'ff8H',x,z,*edges[i],*([i]*(8-len(edges[i])))))

def loadout(f,order):
    weapons=json.load(open('assets/weapons.json'))
    assert len(weapons)==12
    for w in weapons:
        f.write(struct.pack(order+'16s4I3f2I4f2I',w['name'].encode('ascii'),w['capacity'],w['interval'],
                            w['reload'],w['power'],w['kick'],w['spread'],w['zoom'],w['pellets'],w['burst'],
                            w['climb'],w['pull'],w['handling'],w['range'],w['chamber'],w['empty']))
