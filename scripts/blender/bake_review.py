"""Rebake inspection meshes after editing armory.py or operator_mesh.py."""
import sys
from pathlib import Path
from math import cos,sin,sqrt
from mathutils import Vector
from mathutils.bvhtree import BVHTree
root=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(root/'scripts/art'))
import geometry as g
import operator_mesh,armory
operator_mesh.generate()
armory.carbine()
samples=[]
for i in range(72):
    y=2*(i+.5)/72-1
    r=sqrt(1-y*y)
    samples.append(Vector((r*sin(2.399963*i),y,r*cos(2.399963*i))))
out=bytearray()
for ids,reach,epsilon in ((range(30,36),.245,.0015),((2,3,4),.065,.0004)):
    vertices=[v[:3] for (m,mat),vv in g.parts.items() if m in ids for v in vv]
    tree=BVHTree.FromPolygons(vertices,[(i,i+1,i+2) for i in range(0,len(vertices),3)],all_triangles=True)
    colors={}
    for point in vertices:
        if point not in colors:
            p=Vector(point)
            light=0
            for ray in samples:
                t=tree.ray_cast(p+epsilon*ray,ray,reach)[3]
                light+=1 if t is None else min(1,t/reach)**.65
            colors[point]=round(min(1,.26+1.02*light/len(samples))*255)
        out.append(colors[point])
    print('AO',ids[0],len(colors),'unique positions',len(vertices),'vertices')
(root/'assets/review.ao').write_bytes(out)
