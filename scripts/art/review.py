"""Twenty-metre inspection bay, lit copies and projected contact shadow."""
import geometry as g
from math import sin,cos
from pathlib import Path

def bake():
    ao=Path('assets/review.ao').read_bytes()
    offset=0
    for ids in (range(30,36),(2,3,4)):
        for (m,material),batch in list(g.parts.items()):
            if m not in ids:continue
            for i,(x,y,z,r,green,b,u,v) in enumerate(batch):
                visibility=ao[offset]/255
                offset+=1
                # Bake contact shading into gameplay meshes too.
                shade=.43+.72*visibility
                batch[i]=(x,y,z,r*shade,green*shade,b*shade,u,v)
                if m<30:
                    gain=.46+.74*visibility
                    g.parts[m+40,material].append((x,y,z,r*gain,green*gain,b*gain,u,v))
                    continue
                # Slightly offset feet, independent upper-body yaw, asymmetric stance.
                if m>=32:
                    lead=1 if m<34 else -1
                    flex=min(1,max(0,(.89-y)/.74))
                    x+=.047*flex*(-lead)
                    z+=lead*flex*.132
                yaw=2.74 if m!=31 else 2.97
                x,z=cos(yaw)*x+sin(yaw)*z,4+cos(yaw)*z-sin(yaw)*x
                gain=.35+.92*visibility
                g.parts[40,material].append((x,y,z,r*gain,green*gain,b*gain,u,v))
                X=x-y*1.12
                Z=z-y*.964
                g.parts[41,g.ROAD].append((X,.003,Z,.71,.83,.94,(X+.195*Z)/5,(Z-.195*X)/5))
    assert offset==len(ao)
    g.model=45
    for i in range(-10,10):
        for s in (-1,1):
            g.box(i+.5,.006,6+s*10,.81,.003,.052,(2,1.3,.25),g.CAST,.34)
            g.box(s*10,.006,6+i+.5,.052,.003,.81,(2,1.3,.25),g.CAST,.34)
