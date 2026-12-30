import zipfile, xml.etree.ElementTree as E
import numpy as np
import trimesh as tr

def export(path,parts):
    model=E.Element('model',unit='millimeter',xmlns='http://schemas.microsoft.com/3dmanufacturing/core/2015/02')
    res=E.SubElement(model,'resources')
    mats=E.SubElement(res,'basematerials',id='4')
    for i,(name,color,t) in enumerate(parts):
        print(name,t.is_volume,t.is_watertight,t.volume,t.body_count); assert t.is_volume
        E.SubElement(mats,'base',name=name,displaycolor=color)
        o=E.SubElement(res,'object',id=str(i+1),type='model',name=name,pid='4',pindex=str(i))
        m=E.SubElement(o,'mesh');v=E.SubElement(m,'vertices');f=E.SubElement(m,'triangles')
        for x,y,z in t.vertices: E.SubElement(v,'vertex',x=str(float(x)),y=str(float(y)),z=str(float(z)))
        for a,b,c in t.faces: E.SubElement(f,'triangle',v1=str(a),v2=str(b),v3=str(c))
    assembly=E.SubElement(res,'object',id='3',name='Duet - Freeman',type='model')
    comp=E.SubElement(assembly,'components')
    for i in ['1','2']: E.SubElement(comp,'component',objectid=i)
    E.SubElement(E.SubElement(model,'build'),'item',objectid='3',transform='1 0 0 0 1 0 0 0 1 128 128 0')
    with zipfile.ZipFile(path,'w',zipfile.ZIP_DEFLATED) as z:
        z.writestr('[Content_Types].xml','<Types xmlns="http://schemas.openxmlformats.org/package/2006/content-types"><Default Extension="rels" ContentType="application/vnd.openxmlformats-package.relationships+xml"/><Default Extension="model" ContentType="application/vnd.ms-package.3dmanufacturing-3dmodel+xml"/></Types>')
        z.writestr('_rels/.rels','<Relationships xmlns="http://schemas.openxmlformats.org/package/2006/relationships"><Relationship Target="/3D/3dmodel.model" Id="rel0" Type="http://schemas.microsoft.com/3dmanufacturing/2013/01/3dmodel"/></Relationships>')
        z.writestr('3D/3dmodel.model',E.tostring(model,encoding='utf-8',xml_declaration=True))
