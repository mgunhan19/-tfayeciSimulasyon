# Itfaiye istasyonu modelleri. Olculer Unreal santimetresi, baslangic noktasi haritada (-31000,-6000,0).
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
def holes(m,ax,t0,t1,u0,u1,z0,z1,H,mt):
    # ax: duvarin kalinlik ekseni; H: (u0,u1,z0,z1) bosluklar
    us=sorted({u0,u1,*[h[0] for h in H],*[h[1] for h in H]}); zs=sorted({z0,z1,*[h[2] for h in H],*[h[3] for h in H]})
    for a,b in zip(us,us[1:]):
        run=None
        for c,d in zip(zs,zs[1:]):
            ok=not any(h[0]<=a and b<=h[1] and h[2]<=c and d<=h[3] for h in H)
            if ok and run: run=(run[0],d)
            elif ok: run=(c,d)
            if (not ok or d==z1) and run:
                p,q=((t0,a,run[0]),(t1,b,run[1])) if ax=='x' else ((a,t0,run[0]),(b,t1,run[1]))
                m.box(p,q,mt); run=None
def window(m,ax,t,u0,u1,z0,z1,nu,nz,fr='Koyu',gl='Cam',th=8):
    def B(a,b,c,d,mt,k): m.box((t-k,a,c) if ax=='x' else (a,t-k,c),(t+k,b,d) if ax=='x' else (b,t+k,d),mt)
    w=5
    for a,b,c,d in ((u0,u1,z0,z0+w),(u0,u1,z1-w,z1),(u0,u0+w,z0,z1),(u1-w,u1,z0,z1)): B(a,b,c,d,fr,th)
    for i in range(1,nu): c=u0+(u1-u0)*i/nu; B(c-2,c+2,z0,z1,fr,th*.7)
    for i in range(1,nz): c=z0+(z1-z0)*i/nz; B(u0,u1,c-2,c+2,fr,th*.7)
    B(u0,u1,z0,z1,gl,.6)

X0,X1,Y0,Y1,ZC=-1230,330,-540,520,826
WF=[(-250,250,0,430),(-470,-370,0,215),(-450,450,520,690)]     # on cephe
WS=[(-280,-40,500,700),(20,260,500,700)] # -y duvari
WB=[(-250,-90,560,700),(40,130,580,700),(230,320,580,700)]                       # arka duvar
def dis(n,f): m=M(n); f(m); return m.done()
# --- dis tugla duvarlar
dis('SM_Ist_DisOn',lambda m:(holes(m,'x',338,365,Y0-35,Y1+35,-10,900,WF,'Tugla')))
dis('SM_Ist_DisSol',lambda m:holes(m,'y',Y0-35,Y0-8,X0-35,338,-10,900,WS,'Tugla'))
dis('SM_Ist_DisArka',lambda m:holes(m,'x',X0-35,X0-8,Y0-8,Y1+8,-10,900,WB,'Tugla'))
dis('SM_Ist_DisSag',lambda m:m.box((X0-35,Y1+8,-10),(338,Y1+35,900),'Tugla'))
# --- ic sivalar + kirmizi bant + supurgelik
def ic(m,ax,t,s,u0,u1,H):
    a,b=(t,t+s*8)
    holes(m,ax,a,b,u0,u1,0,ZC,H,'Siva')
    k=s*-1.0
    def st(z0,z1,mt,d):
        cuts=[(h[0],h[1]) for h in H if h[2]<z1 and h[3]>z0]; u=u0
        for c in sorted(cuts)+[(u1,u1)]:
            if c[0]>u: 
                p=(t,u,z0) if ax=='x' else (u,t,z0); q=(t+k*d,c[0],z1) if ax=='x' else (c[0],t+k*d,z1); m.box(p,q,mt)
            u=max(u,c[1])
    st(0,130,'Gri',.6); st(130,150,'Kirmizi',.9); st(0,12,'Koyu',1.6); st(431,443,'Koyu',1.6)
dis('SM_Ist_IcOn',lambda m:ic(m,'x',X1,1,Y0,Y1,WF))
dis('SM_Ist_IcSol',lambda m:ic(m,'y',Y0,-1,X0,X1,WS))
dis('SM_Ist_IcArka',lambda m:ic(m,'x',X0,-1,Y0,Y1,WB))
dis('SM_Ist_IcSag',lambda m:ic(m,'y',Y1,1,X0,X1,[]))
# --- zemin
def zemin(m):
    m.box((X0-35,Y0-35,-20),(365,Y1+35,2),'Epoksi')
dis('SM_Ist_Zemin',zemin)
def cizgi(m):
    for y in (-185,185): m.box((-800,y-5,2),(330,y+5,2.25),'Sari')
    m.box((-805,-190,2),(-795,190,2.25),'Sari')
    for i in range(13):
        y=-240+i*40; m.box((290,y-9,2),(330,y+9,2.3),'Sari' if i%2==0 else 'Koyu')
    m.box((-700,-12,2),(250,12,2.4),'Celik')
    for i in range(95): m.box((-698+i*10,-10,2.4),(-693+i*10,10,2.8),'Koyu')
    m.box((365,-250,-8),(470,250,1),'Beton')
dis('SM_Ist_Cizgiler',cizgi)
# --- ust kat dosemesi (direk boslugu ve merdiven boslugu acik)
def doseme(m):
    R=[(X0,-758,Y0,-200),(X0,-330,-200,310),(X0,-700,310,Y1)]
    for a,b,c,d in R:
        m.box((a,c,425),(b,d,431),'Parke'); m.box((a,c,409),(b,d,425),'Beton'); m.box((a,c,407.5),(b,d,409),'Tavan')
    for p,q in (((-758,Y0,405),(-752,-200,433)),((-758,-206,405),(-330,-200,433)),((-336,-206,405),(-330,310,433)),((-700,310,405),(-330,316,433)),((-706,310,405),(-700,Y1,433))): m.box(p,q,'Kirmizi')
    for y in (-190,300): m.box((X0,y-10,378),(-332,y+10,408),'Gri')
    for y in (-190,300): m.box((-350,y-9,2),(-332,y+9,378),'Gri',1)
dis('SM_Ist_UstKat',doseme)
# --- cati, kirisler, trapez sac
def cati(m):
    m.box((X0-35,Y0-35,830),(365,Y1+35,850),'Cati')
    m.box((X0,Y0,824),(X1,Y1,830),'Tavan')
    y=Y0
    while y<Y1-10: m.box((X0,y,818),(X1,y+10,824),'Tavan'); y+=22
    for x in range(-1100,320,270):
        m.box((x-8,Y0,814),(x+8,Y1,818),'Gri'); m.box((x-8,Y0,784),(x+8,Y1,788),'Gri'); m.box((x-1.5,Y0,788),(x+1.5,Y1,814),'Gri')
    for p,q in (((X0-45,Y0-45,900),(375,Y0-5,912)),((X0-45,Y1+5,900),(375,Y1+45,912)),((X0-45,Y0-45,900),(X0-5,Y1+45,912)),((335,Y0-45,900),(375,Y1+45,912))): m.box(p,q,'Koyu')
dis('SM_Ist_Cati',cati)
# --- cephe: pencere, tabela, sacak, yaya kapisi
def cephe(m):
    window(m,'x',345,-450,450,520,690,8,2); 
    for a,b,c,d in WS: window(m,'y',Y0-15,a,b,c,d,3 if b-a>200 else 2,2)
    for a,b,c,d in WB: window(m,'x',X0-15,a,b,c,d,2,1)
    for a,b,c,d in WS: m.box((a-6,Y0-41,c-8),(b+6,Y0-8,c),'Beton',1)
    # kapi cercevesi ve sacak
    for y in (-262,250): m.box((322,y,0),(372,y+12,442),'Kirmizi',1)
    m.box((322,-262,430),(372,262,446),'Kirmizi',1)
    m.box((365,-330,455),(500,330,470),'Koyu',1); m.box((497,-332,450),(503,332,475),'Kirmizi',1)
    for y in (-300,300): m.cyl((368,y,520),(490,y,471),2.2,'Celik',10)
    # tabela panosu ve harfler
    m.box((365,-330,712),(372,330,868),'Beyaz',1); m.box((372,-330,712),(374,330,722),'Kirmizi'); m.box((372,-330,858),(374,330,868),'Kirmizi')
    m.text('İTFAİYE',(376,0,803),92,6,'Kirmizi'); m.text('112  ACİL ÇAĞRI',(375,0,739),26,3,'Koyu')
    # yaya kapisi
    m.box((340,-470,0),(350,-370,215),'Kirmizi',1); m.box((349.5,-455,115),(351,-385,195),'Cam'); m.box((350,-388,95),(356,-380,115),'Krom',1)
    for a,b in ((-476,-468),(-372,-364)): m.box((336,a,0),(369,b,222),'Koyu')
    m.box((336,-476,214),(369,-364,222),'Koyu')
    m.box((365,-490,-10),(420,-350,4),'Beton')
    # duvar lambalari ve ihbar lambasi
    for y in (-300,300): m.box((365,y-8,330),(380,y+8,365),'Koyu',1); m.box((370,y-6,322),(384,y+6,332),'Lamba')
    m.cyl((366,0,488),(366,0,492),9,'Koyu'); m.cyl((374,0,480),(374,0,498),7,'Kirmizi')
    m.box((365,-345,60),(368,-275,110),'Mavi',1); m.text('GARAJ 1',(369,-310,85),15,1.5,'Beyaz')
    # kirmizi bant
    for a,b in ((-575,-480),(-360,-262),(262,555)): m.box((365,a,120),(367,b,150),'Kirmizi')
dis('SM_Ist_Cephe',cephe)
# --- acik seksiyonel kapi (tavana kaymis)
def kapi(m):
    for y in (-258,258):
        m.box((318,y-4,2),(326,y+4,420),'Celik')
        pts=[(322,y,415)]+[(322-60*(1-math.cos(a)),y,415+45*math.sin(a)) for a in [k*math.pi/16 for k in range(1,9)]]+[(-160,y,460)]
        m.tube(pts,3.2,'Celik',8)
        for x in (120,-60): m.cyl((x,y,460),(x,y,784),1.5,'Celik',8)
    for i in range(7):
        a=250-i*58; m.box((a-56,-250,456),(a,250,462),'Kirmizi',1.2)
        m.box((a-53,-250,462),(a-49,250,466),'Celik')
        if i in (3,4):
            for k in range(5): m.box((a-44,-215+k*90,455.2),(a-14,-145+k*90,462.6),'Cam')
    m.cyl((300,-255,500),(300,255,500),5,'Celik',12); m.cyl((300,-120,500),(300,120,500),9,'Koyu',14)
    m.box((285,262,480),(318,300,525),'Gri',2)
    m.box((322,285,110),(330,305,150),'Sari',1); m.cyl((321,295,138),(325,295,138),4.5,'Kirmizi',12); m.cyl((321,295,122),(325,295,122),4.5,'Koyu',12)
dis('SM_Ist_GarajKapisi',kapi)
# --- celik merdiven
def merdiven(m):
    n=24; r=(431-2)/n; g=620/n; xb=-80
    for i in range(n):
        z=2+r*(i+1); x=xb-g*(i+1); m.box((x-2,322,z-3.5),(x+g+3,508,z),'Celik'); m.box((x+g+1,322,z-3.5),(x+g+3.2,508,z+.3),'Sari')
    ang=math.atan2(429,620)
    for y in (318,510):
        L=math.hypot(620,429); m.box((-390-L/2,y-2.5,216-14),(-390+L/2,y+2.5,216+10),'Koyu',0,Matrix.Rotation(ang,3,'Y'))
    for y in (318,):
        P=lambda t,h:(xb-620*t,y,2+429*t+h)
        for t in [k/6 for k in range(7)]: m.cyl(P(t,0),P(t,100),1.8,'Koyu',10)
        for h,rr in ((100,2.6),(68,1.2),(36,1.2)): m.cyl(P(0,h),P(1,h),rr,'Kirmizi' if h==100 else 'Celik',10)
    m.cyl((-80,512,95),(-700,512,524),2.4,'Kirmizi',10)
dis('SM_Ist_Merdiven',merdiven)
def korkuluk(m):
    def rail(a,b):
        a,b=Vector(a),Vector(b); n=max(1,round((b-a).length/110))
        for k in range(n+1): p=a.lerp(b,k/n); m.cyl(p,p+Vector((0,0,105)),2,'Koyu',10); m.cyl(p,p+Vector((0,0,1.5)),5,'Koyu',10)
        for h,r in ((105,2.6),(72,1.2),(40,1.2)): m.cyl(a+Vector((0,0,h)),b+Vector((0,0,h)),r,'Kirmizi' if h==105 else 'Celik',10)
        d=(b-a); lo=(min(a.x,b.x)-.6,min(a.y,b.y)-.6,432); hi=(max(a.x,b.x)+.6,max(a.y,b.y)+.6,443); m.box(lo,hi,'Sari')
    rail((-764,-535,431),(-764,-350,431)); rail((-555,-207,431),(-338,-207,431)); rail((-338,-207,431),(-338,303,431)); rail((-338,303,431),(-692,303,431))
dis('SM_Ist_Korkuluk',korkuluk)
# --- itfaiyeci ceketi
def ceket(m,ox,oy,oz,yaw=0,sc=1,seed=1):
    rnd=random.Random(seed); ph=[rnd.uniform(0,6.28) for _ in range(6)]; cy,sy=math.cos(yaw),math.sin(yaw)
    def W(x,y,z): return (ox+(x*cy-y*sy)*sc,oy+(x*sy+y*cy)*sc,oz+z*sc)
    prof=[(-74,24.5,9.5),(-70,24,10),(-61,23,10),(-60.8,23.4,10.4),(-55,23.2,10.4),(-54.8,22.8,10),(-40,22,10),(-30,21.5,10.5),(-29.8,22,10.9),(-24,22,10.9),(-23.8,21.6,10.5),(-12,22,10.5),(-4,21,9.5),(1,15,7.5),(4,8.5,7),(11,8,7.2),(11.2,6.8,6),(4,6,5)]
    stripes={3,8}; N=36
    def ring(z,a,b):
        o=[]
        for k in range(N):
            t=k*2*math.pi/N; f=max(0,min(1,-z/50)); w=1+f*(.05*math.sin(5*t+ph[0]+z*.02)+.045*math.sin(9*t+ph[1]-z*.03))
            cs,sn=math.cos(t),math.sin(t); e=.8
            o.append(W(b*w*math.copysign(abs(cs)**e,cs),a*w*math.copysign(abs(sn)**e,sn),z))
        return o
    R=[ring(*p) for p in prof]
    s=0
    for i in range(1,len(prof)):
        if i-1 in stripes or i in stripes or i==len(prof)-1:
            pass
    m.loft(R,'Kumas')
    for z0,z1,a,b in ((-61,-55,24.2,11),(-30,-24,22.8,11.4)):
        m.loft([ring(z0,a,b),ring(z0+1.5,a+.2,b+.2),ring(z1-1.5,a+.2,b+.2),ring(z1,a,b)],'Reflektor',False)
    for sg in (-1,1):
        P=[(0,sg*19,-3),(0,sg*24.5,-9),(1,sg*28.5,-24),(2,sg*30,-40),(3.5,sg*30.5,-55),(4,sg*30,-63)]; rr=[7.5,8,7.4,6.8,6.4,6.6]
        RR=[]
        for (x,y,z),r in zip(P,rr):
            RR.append([W(x+r*(1+.06*math.sin(4*t+ph[2]+z*.2))*math.cos(t),y+r*.82*(1+.06*math.sin(3*t+ph[3]+z*.3))*math.sin(t),z) for t in [k*2*math.pi/16 for k in range(16)]])
        m.loft(RR,'Kumas')
        q=lambda z,x,y,r:[W(x+r*math.cos(t),y+r*.84*math.sin(t),z) for t in [k*2*math.pi/16 for k in range(16)]]
        m.loft([q(-55,3.4,sg*30.4,7.3),q(-49,3,sg*30.3,7.5)],'Reflektor',False)
        # cep
        a=W(9.2,sg*12-7,-50); b=W(12.2,sg*12+7,-36)
    a=Vector(W(11.2,-1.6,-70)); 
    m.loft([[W(11.3,-1.8,z),W(12,-1.8,z),W(12,1.8,z),W(11.3,1.8,z)] for z in (-70,-20,-4)],'Koyu')
def hanger(m,x,y,z): m.torus((x,y,z+16),3,.5,'Krom','x',16,6); m.cyl((x,y,z+13),(x,y,z+4),.5,'Krom',6)
def tup(m,x,y,z0,h=58,r=8.5):
    m.cyl((x,y,z0+5),(x,y,z0+h-9),r,'Sari',22); m.sph((x,y,z0+h-9),r,'Sari',(1,1,.8),20); m.sph((x,y,z0+6),r,'Sari',(1,1,.5),20)
    m.cyl((x,y,z0+h-4),(x,y,z0+h+4),2.2,'Krom',12); m.cyl((x-5,y,z0+h+3),(x+2,y,z0+h+3),1.8,'Koyu',10)
    for z in (z0+16,z0+h-20): m.cyl((x,y,z),(x,y,z+3),r+.5,'Koyu',22)
def kask(m,x,y,z,mt='Kirmizi'):
    m.sph((x,y,z+3),12,mt,(1.15,.95,1.0),22); m.cyl((x,y,z),(x,y,z+2),16.5,mt,26,14); m.box((x+11,y-3,z+6),(x+15,y+3,z+15),'Reflektor',1); m.box((x-13,y-1,z+13),(x+12,y+1,z+17),mt,1)
def cizme(m,x,y,z):
    for d in (-6.5,6.5):
        m.cyl((x,y+d,z+3),(x,y+d,z+34),5.4,'Lastik',14,6.2); m.sph((x+7,y+d,z+4.5),5.2,'Lastik',(1.7,.95,.9),14); m.box((x-6,y+d-5,z),(x+16,y+d+5,z+2.4),'Sari',1); m.cyl((x,y+d,z+30),(x,y+d,z+35),6.7,'Sari',14)
def acikdolap(m,n,w,x0,y0,z0,d=52,h=210,face=1,wm='Kirmizi',ful=True,axis='x'):
    # sirt y0'da, yuzu +y*face; bolmeler x boyunca
    F=lambda a,b,c:(a,y0+face*b,c)
    m.box(F(x0,0,z0+8),F(x0+n*w,2,z0+h),'Gri')
    for i in range(n+1): m.box(F(x0+i*w-1.5,0,z0),F(x0+i*w+1.5,d,z0+h),wm,.6)
    for z in (8,168,h-2): m.box(F(x0,0,z0+z),F(x0+n*w,d,z0+z+2.5),wm,.6)
    m.cyl(F(x0,d*.5,z0+160),F(x0+n*w,d*.5,z0+160),1.4,'Krom',10)
    m.box(F(x0,d-1,z0+h-9),F(x0+n*w,d+.5,z0+h+1),wm,.5)
def raf(m):
    n=8;w=66;x0=-715; acikdolap(m,n,w,x0,Y0,2)
    isim=['YILMAZ','DEMİR','KAYA','ÇELİK','ŞAHİN','ARSLAN','KOÇ','AYDIN']
    for i in range(n):
        x=x0+w*(i+.5); ceket(m,x,Y0+27,148,math.pi/2+random.uniform(-.12,.12),.92,i); hanger(m,x,Y0+27,148)
        kask(m,x-6,Y0+27,172.5,'Kirmizi' if i%4 else 'Beyaz'); cizme(m,x-6,Y0+20,12.5)
        m.box((x-16,Y0+52.5,204),(x+16,Y0+53,211),'Beyaz'); m.text(isim[i],(x,Y0+53.4,207.5),6,.5,'Koyu','+y')
dis('SM_Ist_KiyafetDuvari',raf)
# --- alet duvari, tezgah, hortum rulolari
def rulo(m,x,y,z,ax='y',R=22):
    for r in range(5,R,4): m.torus((x,y,z),r,2.4,'Hortum',ax,26,6)
    d=Vector((0,3,0)) if ax=='y' else Vector((3,0,0)); m.cyl(Vector((x,y,z+R+1))-d,Vector((x,y,z+R+1))+d*1.2,3,'Krom',12)
def alet(m):
    x0,x1=-165,95; y=Y0
    m.box((x0,y,2+92),(x1,y+68,98),'Parke',1); 
    for x in (x0+4,x1-4): 
        for yy in (y+5,y+62): m.box((x-3,yy-3,2),(x+3,yy+3,94),'Kirmizi')
    m.box((x0+4,y+4,28),(x1-4,y+64,31),'Celik')
    for k in range(3): m.box((x1-70,y+10,34+k*19),(x1-10,y+66,51+k*19),'Kirmizi',1); 
    for k in range(3): m.box((x1-55,y+66,42+k*19),(x1-25,y+68.5,44+k*19),'Krom')
    m.box((x0,y,110),(x1,y+2.5,250),'Gri'); 
    for i in range(12):
        for j in range(6): m.cyl((x0+14+i*21,y+2.4,122+j*22),(x0+14+i*21,y+2.7,122+j*22),.9,'Koyu',6)
    # baltalar
    for i in range(3):
        a=x0+25+i*30; m.cyl((a,y+7,135),(a,y+7,222),1.7,'Sari',10); m.box((a-4,y+5.6,212),(a+17,y+8.4,220),'Kirmizi',.8); m.box((a+15,y+6,205),(a+18,y+8,227),'Celik',.8)
    # levyeler, kanca, kurek
    for i in range(2): a=x0+122+i*13; m.cyl((a,y+6,130),(a,y+6,215),1.3,'Koyu',8); m.cyl((a,y+6,215),(a+6,y+6,222),1.3,'Koyu',8)
    a=x0+160; m.cyl((a,y+7,150),(a,y+7,238),1.6,'Parke',10); m.box((a-11,y+5.5,122),(a+11,y+8,152),'Celik',2)
    # hidrolik ayirici
    a=x0+205; m.cyl((a,y+11,188),(a,y+11,228),6.5,'Kirmizi',16); m.box((a-9,y+7,228),(a+9,y+15,236),'Koyu',2)
    for s in (-1,1): m.box((a+s*3-3,y+8,146),(a+s*3+3,y+14,190),'Celik',1,Matrix.Rotation(s*.17,3,'Y'),(a,y+11,190))
    # mengene ve kutular
    m.box((x0+20,y+30,98),(x0+42,y+58,104),'Mavi',1); m.box((x0+23,y+34,104),(x0+39,y+42,118),'Mavi',1); m.box((x0+23,y+47,104),(x0+39,y+53,118),'Mavi',1); m.cyl((x0+31,y+53,111),(x0+31,y+72,111),1.5,'Krom',10)
    m.box((x0+80,y+20,98),(x0+130,y+45,122),'Kirmizi',2); m.box((x0+92,y+30,122),(x0+118,y+35,127),'Koyu',1)
    # hortum askisi
    for i in range(3):
        for j in range(2):
            a=135+i*58; z=95+j*62
            m.box((a-3,y,z+24),(a+3,y+16,z+27),'Celik'); rulo(m,a,y+10,z)
    m.box((108,y,182),(276,y+2,200),'Kirmizi'); m.text('HORTUM',(192,y+2.6,191),13,1,'Beyaz','+y')
    m.box((x0,y+2.5,253),(x1,y+3.5,270),'Kirmizi'); m.text('KURTARMA EKİPMANI',((x0+x1)/2,y+4,261),12,1,'Beyaz','+y')
dis('SM_Ist_AletDuvari',alet)
# --- arka duvar: tup rafi, harita panosu, servis kapisi; egzoz hortumu
def arka(m):
    x=X0
    m.box((x,-330,2),(x+45,-130,8),'Kirmizi',1)
    for z in (45,): m.box((x,-330,z),(x+4,-130,z+5),'Kirmizi'); m.box((x+41,-330,z),(x+45,-130,z+5),'Kirmizi',.6)
    for y in (-330,-230,-134): m.box((x,y,2),(x+45,y+4,75),'Kirmizi',.6)
    for i in range(8):
        for d in (12,32): tup(m,x+d,-314+i*24.2-(0 if i<4 else -2),8)
    m.box((x,-330,175),(x+2,-130,195),'Kirmizi'); m.text('SOLUNUM CİHAZI (SCBA)',(x+2.6,-230,185),13,1,'Beyaz')
    # bolge haritasi
    m.box((x,-60,115),(x+3,160,255),'Koyu',.8); m.box((x+3,-55,120),(x+3.6,155,250),'Harita')
    rnd=random.Random(3)
    for k in range(6): a=-45+k*36; m.box((x+3.6,a,120),(x+3.8,a+4,250),'Beyaz')
    for k in range(5): a=132+k*25; m.box((x+3.6,-55,a),(x+3.9,155,a+3),'Beyaz')
    m.tube([(x+3.9,-55,150),(x+3.9,-10,165),(x+3.9,40,158),(x+3.9,90,190),(x+3.9,155,205)],2.2,'Mavi',6)
    for k in range(7): c=(x+4.5,rnd.uniform(-40,140),rnd.uniform(130,240)); m.sph(c,1.8,'Kirmizi',seg=10)
    m.text('MÜDAHALE BÖLGESİ',(x+3.4,50,263),12,.8,'Koyu')
    # servis kapisi
    m.box((x,215,2),(x+4,315,212),'Gri',.8); m.box((x,207,2),(x+7,215,220),'Koyu'); m.box((x,315,2),(x+7,323,220),'Koyu'); m.box((x,207,212),(x+7,323,220),'Koyu')
    m.box((x+4,225,100),(x+10,237,103),'Krom',.8); m.box((x+4,240,140),(x+4.4,290,195),'Cam')
    # egzoz tahliye
    m.box((-1150,196,392),(-340,204,400),'Celik'); 
    P=[Vector(p) for p in ((-768,200,440),(-770,200,392),(-778,198,320),(-795,188,235),(-806,162,155),(-798,125,95),(-772,95,70),(-748,78,64),(-720,65,64))]; Q=[]
    for i in range(1,len(P)-2):
        for k in range(12):
            t=k/12; a,b,c,d=P[i-1:i+3]; Q.append(.5*((2*b)+(c-a)*t+(2*a-5*b+4*c-d)*t*t+(3*b-a-3*c+d)*t**3))
    m.tube(Q,8,'Sari',14)
    for q,w in list(zip(Q,Q[1:]))[::3]: m.cyl(q,q+(w-q)*.35,8.7,'Koyu',14)
    for k in range(6): pass
    m.cyl((-760,200,388),(-760,200,404),12,'Koyu',16)
    # takoz ve koniler
    for y in (150,-150): m.box((-590,y-9,2),(-565,y+9,16),'Sari',3)
dis('SM_Ist_ArkaDonanim',arka)
def koni(m,x,y):
    m.box((x-16,y-16,2),(x+16,y+16,5),'Lastik',1); m.cyl((x,y,5),(x,y,62),11,'Kirmizi',20,2.5); m.cyl((x,y,26),(x,y,38),7.9,'Beyaz',20,6.1)
def merdivenalti(m):
    y=Y1
    # el merdivenleri (duvarda yatay)
    for k,z in enumerate((150,)):
        pass
    # kompresor
    m.cyl((-560,455,42),(-440,455,42),24,'Mavi',24); m.sph((-560,455,42),24,'Mavi',(.4,1,1),20); m.sph((-440,455,42),24,'Mavi',(.4,1,1),20)
    m.box((-535,432,66),(-465,478,71),'Koyu',1); m.box((-528,440,71),(-492,470,102),'Koyu',3); m.cyl((-480,440,86),(-480,470,86),14,'Gri',18); m.cyl((-505,434,86),(-505,440,86),17,'Celik',20)
    for x in (-555,-445): m.cyl((x,430,12),(x,436,12),10,'Lastik',18); m.cyl((x,474,12),(x,480,12),10,'Lastik',18)
    # jenerator
    m.box((-660,430,4),(-590,485,10),'Koyu',1); m.box((-655,434,10),(-595,481,55),'Kirmizi',4); m.box((-657,440,20),(-654,475,45),'Koyu',1)
    for p in ((-662,428),(-588,428),(-662,487),(-588,487)): m.cyl((p[0],p[1],4),(p[0],p[1],66),1.6,'Koyu',10)
    for a,b in (((-662,428,66),(-588,428,66)),((-662,487,66),(-588,487,66))): m.cyl(a,b,1.6,'Koyu',10)
    # kopuk bidonlari
    for i in range(4):
        x=-790-i*36; m.box((x-14,y-34,2),(x+14,y-6,44),'Mavi' if i%2 else 'Beyaz',3); m.cyl((x,y-20,44),(x,y-20,49),4,'Kirmizi',12)
    koni(m,-20,470); koni(m,20,485); koni(m,300,-300)
    # duvara asili uzatma merdiveni
    for z in (172,212): m.box((60,y-9,z),(310,y-4,z+7),'Celik',.8)
    for k in range(9): m.cyl((75+k*27.5,y-6.5,178),(75+k*27.5,y-6.5,214),1.6,'Celik',10)
    for x in (110,260): m.box((x-3,y-12,168),(x+3,y,172),'Kirmizi')
    # bilgilendirme panosu
    m.box((90,y-3,235),(290,y,330),'Koyu',.8); m.box((95,y-3.6,240),(285,y-3,325),'Beyaz')
    m.text('NÖBET ÇİZELGESİ',(190,y-4,313),11,.6,'Kirmizi','-y')
    for r in range(6): m.box((103,y-3.9,298-r*10),(277,y-3.6,298.6-r*10),'Koyu')
    for c in range(8): m.box((103+c*24.8,y-3.9,248),(103.6+c*24.8,y-3.6,298),'Koyu')
    rnd=random.Random(5)
    for r in range(5):
        for c in range(7):
            if rnd.random()<.55: m.box((108+c*24.8,y-3.9,290-r*10),(122+c*24.8,y-3.6,295-r*10),rnd.choice(['Kirmizi','Mavi','Sari']))
dis('SM_Ist_SagDonanim',merdivenalti)
# --- yatakhane: kapali metal dolaplar, zil, masa ustu telsiz, lambalar
def dolaplar(m):
    y=Y1; z=431
    for i in range(6):
        x=-1010+i*41
        m.box((x,y-50,z+8),(x+40,y,z+190),'Gri',.8); m.box((x+1.5,y-51.5,z+11),(x+38.5,y-50,z+187),'Kirmizi',.6)
        for k in range(5):
            for zz in (z+160,z+30): m.box((x+10,y-52,zz+k*4),(x+30,y-51.4,zz+k*4+1.6),'Koyu')
        m.box((x+32,y-54,z+95),(x+35,y-51.5,z+110),'Krom',.6); m.box((x+13,y-52.1,z+140),(x+27,y-51.5,z+148),'Beyaz'); m.text(str(i+1),(x+20,y-52.4,z+144),6,.5,'Koyu','-y')
    m.box((-1010,y-46,z),(-764,y-2,z+8),'Koyu')
    m.box((-1000,y-95,z+42),(-774,y-60,z+46),'Parke',1)
    for x in (-985,-790): m.box((x-3,y-92,z),(x+3,y-63,z+42),'Koyu',.6)
dis('SM_Ist_MetalDolaplar',dolaplar)
def yatakhane(m):
    z=431
    # nobet masasi, telsiz konsolu, iki ekran
    m.box((-420,110,z+72),(-345,290,z+76),'Parke',1)
    for y in (114,280): m.box((-415,y,z),(-350,y+6,z+72),'Koyu',.6)
    for y,t in ((160,.25),(222,-.1)):
        m.box((-372,y-27,z+90),(-369,y+27,z+124),'Koyu',1,Matrix.Rotation(t,3,'Z')); m.box((-372.6,y-25,z+92),(-372,y+25,z+122),'Mavi',0,Matrix.Rotation(t,3,'Z'),(-370.5,y,z+107)); m.cyl((-368,y,z+76),(-368,y,z+95),1.8,'Koyu',10); m.box((-378,y-10,z+76),(-358,y+10,z+77.5),'Koyu',.5)
    m.box((-405,165,z+76),(-392,208,z+78),'Koyu',.5); m.box((-404,240,z+76),(-378,275,z+88),'Koyu',1.5); m.cyl((-404.5,250,z+82),(-404,250,z+82),3,'Kirmizi',10)
    m.tube([(-390,258,z+88),(-396,258,z+102),(-406,256,z+108)],.7,'Koyu',6); m.sph((-407,256,z+108),2,'Koyu',seg=10)
    # alarm zili + hoparlor, saat
    m.cyl((X0,-20,z+215),(X0+5,-20,z+215),13,'Kirmizi',24); m.sph((X0+5,-20,z+215),11,'Kirmizi',(.6,1,1),20)
    m.cyl((X0,-60,z+215),(X0+4,-60,z+215),14,'Beyaz',28); m.cyl((X0+3.8,-60,z+215),(X0+4.4,-60,z+215),12.5,'Beyaz',28); m.torus((X0+4,-60,z+215),14,1.2,'Koyu','x',28,6)
    m.box((X0+4.4,-60.6,z+215),(X0+4.8,-59.4,z+225),'Koyu'); m.box((X0+4.4,-60,z+214.4),(X0+4.8,-52,z+215.6),'Koyu')
    # direk uyari halkasi ve levha
    m.box((-1005,Y0,z+226),(-775,Y0+2,z+248),'Kirmizi'); m.text('KIYAFETİNİ GİY - DİREKTEN İN',(-890,Y0+2.6,z+237),12,1,'Beyaz','+y')
dis('SM_Ist_Yatakhane',yatakhane)
def direkhalka(m):
    m.torus((-660,-260,3),34,2.5,'Sari','z',36,8); m.cyl((-660,-260,2),(-660,-260,3.6),33,'Koyu',36)
    m.cyl((-660,-260,455),(-660,-260,800),5.5,'Sari',20); m.cyl((-660,-260,776),(-660,-260,784),14,'Koyu',24)
dis('SM_Ist_DirekTaban',direkhalka)
def lambalar(m):
    for x,y,z in ((-200,-330,784),(60,-330,784),(-200,370,784),(60,370,784),(-1100,60,776),(-820,60,776),(-540,60,776),(-1000,-60,406),(-600,-60,406)):
        m.box((x-65,y-9,z-10),(x+65,y+9,z-2),'Gri',1.5); m.box((x-62,y-7,z-12),(x+62,y+7,z-9.8),'Lamba')
        if z>700:
            for d in (-50,50): m.cyl((x+d,y,z-2),(x+d,y,820),.5,'Koyu',6)
dis('SM_Ist_Lambalar',lambalar)
# --- yan bina (idare) ve hortum kurutma kulesi: yalniz dis gorunus
def ek(m):
    x0,x1,y0,y1,h=-760,330,Y1+36,Y1+620,470
    holes(m,'x',x1-30,x1,y0,y1,-10,h,[(y0+70,y0+430,0,340),(y0+470,y0+560,120,240)],'Tugla')
    m.box((x0,y1-30,-10),(x1-30,y1,h),'Tugla'); m.box((x0,y0,-10),(x0+30,y1-30,h),'Tugla'); m.box((x0,y0,h-20),(x1,y1,h),'Cati')
    for p,q in (((x0-8,y1-36,h),(x1+8,y1+8,h+12)),((x1-36,y0,h),(x1+8,y1+8,h+12)),((x0-8,y0,h),(x0+36,y1+8,h+12))): m.box(p,q,'Koyu')
    for k in range(6): 
        m.box((x1-22,y0+70,k*57),(x1-14,y0+430,k*57+55),'Kirmizi',1.2)
        if k in (3,): 
            for j in range(4): m.box((x1-14.5,y0+92+j*84,k*57+12),(x1-13,y0+156+j*84,k*57+43),'Lamba' if 0 else 'Cam')
    for a,b,c,d in ((y0+58,y0+70,0,352),(y0+430,y0+442,0,352),(y0+58,y0+442,340,352)): m.box((x1-28,a,c),(x1+6,b,d),'Kirmizi',1)
    window(m,'x',x1-15,y0+470,y0+560,120,240,2,2)
    m.box((x1,y0+40,370),(x1+3,y0+460,440),'Beyaz',1); m.text('İTFAİYE MERKEZİ',(x1+5,y0+250,405),44,4,'Kirmizi')
    m.box((x1,y0,60),(x1+2,y0+58,90),'Kirmizi'); m.box((x1,y0+442,60),(x1+2,y1,90),'Kirmizi')
    m.box((x1,y0+60,-8),(x1+105,y0+440,1),'Beton')
dis('SM_Ist_IdareBinasi',ek)
def kule(m):
    a,b,c,d,h=X0-35,X0+265,Y1+36,Y1+336,1280
    m.box((a,c,-10),(b,d,h),'Tugla'); m.box((a-8,c-8,h),(b+8,d+8,h+14),'Koyu'); m.box((a+20,c+20,h+14),(b-20,d-20,h+50),'Kirmizi',2)
    m.box((a-3,c-3,1010),(b+3,d+3,1040),'Kirmizi'); m.box((a-3,c-3,1190),(b+3,d+3,1200),'Beyaz')
    for z in (560,760,1080): 
        m.box((b-1,(c+d)/2-28,z),(b+2,(c+d)/2+28,z+90),'Koyu',1); m.box((b+1,(c+d)/2-24,z+4),(b+2.6,(c+d)/2+24,z+86),'Cam')
    m.text('112',(b+4,(c+d)/2,1120-15),0.01,1,'Kirmizi') if 0 else None
    m.cyl((a+60,c+60,h+50),(a+60,c+60,h+330),2.5,'Celik',10)
    for k in range(4): m.cyl((a+30,c+60,h+150+k*45),(a+90,c+60,h+150+k*45),1.2,'Celik',8)
    m.sph((a+60,c+60,h+333),6,'Kirmizi',seg=12)
dis('SM_Ist_Kule',kule)
# --- oyundaki giyinme dolabi (kendi merkezli, yuzu +X)
def don(m): # x<->y: y'ye bakan dolabi +x'e cevir
    m.bm.transform(Matrix.Rotation(-math.pi/2,4,'Z'))
def gd(m):
    acikdolap(m,1,110,-55,-29,0,56,210); m.box((-55,-27,40),(55,27,42.5),'Kirmizi',.6)
    cizme(m,-26,-6,42.5) if 0 else None
    m.box((-40,27.5,199),(40,28,209),'Beyaz'); m.text('NÖBETÇİ İTFAİYECİ',(0,28.4,204),7,.5,'Koyu','+y')
    m.box((20,-26,42.5),(48,-22,140),'Koyu',.6)
    don(m)
    cizme(m,4,-26,42.5)
dis('SM_GiyinmeDolabi',gd)
m=M('SM_ItfaiyeciCeketi'); ceket(m,0,0,40,0,1.0,11); hanger(m,0,0,40); m.done()
m=M('SM_OksijenTupu'); tup(m,0,0,-29); m.done()
print('TOPLAM',sum(len(o.data.polygons) for o in bpy.data.objects if o.type=='MESH'))
bpy.ops.wm.save_as_mainfile(filepath='/home/claude/ist/ist.blend')
import os; os.makedirs(OUT,exist_ok=True)
for o in list(bpy.data.objects):
    if o.type!='MESH': continue
    bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.context.view_layer.objects.active=o
    bpy.ops.export_scene.fbx(filepath=f'{OUT}/{o.name}.fbx',use_selection=True,apply_unit_scale=True,apply_scale_options='FBX_SCALE_NONE',axis_forward='-Z',axis_up='Y',mesh_smooth_type='FACE',use_tspace=False,bake_space_transform=False)
