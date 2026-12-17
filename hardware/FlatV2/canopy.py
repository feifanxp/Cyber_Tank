# /// script
# dependencies = ["manifold3d", "trimesh", "numpy", "pillow", "scipy"]
# ///
from pathlib import Path
import manifold3d as m
import trimesh as tr
import numpy as np
from PIL import Image, ImageDraw

out=Path(__file__).resolve().parent
W,D=68,52
pcb_z=20.4
M=m.Manifold
def box(w,d,z,h,x=0,y=0,r=0):
    s=m.CrossSection.square((w-2*r,d-2*r),True)
    if r: s=s.offset(r,m.JoinType.Round,2,48)
    return s.extrude(h).translate((x,y,z))
def pin(x,y,z,d,h): return M.cylinder(h,d/2,-1,48).translate((x,y,z))
def mesh(obj):
    a=obj.to_mesh()
    return tr.Trimesh(a.vert_properties[:,:3],a.tri_verts)
def save(name,obj):
    t=mesh(obj)
    t.apply_translation([0,0,-t.bounds[0,2]])
    t.export(out/(name+'.stl'))
    a=tr.load(out/(name+'.stl'))
    bodies=len(obj.decompose())
    print(name,a.extents,a.is_volume,bodies)
    assert a.is_volume and bodies==1 and a.body_count==1

def load(name):
    a=tr.load(out.parent/'FlatV1'/name)
    return M(m.Mesh(a.vertices.astype('float32'),a.faces.astype('uint32')))
def render(items,az,el,centre,scale):
    az,el=np.radians([az,el]); c,s=np.cos(az),np.sin(az)
    u=np.array([c,-s,0]); v=np.array([s,c,0])*np.sin(el)+[0,0,np.cos(el)]
    R=np.stack([u,-v,np.cross(u,v)]).T
    n=1360; img=np.full((n,n,3),[172,196,192],dtype=np.uint8); depth=np.full((n,n),-1e8)
    for obj,color in items:
        t=mesh(obj); points=(t.vertices-centre)@R*scale+[n/2,n/2,0]
        for face,normal in zip(t.faces,t.face_normals):
            if normal@R[:,2]<1e-7: continue
            p=points[face]; (x,y,z),(a,b,d),(e,f,g)=p[0],p[1]-p[0],p[2]-p[0]
            x0,y0=np.maximum(0,p.min(0)[:2].astype(int)); x1,y1=np.minimum(n,p.max(0)[:2].astype(int)+1)
            if x1<=x0 or y1<=y0: continue
            Y,X=np.ogrid[y0:y1,x0:x1]; det=a*f-b*e
            if abs(det)<1e-8: continue
            l=((X-x)*f-(Y-y)*e)/det; k=((Y-y)*a-(X-x)*b)/det
            Z=z+l*d+k*g; buf=depth[y0:y1,x0:x1]; mask=(l>=-1e-6)&(k>=-1e-6)&(k+l<=1.000001)&(Z>buf)
            buf[mask]=Z[mask]; shade=.63+.47*(normal@[-.6,-.46,.65])
            img[y0:y1,x0:x1][mask]=np.clip(np.array(color)*shade,0,255)
    from scipy.ndimage import gaussian_filter
    mask=depth>-1e6
    occ=np.zeros_like(depth)
    for radius in [3,9,18,37]:
        for i in range(8):
            theta=i*np.pi/4
            diff=np.roll(depth,(round(radius*np.cos(theta)),round(radius*np.sin(theta))),(0,1))-depth
            occ+=np.clip(diff/radius-.42,0,1)*.045
    shade=1-gaussian_filter(occ,1.2)
    shade[~mask]=1-.32*gaussian_filter(np.roll(mask.astype(float),(22,27),(0,1)),26)[~mask]
    return Image.fromarray((img*shade[:,:,None]).astype('uint8')).resize((720,720),Image.Resampling.LANCZOS)
cream=(255,244,220)
glass=box(30,30,25,30)
# Local Z zero sits on the V1 lid. Dimensions in mm.
def square(w,z,r): return box(w,w,z,.02,r=r)
def loft(a,b): return M.batch_hull([square(*a),square(*b)])
deck=M.batch_hull([box(68,52,0,1.2,r=7),box(66.4,50.4,1.98,.02,r=6.2)])
for x in (-25,25):
    for y in (-17,17):
        deck-=pin(x,y,-1,7,1.6)
# Continuous lower bezel, four corner posts, open rim.
outer=box(39,39,1.8,2,r=3.6)+loft((39,3.78,3.6),(35.6,5.48,2.4))
outer+=box(35.6,35.6,5.4,25.8,r=2.4)
outer+=loft((35.6,28.4,2.4),(37.6,29.4,3.4))+box(37.6,37.6,29.4,1.8,r=3.4)
outer+=loft((37.6,31.18,3.4),(36.4,31.78,2.8))
inner=box(35.8,35.8,-1,4.5,r=2.1)+loft((35.8,3.48,2.1),(31.6,5.78,.6))+box(31.6,31.6,5.7,28,r=.6)
hood=deck+outer-inner
window=box(29,23.6,-23,46,0,16.4,2.5).rotate((90,0,0))
hood-=window+window.rotate((0,0,90))
save('04_Canopy',hood)
lid=load('02_Lid.stl').translate((0,0,22))
t=tr.load(out/'03_Duet.stl');body=M(m.Mesh(t.vertices.astype('float32'),t.faces.astype('uint32')))
cover=hood.translate((0,0,25))
# Full vertical insertion: uppermost position of the stationary obstacles in cover coordinates.
assert (hood^box(30,30,-34,64)).volume()<1e-6
assert (hood^box(35,35,-34,37,r=2.1)).volume()<1e-6
assert (cover^lid).volume()<1e-5
for x in (-25,25):
    for y in (-17,17):
        assert (hood^pin(x,y,0,5.6,.5)).volume()<1e-6
        assert abs((hood^pin(x,y,.8,5.6,1)).volume()-pin(x,y,.8,5.6,1).volume())<1e-4
assembly=[(body,cream),(lid,cream),(glass,(121,201,205)),(cover,cream)]
a=render(assembly,28,19,[0,0,24],14)
b=render([(hood,cream)],-26,31,[0,0,12],14)
canvas=Image.new('RGB',(1440,720));canvas.paste(a);canvas.paste(b,(720,0));canvas.save(out/'canopy.png')
