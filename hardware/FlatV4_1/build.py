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
# Keep the V2.3 central geometry, USB datum and PCB mounts.
W,D=66,56
outline=lambda z,h: box(W,D,z,h,r=6)
# Restore wall by filling only outside the original cavity; trim away the old shoulder.
body=body^box(68,52,-1,24,r=7)
outer=M.batch_hull([box(W-3,52,0,.6,r=5),outline(3.4,18.6)])
wall=outer-box(W-3.6,49,-1,25,r=4)
wall-=box(33,14,-1,1.8,-21,0,1)
body=(body^outer)+wall
# Preserve the old lid inside the flat perimeter.
lid=(lid^outline(19,10))+(outline(22,3)-box(W-4,50,21,5,r=5))
usb_width,usb_height,usb_radius=12,6.7,1.5
floor=22-usb_height
notch=box(usb_height+3,usb_width,0,9,0,0,usb_radius).rotate((0,90,0)).translate((-39,-4,floor+(usb_height+3)/2))
# Recessed vertical reeds and a pair of facing fish.
for side in [-1,1]:
    for i,h in enumerate([6,9,11,11,9,6]):
        body-=box(1.42,h,0,2,side*(12.6+2.48*i),11.1,.7).rotate((90,0,0)).translate((0,-27.15,0))
    fish=pin(0,0,0,2,2).scale((3.25,2.1,1))
    tail=m.CrossSection([np.array([[2.1,0],[5.2,-2.1],[5.2,2.1]])]).extrude(2)
    fish=(fish+tail)-pin(-1.35,.3,-1,1.15,4)
    if side<0: fish=fish.mirror((1,0,0))
    body-=fish.rotate((90,0,0)).translate((side*4.45,-27.15,11.1))
for x,z,d in [(-.4,14,1.25),(.85,16,1.8)]:
    body-=pin(0,0,0,d,2).rotate((90,0,0)).translate((x,-27.15,z))
body-=notch
width=W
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
socket=4.0
peg_y=24.4
def peg(x):
    return M.cylinder(2.8,1.88,2.05,64).translate((x,peg_y,22.25))
def bore(x): return M.cylinder(5,socket/2,-1,64).translate((x,peg_y,21))
shell=hood
for x in [-23,0,23]:
    lid-=bore(x)
    hood+=peg(x)
# Check intentional taper contact separately from collisions.
assert (body^lid).volume()<.001 and (body^hood).volume()<.001
assert (shell^lid).volume()<.001 and (body^notch).volume()<.001
assert (hood^box(35,35,0,28)).volume()<.001 and (hood^box(30,30,0,55)).volume()<.001
delta=((body^box(62.4,48,0,23,r=4))-(read_part(v23/'03_Duet.stl')))
assert delta.volume()<.001
assert (body^box(56,40,20.4,1.6)).volume()<.001
assert (hood^lid).volume()<.8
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
probe=box(15,8,25,2,0,peg_y,1)+peg(0)
plate=box(15,8,22,3,0,peg_y,1)-bore(0)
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
a=render([(body,ink),(lid,ink),(hood,ink),(glass,(76,137,148))],-29,12,[0,0,30],13.5)
b=render([(body,cream),(lid,cream),(hood,ink),(glass,(76,137,148))],36,16,[0,0,30],13.5)
canvas=Image.new('RGB',(1440,720));canvas.paste(a);canvas.paste(b,(720,0));canvas.save(out/'preview.png')

def front_view(parts):
    return render([(p,cream if i<2 else ink) for i,p in enumerate(parts)]+[(glass,(76,137,148))],0,8,[0,0,30],16)
prev=out.parent/'FlatV4'
old=[read_part(prev/'03_Duet.stl'),read_part(prev/'02_Lid.stl').translate((0,0,20.8)),read_part(prev/'04_Shade.stl').rotate((180,0,0)).translate((0,0,64))]
canvas.paste(front_view(old));canvas.paste(front_view([body,lid,hood]),(720,0));canvas.save(out/'compare.png')
