# /// script
# dependencies = ["manifold3d", "trimesh", "numpy", "pillow"]
# ///
from pathlib import Path
import manifold3d as m
import trimesh as tr
import numpy as np
from PIL import Image, ImageDraw

out=Path(__file__).resolve().parent
W,D=68,52
pcb_z=20.4
top=pcb_z+1.6
seat=top+3
usb_y=-4
display_y=0
window=28
glass_fit=30.0
pilot=2.1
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
    assert a.is_volume and bodies==1

# Origin: PCB centre in plan, USB on -X, front on -Y.
base=box(W,D,0,top,r=7)-box(W-4,D-4,2,top,r=5)
base-=box(10,16,14.2,10,-32,usb_y,1)
lid=box(W,D,top,3,r=7)-box(35,39,top-1,3.2,0,display_y+.5,.65)
lid-=pin(0,22.5,top-.1,2,.5)
lid-=box(window,window,top-1,5,0,display_y,.8)
corners=box(35,35,seat,3,0,display_y,2.1)-box(glass_fit,glass_fit,seat-1,5,0,display_y,.32)
for sx in (-1,1):
    for sy in (-1,1):
        corners-=pin(sx*glass_fit/2,display_y+sy*glass_fit/2,seat-1,1.2,5)
corners-=box(21,40,seat-1,5,0,display_y)+box(40,21,seat-1,5,0,display_y)
assert len(corners.decompose())==4
lid+=corners
recess=box(40,42,top+.5,1)-lid
assert np.allclose(recess.bounding_box(),(-17.5,display_y-19,top+.5,17.5,display_y+20,top+1.5))
for x in (-25,25):
    for y in (-17,17):
        base+=pin(x,y,1,5.6,pcb_z-1)
        base-=pin(x,y,pcb_z-10,pilot,11)
        lid-=pin(x,y,top-1,2.9,5)
        lid-=pin(x,y,seat-1.6,5.6,3)
# Speaker left; keep a break for the leads. Inset underside sound channel exits at left.
base-=box(32,14,-1,1.8,-21,0,1)
for i,h in enumerate([6,9,10,10,10,9,6]):
    base-=box(h,1.35,-1,4,-22,(i-3)*2.25,.65)
def tray(x,w,d):
    return (box(w+2.4,d+2.4,1.9,2.1,x,0,2)-box(w,d,1,5,x,0,.8)-box(9,6,1,5,x,d/2))
cell_w,cell_d,cell_h=30,32,6
cell_x=5
base+=tray(-22,15,21)+tray(cell_x,cell_w+1.6,cell_d+1.6)
# Small recessed fish and two bubbles on the front wall.
fish=pin(0,0,0,2,1).scale((4.2,2.1,1))+box(2.5,2.5,0,1,-4.3,0,.4)
fish+=pin(1.9,0,0,.96,1) # eye island below
fish-=pin(1.9,.3,-1,1.1,3)
fish+=pin(5.8,1.5,0,1.3,1)+pin(7.6,3.4,0,1.8,1)
base-=fish.rotate((90,0,0)).translate((0,-D/2+.55,11))
save('02_Lid',lid)
verts=tr.load(out/'02_Lid.stl').vertices
xy=np.abs(verts[verts[:,2]>5.9,:2]-[0,display_y])
gap=2*np.min(np.where(xy[:,::-1]<11,xy,np.inf),axis=0)
print('Corner spacing:',gap)
assert np.allclose(gap,glass_fit)
save('03_Body',base)
pcb=box(56,40,pcb_z,1.6,r=2)+box(31.32,33.77,top,2,0,display_y)
glass=box(30,30,seat,30,0,display_y)
speaker=box(14,20,2,7,-22,0,4)
battery=box(cell_w,cell_d,2,cell_h,cell_x)
# Verify insertion path with 0.4 mm margin and clearance below the pin tips.
assert (base ^ box(cell_w+.8,cell_d+.8,2.01,top,cell_x)).volume()<1e-5
assert pcb_z-10-2-cell_h >= 2
parts=[base,lid,pcb,glass,speaker,battery]
for i,a in enumerate(parts):
    for j,b in enumerate(parts[:i]):
        # Only the locating corners may overlap the nominal glass in a press fit.
        overlap=a^b
        if a is glass and b is lid:
            overlap-=corners
        assert overlap.volume()<1e-5,(i,j)

# Orthographic depth rendering of the exact meshes.
def render(items,az,el,centre,scale):
    az,el=np.radians([az,el]); c,s=np.cos(az),np.sin(az)
    u=np.array([c,-s,0]); v=np.array([s,c,0])*np.sin(el)+[0,0,np.cos(el)]
    R=np.stack([u,-v,np.cross(u,v)]).T
    n=1400; img=np.full((n,n,3),[222,231,230],dtype=np.uint8); depth=np.full((n,n),-1e8)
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
            buf[mask]=Z[mask]; shade=.73+.31*(normal@[-.58,-.24,.77])
            img[y0:y1,x0:x1][mask]=np.clip(np.array(color)*shade,0,255)
    return Image.fromarray(img).resize((760,760),Image.Resampling.LANCZOS)
cream=(255,247,227); white=(255,255,248); blue=(126,196,205)
Image.fromarray(np.hstack([np.asarray(render([(lid,cream)],24,48,[0,0,seat],15)),np.asarray(render([(lid,cream)],180,-68,[0,0,seat],17))])).save(out/'lid.png')
views=[render([(base,cream),(lid,white),(glass,blue)],32,26,[0,0,23],14),render([(base,cream),(speaker,(76,90,96)),(battery,(167,192,187))],20,65,[0,0,11],15)]
sheet=Image.new('RGB',(1520,760)); sheet.paste(views[0]); sheet.paste(views[1],(760,0)); sheet.save(out/'preview.png')
