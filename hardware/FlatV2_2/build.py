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
def read_part(path):
    a=tr.load(path)
    return M(m.Mesh(a.vertices.astype('float32'),a.faces.astype('uint32')))
source=read_part(out.parent/'FlatV2_1'/'03_Duet.stl')
original=load('02_Lid.stl').translate((0,0,22))
body=source
lid=original
pcb=box(56,40,20.4,1.6)
fasteners=[]
# Separate the PCB location from the case closure. Leave room for head and driver.
for sx in (-1,1):
    for sy in (-1,1):
        u,v=sx*25,sy*17
        pcb-=pin(u,v,20,3,3)
        lid+=pin(u,v,22,6,3)
        body+=pin(u,v,10,3,10.4)+pin(u,v,20.35,2.5,1.2)
        x,y=sx*30.2,sy*21.2
        # M2 x 20, 2.2 mm counterbore, 4.6 mm thread penetration.
        body+=pin(x,y,1,5.8,16.6)
        body-=pin(x,y,17.6,5.2,6)
        body-=pin(x,y,-1,2.6,20)+pin(x,y,-1,4.6,3.2)
        boss=pin(x,y,17.6,4.6,4.6)
        lid+=boss
        lid-=pin(x,y,17,1.65,6.4)
        screw=pin(x,y,.6,3.8,1.6)+pin(x,y,2.2,2,20)
        assert (screw^body).volume()<1e-5 and (screw^pcb).volume()<1e-5
        fasteners.append((screw,(118,117,110)))
for a,b in [(body,lid),(body,pcb),(lid,pcb)]:
    print('intersection', (a^b).volume());assert (a^b).volume()<1e-4
save('02_Lid',lid)
save('03_Duet',body)
for part,filename,off in [(lid,'02_Lid',17.6),(body,'03_Duet',0)]:
    exported=read_part(out/(filename+'.stl')).translate((0,0,off))
    assert (part-exported).volume()+(exported-part).volume()<.01
assert (box(68,52,24.8,.2,r=7)-lid-box(29,29,24,2)).volume()<1e-4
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
a=render([(body,cream),(lid,cream),(glass,(111,198,202))],32,29,[0,0,22],13.5)
b=render([(body,cream)]+fasteners,24,-52,[0,0,9],14)
canvas=Image.new('RGB',(1440,720));canvas.paste(a);canvas.paste(b,(720,0));canvas.save(out/'preview.png')
