# Solunum tupu (SCBA) ve yuz maskesi. Olculer cm, karakterin A-durusundaki gövde uzayinda (x yana, y one, z yukari).
import bpy, bmesh, math, random, sys
from mathutils import Vector, Matrix
random.seed(7)
OUT=sys.argv[-1]
bpy.ops.wm.read_factory_settings(use_empty=True)
MATS={}
COL=dict(Tugla=(.35,.12,.08),Siva=(.8,.78,.72),Kirmizi=(.6,.02,.02),Beyaz=(.8,.8,.8),Sari=(.9,.65,.02),Koyu=(.05,.05,.06),Gri=(.35,.36,.38),Celik=(.5,.5,.52),Krom=(.8,.8,.82),Beton=(.4,.4,.4),Epoksi=(.28,.3,.32),Parke=(.4,.22,.1),Cam=(.2,.3,.35),Lamba=(1,1,.9),Kumas=(.03,.04,.08),Reflektor=(.8,.9,.1),Lastik=(.02,.02,.02),Cati=(.15,.15,.16),Hortum=(.7,.62,.45),Mavi=(.03,.12,.4),Tavan=(.7,.7,.7),Harita=(.7,.75,.65))
def mat(n):
    if n not in MATS:
        m=bpy.data.materials.new(n); m.diffuse_color=(*COL[n],1); m.use_nodes=True
        b=m.node_tree.nodes.get('Principled BSDF')
        if b: b.inputs['Base Color'].default_value=(*COL[n],1); b.inputs['Roughness'].default_value=.5
        if n=='Lamba' and b: b.inputs['Emission Color'].default_value=(1,1,.9,1); b.inputs['Emission Strength'].default_value=6
        MATS[n]=m
    return MATS[n]
class M:
    def __init__(s,name): s.name=name; s.bm=bmesh.new(); s.sl=[]
    def idx(s,m):
        if m not in s.sl: s.sl.append(m)
        return s.sl.index(m)
    def _add(s,t,m,smooth=False):
        i=s.idx(m)
        for f in t.faces: f.material_index=i; f.smooth=smooth
        me=bpy.data.meshes.new('t'); t.to_mesh(me); t.free(); s.bm.from_mesh(me); bpy.data.meshes.remove(me)
    def box(s,a,b,m,bev=0,rot=None,piv=None):
        a,b=[Vector((min(p,q),max(p,q))) for p,q in zip(a,b)],None
        t=bmesh.new(); bmesh.ops.create_cube(t,size=1)
        c=Vector([(r[0]+r[1])/2 for r in a]); d=Vector([r[1]-r[0] for r in a])
        for v in t.verts: v.co=Vector((v.co.x*d.x,v.co.y*d.y,v.co.z*d.z))+c
        if bev: bmesh.ops.bevel(t,geom=t.edges[:],offset=min(bev,min(d)*.4),segments=2,affect='EDGES',profile=.5)
        if rot: 
            p=Vector(piv or c); t.transform(Matrix.Translation(p)@rot.to_4x4()@Matrix.Translation(-p))
        s._add(t,m)
    def cyl(s,p,q,r,m,seg=16,r2=None,caps=True):
        p,q=Vector(p),Vector(q); d=q-p; t=bmesh.new()
        bmesh.ops.create_cone(t,cap_ends=caps,segments=seg,radius1=r,radius2=r if r2 is None else r2,depth=d.length)
        t.transform(Matrix.Translation((p+q)/2)@Vector((0,0,1)).rotation_difference(d).to_matrix().to_4x4()); 
        s._add(t,m,False)
        s.bm.faces.ensure_lookup_table()
        for f in s.bm.faces[-(seg+2 if caps else seg):]:
            if len(f.verts)==4: f.smooth=True
    def sph(s,c,r,m,sc=(1,1,1),seg=16):
        t=bmesh.new(); bmesh.ops.create_uvsphere(t,u_segments=seg,v_segments=seg//2,radius=r)
        for v in t.verts: v.co=Vector((v.co.x*sc[0],v.co.y*sc[1],v.co.z*sc[2]))+Vector(c)
        s._add(t,m,True)
    def tube(s,pts,r,m,seg=10):
        t=bmesh.new(); P=[Vector(p) for p in pts]; R=[]; up=Vector((0,0,1))
        for i,p in enumerate(P):
            d=(P[min(i+1,len(P)-1)]-P[max(i-1,0)]).normalized(); a=d.cross(up if abs(d.z)<.95 else Vector((1,0,0))).normalized(); b=d.cross(a)
            R.append([t.verts.new(p+(a*math.cos(k*2*math.pi/seg)+b*math.sin(k*2*math.pi/seg))*r) for k in range(seg)])
        for i in range(len(R)-1):
            for k in range(seg): t.faces.new((R[i][k],R[i][(k+1)%seg],R[i+1][(k+1)%seg],R[i+1][k]))
        t.faces.new(R[0]); t.faces.new(R[-1]); s._add(t,m,True)
    def torus(s,c,R,r,m,axis='x',seg=28,rs=8):
        pts=[]
        for k in range(seg+1):
            a=k*2*math.pi/seg; u,v=R*math.cos(a),R*math.sin(a)
            pts.append(Vector(c)+Vector((0,u,v) if axis=='x' else ((u,0,v) if axis=='y' else (u,v,0))))
        s.tube(pts,r,m,rs)
    def loft(s,rings,m,cap=True):
        t=bmesh.new(); R=[[t.verts.new(p) for p in r] for r in rings]; n=len(R[0])
        for i in range(len(R)-1):
            for k in range(n): t.faces.new((R[i][k],R[i][(k+1)%n],R[i+1][(k+1)%n],R[i+1][k]))
        if cap: t.faces.new(R[0]); t.faces.new(R[-1])
        s._add(t,m,True)
    def text(s,txt,pos,size,depth,m,face='+x',align='CENTER'):
        cu=bpy.data.curves.new('t','FONT'); cu.body=txt; cu.size=size; cu.extrude=depth/2; cu.bevel_depth=0; cu.align_x=align; cu.align_y='CENTER'
        cu.offset=size*.012
        o=bpy.data.objects.new('t',cu); bpy.context.collection.objects.link(o); bpy.context.view_layer.update()
        me=o.evaluated_get(bpy.context.evaluated_depsgraph_get()).to_mesh(); t=bmesh.new(); t.from_mesh(me); bpy.data.objects.remove(o)
        # metin Blender (aynasiz) duzleminde; y ekseni en sonda ters cevrildigi icin burada aynalanir
        from mathutils import Euler
        r={'+x':Euler((math.pi/2,0,math.pi/2)),'-x':Euler((math.pi/2,0,-math.pi/2)),'+y':Euler((math.pi/2,0,0)),'-y':Euler((math.pi/2,0,math.pi))}[face]
        t.transform(r.to_matrix().to_4x4())
        for v in t.verts: v.co.y*=-1
        t.transform(Matrix.Translation(Vector(pos))); s._add(t,m)
    def done(s,sharp=35):
        bm=s.bm
        for v in bm.verts: v.co=Vector((v.co.x/100,-v.co.y/100,v.co.z/100))
        bmesh.ops.remove_doubles(bm,verts=bm.verts,dist=1e-6)
        bmesh.ops.recalc_face_normals(bm,faces=bm.faces)
        uv=bm.loops.layers.uv.new('UVMap')
        for f in bm.faces:
            n=f.normal; ax=max(range(3),key=lambda i:abs(n[i]))
            for l in f.loops:
                c=l.vert.co; l[uv].uv=(c.y,c.z) if ax==0 else ((c.x,c.z) if ax==1 else (c.x,c.y))
        me=bpy.data.meshes.new(s.name); bm.to_mesh(me); bm.free()
        for m in s.sl: me.materials.append(mat(m))
        o=bpy.data.objects.new(s.name,me); bpy.context.collection.objects.link(o)
        print(s.name,len(me.polygons),s.sl); return o
COL.update(Kompozit=(.62,.62,.08),Vizor=(.05,.08,.1),Plaka=(.03,.03,.035))
m=M('SM_SCBA')
# sirt plakasi
m.box((-12,-20.5,106),(12,-18.2,146),'Plaka',1.0); m.box((-9,-21.5,110),(9,-20,118),'Plaka',.6); m.box((-9,-21.5,134),(9,-20,142),'Plaka',.6)
# tup: kubbeli uclar, vana altta
cy=-29.2; R=8.2
prof=[(107.2,2.2),(108,4.6),(109.6,6.6),(111.8,7.8),(114.5,R),(141,R),(144.5,7.7),(147,6.0),(148.6,3.6),(149.2,.6)]
n=28
m.loft([[(r*math.cos(k*2*math.pi/n),cy+r*math.sin(k*2*math.pi/n),z) for k in range(n)] for z,r in prof],'Kompozit')
for z in (118,137.5): 
    m.loft([[( (R+.5)*math.cos(k*2*math.pi/n),cy+(R+.5)*math.sin(k*2*math.pi/n),q) for k in range(n)] for q in (z-1.8,z+1.8)],'Plaka')
    m.box((-6,-22,z-1.8),(6,-20,z+1.8),'Plaka')
m.loft([[( (R+.12)*math.cos(k*2*math.pi/n),cy+(R+.12)*math.sin(k*2*math.pi/n),q) for k in range(n)] for q in (126.5,129.5)],'Reflektor')
m.cyl((0,cy,107.6),(0,cy,103.5),2.0,'Krom',14); m.cyl((0,cy,104.5),(6.5,cy,104.5),1.5,'Krom',12); m.cyl((6.5,cy,104.5),(9.5,cy,104.5),2.6,'Koyu',14)
m.cyl((0,cy,104.5),(-5,cy+3,104.5),1.3,'Krom',12); m.box((-9,-25,102),(-3.5,-20,108),'Koyu',.8)
# regulator hortumu: sag omuzdan yuze
m.tube([(-5,-23,107),(-13,-22.5,112),(-13.5,-21.5,128),(-12.5,-20.5,142),(-11.5,-16.5,150.5),(-11,-8,155.5),(-10.5,2,153.5),(-9.5,10,150),(-7,17,153),(-4,20.5,160),(-1.5,21,165.5)],.95,'Lastik',10)
# gogus: basinc gostergesi ve hortumu
m.tube([(5,-23,107),(13,-22.5,112),(13.5,-21.5,130),(12.5,-19.5,144),(11.5,-15,150.8),(11,-6,154),(10.8,4,150),(10.8,11,143),(10.8,15.5,134)],.6,'Lastik',8)
m.cyl((10.8,14.6,130.5),(10.8,17.4,131),3.0,'Koyu',18); m.cyl((10.8,17.3,131),(10.8,17.7,131),2.4,'Beyaz',18)
m.done()
m=M('SM_YuzMaskesi')
c=(0,3.5,173.5); A,B,C=9.4,13.6,12.4
def pt(u,v): # u: yatay aci (0=on), v: dikey aci
    return Vector((A*math.sin(u)*math.cos(v),c[1]+B*math.cos(u)*math.cos(v),c[2]+C*math.sin(v)))
def outline(k,s=1):
    a=k*2*math.pi/36; return (1.18*s*math.cos(a), (.78 if math.sin(a)>0 else .80)*s*math.sin(a))
def cap(mt,smax,off,seg=8):
    t=bmesh.new(); cen=pt(0,0); cen=t.verts.new(cen+Vector((0,off,0))); prev=None
    for i in range(1,seg+1):
        ring=[]
        for k in range(36):
            u,v=outline(k,smax*i/seg); p=pt(u,v); d=(p-Vector(c)).normalized(); ring.append(t.verts.new(p+d*off))
        if prev is None:
            for k in range(36): t.faces.new((cen,ring[k],ring[(k+1)%36]))
        else:
            for k in range(36): t.faces.new((prev[k],ring[k],ring[(k+1)%36],prev[(k+1)%36]))
        prev=ring
    m._add(t,mt,True)
cap('Vizor',1.0,.9)
rim=[pt(*outline(k))+(pt(*outline(k))-Vector(c)).normalized()*.7 for k in range(37)]
m.tube(rim,1.15,'Lastik',8)
# agiz parcasi ve regulator
m.cyl((0,14.5,166.5),(0,19.5,165.6),4.0,'Koyu',20,3.4); m.cyl((0,19.3,165.6),(0,21.6,165.2),2.9,'Plaka',20); m.cyl((0,21.5,165.2),(0,22,165.1),1.9,'Sari',16)
# baslik bantlari
for z,h in ((181,2.0),(170,1.6)):
    for sx in (-1,1):
        P=[(sx*9.4,6,z),(sx*9.4,1,z+.5),(sx*8.2,-3.6,z+1),(sx*4.8,-6.9,z+1.2),(0,-7.8,z+1.3)]
        t=bmesh.new(); V=[(t.verts.new((x,y,q-h/2)),t.verts.new((x,y,q+h/2))) for x,y,q in P]
        for a,b in zip(V,V[1:]): t.faces.new((a[0],b[0],b[1],a[1]))
        bmesh.ops.solidify(t,geom=t.faces[:],thickness=.35); m._add(t,'Lastik',True)
m.done()
import os; os.makedirs(OUT,exist_ok=True)
for o in list(bpy.data.objects):
    if o.type!='MESH': continue
    bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.context.view_layer.objects.active=o
    bpy.ops.export_scene.fbx(filepath=f'{OUT}/{o.name}.fbx',use_selection=True,apply_unit_scale=True,apply_scale_options='FBX_SCALE_NONE',axis_forward='-Z',axis_up='Y',mesh_smooth_type='FACE',use_tspace=False,bake_space_transform=False)
