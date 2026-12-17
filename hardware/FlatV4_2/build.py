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

def read_part(path):
    a=tr.load(path)
    return M(m.Mesh(a.vertices.astype('float32'),a.faces.astype('uint32')))
v23=out.parent/'FlatV2_3'
body=read_part(v23/'03_Duet.stl')
lid=read_part(v23/'02_Lid.stl').translate((0,0,20.8))
glass=box(30,30,25,30)
# V4.2: internal PCB screws, wrap-around lower-cup lip, lateral shade slide.
W,D=66,56
body=read_part(out.parent/'FlatV4_1'/'03_Duet.stl')
base_lid=read_part(out.parent/'FlatV4_1'/'02_Lid.stl').translate((0,0,20.8))
# Remove the old lid perimeter and make a slightly inset top plate so the lower shell can cap its edge.
lid=base_lid^box(W,D,19,12,r=6)
lid+=box(63.2,53.2,22,3,r=5.2)-box(35,39,21,5,0,.5,.65)
# Lower shell rises around the lid. The top lip overlaps the lid edge by 0.4 mm.
outer=box(W,D,21.8,6.6,r=6)
inner=box(63.6,53.6,21,8,r=4.9)
collar=outer-inner
body+=collar
# Keep the original double-fish front and the existing 12 x 6.7 R1.5 USB cutout.
# Internal PCB standoffs. A single M2-ish screw holds PCB to the lower shell at each PCB hole.
for x in (-25,25):
    for y in (-17,17):
        body+=pin(x,y,2,5.4,18.4)
        body-=pin(x,y,1.5,2.05,19.3)
        # 0.35 mm support land under the PCB, without creating a new upper-cover hole.
        body+=pin(x,y,19.7,2.75,.7)
# Shade is a wide equal-width back/top piece, with a single sideways sliding wedge rail.
width=W; front=-16.8; rear=D/2; ceiling=61
width=W
outline=lambda z,h: box(W,D,z,h,r=6)
front=-16.8
rear=D/2
ceiling=61
def arc(y,z,r,a,b):
    return [(y+r*np.cos(t),z+r*np.sin(t)) for t in np.linspace(np.radians(a),np.radians(b),29)]
cy,cz=rear-9,ceiling-6
pts=[(20,25),(rear,25)]+arc(cy,cz,9,0,90)+[(front+.5,64),(front,63.5),(front,61.5),(front+.5,61)]+arc(cy,cz,6,90,0)+[(25,31),(20,26)]
hood=m.CrossSection([np.array(pts)]).extrude(width).translate((0,0,-width/2)).rotate((90,0,90))
# Round the rear corners in plan, with solid returns at both edges.
hood=hood^box(width,rear-front,24,42,0,(front+rear)/2,6)
cap_pts=[(18,25),(rear,25)]+arc(cy,cz,9,0,90)+[(16,64),(16,25)]
cap=m.CrossSection([np.array(cap_pts)]).extrude(width).translate((0,0,-width/2)).rotate((90,0,90))
for side in [-1,1]:
    edge=box(6.5,8,25,40,side*(W/2-3.25),24)^outline(25,40)^cap
    edge-=box(W-6,50,24,42,r=3)
    hood+=edge
# Side-entry wedge rail. The shade slides from the left into a channel in the lid.
rail_y=24.0
rail=box(58,3.45,24.0,2.2,0,rail_y,.35)
rail+=box(58,4.0,24.65,.9,0,rail_y,.35)
hood+=rail
channel=box(59.0,4.45,23.7,2.8,0,rail_y,.5)
lid-=channel
# Closed right stop, left side remains open for insertion.
lid+=box(1.2,5.0,23.4,3.2,30.0,rail_y,.5)
# Trim any seating overlap with the shell and the lid.
hood -= body + lid
# Check intentional taper contact separately from collisions.
print("intersections", (body^lid).volume(), (body^hood).volume()); assert (body^hood).volume()<.001
assert (body^box(56,40,20.4,1.6)).volume()<.001
for obj in [body,lid,hood]: assert np.isclose(obj.bounding_box()[3]-obj.bounding_box()[0],W)
print('press contact volume', (hood^lid).volume())
for obj in [box(30,32,2,6,5),box(14,20,2,7,-22)]: assert (body^obj).volume()<1e-5
# Preserve speaker tray and verify a 2.5 mm side button envelope.
assert (body^box(2.5,5,14,6.4,29.25,-12)).volume()<.001
tray_zone=box(61.6,24,1.9,2.2)
assert ((read_part(v23/'03_Duet.stl')^tray_zone)-body).volume()<.001
save('02_Lid',lid)
save('03_Duet',body)
save('04_Shade',hood.rotate((180,0,0)))
probe=box(22,8,24,2.2,0,rail_y,1)+box(22,3.45,24,2.2,0,rail_y,.35)
plate=box(22,8,22,3,0,rail_y,1)-box(20,4.45,23.7,2.8,0,rail_y,.5)
save('Test_Pin',probe.rotate((180,0,0)))
save('Test_Hole',plate)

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
    if el<.3:
        # Illustrative pixel scene, clipped by the actual visible prism surfaces.
        yy,xx=np.where((img[:,:,1]>img[:,:,0]*1.55)&(img[:,:,0]>5))
        pos=(np.stack([xx-n/2,yy-n/2,depth[yy,xx]],1)@R.T)/scale+centre
        x,y,z=pos.T
        u=np.where(y<-14.98,x,-y)
        edge=np.sort(abs(pos-[0,0,40]),axis=1)[:,1]
        colors=np.stack([14+.5*(z-25),38+1.1*(z-25),52+1.3*(z-25)],1)
        colors+=np.exp(-((u-.38*z+25)/2.5)**2)[:,None]*17
        for i in range(15):
            h=3+2*np.cos(i*2)+1.8*np.sin(i*4)
            blade=(abs(u-(-13+i*1.9+.55*np.sin(z*1.3+i)))<.12)&(z<26+h)
            colors[blade]=[83,202,158]
        for cx,cz,k,col in [(-4,42,1,[255,154,91]),(6,36,-.72,[255,218,143]),(7,47,.55,[142,220,238])]:
            a=(u-cx)/k;b=(z-cz)/abs(k)
            fish=(a*a/11+b*b/4<1)|((a>-5.5)&(a<-2.35)&(abs(b)<(-a-2.35)*.75))
            colors[fish]=col
            colors[fish&(abs(a+.65)<.45)]=[255,234,190]
            colors[(a-1.85)**2+(b-.4)**2<.17]=[15,25,38]
            for i in range(3):
                colors[abs(np.hypot(a-4-i*.7,b-1-i*1.6)-.35)<.09]=[180,245,244]
        colors[y> -14.98]*=.58
        colors+=np.clip((edge-14.65)/.35,0,1)[:,None]*147
        img[yy,xx]=colors.clip(0,255).astype('uint8')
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
ink=(55,67,74)
glass=box(30,30,25,30)
a=render([(body,cream),(lid,cream),(hood,ink),(glass,(76,137,148))],-29,12,[0,0,30],13.5)
b=render([(body,cream),(lid,cream),(hood,ink),(glass,(76,137,148))],36,16,[0,0,30],13.5)
canvas=Image.new('RGB',(1440,720));canvas.paste(a);canvas.paste(b,(720,0));canvas.save(out/'preview.png')
