# Itfaiye merdiveni modeli. Calistir: python merdiven_modeli.py fbx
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
# --- Iki kademeli aluminyum itfaiye merdiveni. X = boy (0 = yer), Y = genislik, Z = tirmanan kisiye bakan yuz.
# Basamaklar 30 cm'de bir: oyundaki el ve ayaklar bu araliga gore yerlesir.
BOY,ARA=400,30
COL.update(Alu=(.7,.71,.73),Plastik=(.03,.03,.03),Ip=(.7,.6,.4),Etiket=(.9,.75,.05))
def ray(m,y,s,x0,x1,mt,h=8.4,w=3.2,t=.45,z=0):
    """C kesitli yan ray; acik yuzu disa bakar. s: dis yon (+1/-1)"""
    m.box((x0,y-t/2,z-h/2),(x1,y+t/2,z+h/2),mt,.12)
    for k in (-1,1): m.box((x0,y-s*t/2,z+k*h/2-(t if k>0 else 0)),(x1,y+s*w,z+k*h/2+(0 if k>0 else t)),mt,.12)
def kademe(m,yb,alt):
    for s in (-1,1):
        y=s*yb
        x0=5 if alt else 0
        ray(m,y,s,x0,BOY-26,'Alu'); ray(m,y,s,BOY-26,BOY,'Kirmizi',8.5,3.25,.5)
        if alt: ray(m,y,s,5,30,'Kirmizi',8.5,3.25,.5)
        # dis yuzde fosforlu serit ve uyari etiketi
        for a in (70,215): m.box((a,y+s*.2,-2.2),(a+46,y+s*.42,2.2),'Reflektor')
        m.box((150,y+s*.2,-2.8),(166,y+s*.45,2.8),'Etiket'); m.box((151,y+s*.44,1.2),(165,y+s*.5,2.2),'Plastik')
        for k in range(3): m.box((151,y+s*.44,-2.2+k*1.0),(163-k*3,y+s*.5,-1.8+k*1.0),'Plastik')
    for i in range(1,BOY//ARA+1):
        x=i*ARA
        m.cyl((x,-yb,0),(x,yb,0),1.55,'Alu',20)
        # kaymaz yivler
        for k in range(8):
            a=k*math.pi/4; m.cyl((x+1.55*math.cos(a),-yb+3.2,1.55*math.sin(a)),(x+1.55*math.cos(a),yb-3.2,1.55*math.sin(a)),.17,'Alu',6)
        for s in (-1,1):
            m.cyl((x,s*(yb-.1),0),(x,s*(yb-1.6),0),2.5,'Alu',20,2.0)       # kaynak bilezigi
            m.cyl((x,s*(yb+.2),0),(x,s*(yb+.75),0),2.1,'Alu',16,1.8)        # dista percin basi
def alt(m):
    yb=22; kademe(m,yb,True)
    for s in (-1,1):
        y=s*(yb+1.3)
        # donen lastik ayak
        m.box((1.5,y-2.6,-1.6),(11,y-1.9,1.6),'Celik',.25); m.box((1.5,y+1.9,-1.6),(11,y+2.6,1.6),'Celik',.25)
        m.cyl((8.5,y-3.1,0),(8.5,y+3.1,0),.75,'Krom',12)
        m.box((.9,y-3.6,-5.2),(2.4,y+3.6,5.2),'Celik',.3); m.box((-.4,y-3.9,-5.6),(1.0,y+3.9,5.6),'Lastik',.35)
        for k in range(5): m.box((-.75,y-3.7,-4.6+k*2.1),(-.3,y+3.7,-3.7+k*2.1),'Lastik')
        # ust kademeyi tutan kilavuzlar
        for x in (250,374):
            m.box((x,s*(yb-.4),4.0),(x+9,s*(yb+3.2),4.8),'Celik',.2); m.box((x,s*(yb-.4),4.0),(x+9,s*(yb+.2),9.6),'Celik',.2)
            m.box((x,s*(yb-3.1),9.2),(x+9,s*(yb+.2),9.9),'Celik',.2); m.box((x+.5,s*(yb-1.0),4.9),(x+8.5,s*(yb-.4),9.1),'Plastik',.15)
            for q in (2.2,6.8): m.cyl((x+q,s*(yb+.1),7),(x+q,s*(yb+.7),7),.55,'Krom',8)
    # makara ve cekme ipi (arka yuzde)
    m.box((388,-1.6,-6.8),(391.5,-1.1,1),'Celik',.2); m.box((388,1.1,-6.8),(391.5,1.6,1),'Celik',.2)
    m.cyl((390,-1.0,-5.6),(390,1.0,-5.6),2.9,'Plastik',20); m.cyl((390,-1.9,-5.6),(390,1.9,-5.6),.6,'Krom',10)
    ip=[(388-i*8,-.2+.35*math.sin(i*.7),-8.3-1.1*math.sin(i/45*math.pi)) for i in range(0,41)]
    m.tube(ip,.6,'Ip',8); m.tube([(x-2,y+1.6,z+.4) for x,y,z in ip[:38]],.6,'Ip',8)
    for k in range(5): m.torus((60,1.2+k*1.25,0),2.3,.58,'Ip','y',18,8)          # basamaga sarili ip
    m.tube([(66,-.2,-8.0),(63,.6,-4.2),(61,1.2,-2.4)],.6,'Ip',8)
def ust(m):
    yb=18.4; kademe(m,yb,False)
    for s in (-1,1):
        # kilit pabuclari: alt kademenin basamagina oturur
        y=s*(yb-3.2)
        m.box((22,y-.5,-7.6),(38,y+.5,2.4),'Celik',.3); m.box((22,y-1.2,-9.2),(29,y+1.2,-6.6),'Celik',.35)
        m.cyl((34,y-1.3,-3),(34,y+1.3,-3),.8,'Krom',10); m.cyl((26,y-1.2,-2),(36,y-1.2,-5),.45,'Krom',8)
        # uc korumasi
        m.box((BOY-1,s*yb-1.0 if s<0 else yb-1.0,-4.9),(BOY+2.2,s*(yb+3.6),4.9),'Lastik',.6)
        m.box((-1.4,s*(yb-.8),-4.7),(.4,s*(yb+3.4),4.7),'Plastik',.4)
m=M('SM_Merdiven_Alt'); alt(m); m.done()
m=M('SM_Merdiven_Ust'); ust(m); m.done()
import os; os.makedirs(OUT,exist_ok=True)
for o in list(bpy.data.objects):
    print(o.name,len(o.data.polygons),[tuple(round(c,1) for c in b) for b in (o.bound_box[0],o.bound_box[6])])
    bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.context.view_layer.objects.active=o
    bpy.ops.export_scene.fbx(filepath=f'{OUT}/{o.name}.fbx',use_selection=True,apply_unit_scale=True,apply_scale_options='FBX_SCALE_NONE',axis_forward='-Z',axis_up='Y',mesh_smooth_type='FACE',use_tspace=False,bake_space_transform=False)
bpy.ops.wm.save_as_mainfile(filepath='/tmp/merdiven.blend')
