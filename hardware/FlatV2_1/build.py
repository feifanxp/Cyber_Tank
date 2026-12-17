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
old=load('03_Body.stl')
lid=load('02_Lid.stl').translate((0,0,22))
# Wrap the existing wall, easing the lower edge outwards and rolling the shoulder back in.
profile=[(1.6,-.2),(4.2,2.25),(5,2.6),(5.8,2.7),(16.6,2.7),(17.6,2.58),(18.5,2.24),(19.3,1.65),(20,.85),(20.5,-.15)]
def layer(z,b): return box(W+2*b,D+2*b,z,.02,r=7+b)
skin=M.batch_hull([layer(*p) for p in profile])-box(66.4,50.4,0,23,r=6.2)
# Restore the uniform inner wall before cutting the new open-top USB notch.
old+=box(2,17,14,8,-33,-4)
usb_width,usb_height,usb_radius=12,6.7,1.5
floor=22-usb_height
notch=box(usb_height+3,usb_width,0,9,0,0,usb_radius).rotate((0,90,0)).translate((-39,-4,floor+(usb_height+3)/2))
body=old+box(21,1.4,7,10,0,-25.6)+skin
# Recessed vertical reeds and a pair of facing fish.
for side in [-1,1]:
    for i,h in enumerate([6,9,11,11,9,6]):
        body-=box(1.42,h,0,2,side*(12.6+2.48*i),11.1,.7).rotate((90,0,0)).translate((0,-27.8,0))
    fish=pin(0,0,0,2,2).scale((3.25,2.1,1))
    tail=m.CrossSection([np.array([[2.1,0],[5.2,-2.1],[5.2,2.1]])]).extrude(2)
    fish=(fish+tail)-pin(-1.35,.3,-1,1.15,4)
    if side<0: fish=fish.mirror((1,0,0))
    body-=fish.rotate((90,0,0)).translate((side*4.45,-27.85,11.1))
for x,z,d in [(-.4,14,1.25),(.85,16,1.8)]:
    body-=pin(0,0,0,d,2).rotate((90,0,0)).translate((x,-27.85,z))
body-=notch
assert (body^lid).volume()<.001
assert (body^notch).volume()<.001
save('03_Duet',body)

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
# Verify exported wall and ensure the change stays local to the connector.
t=tr.load(out/'03_Duet.stl')
new=M(m.Mesh(t.vertices.astype('float32'),t.faces.astype('uint32')))
t=tr.load(out.parent/'FlatV2'/'03_Duet.stl')
prev=M(m.Mesh(t.vertices.astype('float32'),t.faces.astype('uint32')))
zone=box(7,21,12,11,-34,-4)
assert ((new-prev)-zone).volume()<.001 and (prev-new).volume()<.001
for x in (-33,-35.5):
    section=new.rotate((0,-90,0)).slice(x)
    z_top=22 if x==-33 else 18
    void=m.CrossSection.square((z_top-14.5,14)).translate((-z_top,-11))-section
    print('USB section',x,void.bounds())
    assert np.allclose( void.bounds(),[-z_top,-10,-15.3,2],atol=.001)
# Print four identical discs per thickness. Recess minus head plus adhesive stack.
caps=[]
for h in (.2,.4,.6):
    disc=pin(0,0,0,5.4,h)
    plate=tr.util.concatenate([mesh(disc.translate((i,j,0))) for i in (-5,5) for j in (-5,5)])
    path=out/f'04_Caps_4x_{h:.1f}mm.stl'
    plate.export(path)
    check=tr.load(path)
    assert check.is_volume and check.body_count==4
    for x in (-25,25):
        for y in (-17,17):
            cap=disc.translate((x,y,25-h))
            assert (cap^lid).volume()<1e-6 and abs(cap.bounding_box()[5]-25)<1e-5
            if h==.4: caps.append((cap,cream))
assembly=[(body,cream),(lid,cream),(glass,(111,198,202))]+caps
a=render(assembly,32,29,[0,0,22],13.5)
b=render([(body,cream)],79,14,[0,0,11],16)
canvas=Image.new('RGB',(1440,720));canvas.paste(a);canvas.paste(b,(720,0));canvas.save(out/'preview.png')
