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

# Clear the left auxiliary connector housing without breaking the outside skin.
body-=box(2,14,13,9,-28,8)
glass=box(30,30,25,30)
unit=read_part(out/'02_Integrated.stl').translate((0,0,22))
body+=box(W,D,22,3,r=5)-box(W-2.4,D-2.4,21,6,r=4.0)
# Remove inherited screw bosses above the floor and close the underside bores.
for x in (-25,25):
    for y in (-17,17):
        body-=pin(x,y,2,6.3,19)
        body+=pin(x,y,0,6.3,2)

# AI-VOX3: 5 mm holes, 0.1 mm radial clearance, tapered lead-in.
board=box(56,40,pcb_z,1.6)
peg_d,peg_h=4.8,1.4
for x in (-24,24):
    for y in (-16,16):
        body+=pin(x,y,1,6.6,pcb_z-1)
        body+=pin(x,y,pcb_z,peg_d,peg_h-.4)
        body+=M.cylinder(.4,peg_d/2,peg_d/2-.4,48).translate((x,y,pcb_z+peg_h-.4))
        board-=pin(x,y,20,5,3)
# Detent local +Y points toward the wall. Ramped on insertion and removal.
reach=.36
def land(w,depth,z):
    return box(w,depth+.25,z,.02,0,(.25-depth)/2,min(.14,(depth+.23)/2))
bump=M.batch_hull([land(3.2,.01,23.05),land(3.2,reach,23.49),
                   land(3.2,reach,23.97),land(2.4,.01,24.87)])
positions=[(x,side*26.8,0 if side==1 else 180) for side in (-1,1) for x in (-11,11)]
positions+=[(side*28.8,6,-90*side) for side in (-1,1)]
for x,y,angle in positions:
    tab=bump.rotate((0,0,angle)).translate((x,y,0))
    body+=tab
    assert (tab^unit).volume()<.001 and (tab^unit.translate((0,0,1.4))).volume()>.01
button_y,button_z=-12.7+1.5,17.9
power_hole=pin(0,0,0,2.8,6).rotate((0,90,0)).translate((27,button_y,button_z))
body-=power_hole
assert (body^power_hole).volume()<.001 and ((body^usb)^box(70,60,0,22)).volume()<.001
assert (body^unit).volume()<.001
assert (body^unit.translate((0,0,1.4))).volume()>.1
assert (body^unit.translate((0,0,3.1))).volume()<.001
for obj in [board,glass,box(30,90,29.5,30,0,-30),box(30,30,25,34.5),box(30,32,2,6,5),box(14,20,2,7,-20.9,0,4),box(31.32,33.77,22,2)]:
    print(obj.bounding_box(), (body^obj).volume(), (unit^obj).volume())
    assert (body^obj).volume()<.001 and (unit^obj).volume()<.001
body+=box(51.6,0.65,5,13,0,-27.275)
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
save('03_AI_VOX3_48x32',inlaid)
export(out/'03_AI_VOX3_48x32_Freeman.3mf',[('Body','#252A32',tr.load(out/"03_AI_VOX3_48x32.stl")),('Signature','#FFF1CF',tr.util.concatenate([mesh(p) for p in sign.decompose()]))])
model=read_part(out/'03_AI_VOX3_48x32.stl')
for obj in [unit,board,usb^box(70,60,0,22),power_hole]:
    assert (model^obj).volume()<.001
frame=box(51,39.6,0,1.4,r=2)-box(45,35.6,-1,4,r=1)
for x in (-24,24):
    for y in (-16,16):
        stud=model^pin(x,y,pcb_z,6,2)
        print('peg bounds:', stud.bounding_box())
        assert np.allclose(stud.bounding_box(),[x-2.4,y-2.4,20.4,x+2.4,y+2.4,21.8],atol=.001)
        frame+=pin(x,y,0,6.6,1.4)+stud.translate((0,0,1.4-pcb_z))
save('Test_48x32',frame)
