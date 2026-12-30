# /// script
# dependencies = ["manifold3d", "trimesh", "numpy", "pillow", "scipy", "matplotlib"]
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
v41=out.parent/'FlatV4_1'
body=read_part(v41/'03_Duet.stl')
W,D=60,56
outer=M.batch_hull([box(58,52,0,.6,r=4),box(W,D,3.4,18.6,r=5)])
body=body^outer
# Move speaker pocket inboard and use left wall as its outer stop.
body-=box(18,18,2,3,-22,0)
body+=box(1.2,16,1.9,2.1,-12.6,0)
body+=(outer-box(57.2,49,-1,25,r=3.6))-box(52,60,-1,25)
body-=box(10,14,-1,1.8,-30,0,1)
usb=box(9.7,12,0,6,0,0,1.5).rotate((0,90,0)).translate((-33,-4,20.15))
body-=usb
pilot=2.10
# Clear the left auxiliary connector housing without breaking the outside skin.
body-=box(2,14,13,9,-28,8)
base=read_part(v41/'02_Lid.stl').translate((0,0,20.8))
glass=box(30,30,25,30)
# Remove old pin holes and underside projections. Preserve LCD and prism seats.
lid=base^box(W-2.6,D-2.6,22,7,r=4.0)
for x in [-23,0,23]: lid+=pin(x,24.4,22,4.2,3)
# Flush lip, short rounded pressure pads rather than full perimeter interference.
body+=box(W,D,22,3,r=5)-box(W-2.4,D-2.4,21,6,r=4.0)
# Inside-down M2 x 8 screws with head relief in lid.
board=box(56,40,20.4,1.6)
for x in [-25,25]:
    for y in [-17,17]:
        body+=pin(x,y,0,5,20.4)
        body-=pin(x,y,12,pilot,10)
        lid-=pin(x,y,21,5.6,3)
        board-=pin(x,y,20,3,3)
        assert (lid^pin(x,y,22,4.6,1.7)).volume()<1e-5
# Detent local +Y points toward the wall. Ramped on insertion and removal.
reach=.36
def land(w,depth,z):
    return box(w,depth+.25,z,.02,0,(.25-depth)/2,min(.14,(depth+.23)/2))
bump=M.batch_hull([land(3.2,.01,23.05),land(3.2,reach,23.49),
                   land(3.2,reach,23.97),land(2.4,.01,24.87)])
slot=M.batch_hull([land(3.8,.1,22.8),land(3.8,.5,23.28),
                   land(3.8,.5,24.14),land(3.4,.1,24.97)])
positions=[(x,side*26.8,0 if side==1 else 180) for side in (-1,1) for x in (-11,11)]
positions+=[(side*28.8,6,-90*side) for side in (-1,1)]
for x,y,angle in positions:
    tab=bump.rotate((0,0,angle)).translate((x,y,0))
    cut=slot.rotate((0,0,angle)).translate((x,y,0))
    assert (tab^lid).volume()>.15
    body+=tab
    lid-=cut
# POWER centre estimated from the board photograph.
button_y,button_z=-12.7,17.9
power_hole=pin(0,0,0,2.8,6).rotate((0,90,0)).translate((27,button_y,button_z))
body-=power_hole
assert (body^power_hole).volume()<.001 and ((body^usb)^box(70,60,0,22)).volume()<.001
# Tangent inner radius and smooth outward blend. Full width above the collar.
front=-16.8
def arc(y,z,r,a,b):
    return [(y+r*np.cos(t),z+r*np.sin(t)) for t in np.linspace(np.radians(a),np.radians(b),29)]
def smooth(t):return t*t*(3-2*t)
pts=[(26.4+1.6*smooth(t),25+4*t) for t in np.linspace(0,1,18)]
pts+=arc(18,54,10,0,90)+[(front,64),(front,61)]
pts+=arc(18,54,7,90,0)+arc(19,31,6,0,-90)
hood=m.CrossSection([np.array(pts)]).extrude(W).translate((0,0,-W/2)).rotate((90,0,90))
lim=M.batch_hull([box(W-3,53,25,.01,r=4),box(W,56,29,36,r=5)])
# Offset round-rect profiles maintain the same bevel around front corners.
bevel=.5
def trim(z,inset,h=.01):
    return box(W-2*inset,28-front-2*inset,z,h,0,(front+28)/2,5-inset)
upper=M.batch_hull([trim(24,0,40-bevel),trim(64,bevel)])
lower=M.batch_hull([trim(60.99,bevel),trim(61+bevel,0,4)])+box(70,30,20,50,0,31)
hood=hood^lim^upper^lower
unit=lid+hood
assert (body^unit).volume()<.001
assert (body^unit.translate((0,0,1.4))).volume()>.1
assert (body^unit.translate((0,0,3.1))).volume()<.001
for obj in [board,glass,box(30,90,29.5,30,0,-30),box(30,30,25,34.5),box(30,32,2,6,5),box(14,20,2,7,-20.9,0,4),box(31.32,33.77,22,2)]:
    print(obj.bounding_box(), (body^obj).volume(), (unit^obj).volume())
    assert (body^obj).volume()<.001 and (unit^obj).volume()<.001
save('02_Integrated',unit)
# Fill only the last 0.45 mm of the blind front engravings.
body+=box(51.6,0.65,5,13,0,-27.275)
old=read_part(out.parent/'FlatV4_4'/'03_Duet.stl')
assert ((old-body)^box(70,60,0,22)).volume()<.001
from matplotlib.textpath import TextPath
from matplotlib.font_manager import FontProperties
from parts import export

def lettering(text,width,y,x=0,italic=False):
    font=FontProperties(family='DejaVu Sans',weight='bold',style='oblique' if italic else 'normal')
    paths=TextPath((0,0),text,size=30,prop=font).to_polygons()
    shape=m.CrossSection([p[::-1] for p in paths])
    l,b,r,t=shape.bounds()
    scale=width/(r-l)
    return shape.simplify(.025).translate((-(l+r)/2,-(b+t)/2)).scale((scale,scale)).extrude(.6).rotate((180,0,0)).translate((x,y,.6))
# Seen from underneath, with the front edge uppermost.
sign=lettering('Find your inner peace',49,-18)+lettering('-Freeman',21,-11,14,True)
assert (sign-body).volume()<.001
inlaid=body-sign
assert (inlaid^sign).volume()<.001 and abs(inlaid.volume()+sign.volume()-body.volume())<.001
save('03_Duet',inlaid)
export(out/'03_Freeman.3mf',[('Body','#252A32',tr.load(out/"03_Duet.stl")),('Signature','#FFF1CF',tr.util.concatenate([mesh(p) for p in sign.decompose()]))])
for ver,d in [('FlatV4_3',1.65),('FlatV4_6',pilot)]:
    verts=tr.load(out.parent/ver/'03_Duet.stl').vertices
    for x in (-25,25):
        for y in (-17,17):
            r=np.linalg.norm(verts[np.isclose(verts[:,2],20.4),:2]-[x,y],axis=1)
            assert np.isclose(r.min()*2,d,atol=.001)
    print(ver, 'PCB hole diameter',round(r.min()*2,3))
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
    if 0<el<.3:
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
a=render([(body,cream),(unit,cream),(glass,(76,137,148))],-30,12,[0,0,30],13.5)
b=render([(inlaid,ink),(sign,cream)],0,-90,[0,0,12],20)
canvas=Image.new('RGB',(1440,720));canvas.paste(a);canvas.paste(b,(720,0));canvas.save(out/'preview.png')
# Alternate orientation: continuous C-shaped paths, rear face on bed.
save('02_BackDown',unit.rotate((-90,0,0)))

# Detail images of the interior face and corresponding outside lid edge.
a=render([(body^box(12,5,21,6,11,27),cream)],-23,24,[11,26.8,23.5],90)
b=render([(unit^box(12,4,21,5,11,26),cream)],158,21,[11,26,23.5],90)
canvas.paste(a);canvas.paste(b,(720,0));canvas.save(out/'detail.png')
