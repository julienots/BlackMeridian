"""Build the field's native-endian vertex buffers and ARGB mip chains."""
from pathlib import Path
import struct
import sys
import numpy as np
from PIL import Image
from geometry import parts
from yard import yard,obstacles,roofs as yard_roofs
import surfaces, polar, front, town, island, armory, arsenal, wave, navigation, operator_mesh, review

root=Path('assets/materials')
target=Path(sys.argv[1])
order={'big':'>','little':'<'}[sys.argv[2]]
names=['white','concrete_layers_02','asphalt_02','metal_plate_02','blue_metal_plate',
       'painted_metal_shutter','gravel_ground_01','industrial_sunset','fieldcloth','anodized','webbing','firebreak','timber','snow_03','lago_disola','glow','details','grass','sand','water']
def material(name):
    if name=="details":return surfaces.atlas()
    if name=='lago_disola':
        return Image.open(root/'lago_disola.jpg').convert('RGB').resize((2048,1024),Image.Resampling.LANCZOS)
    if name in ("firebreak","timber"):return front.texture(name)
    if name in ('anodized','webbing'):
        rng=np.random.default_rng(907)
        y,x=np.mgrid[:1024,:1024]
        if name=='webbing':
            h=176+18*np.sin(1.7*x+.83*y)+14*np.cos(1.28*y-1.6*x)
            h+=np.where((x%59<3)|(y%59<3),-17,0)+rng.normal(0,12,x.shape)
        else:
            h=160+rng.normal(0,11,x.shape)+np.sin(y*2.7+.004*x)*4
            for _ in range(720):
                u,v=rng.integers(0,1024,2)
                t=np.arange(rng.integers(2,59))
                h[(v+(t*rng.normal(0,.45)).astype(int))%1024,(u+t)%1024]+=rng.uniform(14,79)
            h+=np.array(Image.open(root/'metal_plate_02-Diffuse.jpg').convert('L').resize((1024,1024)))*.21
        return Image.fromarray(np.clip(h,0,255).astype('uint8')).convert('RGB')
    if name=='fieldcloth':
        rng=np.random.default_rng(411)
        layer=np.zeros((512,512))
        for n in (10,24,46,74):
            layer+=np.array(Image.fromarray(rng.normal(size=(n,n)).astype('float32')).resize((512,512),Image.Resampling.BICUBIC))
        values=np.select([layer< -1.6,layer<0,layer<1.6],[75,112,147],185)
        weave=values*.77+27+np.sin(layer*12)*5+rng.normal(0,14,values.shape)+np.tile([9,-9],256)
        return Image.fromarray(np.clip(weave,0,255).astype('uint8')).convert('RGB')
    if name=='glow':
        # Soft flame sprite: a turbulent radial falloff, black at the border for additive blending.
        rng=np.random.default_rng(1409)
        n=256
        y,x=(np.mgrid[:n,:n]+.5)/n*2-1
        noise=np.zeros((n,n))
        for size,weight in ((6,.5),(12,.3),(24,.2)):
            noise+=weight*np.array(Image.fromarray(rng.normal(size=(size,size)).astype('float32')).resize((n,n),Image.Resampling.BICUBIC))
        r=np.sqrt(x*x+y*y)*(1+.32*noise)
        v=np.clip(1-r,0,1)**1.7*255
        return Image.fromarray(np.clip(v,0,255).astype('uint8')).convert('RGB')
    if name in ('grass','sand','water'):return surfaces.nature(name)
    if name=='white':return Image.new('RGB',(16,16),'white')
    if name=='industrial_sunset':
        return Image.open(root/(name+'-tonemapped.jpg')).convert('RGB').resize((2048,1024),Image.Resampling.LANCZOS)
    base=np.array(Image.open(root/(name+'-Diffuse.jpg')).convert('RGB'),dtype=np.float32)
    base=surfaces.patina(name,base)
    n=np.array(Image.open(root/(name+'-nor_gl.jpg')).convert('RGB'),dtype=np.float32)/127.5-1
    # Bake raking light from the normal scan into the diffuse response.
    value=np.clip(.97+n[:,:,0]*.78+n[:,:,1]*.6+(.55*(n[:,:,2]-1)),.27,1.65)
    if name=='snow_03':
        # Preserve shadow detail in the albedo and soften the micro-normal response.
        base=base*.39+np.array([142,148,153],dtype=np.float32)
        value=.66+.34*value
    return Image.fromarray(np.clip(base*value[:,:,None],0,255).astype('uint8'))

def write_texture(f,tex):
    # Square surface textures go to the 360 at 512 px: the 1024 px set (44 MB with mips)
    # no longer fitted beside the island and its relief. Sky panoramas keep 2048 x 1024.
    if tex.size==(1024,1024):tex=tex.convert('RGB').resize((512,512),Image.Resampling.LANCZOS)
    w,h=tex.size
    levels=min(8,min(w,h).bit_length()-2)
    f.write(struct.pack(order+'3I',w,h,levels))
    for _ in range(levels):
        rgb=np.asarray(tex,dtype=np.uint32)
        pixels=(255<<24)|(rgb[:,:,0]<<16)|(rgb[:,:,1]<<8)|rgb[:,:,2]
        f.write(pixels.astype(order+'u4').tobytes())
        w//=2; h//=2
        tex=tex.resize((w,h),Image.Resampling.BOX)

yard()
for kind in range(3):armory.carbine(kind)
operator_mesh.generate()
armory.support()
arsenal.build()
for ids in ((2,3,4),(20,3,4),(21,3,4),(70,73,4),(71,74,4),(72,75,4),(25,46,4),(26,47,4),(27,48,4),(28,49,4),(29,58,4),(38,59,4),range(30,36)):
    print('model',ids[0],sum(len(v)//3 for (m,t),v in parts.items() if m in ids),'triangles')
armory.targets()
armory.interface()
review.bake()
front.build()
polar.build()
town.build()
island.build()
island.extras()
surfaces.bake()
# Coarser geometry for distant operators. Merge vertices within 3 cm and
# keep the original UVs, colors and joint origins of surviving triangles.
def simplify(vertices,grid):
    arr=np.array(vertices,dtype=np.float32).reshape(-1,3,8)
    pos=arr[:,:,:3]
    original=pos.copy()
    pos[:]=np.round(pos/grid)*grid
    area=np.cross(pos[:,1]-pos[:,0],pos[:,2]-pos[:,0])
    if grid>.1: pos[:]=original
    return arr[np.sum(area*area,axis=1)>1e-10].reshape(-1,8)
for (model,mat),vertices in list(parts.items()):
    if 30<=model<=35:
        lod=simplify(vertices,.031)
        if len(lod):parts[model+50,mat]=lod
# Far operators (beyond 35 m, or past the nearest twelve in a 10 vs 10): one plain-coloured
# mesh for torso and head (110) and one per leg (111, 112), the texture folded into the vertex
# colour. Three draws instead of twenty.
shade={}
def mean_colour(mat):
    if mat not in shade:
        shade[mat]=np.asarray(material(names[mat]).convert('RGB').resize((16,16),Image.Resampling.BOX),dtype=np.float32).reshape(-1,3).mean(0)/255
    return shade[mat]
for far,members in ((110,(30,31)),(111,(32,33)),(112,(34,35))):
    merged=[]
    for (model,mat),vertices in list(parts.items()):
        if model not in members:continue
        arr=np.array(vertices,dtype=np.float32).reshape(-1,8).copy()
        arr[:,3:6]*=mean_colour(mat)
        arr[:,6:8]=.5
        merged.append(arr)
    merged=np.concatenate(merged).reshape(-1,8)
    coarse=simplify(merged.tolist(),.085)
    parts[far,0]=coarse.tolist()
    print('far operator',far,len(coarse)//3,'triangles')
# Cluster static triangles into spatial batches. Keep articulated meshes intact.
batches=[]
for (model,mat),vertices in parts.items():
    groups={}
    if model==113:
        # Island: 48 m tiles, shared by the detail and the coarse copy (same tiling, so the
        # near/far switch leaves no hole), and 96 m tiles for the far copy seen from the plane.
        far={}
        for i in range(0,len(vertices),3):
            tri=vertices[i:i+3]
            x=sum(v[0] for v in tri)/3
            z=sum(v[2] for v in tri)/3
            groups.setdefault((int((x+288)//48),int((z+382)//48)),[]).extend(tri)
            # The 3 m meadow and its tufts stay near; the far copy has its own 12 m ground.
            if mat in (17,18) and island.meadow(tri):continue
            far.setdefault((int((x+288)//96),int((z+382)//96)),[]).extend(tri)
        for gm,tri in island.far_ground:
            if gm!=mat:continue
            x=sum(v[0] for v in tri[:3])/3;z=sum(v[2] for v in tri[:3])/3
            far.setdefault((int((x+288)//96),int((z+382)//96)),[]).extend(tri)
        for v in far.values():
            rough=simplify(v,1.4)
            if len(rough):batches.append((119,mat,rough))
    elif model in (1,50,57,60,100):
        for i in range(0,len(vertices),3):
            tri=vertices[i:i+3]
            x=sum(v[0] for v in tri)/3
            z=sum(v[2] for v in tri)/3
            key=(int(max(0,min(7,(x+64)//16))),int(max(0,min(10,(z+74)//16))))
            if model==60:key=(int(max(0,min(3,(x+48)//24))),int(max(0,min(5,(z+52)//22))))
            if model==100:key=(int(max(0,min(7,(x+96)//24))),int(max(0,min(10,(z+118)//24))))
            groups.setdefault(key,[]).extend(tri)
    else:
        groups[0]=vertices
    if model==113:
        mid={}
        for gm,tri in island.mid_ground:
            if gm!=mat:continue
            x=sum(v[0] for v in tri[:3])/3;z=sum(v[2] for v in tri[:3])/3
            mid.setdefault((int((x+288)//48),int((z+382)//48)),[]).extend(tri)
    for key,v in groups.items():
        if model in (1,50,100,113):
            source=v
            if model==113:
                # The coarse copy takes the 6 m ground instead of the 3 m meadow and its tufts.
                source=[]
                for i in range(0,len(v),3):
                    tri=v[i:i+3]
                    if not(mat in (17,18) and island.meadow(tri)):source.extend(tri)
                source+=mid.get(key,[])
            coarse=simplify(source,.4 if model!=113 else .5)
            if len(coarse):
                batches.append(({1:90,50:91,100:102,113:114}[model],mat,coarse))
        batches.extend((model,mat,v[i:i+60000]) for i in range(0,len(v),60000))
print('batches',len(batches))
assert len(batches)<=6144 and max(len(polar.walls),len(front.walls),len(obstacles),len(town.walls))<=600 and len(island.walls)<=1400
target.parent.mkdir(exist_ok=True,parents=True)
with target.open('wb') as f:
    f.write(struct.pack(order+'3I',0x424d330b,len(names),len(batches)))
    for name in names:write_texture(f,material(name))
    for model,mat,vertices in batches:
        assert len(vertices)%3==0
        f.write(struct.pack(order+'3I',model,mat,len(vertices)))
        f.write(np.asarray(vertices,dtype=order+'f4').tobytes())
    # Per arena: half width in metres, obstacles, roof undersides, then the walk graph.
    for cover,roofs,extent in ((obstacles,yard_roofs,64),(front.walls,front.roofs,64),(polar.walls,polar.roofs,48),(town.walls,town.roofs,96),(island.walls,island.roofs,288)):
        assert len(roofs)<=48
        f.write(struct.pack(order+'2I',extent,len(cover)))
        for bounds in cover:f.write(struct.pack(order+'5f',*bounds))
        f.write(struct.pack(order+'I',len(roofs)))
        for bounds in roofs:f.write(struct.pack(order+'5f',*bounds))
        if extent==288:navigation.bake(f,order,cover,extent,grid=2,land=lambda x,z:island.land(x,z,.03))
        else:navigation.bake(f,order,cover,extent)
        # Relief: columns, rows, then heights on a 4 m grid from (-extent, 14 - extent*11/8).
        if extent==288:
            rows,cols=island.heights.shape
            f.write(struct.pack(order+'2I',cols,rows))
            f.write(island.heights.astype(order+'f4').tobytes())
        else:f.write(struct.pack(order+'2I',0,0))
    navigation.loadout(f,order)
    # Alternate takes for each sound event. Same order as enum Sound in src/sound.hpp.
    sounds=[f'shot{i}' for i in range(6)]+['tail0','tail1','tail2','far','whiz']
    sounds+=[f'{part}{i}' for part in ('heel','toe','land','slide') for i in range(5)]
    sounds+=['gear','cloth','mag_out','mag_in','bolt','pump','shell','dry','cover','belt','swap','select',
             'brass','brass_soft','hull','hit_stone','hit_metal','hit_dirt','hit_wood','ricochet',
             'body','helmet','hurt','fall','air0','air1','air2','rumble','creak','gust',
             'dash','slam','warp','thermal','shield','thrust','ready',
             'shot6','shot7','shot8','shot9','shot10','shot11','boom','ring','pin','music0','music1','rain','breath','flame','fireball','zap','ice','cast','whistle','radio','surf','gull']
    banks=[]
    for name in sounds:
        takes=[]
        while (path:=Path(f'assets/sound/bank/{name}_{len(takes)}.wav')).exists():
            with wave.open(str(path)) as source:
                assert source.getframerate() in (48000,24000) and (source.getnchannels(),source.getsampwidth())==(1,2),path
                takes.append((source.getframerate(),np.frombuffer(source.readframes(source.getnframes()),'<i2')))
        assert 1<=len(takes)<=10,name
        assert all(len(x)<=1600000 for _,x in takes),name
        banks.append(takes)
    total=sum(len(x)+2 for takes in banks for _,x in takes)
    f.write(struct.pack(order+'II',len(banks),total))
    for takes in banks:
        f.write(struct.pack(order+'I',len(takes)))
        for rate,x in takes:
            f.write(struct.pack(order+'II',len(x),rate))
            f.write(x.astype(order+'i2').tobytes())
    print('sound:',len(banks),'events',sum(map(len,banks)),'takes',total*2,'bytes')
print('field:',sys.argv[2],sum(len(v)//3 for _,_,v in batches),'triangles',len(batches),'batches',target.stat().st_size,'bytes')
